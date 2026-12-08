# Speaker notes: Beyond the Bench — Testing STM32 Firmware Without the Hardware

One section per slide, in presentation order.

## 1. Beyond the bench

Welcome. The one-line version of this session: if your firmware can also run as a Linux process, you can test it like ordinary software, quickly, in CI and at scale. We’ll cover why, the philosophy behind it, the tooling, and then a real example from the 802.1X work. After the talk you’ll get lab material to work through on your own.

## 2. What we’ll cover

Five parts plus the labs. Parts one to three are general and apply to any firmware feature. Part four is the toolbox. Part five makes it concrete with 802.1X, which I built alongside the test pipeline. Then you go hands-on.

## 3. Testing only on the board doesn’t scale

Ask the room: how long does it take you to go from a code change to knowing whether it works on the board? Most answers will be minutes, not seconds. And how often has a bench failure turned out to be a cable? Those two things together are why on-target-only testing quietly limits how much we test.

## 4. Most bugs live in logic. Logic doesn’t need a board.

This is the core bet of the whole talk. The hardware-specific part of our firmware, the drivers and the peripheral setup, is real and needs real hardware. But it’s a thin layer. The bulk of the code, and the bulk of the bugs, sit above it. If we can run that bulk somewhere cheap, we can test it constantly.

## 5. One codebase, two build targets

The trick is not an emulator. We compile the same application code twice. On the STM32 it links the Cortex-M port of FreeRTOS and the ST HAL. On Linux it links the project’s own RTOS layer implemented on pthreads, so tasks become threads in one process, and drivers backed by Linux: a raw socket instead of the Ethernet MAC, files instead of flash. Everything above the seam is byte-for-byte the same source.

## 6. The seam is the architecture

This is the part that decides whether any of this works. If application code calls the vendor HAL directly, there’s nothing to swap. The fix is boring: small interfaces we own, one implementation per target, chosen by the build system. Keep the target-specific layer as thin as you can, because everything above it becomes testable on a laptop. The code is a simplified illustration of the pattern; in our tree the Linux side is Platform/Linux/lwip2/netif/ethernetif.c, an AF_PACKET raw socket that sends and receives raw Ethernet frames, which is exactly what 802.1X needs.

## 7. What the host build can and can’t tell you

Be explicit about this with your team and your lead, because overselling host testing is how it loses credibility. The host build is great at logic and interop. It says nothing about interrupts, DMA, memory limits or timing; the host build runs tasks as threads on a desktop scheduler. That’s what hardware-in-the-loop is for. The two complement each other.

## 8. Climb the test ladder

Each rung trades speed for fidelity. Push every test as low as it can go: if a unit test can catch it, don’t spend a container on it. If a container can catch it, don’t spend the rig on it. The rig is the scarcest thing we have, so it should only run what genuinely needs silicon. Note rung 4 runs the same suites as rung 3; we’ll see how on the next slides.

## 9. Six principles we test by

These are opinions, and I’d like you to argue with them. The two that matter most in practice: number four, because embedded code is usually tested on the happy path and fails in the field on the unhappy one. And number six: when a nightly fails at 3 a.m., whoever picks it up should have the packet capture and the logs attached, not a ticket that says “flaky, can’t reproduce”.

## 10. Abstract over the DUT, not the container

This is the single design decision I’d push hardest on. If the container is baked into your fixtures, every suite gets rewritten when the rig arrives. Tests talk to a DUT interface: start, stop, send RPC, read logs, get a network handle. One implementation drives a container running the Linux build; another drives a real board on a rig. This is a pattern to grow into, not something we have today: our current suites talk to the panel through the console client, as part two shows. Same test IDs, two targets, and you finally get a real answer to “does the container result predict the hardware result?”

## 11. The toolbox, layer by layer

Nothing here is exotic, and that’s the point: these are mainstream tools with big communities. The embedded-specific part is mostly in the build layer, getting one CMake tree to produce both the STM32 image and the Linux process, and in the isolate layer, where network namespaces and veth pairs give us private layer-2 links that behave like a cable between two devices.

## 12. Three layers, hard boundaries

The goal is that no feature gets its own bespoke test setup. Suites only declare and assert. The harness library owns everything reusable. Images are built once in CI. Today our 802.1X suites run on a purpose-built YAML runner rather than a shared harness; part two shows it in detail. This slide is the direction: build the next feature on a shared harness while moving the existing suites into it.

## 13. Every test run is data

