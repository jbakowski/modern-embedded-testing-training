# Speaker notes: Under the Hood — Testing 802.1X on the Linux Target

One section per slide, in presentation order.

## 1. Under the hood

Part one was the why and the philosophy. This one is the how: the actual code and configuration behind our 802.1X tests. Everything on these slides comes from the working setup in the firmware repository and python-fbp-api, and the last green run was eight checks passed, none failed.

## 2. What we’ll cover

Six parts. We follow the data path: first the firmware that’s being tested, then the network it lives in, then how the tests talk to it, then the test definitions themselves, and finally how a full run works and what we learned.

## 3. Three facts before we start

I want to set expectations honestly, because part one described where we want to go. Today: the device under test is genuinely the real firmware, not a mock. The tests are defined in YAML and run by a small purpose-built runner, not pytest; later there’s a slide mapping pytest concepts onto what we have. And nothing runs in CI yet; it’s run by hand. The last full run was eight checks, all green.

## 4. MODE=linux: the real firmware on a host

The Linux target is the firmware’s own build mode, MODE=linux, which defines EMULATOR. Everything in AppLayer and Platform/Common is the same source as on the panel. Only Platform/Linux differs: the project’s RTOS API implemented on pthreads, a network driver built on an AF_PACKET raw socket, and heap macros. Build the database mode first, then the Linux mode with the sanitizer off; we’ll see why later. The result is an ELF you run with a hardware id.

## 5. How the Linux build gets its network

The Linux network driver lives in Platform/Linux/lwip2/netif/ethernetif.c. It opens an AF_PACKET raw socket on the interface named in system.ini, here sim0; it used to use libpcap, but Docker’s veth doesn’t support libpcap’s timestamp ioctl reliably. The receive loop switches on ethertype and only passes IP, ARP and PPPoE up to lwIP; everything else is freed. EAPOL had to be added, behind LWIP_DOT1X. Before that, the authenticator was sending identity requests and the firmware never saw one. The right-hand snippet is simplified from the real switch.

## 6. Three build switches, deliberately scoped

Three switches make 802.1X work in the host build. USE_DOT1X is what starts the supplicant at all, and it’s scoped to EMULATOR rather than the whole platform, because the same host platform builds the database, code generation and CuTest modes. LWIP_DOT1X turns on the EAPOL path through lwIP. And SANITIZER must be false for the device under test, or the address-sanitizer build gets killed by a memory watchdog. That one is a gotcha we’ll come back to.

## 7. One namespace, one cable, six services

The whole environment is one network namespace, owned by a service called net. It creates a veth pair: the panel’s end is sim0, and everything else binds the other end, sim0host, at 192.168.156.1. hostapd is the wired authenticator; it relays to FreeRADIUS on localhost, since they share the namespace. dnsmasq hands the panel its address, always .50. The driver container runs the test client, and only starts when you run tests. Every service is still its own container, so we can stop RADIUS on its own, which the outage scenario needs.

## 8. docker-compose.yml: the four lines that matter

An excerpt of the real compose file. Four things carry the design. network_mode service:net is how every container shares one namespace. The healthcheck on net plus condition service_healthy means nothing starts until the veth pair exists. The panel runs as root because of the raw socket and because the firmware writes its database into the build directory. And the driver is in the tools profile, so it only runs when you ask it to.

## 9. No bridge, by design

The single most expensive lesson. 802.1X frames go to a reserved group MAC address, and a Linux bridge, which is what Docker networks are, filters that range by default. Forwarding it needs group_fwd_mask bit 3 written under /sys, which is read-only inside a container. The symptom was the panel sitting in AUTHENTICATING and then reporting AUTH_TIMEOUT, while hostapd kept sending identity requests that never arrived. A bridge bought us nothing anyway, since every service shares one namespace. The second fix on this slide, TX checksum offload, is separate: without it you can ping the panel but TCP fails.

