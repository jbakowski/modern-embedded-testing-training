#!/usr/bin/env python3
"""runner.py - run YAML scenarios against zonectl.

    python3 runner.py scenarios.yaml [--only 10,20] [--all]

Exit code: 0 all passed, 1 something failed, 2 the suite itself is broken.

Reference solution for Lab 3: Lab 2 plus `within`.
"""
import argparse
import re
import sys
import time

import yaml

from client import Device, DeviceError

POLL_S = 0.2


class Failure(Exception):
    """A scenario did not do what it promised. The message says what happened."""


def run_step(dev, step, n):
    """Send one command and check the whole reply against a regex,
    either once, or (with `within`) repeatedly until it matches."""
    sent = str(step["send"])
    pattern = str(step["expect"])

    if "within" in step:                       # eventually: poll until it matches
        deadline = time.monotonic() + float(step["within"])
        reply = None
        while time.monotonic() < deadline:
            reply = dev.command(sent)
            if re.fullmatch(pattern, reply):
                return
            time.sleep(POLL_S)
        raise Failure(f"step {n}: sent {sent!r}, expected '{pattern}' within {step['within']} s, last reply {reply!r}")

    reply = dev.command(sent)
    if not re.fullmatch(pattern, reply):
        raise Failure(f"step {n}: sent {sent!r}, expected '{pattern}', got {reply!r}")


def run_scenario(settings, sc):
    with Device(settings["host"], int(settings["port"]), float(settings.get("timeout", 2.0))) as dev:
        if sc.get("reset", True):              # every zone starts disarmed
            for z in range(1, 5):
                if dev.command(f"DISARM {z}") != "OK":
                    raise Failure(f"reset: DISARM {z} was refused")
        for n, step in enumerate(sc.get("steps", []), 1):
            run_step(dev, step, n)


def main() -> int:
    ap = argparse.ArgumentParser()
    ap.add_argument("suite")
    ap.add_argument("--only", help="comma-separated scenario ids")
    ap.add_argument("--all", action="store_true", help="include scenarios with enabled: false")
    ap.add_argument("--host")
    ap.add_argument("--port", type=int)
    args = ap.parse_args()

    try:
        with open(args.suite) as f:
            doc = yaml.safe_load(f)
        settings = {"host": "127.0.0.1", "port": 5000, "timeout": 2.0, **(doc.get("settings") or {})}
        scenarios = doc["scenarios"]
    except (OSError, yaml.YAMLError, KeyError, TypeError) as e:
        print(f"cannot load {args.suite}: {e}")
        return 2
    if args.host:
        settings["host"] = args.host
    if args.port:
        settings["port"] = args.port

    only = {int(x) for x in args.only.split(",")} if args.only else None
    selected = [s for s in scenarios
                if (only is None or s["id"] in only)
                and (args.all or only is not None or s.get("enabled", True))]
    if not selected:
        print("no scenarios selected")
        return 2

    failed = 0
    for sc in selected:
        try:
            run_scenario(settings, sc)
            reason = None
        except (Failure, DeviceError) as e:
            reason = str(e)
        failed += bool(reason)
        print(f"{'FAIL' if reason else 'PASS'}  {sc['id']:>4}  {sc.get('name', '')}")
        if reason:
            print(f"            {reason}")

    print(f"\n{len(selected) - failed} passed, {failed} failed")
    return 1 if failed else 0


if __name__ == "__main__":
    sys.exit(main())
