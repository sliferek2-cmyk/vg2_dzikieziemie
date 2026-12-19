"""Exact authored R11 gallery and three 12 m corridor stubs, in local metres."""
import gzip,json,math,sys
from pathlib import Path
CENTER=(500,0,-30)
WIDTH,DEPTH,HEIGHT=28,20,7
RUN=12
GATE=4.5

def get_gallery(path):
    """Check that the R11 source topology has not changed."""
    with gzip.open(path,"rt",encoding="utf-8") as f:cat=json.load(f)
    v=next(x for x in cat["variants"] if x["id"]=="R11")
    room=next(r for r in v["rooms"] if r["id"]=="gallery")
    if room["xyz"]!=list(CENTER) or room["size_m"]!=[WIDTH,DEPTH,HEIGHT]:raise ValueError("Gallery dimensions changed")
    ts={t["id"]:t for t in v["tunnels"]}
    for key,p in {"T04":[486,0,-30],"T05":[500,10,-30],"T07":[514,0,-30]}.items():
        t=ts[key]
        if "gallery" not in (t["a"],t["b"]) or t["clear_width_m"]!=GATE or p not in (t["centerline"][0],t["centerline"][-1]):
            raise ValueError(f"{key} changed")
    return room

def transform(p,yaw=0):
    """Mirror Y and convert authored metres to UE centimetres; local origin at gallery."""
    return [round(p[0]*100,5),round(-p[1]*100,5),round(p[2]*100,5)],-yaw

def placements():
    """Unique mesh instances; doorway gaps remain at west, north and east."""
    out=[]
    def add(name,p,yaw=0,collision=True,scale=(1,1,1)):
        """Create an immutable local placement record."""
        cm,ay=transform(p,yaw)
        out.append(dict(mesh=name,xyz=list(p),yaw_deg=yaw,position_cm=cm,yaw=ay,collision=collision,scale=list(scale)))
    add("SM_MineGalleryFloor",(0,0,0))
    add("SM_MineGalleryRoof",(0,0,7))
    # Walls have local X length 4, local Y extends outward; inner face Y=0.
    # South: inner side +Y, so yaw 180; north: yaw 0.
    for i in range(7):add("SM_RockWallHigh",(-12+4*i,-10,0),180)
    for sign in (-1,1):
        for x in (4.25,8.25):add("SM_RockWallHigh",(sign*x,10,0))
        add("SM_RockWallHighEdge",(sign*12.125,10,0))
    # East/west, width 20: each side from 2.25 to 10 = 4+3.75 m.
    for x,yaw in [(-14,90),(14,-90)]:
        for sign in (-1,1):
            add("SM_RockWallHigh",(x,sign*4.25,0),yaw)
            add("SM_RockWallHighEdge",(x,sign*8.125,0),yaw)
    for p,a in [((-14,0,3.6),90),((14,0,3.6),-90),((0,10,3.6),0)]:add("SM_RockLintel",p,a)
    # Corridor module axis Y, length 4, clear width 4.5m.
    for j in (2,6,10):
        for p,a in [((-14-j,0,0),90),((14+j,0,0),-90),((0,10+j,0),0)]:
            add("SM_MineTunnelFloor",p,a)
            add("SM_MineTunnelRoof",(p[0],p[1],3.6),a)
            for s in (-1,1):
                # rotate outward-facing wall from its local X direction to tunnel sides
                th=math.radians(a); dx=s*2.25*math.cos(th);dy=s*2.25*math.sin(th)
                add("SM_RockWallLow",(p[0]+dx,p[1]+dy,0),a+(-90 if s==1 else 90))
            add("SM_MineFrame",p,a)
            add("SM_Rail4",p,a,False)
    # Rail line follows east/west access. Non-blocking decorative rails.
    for x in range(-12,13,4):add("SM_Rail4",(x,0,0),90,False)
    # Side siding, no cart on the central traverse.
    for x in (-8,-4,0,4,8):add("SM_Rail4",(x,-4,0),90,False)
    add("SM_MineCart",(4,-4,.09),90)
    for p,yaw in [((-11,-7,0),30),((7,7,0),-10),((11,-7,0),77)]:
        add("SM_OreCluster",p,yaw)
    for p in [(-10,-8.3,0),(-5,-8.4,0),(7,-8.5,0),(-11,7.8,0),(8,8,0)]:add("SM_RockButtress",p,20)
    for p in [(-7,-8,0),(5,8,0),(10,6,0)]:add("SM_RockPile",p,25)
    for p in [(-7,6,.012),(8,-7,.012)]:add("SM_Puddle",p,0,False)
    for p,a in [((-14.05,3.8,2.1),90),((14.05,-3.8,2.1),-90),((-4,10.05,2.1),0),((4,-10.05,2.1),180),
                ((-20,2.30,1.9),0),((20,-2.30,1.9),180),((2.30,16,1.9),-90)]:
        add("SM_Torch",p,a,False)
    return out

def lights():
    """Warm point lights near torches; editor and Blender use same positions."""
    result=[]
    for r in placements():
        if r["mesh"]!="SM_Torch":continue
        x,y,z=r["xyz"];a=math.radians(r["yaw_deg"])
        p=[x+.55*math.sin(a),y-.55*math.cos(a),z+.69]
        result.append(dict(xyz=p,position_cm=transform(p)[0]))
    return result

def manifest(records):
    """Sector metadata and original world anchor; no automatic world placement."""
    return dict(schema=1,ruin="R11",room="gallery",source_anchor_m=list(CENTER),source_tunnels=["T04","T05","T07"],bounds_m=[52,32,7],meshes=records,
                placements=placements(),lights=lights(),status="editor_test_sector_not_full_mine",
                player_start_cm=[-2400,0,100],test_caps=[dict(mesh="SM_RockLintel",position_cm=transform(p,a)[0],yaw=transform(p,a)[1],collision=True) for p,a in [((-26,0,0),90),((26,0,0),-90),((0,22,0),0)]])