## 10. Six services, three images

The full cast. Only three images: the hostapd image, which also carries dnsmasq, iproute2, ethtool and tcpdump, so it serves as net, hostapd and dhcp; the stock FreeRADIUS image; and a small driver image with Python and the client’s dependencies. The panel runs in the same builder image we already use for builds. Two small decisions worth knowing: RADIUS runs with -X so a rejected handshake is readable, and DHCP has a one-address pool because the veth MAC is random on every bring-up, so a reservation can’t be keyed to it.

## 11. The control path

This is the part people find surprising. The runner doesn’t speak the protocol itself. It launches console_app.py, the same interactive client a person would use, presses keys on its stdin and regex-matches its log lines on stdout. The client speaks FBP over a WebSocket to the panel’s web server, which calls into the credential manager. So the test path and the human path are identical. The pills are the actual keys: connect, log in, set the clock, open the 802.1X menu, upload files, set the resource mask, apply, flip the feature switch, read status.

## 12. Scripting the real client: gains and costs

Be honest about this design. Driving the shipping client means the test exercises exactly what a technician would, and we didn’t have to write a second FBP implementation. But the runner depends on menu keys and on the exact wording of log lines. The panel allows one FBP session per user and doesn’t release it immediately, so run-tests.sh waits 25 seconds between scenarios. And the client drops the file-transfer close response, so the runner falls back to a fixed settle after uploads. If that’s ever fixed, the runner gets faster and stricter automatically.

## 13. Turning a menu into an API

Two small ideas make the keypress approach robust. First, wait keeps a cursor into the output, so a pattern can never match a line that was already consumed by an earlier step. Second, every wait has a timeout, and every caller turns a timeout into a Failure with a sentence saying what didn’t happen. A scenario fails with “never connected” or “login rejected”, never by hanging forever. The real wait also holds a lock and checks whether the process has exited; that’s left out here for space. And note the clock: an emulated panel has no meaningful time, so certificate validity checks would be nonsense until the runner sets it.

## 14. Two suites, one schema

Two YAML files share one schema and one runner. The lifecycle suite in python-fbp-api has 36 scenarios, one of them parked, and only needs a panel; it checks what the credential manager accepts and rejects, as seen over the wire. The environment suite has five, one parked, and needs the full compose environment because it’s about the actual authentication. And under both sits the CuTest suite: 78 unit tests against the manager directly, so the YAML suites don’t re-test validation logic, they test the layers around it.

## 15. A scenario is data, not code

Here’s real YAML, trimmed slightly for space. Settings are suite-wide and become the console client’s command line. Scenario 100 wipes the active set, stages a valid certificate chain and trusted CA, applies everything, switches 802.1X on and forces a reauthentication, then expects no issues and a successful promotion. Scenario 101 touches nothing and polls the panel’s own status until it says AUTHENTICATED. Scenario 110 is the interesting negative: the panel accepts the wrong server name, because nothing on the panel can know it’s wrong, so the failure can only appear during the TLS handshake, and the panel reports exactly that.

## 16. The schema in three groups

The whole schema fits on one slide, in three groups. Setup keys say what state the panel should be in: staged files, passwords, server name, and whether to reset. Action keys are the thing under test. Expectation keys say what should come back, either from the action itself or from the panel’s own status. Masks and issue bits can be written by name, as a list of names, or as a number, so the YAML stays readable. Selection is deliberately minimal: run specific ids, or include the parked ones.

## 17. From YAML file to exit code

The runner’s main function, step by step. Load the YAML, filter by id or by the enabled flag, make sure the certificate fixtures are fresh, then run each scenario as its own client process. run_scenario returns a dictionary of what actually happened; check compares it with the expectations and returns the mismatches. The report prints PASS or FAIL per scenario, the exact command line to reproduce it, and expected versus got for each mismatch. The fixture age check is a nice detail: some certificates are generated as “expiring soon”, which only stays true for a few days.

