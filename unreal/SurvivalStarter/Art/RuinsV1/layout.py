"""Shared human-scale module contract and demo placement, in metres."""
import math
MODULES = {
    "SM_Floor": (4,4,.28), "SM_Wall": (4,.60,3),
    "SM_Arch": (4,.70,3.55), "SM_Support": (4,.52,3.4),
    "SM_Tunnel": (4.8,4,3.65), "SM_Stairs": (2.4,4,1.5),
    "SM_Ladder": (.72,.20,3), "SM_Cache": (1.0,.62,.65),
    "SM_Pillar": (.85,.85,3.2), "SM_BrokenWall": (4,.60,2.4), "SM_Rubble": (1.65,1.25,.65),
}
# module, position (m), yaw (degrees), collision-enabled
DEMO = [
    ("SM_Floor",(0,y,0),0,True) for y in (0,4,8,12)
] + [
    ("SM_Wall",(x,y,0),90,True) for x in (-2.3,2.3) for y in (0,4,8)
] + [
    ("SM_Arch",(0,2,0),0,True), ("SM_Support",(0,6,0),0,True),
    ("SM_Tunnel",(0,12,0),0,True), ("SM_Cache",(1.15,8.5,0),0,True),
    ("SM_Rubble",(-1.8,4.4,0),20,True), ("SM_BrokenWall",(7.4,0,0),90,True),
    ("SM_Floor",(5,-2.1,0),0,True), ("SM_Floor",(5,5.9,1.5),0,True), ("SM_Stairs",(5,1.9,0),0,True),
    ("SM_Pillar",(6.3,-1,0),0,True), ("SM_Ladder",(6.4,3.5,0),0,False),
] + [("SM_Pillar",(x,y,-1.98),0,True) for x in (3.5,6.5) for y in (4.5,7.3)]

def ue_transform(position,yaw):
    """Convert Blender RH metres to Unreal LH centimetres; FBX uses -Y forward."""
    return [round(position[0]*100,4),round(-position[1]*100,4),round(position[2]*100,4)], -yaw

def validate_demo():
    """Require known modules, unique transforms and finite coordinates."""
    seen=set()
    for name,position,yaw,collision in DEMO:
        assert name in MODULES and all(math.isfinite(x) for x in (*position,yaw))
        assert (name,position,yaw) not in seen
        assert collision == (name!="SM_Ladder")
        seen.add((name,position,yaw))
    return len(seen)
