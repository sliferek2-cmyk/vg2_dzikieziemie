"""Independently reimport each FBX; sample complete gallery traversal against UCX hulls."""
import bpy,sys,json,math
from pathlib import Path
from mathutils import Vector
HERE=Path(__file__).resolve().parent;BASE=HERE.parent/"ruinart"
if not BASE.exists():BASE=HERE.parent/"RuinsV1"
sys.path.insert(0,str(BASE))
from test_fbx import clear,bounds,planes,inside
KIT=Path(sys.argv[sys.argv.index("--")+1])
M=json.loads((KIT/"manifest.json").read_text())

def import_hulls():
    """Return convex planes and bounds for every reimported named module."""
    result={}
    for r in M["meshes"]:
        clear();name=r["name"];bpy.ops.import_scene.fbx(filepath=str(KIT/"Meshes"/(name+".fbx")))
        objs=[o for o in bpy.context.scene.objects if o.type=="MESH"]
        visible=[o for o in objs if o.name==name];h=[o for o in objs if o.name.startswith("UCX_"+name+"_")]
        assert len(visible)==1 and len(h)==r["hulls"] and len(objs)==len(h)+1,(name,[o.name for o in objs])
        assert visible[0].data.uv_layers and len(visible[0].data.materials)==len(r["materials"]),name
        result[name]=[(bounds(o),planes(o)) for o in h]
        print("PASS",name,"hulls",len(h))
    return result

def blocked(p,assembly):
    """Inverse-transform sample into each instance, then AABB and convex half-space test."""
    for r,hulls in assembly:
        if not r["collision"]:continue
        x,y,z=r["xyz"];a=-math.radians(r["yaw_deg"]);dx=p[0]-x;dy=p[1]-y
        q=(math.cos(a)*dx-math.sin(a)*dy,math.sin(a)*dx+math.cos(a)*dy,p[2]-z)
        for bb,poly in hulls:
            if all(bb[i][0]-1e-5<=q[i]<=bb[i][1]+1e-5 for i in range(3)) and inside(poly,q):return True
    return False

def main():
    """Reimport real FBX and check swept cage clearance, both approaches and guards."""
    hulls=import_hulls();a=[(r,hulls[r["mesh"]]) for r in M["placements"]]
    points=0
    for z in range(1,326):
        for x in (-1.95,0,1.95):
            for y in (-1.95,0,1.95):
                assert not blocked((x,y,z/10),a),("cage blocked",x,y,z)
                points+=1
    for z,side in ((0,1),(30,-1)):
        for k in range(25,139):
            x=k/10*side
            assert blocked((x,0,z-.12),a),("floor gap",x,z)
            for y in (-.42,0,.42):
                for h in (.1,.9,1.8):
                    assert not blocked((x,y,z+h),a),("approach blocked",x,y,z,h)
                    points+=1
    for z in M["levels_m"]:
        for x,y in ((0,2.2),(0,-2.2)):
            assert blocked((x,y,z+.9),a),("guard absent",x,y,z)
    ladder=0
    # conservative rectangular envelope for 48cm radius/105cm half-height
    for k in range(301):
        for x in (-.48,0,.48):
            for y in (2.77,3.25,3.73):
                for h in (.05,1.1,2.15):
                    p=(x,y,k/10+h)
                    assert not blocked(p,a),("ladder blocked",p)
                    ladder+=1
    for z in M["levels_m"]:
        assert blocked((1.5,3.25,z-.12),a),("landing absent",z)
        for k in range(16):
            for xoff in (-.48,0,.48):
                for y in (2.77,3.25,3.73):
                    for h in (.05,1.1,2.15):
                        p=(k/10+xoff,y,z+h)
                        assert not blocked(p,a),("ladder exit blocked",p)
                        ladder+=1
        if z>0:
            assert not blocked((0,3.25,z-.12),a),("aperture closed",z)
            assert blocked((-.9,3.25,z+.9),a),("west guard absent",z)
    print("ALL R11 SHAFT FBX E2E PASS",len(hulls),"lift samples",points,"ladder envelope samples",ladder)
if __name__=="__main__":main()
