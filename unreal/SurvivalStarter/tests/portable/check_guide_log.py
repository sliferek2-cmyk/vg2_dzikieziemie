"""Verify the solo guide in a complete 34 second UE -DZCheck -GuideQA run."""
from math import dist
from pathlib import Path
import re
import sys


def check(log):
    if any(token in log for token in ("Fatal error:", "Ensure condition failed", "Assertion failed:", "DZMentor fallback")):
        raise ValueError("Guide fallback or runtime failure")
    if "DZMentor R1 sections=1" not in log:
        raise ValueError("R1 mesh missing")
    samples = {}
    for t, x, y, z, nearby, stage in re.findall(
            r"GuideQA t=(\d+) x=([-\d.]+) y=([-\d.]+) z=([-\d.]+) nearby=(\d+) stage=(\d+)", log):
        samples[int(t)] = ((float(x), float(y), float(z)), int(nearby), int(stage))
    if not all(t in samples for t in range(15, 1006, 15)):
        raise ValueError("Incomplete observation window")
    origin = samples[15][0]
    if dist(origin, samples[105][0]) < 100:
        raise ValueError("Mentor never started walking")
    if samples[135][1:] != (1, 0) or samples[180][1:] != (1, 1):
        raise ValueError("Interaction did not advance MeetMentor to Gather")
    if any(dist(samples[135][0], samples[t][0]) > 1 for t in range(120, 256, 15)):
        raise ValueError("Moved during the conversation")
    if dist(samples[300][0], samples[180][0]) < 25 or samples[300][1:] != (0, 1):
        raise ValueError("Mentor did not resume the interrupted route")
    events = re.findall(r"GuideTour action=(\d+) stop=(\d+) walked=([\d.]+) short=(\d+)", log)
    expected = iter([("4", "0", "0"), ("2", "2", "0"), ("3", "3", "0"), ("2", "2", "1"), ("0", "0", "1")])
    target = next(expected)
    for task, stop, distance, short in events:
        if stop == "4":
            raise ValueError("Rain did not shorten the route")
        if (task, stop, short) == target:
            target = next(expected, None)
    if target or dist(origin, samples[1005][0]) > 3 or float(events[-1][2]) < 1100:
        raise ValueError("Missing stop or failed return")
    print(f"Guide OK: walk, E, resume, inspect, rain, return. Distance {events[-1][2]} cm")


if __name__ == "__main__":
    check(Path(sys.argv[1]).read_text(encoding="utf-8", errors="replace"))
