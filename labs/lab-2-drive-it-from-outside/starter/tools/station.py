#!/usr/bin/env python3
"""station.py - a monitoring station (provided).

Receives "EVT <seq> ZONE <z> ALARM" datagrams over UDP and answers
"ACK <seq>". Run it, stop it, start it again: the firmware should keep
unacknowledged alarms and retry until the station answers.
"""
import argparse
import socket


def main() -> None:
    ap = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    ap.add_argument("--port", type=int, default=6000)
    args = ap.parse_args()

    sock = socket.socket(socket.AF_INET, socket.SOCK_DGRAM)
    sock.bind(("0.0.0.0", args.port))
    print(f"station: listening on udp/{args.port}", flush=True)

    while True:
        data, peer = sock.recvfrom(256)
        text = data.decode(errors="replace").strip()
        parts = text.split()
        if len(parts) == 5 and parts[0] == "EVT" and parts[2] == "ZONE" and parts[4] == "ALARM":
            print(f"station: ALARM in zone {parts[3]} (event {parts[1]})", flush=True)
            sock.sendto(f"ACK {parts[1]}".encode(), peer)
        else:
            print(f"station: ignoring unexpected datagram {text!r}", flush=True)


if __name__ == "__main__":
    main()
