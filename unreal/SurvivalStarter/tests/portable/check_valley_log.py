"""Verify independent new-game and subsequent F6 processes in packaged Win64."""
import re
import sys
from pathlib import Path


def check(path, load):
    log = Path(path).read_text(encoding="utf-8", errors="replace")
    def require(condition, detail):
        if not condition:
            raise SystemExit(f"{path}: {detail}")
    require("Valley1km size=100000 nodes=1000 stacks=303" in log, "generation")
    for mesh in ("GladeTuft","GladeFern"):
        require(re.search(rf"ValleyPlants mesh={mesh} count=[1-9]\d* quality=",log),mesh)
    require("RegionQA terrain=25/25" in log, "terrain collision")
    require(not re.search(r"Fatal error:|Assertion failed:|Ensure condition failed:", log), "UE error")
    records = re.findall(
        rf"RegionQA load={load} t=(\d+) wood=(\d+) stone=(\d+) drops=(\d+) "
        r"nodes=1005 built=(\d+) gap=([\d.]+) strip=(\d+) walking=1", log)
    data = {int(row[0]): tuple(map(float, row[1:])) for row in records}
    empty = (0, 0, 303, 0, 0, 1)
    gathered = (6, 2, 300, 0, 0, 1)
    placed = (0, 2, 300, 2, 200, 1)
    initial = {35: empty, 73: empty, 89: gathered, 123: gathered[:-1] + (2,),
               144: placed[:-1] + (2,), 165: placed}
    for t, state in initial.items():
        expected = placed if load else state
        require(data.get(t) == expected, f"frame {t}: {data.get(t)} vs {expected}")


if __name__ == "__main__":
    if len(sys.argv) != 3:
        raise SystemExit("Usage: check_valley_log.py NEW.log LOAD.log")
    for mode, name in enumerate(sys.argv[1:]):
        check(name, mode)
    print("PASS 1 km x 1 km, 25 traces, 303 -> 300, 6 timber -> 2 slabs, F6")
