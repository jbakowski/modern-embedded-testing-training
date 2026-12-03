# Lab 4: Break it on purpose

You will write the negative matrix and an outage test, wire every suite into
one script with an exit code, and then prove the suite catches three bugs
planted in the firmware.

**Goal:** a suite you can trust, because you have watched it fail for the
right reasons.

**Work in:** `starter/` (labs 1 to 3 are already done there).
**Compare with:** `solution/`, which has `run-tests.sh`.

## Runner additions

| Feature | What it does |
| --- | --- |
| `send_raw: "..."` | Sends bytes exactly as written, no newline added; YAML `\x00`-style escapes allowed in double quotes |
| A step with only `expect` | Reads the next reply without sending; for several commands sent in one write |
| `hold: <s>` | The reply must keep matching for the whole time: "always", the opposite of `within` |
| `repeat: <n>` with nested `steps:` | Runs a block of steps n times |
| `--junit <file>` | Also writes JUnit XML, for CI |

## The negative matrix

Write `tests/negative.yaml` so each row below is a scenario, or a step in one.

| Input | Expected | Why it matters |
| --- | --- | --- |
| An empty line | `ERR BADCMD` | The parser's first edge case |
| `ping` in lower case | `ERR BADCMD` | Commands are case-sensitive |
| `ARM 0`, `ARM 5`, `STATUS -1`, `TRIGGER one`, `DISARM` | `ERR BADZONE` | Bounds and parsing, both sides |
| `ARM 1 2`, `PING now` | `ERR BADCMD` | Extra arguments are not ignored |
| A line of 65 or more characters | `ERR TOOLONG`, then `PING` answers `PONG` | Refuses, and recovers |
| Binary garbage, such as `\x00\xff\x1b[2J` | `ERR BADCMD`, then `PONG` | Survives what a fuzzer would send |
| `PING` ending in `\r\n` | `PONG` | Windows terminals send CRLF |
| `PING`, `STATUS 1`, `VERSION` in one write | Three replies, in that order | Framing does not depend on timing |
| `ARM` on a zone in ALARM | `ERR BADSTATE`, zone stays ALARM | The state machine holds |
| `TRIGGER` on a disarmed zone | `OK`, zone stays DISARMED | No alarm from nothing |

## The outage

Add three scenarios to `reporting.yaml`, all `enabled: false`, because each
needs the station stopped or started around it:

1. **210, station stopped.** Arm and trigger a zone; `QUEUE 1 DROPPED \d+` must
   **hold** for 3 s.
2. **230, station still stopped.** Raise 20 more alarms with `repeat` (arm,
   trigger, disarm). The device holds 16 queued plus 1 in flight, so expect
   `QUEUE 17` and a non-zero `DROPPED`.
3. **220, station restarted.** With `reset: false`, `QUEUE 0` must arrive
   **within** 15 s.

## run-tests.sh

One script runs everything in acts and exits 0 (all green), 1 (a test failed)
or 2 (the environment would not start):

1. `docker compose up -d --build --wait net firmware station`; if that fails,
   print the logs and exit 2.
2. Run `scenarios.yaml`, `negative.yaml` and scenario 200, each with
   `--junit results/<name>.xml`.
3. `docker compose stop station`, then run 210 and 230.
4. `docker compose start station`, then run 220.
5. Save `docker compose logs` to `tests/results/`, run `docker compose down`,
   and exit with the right code.

Keep going after a failed act: one red suite should not hide the others. Pass
`BUGS` through to the firmware build: in compose,
`args: { BUGS: "${BUGS:-}" }`.

## Prove it catches bugs

The firmware has three bugs behind compile flags. Run
`BUGS=-D<flag> ./run-tests.sh` for each; every run must exit 1.

| Flag | What it breaks | Caught by your scenario |
| --- | --- | --- |
| `BUG_NO_RETRY` | Gives up on an unacknowledged alarm after one try | |
| `BUG_ARM_IN_ALARM` | Lets `ARM` succeed on a zone in ALARM | |
| `BUG_TRIGGER_DISARMED` | Lets a disarmed zone raise an alarm | |

## Done when

- [ ] `./run-tests.sh` exits 0 on the clean firmware.
- [ ] It exits 1 for each of the three flags, and you have filled in the last column above.
- [ ] `tests/results/` holds one JUnit file per act and the container logs.

## Think about

- With `BUG_NO_RETRY`, which of 210, 230 and 220 still pass? Why is the
  "eventually" check alone not enough?
- Run the clean suite 20 times in a loop. Does anything fail even once? A test
  that is green 19 times in 20 is not green.
- Stretch: add a CI job that runs `./run-tests.sh` on every push and publishes
  `tests/results/*.xml`. Then plant a fourth bug of your own and write the
  scenario that catches it.
