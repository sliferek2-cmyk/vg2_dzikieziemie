"""Verify the shipped NPC, input binding and story progression in a solo UE log."""
import re
import sys
from pathlib import Path


def check(log):
    if not re.search(r"DZMentor R1 sections=[1-9]\d*\b", log) or "DZMentor fallback" in log:
        raise ValueError("Missing R1 mesh or guide fallback active")
    events = re.findall(r"DZMentor frame=(\d+) nearby=(\d+) stage=(\d+)", log)
    if events != [("50", "1", "0"), ("90", "1", "1")]:
        raise ValueError(f"Expected MeetMentor -> Gather in reach, got {events}")
    if any(error in log for error in ("Fatal error:", "Ensure condition failed", "Assertion failed:")):
        raise ValueError("Runtime failure during mentor test")
    print("R1 and E interaction OK: MeetMentor -> Gather")


if __name__ == "__main__":
    check(Path(sys.argv[1]).read_text(encoding="utf-8", errors="replace"))