Pass or fail per build is the least interesting thing a test suite produces. If every framework emits the same document shape and we ship it to Elasticsearch, we can ask real questions: which tier catches most bugs, which tests are flaky, whether duration is creeping up. The numbers in this example are illustrative. Two rules for the shipper: write the results file to disk first, and never fail the build because the results store is down.

## 14. 802.1X in one slide

A quick refresher for anyone who hasn’t touched 802.1X. Three roles: the supplicant is our device, the authenticator is the switch port, the authentication server is RADIUS. The device talks EAP over Ethernet, called EAPOL, to the switch; the switch relays it to RADIUS over UDP. With EAP-TLS the device presents a client certificate and must validate the server’s. Lots of state, lots of timers, lots of ways to fail: perfect for automated testing.

## 15. The testbed: three roles, one namespace

Three roles, and since part two goes deep, just the shape here. Our firmware’s Linux build is the supplicant. hostapd with the wired driver plays the switch port. FreeRADIUS is the authentication server. They all share one network namespace, and the panel’s end of a veth pair is the cable. Tests are YAML scenarios executed by a small runner that drives the shipping console client over FBP; run-tests.sh brings the containers up and stops and starts RADIUS for the outage test. Evidence today is the container logs, tcpdump on the authenticator side, and the client’s verbose FBP output.

## 16. Four traps that cost a day each

These are the ones I actually hit. Trap one is the classic: Docker networks are Linux bridges, and bridges drop the 802.1X group address by default, so the frames silently vanish and it looks exactly like a broken supplicant. Trap two: without turning off TX checksum offload you can ping the panel but TCP fails. Trap three took TLS tracing to find. Trap four: the switch is in the panel’s database, and writing it in the wrong place returns OK and changes nothing. Part two covers each in detail.

## 17. The negative matrix is where the value is

Rows from our two suites. The top four need the live environment: the happy path, the wrong server name, an outage and recovery. The bottom four come from the credential-lifecycle suite, which needs only a panel: the panel refuses broken credentials when they’re applied, long before any authentication. The wrong server name is the important one: plenty of embedded supplicants accept any server, which defeats the point of EAP-TLS. The happy path is one row; everything else is where firmware actually breaks.

## 18. What a test looks like

A real scenario, trimmed slightly. It stages a RADIUS server name the server’s certificate doesn’t carry, applies only that resource, switches 802.1X on and forces a reauthentication. The panel accepts the name, because nothing on the panel can know it’s wrong; the failure can only appear during the TLS handshake, and the test expects exactly that: RETRY_WAIT with a server-name mismatch. Adding a case is a few lines of YAML. Part two shows the runner behind it.

## 19. What a test looks like

A real scenario, trimmed slightly. It stages a RADIUS server name the server’s certificate doesn’t carry, applies only that resource, switches 802.1X on and forces a reauthentication. The panel accepts the name, because nothing on the panel can know it’s wrong; the failure can only appear during the TLS handshake, and the test expects exactly that: RETRY_WAIT with a server-name mismatch. Adding a case is a few lines of YAML. Part two shows the runner behind it.

## 20. How it runs today, and where CI fits

Honest status: today this all runs by hand. Build, run the unit tests, run the orchestration script, read the exit code and the logs. The second row is a proposal, not something that exists: the cheapest win is putting run-tests.sh into CI as a gate, because it already returns a non-zero exit code. JUnit output from the runner would let CI show per-scenario results, and from there we can start treating results as data.

## 21. Know what a green test means.

This is the honesty slide. When we report “802.1X passes in CI”, we must say what that covers. The protocol logic and certificate handling, yes. The physical link, the Ethernet driver and real timing, no. Those stay with the hardware rig. Being precise about this is what keeps people trusting the pipeline.

## 22. Four labs, at your own pace

The labs use a deliberately small device instead of 802.1X: a four-zone alarm controller, written like MCU firmware, that reports alarms to a monitoring station. Lab one is the seam: you write the OS layer on pthreads. Lab two drives it from outside with YAML scenarios. Lab three puts it in containers sharing one namespace, gated on a real health check. Lab four is the payoff: negative tests, a station outage, and proving the suite catches three bugs planted in the firmware. The guide has a tab per lab, and a reference solution exists for afterwards.

## 23. Three things to take home

If you remember one thing: the ability to run firmware as a Linux process is a design decision, not a tool you install. Everything else in this talk, the ladder, the containers, the CI, follows from it. Then open it up for questions and point people at the labs.
