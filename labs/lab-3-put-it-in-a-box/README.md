# Lab 3: Put it in a box

You will package the firmware, the station and the tests as containers that
share one network namespace, and gate everything on a health check that
actually asks the device a question.

**Goal:** one command builds and starts a reproducible environment, and any
part of it can be stopped on its own.

**Work in:** `starter/` (labs 1 and 2 are already done there, and `compose.yml`
is a skeleton with TODOs). **Compare with:** `solution/`.

```mermaid
flowchart LR
    subgraph ns["one network namespace, owned by net: everything reaches everything on 127.0.0.1"]
        tests["tests<br/>runner.py, on demand"]
        fw["firmware<br/>zonectl, tcp 5000"]
        st["station<br/>station.py, udp 6000"]
        net["net<br/>sleeps forever, holds the namespace"]
        tests -- "PING ..." --> fw
        fw -- EVT --> st
        st -- ACK --> fw
    end
```

The test container never starts with the environment: you run it on demand.
The station can be stopped and started while everything else keeps running,
which Lab 4 depends on.

## Images

Two images are enough. The firmware is built in a toolchain image and runs in
a slim one; Python with PyYAML covers the station, the tests and the namespace
holder. Create both files under `docker/`:

```dockerfile
# docker/Dockerfile.firmware
FROM gcc:14-bookworm AS build
WORKDIR /src
COPY Makefile ./
COPY include include
COPY app app
COPY port port
ARG BUGS=
RUN make BUGS="$BUGS"

FROM debian:bookworm-slim
COPY --from=build /src/build/zonectl /usr/local/bin/zonectl
CMD ["zonectl"]
```

Pin the build image to the same Debian release as the runtime image
(`gcc:14-bookworm`, not `gcc:14`): a binary built against a newer glibc will not
start on an older one (`GLIBC_2.38 not found`).

```dockerfile
# docker/Dockerfile.tools
FROM python:3.12-slim
RUN pip install --no-cache-dir pyyaml
WORKDIR /work
```

## compose.yml

The starter has this skeleton. Fill in the TODOs.

```yaml
name: zonectl

services:
  net:                         # owns the namespace; does nothing else
    build: { context: ., dockerfile: docker/Dockerfile.tools }
    image: zonectl-tools
    command: ["sleep", "infinity"]
    init: true

  firmware:
    build: { context: ., dockerfile: docker/Dockerfile.firmware }
    image: zonectl-firmware
    network_mode: "service:net"
    # TODO: STATION_HOST and STATION_PORT
    # TODO: a healthcheck that sends PING and expects PONG

  station:
    image: zonectl-tools
    # TODO: join net's namespace, run /tools/station.py, mount ./tools read-only

  tests:
    image: zonectl-tools
    profiles: ["tools"]          # never started by `up`
    # TODO: join net's namespace, mount ./tests, start only once firmware is HEALTHY
```

## Steps

1. Write both Dockerfiles and finish `compose.yml`.
2. **The health check.** "Healthy" must mean the device answers, not that a
   process exists. The firmware image has bash, so a TCP round trip needs no
   extra tools. In compose, `$$` stands for a literal `$`:

   ```yaml
   healthcheck:
     test: ["CMD", "bash", "-c", "exec 3<>/dev/tcp/127.0.0.1/5000 && echo PING >&3 && read -t 2 reply <&3 && [ \"$$reply\" = PONG ]"]
     interval: 1s
     retries: 30
   ```

3. Use `depends_on` with `condition: service_healthy` for the tests. Plain
   `depends_on` only waits for the container to start.
4. **Eventually, not immediately.** Add a `within: <seconds>` option to
   `run_step()`: re-send the command every 0.2 s until the reply matches, and
   fail with the last reply if time runs out.
5. Write `tests/reporting.yaml` with scenario 200: arm and trigger zone 2, then
   expect `QUEUE 0 DROPPED \d+` within 5 s.
6. Bring it up and run the suites from inside the namespace:

```bash
docker compose up -d --build --wait net firmware station
docker compose run --rm -T tests python3 runner.py scenarios.yaml
docker compose run --rm -T tests python3 runner.py reporting.yaml
docker compose logs station            # the alarm arrived
docker compose down
```

## Done when

- [ ] `docker compose up --wait` returns only after the firmware answers PING.
- [ ] Your Lab 2 suite is green inside the tests container.
- [ ] Scenario 200 is green, and the station's log shows the alarm.
- [ ] `docker compose stop station` leaves the firmware running and still answering.

## Think about

- Why a separate `net` container instead of `network_mode: service:firmware`?
  What breaks when you stop the firmware?
- Your Lab 2 runner never waited for anything. Which of its checks would have
  been flaky here without `within`?
- Stretch: build with `BUGS=-DBUG_NO_RETRY` (add `args: { BUGS: "${BUGS:-}" }`
  to the firmware's `build:`). Does scenario 200 notice? Keep the answer for Lab 4.
