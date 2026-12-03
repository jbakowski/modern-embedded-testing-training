# Lab 2: Drive it from outside

You will finish a small client and a runner so that tests are written as YAML
data, and every failure is a sentence, never a hang. Everything is driven over
the device's real protocol, as a person with `nc` would.

**Goal:** adding a test means adding a few lines of YAML, and a dead device
fails the suite in seconds with a reason.

**Work in:** `starter/` (Lab 1's OS layer is already done there).
**Compare with:** `solution/`.

## What you get

- `tests/client.py`: connects and sends; you write `read_line()`.
- `tests/runner.py`: loads the YAML, selects scenarios, prints results; you
  write `run_step()` and `run_scenario()`.
- `tests/scenarios.yaml`: two example scenarios.

## The scenario format

```yaml
settings:
  host: 127.0.0.1
  port: 5000
  timeout: 2.0            # seconds to wait for any single reply

scenarios:
  - id: 40
    name: A trigger on an armed zone raises an alarm
    steps:
      - send: ARM 1
        expect: OK          # a regex the WHOLE reply must match
      - send: TRIGGER 1
        expect: OK
      - send: STATUS 1
        expect: ZONE 1 ALARM
```

| Key | Meaning |
| --- | --- |
| `id`, `name` | Stable id for `--only`, and a sentence saying what must be true |
| `enabled: false` | Parked: skipped unless `--all` or `--only` names it |
| `reset: false` | Skip the reset; by default every zone is disarmed before the steps |
| `send` | One command line |
| `expect` | A regular expression for the next reply, matched with `re.fullmatch` |

## Steps

1. **`read_line(timeout)`.** Compute a deadline once. Loop on `recv()` into a
   buffer until it holds a newline, setting the socket timeout to whatever time
   is left. One reply can arrive in several chunks, and one chunk can hold
   several replies: keep the leftovers. Raise `DeviceError` on timeout, on a
   closed connection and on socket errors, each with its own message.
2. **`run_scenario()`.** Open a fresh connection per scenario. Unless
   `reset: false`, send `DISARM 1` to `DISARM 4` first and check each answer.
   Then run the steps in order.
3. **`run_step()`.** Send, read one line, `fullmatch` it. On a mismatch raise
   `Failure` with the step number, what was sent, what was expected and what
   came back.
4. Build and start the firmware (`make && ./build/zonectl`), then run the
   examples: `cd tests && python3 runner.py scenarios.yaml`.
5. Add scenarios until every row of the
   [command table](../README.md#commands) has at least one.
6. Stop the firmware with Ctrl-C and run the suite again. Watch how it fails.

A good failure reads like this:

```text
FAIL    40  A trigger on an armed zone raises an alarm
            step 3: sent 'STATUS 1', expected 'ZONE 1 ALARM', got 'ZONE 1 ARMED'

1 passed, 1 failed
```

## Done when

- [ ] Both example scenarios pass.
- [ ] Every row of the command table has a scenario; that is at least six.
- [ ] With the firmware stopped, every scenario fails with a reason within a few seconds, and the exit code is 1.
- [ ] `--only 10` runs one scenario, and a scenario with `enabled: false` is skipped.

## Think about

- Why `fullmatch` and not `search`? Write a reply that `search` would wrongly accept.
- The runner resets at the start of each scenario instead of cleaning up at
  the end. What does that buy, and what does it cost?
- Stretch: add `--junit results.xml` so a CI server can show per-scenario
  results. You will want it in Lab 4.
