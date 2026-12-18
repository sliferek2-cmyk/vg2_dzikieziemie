# R11 detailed large mine design

Follow-up to #92 and #89. Design-only data; not a new Unreal actor.
The layout preserves the 27 sector centers and 29 links of R11-MACRO,
adds room internal dimensions, 25 actual horizontal connection ribbons
(5,117 m between room boundaries), 36 interest markers, four vertical shafts
and 26 concept landings. Maximum center span 1500 × 650 m, depth 150 m.
Seven creature encounter locations include two elites, one miniboss and one boss.
Names, AI and loot are planned, not implemented.

Reproduce from this directory:
```sh
python plan.py R11_Projekt_kopalni.json
python -m unittest -v
python render_pdf.py R11_Projekt_kopalni.json R11_Projekt_Starej_Kopalni.pdf
blender -b -t 6 --python render_blender.py -- R11_Projekt_kopalni.json .
```
PDF renderer requires ReportLab and DejaVu Sans at the declared Linux font
paths. Blender 4.3.2 Linux rendered an actual-scale blockout of rooms and
corridors, with roof and selected walls omitted for inspection. Separate
exploded diagram exaggerates Z and route widths to be readable. No collision
or movement test: corner door joins, shafts/lifts, terrain excavation,
ceiling meshes, lighting, navmesh, AI, streaming and saves require UE work.
The .blend contains real-meter geometry, not an installed Unreal level.
8 portable tests ran and passed; design reachability is not physical validation.
