"""Reimport all FBXs and traverse the actual combined convex collision geometry."""
import sys,json,math
from pathlib import Path
ROOT=Path(__file__).resolve().parent.parent
sys.path.insert(0,str(Path(__file__).resolve().parent))
from network_paths import RUINS,GALLERY_KIT,SHAFT_KIT
sys.path.insert(0,str(RUINS))
import bpy
from test_fbx import clear,bounds,planes,inside
KIT=Path(sys.argv[sys.argv.index("--")+1])
M=json.loads((KIT/"manifest.json").read_text())
def load():
    """Verify mesh count, UCX count, UV and material slots for each asset."""
    out={}
    for namespace,path in (("network",KIT),("shaft",SHAFT_KIT),("gallery",GALLERY_KIT)):
        d=json.loads((path/"manifest.json").read_text())
        for r in d["meshes"]:
            clear();name=r["name"];bpy.ops.import_scene.fbx(filepath=str(path/"Meshes"/(name+".fbx")))
            objs=[o for o in bpy.context.scene.objects if o.type=="MESH"]
            vis=[o for o in objs if o.name==name];hs=[o for o in objs if o.name.startswith("UCX_"+name+"_")]
            assert len(vis)==1 and len(hs)==r["hulls"] and len(objs)==len(hs)+1,(namespace,name)
            assert vis[0].data.uv_layers and len(vis[0].data.materials)==len(r["materials"]),name
            out[namespace,name]=[(bounds(o),planes(o)) for o in hs]
    return out
def prepare(hulls):
    """Cache per-instance inverse transforms and conservative broad-phase bounds."""
    result=[]
    for r in M["placements"]:
        if not r["collision"]:continue
        h=hulls[r["kit"],r["mesh"]]
        if not h:continue
        a=math.radians(r["yaw_deg"]);sx,sy,sz=r["scale"]
        radius=max(math.hypot(x*sx,y*sy) for bb,_ in h for x in bb[0] for y in bb[1])+.01
        result.append((r["xyz"],math.cos(a),math.sin(a),(sx,sy,sz),radius,h))
    return result
def blocked(p,assembly):
    """Transform point into convex local hulls, respecting nonuniform length scale."""
    for (x,y,z),c,s,(sx,sy,sz),radius,h in assembly:
        dx=p[0]-x;dy=p[1]-y
        if abs(dx)>radius or abs(dy)>radius:continue
        q=((c*dx+s*dy)/sx,(-s*dx+c*dy)/sy,(p[2]-z)/sz)
        for bb,poly in h:
            if all(bb[i][0]-1e-5<=q[i]<=bb[i][1]+1e-5 for i in range(3)) and inside(poly,q):return True
    return False
def traverse(a,b,scene):
    """Sample floor and standing-player clearance along an axis-aligned route."""
    n=math.ceil(math.dist(a,b)*2);count=0
    for i in range(n+1):
        x=a[0]+(b[0]-a[0])*i/n;y=a[1]+(b[1]-a[1])*i/n
        for offset in (-.42,0,.42):
            for z in (.08,.6,1.2,1.8,2):
                p=(x+offset,y,z) if a[0]==b[0] else (x,y+offset,z)
                assert not blocked(p,scene),("obstruction",p)
        assert blocked((x,y,-.15),scene),("floor gap",x,y)
        count+=1
    return count
def main():
    """Walk both loop branches, the connected dock and endpoint; check walls/chest."""
    hulls=load();scene=prepare(hulls);count=0
    routes=[((-145,0),(200,0)),((0,0),(0,180)),((0,180),(343.5,180)),((200,0),(200,180))]
    for a,b in routes:count+=traverse(a,b,scene)
    for p in ((344.3,180,1),(-5,183,.6),(0,187.3,1),(200,-11.3,1),(100,2.4,1),(100,0,3.8)):
        assert blocked(p,scene),("missing solid",p)
    print("ALL NETWORK FBX E2E PASS",len(hulls),"assets",count,"route samples")
if __name__=="__main__":main()
