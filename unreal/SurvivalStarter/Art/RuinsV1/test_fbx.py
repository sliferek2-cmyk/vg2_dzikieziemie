"""Blender E2E: independently re-import every FBX and inspect geometric collision."""
import bpy,sys,json,math
from pathlib import Path
from mathutils import Vector
KIT=Path(sys.argv[sys.argv.index("--")+1])
manifest=json.loads((KIT/"manifest.json").read_text())

def clear():
    """Remove prior imported objects."""
    bpy.ops.object.select_all(action="SELECT");bpy.ops.object.delete(use_global=False)

def bounds(o):
    """Return world-space AABB of the reimported object."""
    pts=[o.matrix_world@Vector(v) for v in o.bound_box]
    return [[min(p[i] for p in pts),max(p[i] for p in pts)] for i in range(3)]

def planes(o):
    """Compute outward world-space planes for convex UCX mesh."""
    pts=[o.matrix_world@v.co for v in o.data.vertices];center=sum(pts,Vector())/len(pts)
    result=[]
    for f in o.data.polygons:
        a,b,c=[pts[i] for i in f.vertices[:3]];n=(b-a).cross(c-a).normalized()
        if n.dot(center-a)>0:n=-n
        assert all(n.dot(v-a)<.0002 for v in pts),o.name+" not convex"
        result.append((a,n))
    return result

def inside(poly,p):
    """Check a point against all convex halfspaces."""
    p=Vector(p)
    return all(n.dot(p-a)<=.00001 for a,n in poly)

def blocked(hulls,p):
    """Detect intersection with any collision hull."""
    return any(inside(h,p) for h in hulls)

def check(name,hulls):
    """Validate sampled standing corridor, blocking solids and step elevations."""
    if name in ("SM_Arch","SM_Support","SM_Tunnel"):
        for x in (-.42,0,.42):
            for z in (.1,.6,1.2,1.8,2.0):
                for y in (-.2,0,.2):
                    assert not blocked(hulls,(x,y,z)),(name,x,y,z)
        if name=="SM_Arch":assert blocked(hulls,(1.6,0,1.2))
        if name=="SM_Tunnel":assert blocked(hulls,(2.15,0,1.0))
        if name=="SM_Support":assert blocked(hulls,(1.77,0,1))
    if name=="SM_Floor":
        assert blocked(hulls,(0,0,-.1)) and not blocked(hulls,(0,0,.05))
    if name=="SM_Wall":assert blocked(hulls,(0,0,1.4)) and not blocked(hulls,(0,1,1.4))
    if name=="SM_Stairs":
        for i in range(10):
            z=(i+1)*.15;y=-1.8+i*.4
            assert blocked(hulls,(0,y,z-.025)) and not blocked(hulls,(0,y,z+.025))
    if name=="SM_Ladder":assert not hulls

def main():
    """One full reimport per asset, matching names, material slots, hulls and dimensions."""
    collision_by_mesh={}
    for r in manifest["modules"]:
        clear();n=r["name"];bpy.ops.import_scene.fbx(filepath=str(KIT/"Meshes"/(n+".fbx")))
        objs=[o for o in bpy.context.scene.objects if o.type=="MESH"]
        visible=[o for o in objs if o.name==n];h=[o for o in objs if o.name.startswith("UCX_"+n+"_")]
        assert len(visible)==1 and len(h)==r["hulls"] and len(objs)==1+len(h),(n,[o.name for o in objs])
        o=visible[0]
        assert o.data.uv_layers and len(o.data.materials)==len(r["materials"]),n
        b=bounds(o);dims=[v[1]-v[0] for v in b]
        assert .05<min(dims) and max(dims)<5,n
        collision_by_mesh[n]=[planes(hh) for hh in h]
        check(n,collision_by_mesh[n])
        print("PASS",n,"hulls",len(h),"bounds m",[round(v,3) for v in dims])
    # UE manifest stores mirrored Y and yaw. Reverse into the Blender geometry
    # frame; inspect the assembled demo using the re-imported collision meshes.
    def demo_blocked(p):
        """Check world-space sample against every placed collision primitive."""
        for r in manifest["demo"]:
            if not r["collision"]:continue
            x,y,z=r["position_cm"];a=math.radians(r["yaw"])
            dx=p[0]-x/100;dy=p[1]+y/100
            local=(math.cos(a)*dx-math.sin(a)*dy,math.sin(a)*dx+math.cos(a)*dy,p[2]-z/100)
            if blocked(collision_by_mesh[r["mesh"]],local):return True
        return False
    for i in range(77):
        y=-1.8+i*.2
        for x in (-.42,0,.42):
            for z in (.1,.6,1.2,1.8,2.0):
                assert not demo_blocked((x,y,z)),("demo passage",x,y,z)
        assert demo_blocked((0,y,-.1)),("demo floor gap",y)
    print("ALL FBX E2E PASS",len(manifest["modules"]),"; assembled corridor 77 samples")

if __name__=="__main__":main()
