# Ruin catalog: 20 design configurations (R01–R20)

Design-only follow-up to #89/#90. This catalog does **not** change existing
placeable ruin actors, map, installer, or runtime. The 20 layouts are proposals
for owner review. Coordinates are local to each ruin, in a three-meter grid;
level elevations are floor heights relative to local ground (0 m). One
entrance per layout, 2–5 floors, elevation range -18 to +9 m.
The generator reserves aligned endpoints and a stair footprint; six-meter
ladder sections are conceptual. Real climbing, player clearance, tunnel
excavation, stair geometry, collision, navmesh, and terrain integration
remain to be implemented/verified in UE 5.9. No Windows test of these designs.

## Reproduce / validate

From this directory with Python 3:
```sh
python ruin_configurations.py Konfiguracje_ruin_20.json
python -m unittest -v
```

10 tests passed on Linux, including the complete 20-design graph and negative
validation cases. Every occupied cell is reachable from the entrance,
and secret-cache edges are not necessary for ordinary routes. This is
topological reachability, not a physical traversal test.

Optional vector PDF renderer (ReportLab and DejaVu Sans fonts installed at
the Linux paths declared in the script):
```sh
python render_catalog.py Konfiguracje_ruin_20.json Katalog_20_ruin_Dzikie_Ziemie.pdf
```
The 20 PDF sheets are conceptual plans, not UE screenshots. The JSON is
the machine-readable source for an eventual importer or modular actor.
