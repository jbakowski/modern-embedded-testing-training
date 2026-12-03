#!/usr/bin/env python3
"""runner.py - run YAML scenarios against zonectl.

    python3 runner.py scenarios.yaml [--only 10,20] [--all] [--junit out.xml]

Exit code: 0 all passed, 1 something failed, 2 the suite itself is broken.
"""
import argparse
import re
import sys
import time
import xml.etree.ElementTree as ET

import yaml

from client import Device, DeviceError

POLL_S = 0.2


class Failure(Exception):
    """A scenario did not do what it promised. The message says what happened."""


def payload(step):
    """What a step sends: a command line, raw bytes, or nothing."""
    if "send" in step:
        return str(step["send"])
    if "send_raw" in step:
        return str(step["send_raw"]).encode("latin-1")
    return None


def run_step(dev, step, n):
    data = payload(step)
    shown = repr(step.get("send", step.get("send_raw", "")))
    pattern = step.get("expect")

    if "repeat" in step:                       # a block of steps, run N times
        for _ in range(int(step["repeat"])):
            for i, inner in enumerate(step["steps"], 1):
                run_step(dev, inner, f"{n}.{i}")
        return

    if pattern is None:                        # fire and forget
        dev.send(data)
        return

    rx = re.compile(str(pattern))

    if "within" in step:                       # eventually: poll until it matches
        deadline = time.monotonic() + float(step["within"])
        reply = None
        while time.monotonic() < deadline:
            reply = dev.command(data)
            if rx.fullmatch(reply):
                return
            time.sleep(POLL_S)
        raise Failure(f"step {n}: sent {shown}, expected '{pattern}' within {step['within']} s, last reply {reply!r}")

    if "hold" in step:                         # always: must keep matching for the whole time
        deadline = time.monotonic() + float(step["hold"])
        while time.monotonic() < deadline:
            reply = dev.command(data)
            if not rx.fullmatch(reply):
                raise Failure(f"step {n}: sent {shown}, expected '{pattern}' to hold for {step['hold']} s, got {reply!r}")
            time.sleep(POLL_S)
        return

    if data is not None:
        dev.send(data)
    reply = dev.read_line()
    if not rx.fullmatch(reply):
        raise Failure(f"step {n}: sent {shown}, expected '{pattern}', got {reply!r}")


def run_scenario(settings, sc):
    with Device(settings["host"], int(settings["port"]), float(settings.get("timeout", 2.0))) as dev:
        if sc.get("reset", True):              # the "autouse fixture": every zone starts disarmed
            for z in range(1, 5):
                if dev.command(f"DISARM {z}") != "OK":
                    raise Failure(f"reset: DISARM {z} was refused")
        for n, step in enumerate(sc.get("steps", []), 1):
            run_step(dev, step, n)


def write_junit(path, suite, results):
    root = ET.Element("testsuite", name=suite, tests=str(len(results)),
                      failures=str(sum(1 for r in results if r[2])))
    for sid, name, reason, secs in results:
        case = ET.SubElement(root, "testcase", classname=suite, name=f"{sid} {name}", time=f"{secs:.2f}")
        if reason:
            ET.SubElement(case, "failure", message=reason)
    ET.ElementTree(root).write(path, encoding="utf-8", xml_declaration=True)


def main() -> int:
    ap = argparse.ArgumentParser()
    ap.add_argument("suite")
    ap.add_argument("--only", help="comma-separated scenario ids")
    ap.add_argument("--all", action="store_true", help="include scenarios with enabled: false")
    ap.add_argument("--host")
    ap.add_argument("--port", type=int)
    ap.add_argument("--junit", help="also write JUnit XML here")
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

    results = []
    for sc in selected:
        t0 = time.monotonic()
        try:
            run_scenario(settings, sc)
            reason = None
        except (Failure, DeviceError) as e:
            reason = str(e)
        results.append((sc["id"], sc.get("name", ""), reason, time.monotonic() - t0))
        print(f"{'FAIL' if reason else 'PASS'}  {sc['id']:>4}  {sc.get('name', '')}")
        if reason:
            print(f"            {reason}")

    failed = sum(1 for r in results if r[2])
    print(f"\n{len(results) - failed} passed, {failed} failed")
    if args.junit:
        write_junit(args.junit, args.suite, results)
    return 1 if failed else 0


if __name__ == "__main__":
    sys.exit(main())
