"""Exact R11 upper-loop geometry plan, using gallery-centred metres."""
import gzip,json,math
from pathlib import Path
ANCHOR=(500,0,-30)
# Residual portions after preserving existing 12 m gallery stubs and shaft access.
RUNS={"T04":((-136,0),(-26,0)),"T05":((0,22),(0,173)),"T06":((9,180),(193.5,180)),"T07":((26,0),(188,0)),"T08":((200,11),(200,173.5)),"T09":((206.5,180),(344,180))}
ROOMS={"SM_R11Workshop":((0,180),18,14,4,("S","E")),"SM_R11Guardroom":((200,0),24,22,6,("W","N")),"SM_R11Junction":((200,180),13,13,4,("S","W","E"))}
def record(mesh,p,yaw=0,scale=(1,1,1),collision=True,kit="network"):
    """Build both Blender and reflected Unreal coordinates."""
    return dict(mesh=mesh,xyz=list(p),yaw_deg=yaw,position_cm=[round(p[0]*100,5),round(-p[1]*100,5),round(p[2]*100,5)],yaw=-yaw,scale=list(scale),collision=collision,kit=kit)
def segments(a,b):
    """Split a straight axis-aligned run into equal modules of length <= 12 m."""
    dx,dy=b[0]-a[0],b[1]-a[1]
    if bool(dx)==bool(dy) or dx<0 or dy<0:raise ValueError("Expected positive axis-aligned run")
    length=math.hypot(dx,dy);n=math.ceil(length/12)
    return [((a[0]+dx*(i+.5)/n,a[1]+dy*(i+.5)/n,0),-90 if dx else 0,length/n) for i in range(n)]
def verify_catalog(path):
    """Reject obsolete plan if any authored endpoint, room or width differs."""
    with gzip.open(path,"rt") as f:cat=json.load(f)
    v=next(x for x in cat["variants"] if x["id"]=="R11")
    ts={t["id"]:t for t in v["tunnels"]}
    expected={"T04":((356,0),(486,0)),"T05":((500,10),(500,173)),"T06":((509,180),(693.5,180)),"T07":((514,0),(688,0)),"T08":((700,11),(700,173.5)),"T09":((706.5,180),(844,180))}
    for key,(a,b) in expected.items():
        t=ts[key];ends={tuple(t["centerline"][0]),tuple(t["centerline"][-1])}
        assert ends=={(*a,-30),(*b,-30)} and t["clear_width_m"]==4.5,(key,t)
    for name,(p,w,d,h,_) in ROOMS.items():
        assert any(r["xyz"]==[p[0]+500,p[1],-30] and r["size_m"]==[w,d,h] for r in v["rooms"]),name
def assembly(gallery,shaft,meshes):
    """Combine old sectors without gallery caps or one obsolete shaft access guard."""
    out=[];lights=[]
    for kit,data,offset in (("gallery",gallery,0),("shaft",shaft,-150)):
        for r in data["placements"]:
            if kit=="shaft" and r["mesh"]=="SM_ShaftGuard" and r["xyz"]==[14,0,0]:continue
            x,y,z=r["xyz"];out.append(record(r["mesh"],(x+offset,y,z),r["yaw_deg"],r.get("scale",(1,1,1)),r["collision"],kit))
        for r in data.get("lights",[]):
            x,y,z=r["xyz"];lights.append([x+offset,y,z])
    lights.extend([[-146.85,0,z+2.35] for z in shaft["levels_m"]])
    for key,(a,b) in RUNS.items():
        for i,(p,yaw,length) in enumerate(segments(a,b)):
            out.append(record("SM_R11Drift12",p,yaw,(1,length/12,1)))
            if i%2==0:
                x,y,z=p
                tp=(x,y-2.27,1.9) if yaw==-90 else (x-2.27,y,1.9)
                ty=180 if yaw==-90 else 90
                out.append(record("SM_Torch",tp,ty,collision=False,kit="gallery"))
                lights.append([x,y-1.6,2.6] if yaw==-90 else [x-1.6,y,2.6])
    for name,(p,w,d,h,doors) in ROOMS.items():
        x,y=p;out.append(record(name,(x,y,0)))
        for tx,sign in ((x-3,-1),(x+3,1)):
            ty=y+sign*(d/2+.03);out.append(record("SM_Torch",(tx,ty,1.9),180 if sign<0 else 0,collision=False,kit="gallery"))
            lights.append([tx,y+sign*(d/2-.6),2.6])
    # Side storage (not a functional loot chest), away from the traverse.
    out.append(record("SM_R11Cache",(-5,183,0),90))
    out.append(record("SM_R11Cache",(-6.5,183,0),90))
    for p in ((-7.3,178,0),(194,-7,0),(206,6,0)):
        out.append(record("SM_OreCluster",p,kit="gallery"))
    out.append(record("SM_R11EndCap",(344,180,0),-90))
    return dict(schema=1,ruin="R11",sector="upper_network",anchor_m=ANCHOR,meshes=meshes,placements=out,lights=lights,runs=RUNS,player_start_cm=[-13000,0,100],shaft_origin_cm=[-15000,0,0],ladder_anchor_cm=[-15000,-325,0],new_tunnel_m=sum(math.dist(*r) for r in RUNS.values()),status="offline_test_sector")
