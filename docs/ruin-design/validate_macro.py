"""Validate the design-only macro ruin graph and scale contract."""
import json
import math
from pathlib import Path

def reachable(graph, start):
    """Return all nodes accessible from start in an undirected graph."""
    seen, todo = set(), [start]
    while todo:
        node = todo.pop()
        if node not in seen:
            seen.add(node)
            todo.extend(graph[node] - seen)
    return seen

def validate(data):
    """Check scale, vertical alignment, optional locks and ordinary escape."""
    nodes = {n["id"]: n for n in data["nodes"]}
    assert len(nodes) == len(data["nodes"])
    xs, ys, zs = zip(*(n["xyz"] for n in nodes.values()))
    extent = (max(xs)-min(xs), max(ys)-min(ys))
    assert 1000 <= max(extent) <= 2000 and max(extent) == data["target_span_m"]
    graph = {n:set() for n in nodes}
    ordinary = {n:set() for n in nodes}
    no_boss = {n:set() for n in nodes}
    length = 0.0
    pair_set = set()
    for a,b,kind in data["edges"]:
        assert a != b and a in nodes and b in nodes
        assert kind in {"walk","vertical","secret","boss_gate"}
        pair = frozenset((a,b))
        assert pair not in pair_set
        pair_set.add(pair)
        p,q = nodes[a]["xyz"],nodes[b]["xyz"]
        if kind == "vertical":
            assert p[:2] == q[:2] and p[2] != q[2]
        else:
            assert p[2] == q[2]
        length += math.dist(p,q)
        graph[a].add(b); graph[b].add(a)
        if kind not in {"secret","boss_gate"}:
            ordinary[a].add(b); ordinary[b].add(a)
            if all(nodes[n]["kind"] not in {"boss","miniboss"} for n in (a,b)):
                no_boss[a].add(b); no_boss[b].add(a)
    entry, = [n for n in nodes if nodes[n]["kind"] == "entrance"]
    exits = [n for n in nodes if nodes[n]["kind"] == "exit"]
    assert exits and reachable(graph,entry) == set(nodes)
    assert set(exits) <= reachable(no_boss,entry)
    required = {n for n in nodes if nodes[n]["kind"] not in {"secret_cache","boss_reward"}}
    assert required <= reachable(ordinary,entry)
    assert all(n not in reachable(ordinary,entry) for n in nodes if nodes[n]["kind"]=="boss_reward")
    return {"extent_m":extent,"depth_m":max(zs)-min(zs),"nodes":len(nodes),"edges":len(pair_set),
            "minimum_link_length_m":round(length),"levels":len(set(zs))}
if __name__ == "__main__":
    print(validate(json.loads(Path(__file__).with_name("r11_macro.json").read_text())))
