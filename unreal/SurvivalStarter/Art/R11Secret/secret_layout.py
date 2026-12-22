"""R11 lower loop and hidden route, snapped to room-centred entrances."""
import gzip,json,math
from secret_paths import RUINS
from network_layout import record,segments
Z=-60
BRANCH=(350,226.25)
# Revised T14/T15 routes branch from T18 then use safe orthogonal bends.
RUNS={
 "T14": [((346,226.25),(282,226.25)),((278,230.25),(278,336)),((274,340),(154,340)),((150,344),(150,443.5))],
 "T17": [((156.5,450),(338,450))],
 "T15": [((150,456.5),(150,516)),((146,520),(-46,520)),((-50,524),(-50,640))],
 "T16": [((-64,650),(-245,650))]
}
BENDS=[(278,226.25,90),(278,340,-90),(150,340,90),(150,520,-90),(-50,520,90)]
ROOMS={"SM_R11VeinJunction":((150,450),13,13,4,{"S":(4.5,3.6),"N":(4.5,3.6),"E":(4.5,3.6)}),
       "SM_R11OreCave":((-50,650),28,20,7,{"S":(4.5,3.6),"W":(1.8,2.4)}),
       "SM_R11SecretVault":((-250,650),10,8,3,{"E":(1.8,2.4)}),
       "SM_R11NestLoop":((350,450),24,22,6,{"S":(4.5,3.6),"E":(4.5,3.6),"W":(4.5,3.6)})}
def verify_catalog():
    """Confirm preserved room centres and original route topology."""
    with gzip.open(RUINS/"CatalogV2.json.gz","rt") as f:v=next(r for r in json.load(f)["variants"] if r["id"]=="R11")
    for p,w,d,h,_ in ROOMS.values():
        assert any(r["xyz"]==[p[0]+500,p[1],-90] and r["size_m"]==[w,d,h] for r in v["rooms"])
    expected={"T14":("shaft_b_bottom","lower_junction",4.5),"T15":("lower_junction","ore_cave",4.5),"T16":("ore_cave","ore_cache",1.8),"T17":("lower_junction","nest",4.5)}
    for t,(a,b,w) in expected.items():
        r=next(r for r in v["tunnels"] if r["id"]==t)
        assert (r["a"],r["b"],r["clear_width_m"])==(a,b,w)
def sorted_segments(a,b):
    """Use axis-aligned original segmentation in either direction."""
    return segments(*sorted((a,b)))
def assembly(old,meshes):
    """Replace only branch drift and nest, preserve remaining modules and attach new loop."""
    verify_catalog()
    d={**old,"schema":3,"sector":"secret_network","meshes":meshes,"secret_runs":RUNS}
    d["placements"]=[];d["lights"]=list(old["lights"])
    replacements=0
    for r in old["placements"]:
        if r["mesh"]=="SM_R11Drift12" and tuple(r["xyz"][:2])==BRANCH and r["xyz"][2]==Z:
            d["placements"].append(record("SM_R11BranchT",(350,226.25,Z),kit="secret"));replacements+=1
        elif r["mesh"]=="SM_R11Nest" and r["xyz"]==[350,450,Z]:
            d["placements"].append(record("SM_R11NestLoop",(350,450,Z),kit="secret"));replacements+=1
        else:d["placements"].append(r)
    assert replacements==2
    for x,y,a in BENDS:d["placements"].append(record("SM_R11Turn",(x,y,Z),a,kit="secret"))
    for name,(p,w,dep,h,doors) in ROOMS.items():
        if name=="SM_R11NestLoop":continue
        x,y=p;d["placements"].append(record(name,(x,y,Z),kit="secret"))
        for dx in (-min(5,w/3),min(5,w/3)):d["lights"].append([x+dx,y+1,Z+min(3,h-.4)])
    for key,runs in RUNS.items():
        for a,b in runs:
            for i,(p,yaw,length) in enumerate(sorted_segments(a,b)):
                x,y,_=p;secret=key=="T16"
                d["placements"].append(record("SM_R11SecretDrift" if secret else "SM_R11Drift12",(x,y,Z),yaw,(1,length/12,1),kit="secret" if secret else "network"))
                if i%2==0:
                    d["lights"].append([x,y,Z+(1.95 if secret else 2.8)])
                    if not secret:
                        t=(x,y-2.27,Z+1.9) if yaw==-90 else (x-2.27,y,Z+1.9)
                        d["placements"].append(record("SM_Torch",t,180 if yaw==-90 else 90,collision=False,kit="gallery"))
    for p,yaw in [((-58,643,Z),25),((-42,643,Z),-20),((-40,656,Z),15),((-60,655,Z),30)]:
        d["placements"].append(record("SM_R11MineralVein",p,yaw,kit="secret"))
    # Actor meshes imported separately; avoid overlapping static collision with interactives.
    d["secret_door"]={"xyz":[-64,650,Z],"position_cm":[-6400,-65000,-6000],"yaw":0}
    d["cache"]={"xyz":[-253,650,Z],"position_cm":[-25300,-65000,-6000],"yaw":0,"iron":4,"copper":2}
    d["ore_nodes"]=[{"position_cm":[-5500,-65600,-6000],"mineral":1},{"position_cm":[-4500,-65600,-6000],"mineral":2}]
    d["player_start_cm"]=[35000,-21400,-5900]
    d["added_tunnel_m"]=sum(math.dist(a,b) for runs in RUNS.values() for a,b in runs)
    return d
