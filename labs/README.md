# Labs: firmware as a Linux process

Four self-paced labs take a small toy firmware from "runs only on a board" to
"tested in containers, with an exit code CI can use". They teach the
techniques from the two talks without the weight of 802.1X: the device is a
tiny alarm-zone controller you can understand in ten minutes.

| Lab | You build | What it teaches | Rough time |
| --- | --- | --- | --- |
| [1. A second target](lab-1-a-second-target) | The Linux OS layer, on pthreads | The seam: same app code, two targets | 1–2 h |
| [2. Drive it from outside](lab-2-drive-it-from-outside) | A client and a YAML-driven runner | Tests as data; timeouts, never hangs | 1–2 h |
| [3. Put it in a box](lab-3-put-it-in-a-box) | Containers, a shared namespace, a peer | Reproducible environments, health gates | 1–2 h |
| [4. Break it on purpose](lab-4-break-it-on-purpose) | The negative matrix and an outage test | Negative paths; proving the suite catches bugs | 2 h |

Each lab folder has the same shape:

- `README.md`: the reading sheet: goal, steps, a **Done when** checklist, questions.
- `starter/`: the code you work in. It already contains the previous lab's
  reference solution, so you can start any lab fresh.
- `solution/`: the reference solution. Try first, compare after:
  `diff -ru starter solution`.

## Prerequisites and setup

You need a Linux shell, a C compiler, Python with PyYAML, and Docker for labs
3 and 4. No board, no debugger, no network hardware.

| Tool | Version | Needed for |
| --- | --- | --- |
| Linux or WSL2 (Ubuntu 22.04 or newer) | any recent | everything |
| gcc, make | any recent gcc | labs 1–4 |
| Python, PyYAML | Python 3.10+ | labs 2–4 |
| Docker Engine with Compose | Compose v2 | labs 3–4 |
| netcat (`nc`) | any | handy for poking the device by hand |

On Ubuntu or WSL:

```bash
sudo apt install build-essential python3 python3-yaml netcat-openbsd
# Docker: Docker Desktop with WSL integration, or docker-ce inside WSL
docker compose version
```

The code is laid out the way a real firmware tree is: application code that
knows nothing about the OS, and one folder per target behind the seam.

```text
include/osal.h        the seam: tasks, queues, mutexes, time
include/net.h         a minimal socket layer
app/                  the application: zones, commands, reporting
port/linux/           the Linux target (you finish osal_linux.c in Lab 1)
port/freertos/        the same seam on FreeRTOS, for comparison (not built)
tests/                test_osal.c, then your runner and suites
tools/station.py      the monitoring station the device reports to
Makefile
```

## The device: zonectl

zonectl is a four-zone alarm controller: about 500 lines of application C, a
few tasks, one event queue. It is small enough to read in ten minutes and has
the same shape as real firmware: a state machine, a command protocol, and
events it must deliver to a remote peer.

### Zones

Each zone is DISARMED, ARMED or ALARM. A trigger on an armed zone raises an
alarm and queues an event for the monitoring station. Arming a zone that is in
alarm is refused: it must be disarmed first.

```mermaid
stateDiagram-v2
    direction LR
    DISARMED --> ARMED: ARM
    ARMED --> ALARM: TRIGGER (event queued)
    ALARM --> DISARMED: DISARM
    ARMED --> DISARMED: DISARM
    note right of ALARM: ARM here gives ERR BADSTATE
    note left of DISARMED: TRIGGER here is ignored
```

### Commands

The device listens on TCP port 5000. Every command is one line, and every
line gets exactly one line back.

| Command | Reply | Notes |
| --- | --- | --- |
| `PING` | `PONG` | Liveness check |
| `VERSION` | `ZONECTL 1.0` | |
| `ARM <z>` | `OK`, `ERR BADZONE`, `ERR BADSTATE` | Zones are 1–4; refused while in ALARM |
| `DISARM <z>` | `OK`, `ERR BADZONE` | Allowed from any state |
| `TRIGGER <z>` | `OK`, `ERR BADZONE` | Simulates a sensor; ignored unless ARMED |
| `STATUS <z>` | `ZONE <z> <state>`, `ERR BADZONE` | |
| `QUEUE` | `QUEUE <pending> DROPPED <dropped>` | Events not yet acknowledged, and events lost |
| anything else | `ERR BADCMD` | Commands are case-sensitive |
| a line over 64 characters | `ERR TOOLONG` | The rest of that line is discarded |

### Alarm reporting

Each alarm is sent to the monitoring station over UDP as
`EVT <seq> ZONE <z> ALARM`, and the station answers `ACK <seq>`. An event stays
pending until it is acknowledged and is retried about once a second while the
station is unreachable. The device holds 16 queued events plus one in flight;
beyond that, new events are dropped and counted.

The station is `tools/station.py`. By default the device reports to
127.0.0.1:6000; `STATION_HOST`, `STATION_PORT` and `CMD_PORT` override that.
