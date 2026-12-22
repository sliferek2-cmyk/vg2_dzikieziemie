"""Verify camera placement and locomotion from a packaged -DZCheck -CameraQA log."""
from pathlib import Path
import re
import sys


def check(log):
    if any(error in log for error in ("Fatal error:", "Ensure condition failed", "Assertion failed:")):
        raise ValueError("Unreal runtime failure")
    samples = [[] for _ in range(4)]
    for line in log.splitlines():
        if "GroundQA mode=" not in line:
            continue
        row = {k: float(v) for k, v in re.findall(r"(\w+)=(-?\d+(?:\.\d+)?)", line)}
        samples[int(row["mode"])].append(row)
    for mode, rows in enumerate(samples):
        if len(rows) != 11:
            raise ValueError(f"Expected 11 angles per mode, got {len(rows)} for {mode}")
        if min(r["pitch"] for r in rows) > -70 or max(r["pitch"] for r in rows) < 85:
            raise ValueError("Missing steep look angles")
        for r in rows:
            if r["ground"] != 1 or r["walking"] != 1 or not -0.5 <= r["foot"] <= 4:
                raise ValueError(f"Lost ground contact {r}")
            if r["ride"] != (mode == 2) or r["crouch"] != (mode == 3):
                raise ValueError(f"Wrong active mode {r}")
            if mode in (0, 3):
                if r["body"] or r["arm"] or r["dist"] > .05 or r["eyeError"] > .05:
                    raise ValueError(f"Not at eye point {r}")
            elif r["arm"] <= 0 or r["fov"] != 90 or (mode == 1 and not r["body"]):
                raise ValueError(f"External camera disabled {r}")
        if mode in (0, 3):
            heights = [r["cam"] for r in rows]
            if max(heights)-min(heights) > .1 or min(heights) < (140 if mode == 0 else 50):
                raise ValueError(f"Unexpected height {heights}")
            if rows[7]["fov"] < 104 or rows[9]["fov"] > 66:
                raise ValueError("Optical zoom did not reach both limits")
            print(f"Mode {mode}: {len(rows)} eye-height samples at {heights[0]:.2f} cm")
    print("44 camera samples OK")


if __name__ == "__main__":
    check(Path(sys.argv[1]).read_text(encoding="utf-8", errors="replace"))