## 18. pytest concepts, and what we have instead

For anyone who expected pytest, here’s the honest mapping. Most pytest ideas have an equivalent, just simpler and specific to this problem. The two real gaps are teardown, because scenarios clean up by resetting at the start of the next one, which makes ordering matter, and reporting, which is console output only, with no JUnit XML. Both matter once this goes into CI, and we’ll come back to that on the next-steps slide.

## 19. One PKI, and the trap of two identical names

The environment uses one PKI, the firmware’s, because it’s the only set that holds both the RADIUS server’s material and the panel’s. python-fbp-api has its own generator for the lifecycle suite, and its CA happens to have the same subject name with a different key. Provision the panel from that set while RADIUS serves the firmware set, and you get an unknown_ca rejection where every certificate looks correct by name. It took TLS tracing to find. The fix is simply pinning certs_dir. The fixture key password is a throwaway, so it’s fine to have in the suite.

## 20. run-tests.sh: eight checks in three acts

run-tests.sh is the orchestration layer above the runner, because the runner can’t stop containers. Act one: bring the environment up, wait for the panel’s web server, provision, authenticate, and confirm the panel got its DHCP lease, which proves it’s actually using the segment. Act two: the wrong server name, then put it back and authenticate again. Act three: stop RADIUS, force a fresh exchange and check it stalls, start RADIUS, check recovery. Eight checks; the dark boxes are the checks, the light ones are infrastructure steps. Note scenario 120 forces a reauth, because an already authorized session correctly stays authenticated when the server disappears.

## 21. What green looks like, and what red tells you

When a run is green, each component says so in its own log, and the table lists the exact lines. tcpdump on the authenticator side with the EAPOL ethertype shows the exchange itself. When something fails, the runner prints the scenario, the command line to reproduce it, and expected versus got for each field that didn’t match. The example output is illustrative, but the format is the real one. The first thing to reach for after that is -vv, which streams the client’s output with the raw FBP frames.

## 22. Assert on the panel’s own status

The primary assertion is the panel’s own view of itself, from getEapStatus: enabled, authenticated, the supplicant stage and the last failure reason. The stages are the supplicant’s enum: stopped, connecting, authenticating, authenticated, and retry-wait after a refusal. Asserting on this rather than on hostapd or RADIUS logs is what tells you whether the panel wasn’t configured or was configured and refused, and why. One subtlety: the failure reason describes the last attempt, not the current one. It’s cleared only by success, and a stalled attempt records AUTH_TIMEOUT only once it times out. So assert on the stage and treat the reason as diagnostic.

## 23. Six gotchas we actually hit

The six that cost real time. The bridge, the duplicate CA names and the checksum offload we’ve already seen. Number four is subtle: the 802.1X switch lives in the panel’s database, nested under the data-link object’s OPTS field, and updateObject merges only what it’s sent, so writing the member at the wrong level returns OK and changes nothing. A complete, valid credential set authenticates nothing until that switch is written. Number five: the panel allows one FBP session per user and doesn’t release it immediately. Number six: build the device under test without the address sanitizer. One more for your toolbox: supplicant tracing is compiled out in every build mode; the README says which three switches turn it on.

## 24. What’s unfinished, and where it could go

The left side is the honest list of what isn’t done, straight from the handoff notes. The right side is a set of proposals to discuss as a team, not commitments. The cheapest win is a CI stage: run-tests.sh already returns a non-zero exit code on failure, so wrapping it is mostly plumbing, and adding JUnit XML output to the runner would let CI show per-scenario results. A pytest adapter is a later option if we want fixtures, plugins and the wider ecosystem; the YAML could stay exactly as it is, with each scenario collected as a test.

## 25. Questions?

Where to start if you want to try it yourself: generate the certificates first, then follow the environment README, then the getting-started guide for the runner. Happy to pair with anyone who wants to add a scenario.
