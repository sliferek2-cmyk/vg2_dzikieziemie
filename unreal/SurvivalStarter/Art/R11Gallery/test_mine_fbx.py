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
    """Check 15 assets, three open routes, floor and roof, cart obstacle and perimeter."""
    hulls=import_hulls();a=[(r,hulls[r["mesh"]]) for r in M["placements"]]
    pts=[(x/4,0) for x in range(-103,104)]+[(0,y/4) for y in range(1,88)]
    for x,y in pts:
        along_x=y==0
        for offset in (-.42,0,.42):
            for z in (.08,.6,1.2,1.8,2.0):
                p=(x,y+offset,z) if along_x else (x+offset,y,z)
                assert not blocked(p,a),("passage blocked",p)
        assert blocked((x,y,-.15),a),("floor gap",x,y)
        top=7 if abs(x)<14 and y<10 else 3.6
        assert blocked((x,y,top+.1),a),("roof gap",x,y)
    for p in ((-14.4,6,1),(14.4,-5,1),(5,10.4,1),(0,-10.4,1),(4,-4,.8)):
        assert blocked(p,a),("missing solid",p)
    # Temporary UE-only caps must stop exit at the extent without blocking the spawn.
    capped=list(a)
    for r in M["test_caps"]:
        x,y,z=r["position_cm"]
        rr={**r,"xyz":[x/100,-y/100,z/100],"yaw_deg":-r["yaw"]}
        capped.append((rr,hulls[rr["mesh"]]))
    for p in ((-26.2,0,1),(26.2,0,1),(0,22.2,1)):
        assert blocked(p,capped),("missing temporary cap",p)
    assert not blocked((-24,0,1),capped),"spawn blocked"
    print("ALL R11 FBX E2E PASS",len(hulls),"route samples",len(pts),"3 caps + spawn")
if __name__=="__main__":main()
