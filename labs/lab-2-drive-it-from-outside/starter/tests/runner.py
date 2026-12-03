#!/usr/bin/env python3
"""runner.py - run YAML scenarios against zonectl.

    python3 runner.py scenarios.yaml [--only 10,20] [--all]

Exit code: 0 all passed, 1 something failed, 2 the suite itself is broken.

LAB 2: loading, selection and reporting are done. Write run_step() and
run_scenario() so the scenarios in scenarios.yaml pass, then add your own.
"""
import argparse
import re
import sys
import time

import yaml

from client import Device, DeviceError


class Failure(Exception):
    """A scenario did not do what it promised. The message says what happened."""


def run_step(dev, step, n):
    """Run one step. Raise Failure with a sentence if the reply doesn't match.

    A step is a dict, e.g. {"send": "PING", "expect": "PONG"}:
      send    the line to send
      expect  a regular expression the WHOLE reply must match (re.fullmatch)
    TODO
    """
    raise NotImplementedError


def run_scenario(settings, sc):
    """Open a fresh connection, reset the device, run the steps in order.

    Reset: unless the scenario says `reset: false`, disarm zones 1-4 first,
    so no scenario depends on what an earlier one left behind.
    TODO
    """
    raise NotImplementedError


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
