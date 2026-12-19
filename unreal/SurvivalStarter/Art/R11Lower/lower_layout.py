"""Shaft B (V3) and floor −90: exact catalog T18 and T19 endpoints."""
import json,gzip,math
from lower_paths import RUINS
from network_layout import record,segments
ORIGIN=(350,180,-60)
RUNS={"T18":((350,186),(350,439)),"T19":((362,450),(536,450))}
ROOMS={"SM_R11Nest":((350,450),24,22,6,("S","E")),"SM_R11Foreman":((550,450),28,26,9,("W",))}
def verify_catalog():
    """Reject stale V3/tunnel anchors in the original 1.5 km plan."""
    with gzip.open(RUINS/"CatalogV2.json.gz","rt") as f:v=next(r for r in json.load(f)["variants"] if r["id"]=="R11")
    s=next(r for r in v["shafts"] if r["id"]=="V3")
    assert s["xy"]==[850,180] and s["low_m"]==-90 and s["high_m"]==-30 and s["shaft_size_m"]==[8,8]
    for k,(a,b) in RUNS.items():
        t=next(r for r in v["tunnels"] if r["id"]==k)
        assert [*t["centerline"][0]]==[a[0]+500,a[1],-90] and t["centerline"][-1]==[b[0]+500,b[1],-90]
        assert t["clear_width_m"]==4.5 and t["clear_height_m"]==3.6
    for p,w,d,h,_ in ROOMS.values():
        assert any(r["xyz"]==[p[0]+500,p[1],-90] and r["size_m"]==[w,d,h] for r in v["rooms"])
def shaft_records():
    """Assemble 60m V3 with 11 dock heights using the tested V1 module family."""
    out=[]
    def add(n,p,a=0,collision=True,kit="shaft"):
        """Convert shaft-local metres to the existing gallery-centered stage."""
        out.append(record(n,tuple(x+y for x,y in zip(p,ORIGIN)),a,collision=collision,kit=kit))
    for z in range(0,60,6):
        for x,y,yaw in ((0,-4,180),(0,4,0),(-4,0,90),(4,0,-90)):
            door=z==0 and (x==4 or y==4)
            add("SM_ShaftWallDoor6" if door else "SM_ShaftWall6",(x,y,z),yaw)
        for y in (-2.09,2.09):add("SM_LiftGuide6",(0,y,z))
        add("SM_ShaftLadder6",(0,3.78,z),0,False)
    for z in range(0,61,6):
        add("SM_ShaftRoomRing" if z==0 else "SM_ShaftRoomRingClimb" if z==60 else "SM_ShaftLandingClimb",(0,0,z))
        add("SM_LadderMarker",(1.5,3.25,z),0,False)
        if z>0:
            add("SM_LadderGuardShort",(-.9,3.275,z),90)
            add("SM_LadderGuardLong",(0,2.55,z))
            if z==60:add("SM_LadderGuardLong",(0,4,z))
        for x,y,yaw in ((0,-2.2,0),(0,2.2,0),(-2.2,0,90),(2.2,0,90)):
            if (z==0 and x==2.2) or (z==60 and x==-2.2):continue
            add("SM_ShaftGuard",(x,y,z),yaw)
    add("SM_ShaftHeadframe",(0,0,60))
    add("SM_LadderGrip",(0,3.78,60),0,False)
    add("SM_R11BTopShell",(0,0,60),kit="lower")
    add("SM_R11BBottomShell",(0,0,0),kit="lower")
    return out
def assembly(upper,meshes):
    """Retain previous sector, remove only T09 end cap and attach lower network."""
    verify_catalog()
    d={**upper,"schema":2,"sector":"lower_network","meshes":meshes,"lower_runs":RUNS}
    d["placements"]=[r for r in upper["placements"] if not(r["mesh"]=="SM_R11EndCap" and r["xyz"]==[344,180,0])]+shaft_records()
    d["lights"]=list(upper["lights"])+[[350+3.15,180,-60+z+2.35] for z in range(0,61,6)]
    for key,(a,b) in RUNS.items():
        for i,(p,yaw,length) in enumerate(segments(a,b)):
            x,y,_=p;d["placements"].append(record("SM_R11Drift12",(x,y,-60),yaw,(1,length/12,1),kit="network"))
            if i%2==0:
                t=(x,y-2.27,-58.1) if yaw==-90 else (x-2.27,y,-58.1)
                d["placements"].append(record("SM_Torch",t,180 if yaw==-90 else 90,collision=False,kit="gallery"))
                d["lights"].append([x,y,-57.2])
    for name,(p,w,dep,h,doors) in ROOMS.items():
        x,y=p;d["placements"].append(record(name,(x,y,-60),kit="lower"))
        for dx in (-5,5):
            for dy in (-4,4):d["lights"].append([x+dx,y+dy,-56.5])
    for p in ((344,444,-60),(357,456,-60),(542,440,-60),(558,460,-60)):
        d["placements"].append(record("SM_OreCluster",p,kit="gallery"))
    d["shaft_b_origin_cm"]=[35000,-18000,-6000]
    d["shaft_b_ladder_cm"]=[35000,-18325,-6000]
    d["player_start_cm"]=[33700,-18000,100]
    d["lower_tunnel_m"]=sum(math.dist(*r) for r in RUNS.values())
    return d
