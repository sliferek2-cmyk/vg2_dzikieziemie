"""R11 shaft V1: original 8m shaft, 30m travel, 6m landings and 12m rooms."""
import gzip,json,math
from pathlib import Path
CENTER=(350,0,-30);LEVELS=(0,6,12,18,24,30)

def source(path):
    """Require the exact V2 design of shaft A and its two rooms."""
    with gzip.open(path,"rt",encoding="utf-8") as f:v=next(v for v in json.load(f)["variants"] if v["id"]=="R11")
    s=next(s for s in v["shafts"] if s["id"]=="V1")
    if s["xy"]!=[350,0] or s["low_m"]!=-30 or s["high_m"]!=0 or s["shaft_size_m"]!=[8,8] or s["lift_clear_m"]!=[3.5,3.5] or s["landings_m"]!=[-24,-18,-12,-6]:raise ValueError("V1 changed")
    rooms={r["id"]:r for r in v["rooms"]}
    for n,z in [("shaft_a_top",0),("shaft_a_bottom",-30)]:assert rooms[n]["xyz"]==[350,0,z] and rooms[n]["size_m"]==[12,12,5]
    return s

def transform(p,yaw=0):
    """Metres to UE cm; mirror local Y."""
    return [100*p[0],-100*p[1],100*p[2]],-yaw

def placements():
    """Layout with continuous central lift channel and guarded landing edges."""
    result=[]
    def add(n,p,a=0,collision=True):
        """Add one snap-aligned original mesh placement."""
        cm,y=transform(p,a);result.append(dict(mesh=n,xyz=list(p),yaw_deg=a,position_cm=cm,yaw=y,collision=collision))
    # Walls outward from local y=0, 8m span every 6m; bottom east opening.
    for z in LEVELS[:-1]:
        for p,a in [((0,-4,z),180),((0,4,z),0),((-4,0,z),90),((4,0,z),-90)]:
            add("SM_ShaftWallDoor6" if z==0 and p[0]==4 else "SM_ShaftWall6",p,a)
        # Double guides on N/S outer frame, outside the 3.9m moving envelope.
        for y in (-2.09,2.09):add("SM_LiftGuide6",(0,y,z))
        # Emergency ladders are visual only until climb mechanics are implemented.
        add("SM_ShaftLadder6",(0,3.78,z),0,False)
    for z in LEVELS:
        add("SM_ShaftRoomRing" if z==0 else "SM_ShaftRoomRingClimb" if z==30 else "SM_ShaftLandingClimb",(0,0,z))
        # Ladder opening is separate from the lift; east side remains a marked access.
        add("SM_LadderMarker",(1.5,3.25,z),0,False)
        if z>0:
            add("SM_LadderGuardShort",(-.9,3.275,z),90)
            add("SM_LadderGuardLong",(0,2.55,z))
            if z==30:add("SM_LadderGuardLong",(0,4,z))
        for p,a in [((0,-2.20,z),0),((0,2.20,z),0),((-2.20,0,z),90),((2.20,0,z),90)]:
            if z==0 and p[0]==2.20 or z==30 and p[0]==-2.20:continue
            add("SM_ShaftGuard",p,a)
    # Access stubs; actual surrounding rooms and further corridors are deferred.
    add("SM_ShaftAccess",(-10,0,30),90);add("SM_ShaftAccess",(10,0,0),90)
    for z,side in [(30,-1),(0,1)]:
        for y in (-2.25,2.25):add("SM_AccessGuard",(side*10,y,z),0)
        add("SM_ShaftGuard",(side*14,0,z),90)
        # Guard 12m room outer perimeter except the portal.
        for y in (-6,6):
            for x in (-4,0,4):add("SM_RoomGuard",(x,y,z))
        for x in (-6,6):
            if x==side*6:
                for y in (-4.125,4.125):add("SM_RoomGuardShort",(x,y,z),90)
            else:
                for y in (-4,0,4):add("SM_RoomGuard",(x,y,z),90)
    add("SM_ShaftHeadframe",(0,0,30))
    add("SM_LadderGrip",(0,3.78,30),0,False)
    return result

def manifest(records):
    """Preserve design origin, gate directions and isolated test start."""
    return dict(schema=2,ruin="R11",shaft="V1",source_anchor_m=list(CENTER),travel_m=30,
                levels_m=list(LEVELS),shaft_clear_m=[8,8],cabin_clear_m=[3.5,3.5],
                cabin_outer_m=[3.9,3.9],ladder_anchor_cm=[0,-325,0],ladder_docks_cm=[0,600,1200,1800,2400,3000],ladder_entry_offset_cm=[150,0,0],player_start_cm=[1000,0,100],meshes=records,
                placements=placements(),status="solo_editor_test_not_world_placement")
