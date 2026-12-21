"""Verify the actual mesh on foot, in sandbox, riding, after dismount and in first person."""
from pathlib import Path
import re
import sys


def check(hero, tree):
    for log in (hero, tree):
        if re.search(r"Fatal error:|Assertion failed:|Ensure condition failed|invalid or missing Content/DZRody", log):
            raise ValueError("Unreal runtime error")
    rows = re.findall(r"HeroQA t=(\d+) profile=(\d+) body=(\d+) cm=(\d+) visible=(\d+) vertices=(\d+) horse=(\d+) match=(\d+)", hero)
    if [int(r[0]) for r in rows] != [29, 70, 98, 141, 172, 222, 253]:
        raise ValueError("Incomplete QA replay")
    if len(set(r[1:4] for r in rows)) != 1 or len(set(r[5] for r in rows[1:-1])) != 1:
        raise ValueError("Character changed")
    for t, profile, body, cm, visible, vertices, horse, match in rows[1:]:
        should_show = t != "253"
        if match != "1" or bool(int(visible)) != should_show or (int(vertices) > 500) != should_show:
            raise ValueError(f"Creator and world disagree at {t}")
        if (horse == "1") != (t in ("141", "172")):
            raise ValueError(f"Mount mismatch at {t}")
    calls = re.findall(r"CallQA t=(\d+) waiting=(\d+) mounted=(\d+) wolf=(\d+) mesh=(\d+)", hero)
    expected = [(110, 0), (124, 0), (141, 1), (172, 1), (222, 0), (246, 0), (267, 1), (295, 0)]
    if [(int(t), int(r)) for t, w, r, k, mesh in calls] != expected:
        raise ValueError(f"Bad summon, range, remount or dismount sequence {calls}")
    if len(set(c[-1] for c in calls)) != 1 or any(w == r or m == "0" for _, w, r, _, m in calls):
        raise ValueError("Mount was duplicated or absent")
    if any(c[3] != str(int("-WolfQA" in hero)) for c in calls): raise ValueError("Wrong species")
    if "TrunkSupport length=240" not in tree or "phase=4 remaining=0 loot=0 wood=3 bark=3 branches=3 stump=1" not in tree:
        raise ValueError("Missing tree contact or harvest")
    print("PASS creator, F10, F9, F8, travel, dismount, first person, log and loot", rows[1][1:6])


if __name__ == "__main__":
    check(*(Path(name).read_text(encoding="utf-8", errors="replace") for name in sys.argv[1:]))
