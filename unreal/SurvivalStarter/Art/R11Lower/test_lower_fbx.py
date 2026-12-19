"""Reopen exported FBXs and validate both V3 dock routes and vertical clearances."""
import sys,json,math
from pathlib import Path
sys.path.insert(0,str(Path(__file__).resolve().parent))
from lower_paths import NETWORK,RUINS,NETWORK_KIT,GALLERY_KIT,SHAFT_KIT
sys.path[:0]=[str(NETWORK),str(RUINS)]
import test_network_fbx as old
import bpy
KIT=Path(sys.argv[sys.argv.index("--")+1])
M=json.loads((KIT/"manifest.json").read_text())
def load():
    """Independently verify 44 FBXs and convex hulls across all namespaces."""
    out={}
    for namespace,path in (("lower",KIT),("network",NETWORK_KIT),("shaft",SHAFT_KIT),("gallery",GALLERY_KIT)):
        for r in json.loads((path/"manifest.json").read_text())["meshes"]:
            old.clear();name=r["name"];bpy.ops.import_scene.fbx(filepath=str(path/"Meshes"/(name+".fbx")))
            objs=[o for o in bpy.context.scene.objects if o.type=="MESH"]
            vis=[o for o in objs if o.name==name];hs=[o for o in objs if o.name.startswith("UCX_"+name+"_")]
            assert len(vis)==1 and len(hs)==r["hulls"] and len(objs)==len(hs)+1,(namespace,name)
            assert vis[0].data.uv_layers and len(vis[0].data.materials)==len(r["materials"]),name
            out[namespace,name]=[(old.bounds(o),old.planes(o)) for o in hs]
    return out
def traverse(a,b,z,scene):
    """Sample player clearance and support along axis-aligned floor route."""
    n=math.ceil(math.dist(a,b)*2)
    for i in range(n+1):
        x=a[0]+(b[0]-a[0])*i/n;y=a[1]+(b[1]-a[1])*i/n
        for offset in (-.42,0,.42):
            for h in (.08,.6,1.2,1.8,2):
                p=(x+offset,y,z+h) if a[0]==b[0] else (x,y+offset,z+h)
                assert not old.blocked(p,scene),("obstruction",p)
        assert old.blocked((x,y,z-.12),scene),("floor gap",x,y,z)
    return n+1
def shaft(scene):
    """Sample 60m cage envelope and ladder, aperture/guards/dock supports."""
    count=0
    for i in range(1,626):
        z=-60+i/10
        for x in (-1.95,0,1.95):
            for y in (-1.95,0,1.95):
                assert not old.blocked((350+x,180+y,z),scene),("cage",x,y,z);count+=1
    for i in range(601):
        z=-60+i/10
        for x in (-.48,0,.48):
            for y in (2.77,3.25,3.73):
                for h in (.05,1.1,2.15):
                    p=(350+x,180+y,z+h);assert not old.blocked(p,scene),("ladder",p);count+=1
    for z in range(-60,1,6):
        assert old.blocked((351.5,183.25,z-.12),scene),("landing floor",z)
        for k in range(16):
            for x in (-.48,0,.48):
                for y in (2.77,3.25,3.73):
                    for h in (.05,1.1,2.15):
                        p=(350+k/10+x,180+y,z+h);assert not old.blocked(p,scene),("exit",p);count+=1
        if z>-60:
            assert not old.blocked((350,183.25,z-.12),scene),("hatch",z)
            assert old.blocked((349.1,183.25,z+.9),scene),("guard",z)
    return count
def main():
    """Test full combined geometry, both lower tunnels and both lift approaches."""
    hulls=load();old.M=M;scene=old.prepare(hulls)
    # Shaft-only scene accelerates the 3D sampling without ignoring adjacent tunnel geometry.
    near=[a for a in scene if abs(a[0][0]-350)<20 and abs(a[0][1]-180)<20]
    for a,b,z in [((330,180),(347.4,180),0),((352.6,180),(353,180),-60),((353,180),(353,183),-60),((353,183),(351.5,183),-60),((351.5,183),(351.5,186),-60),((351.5,186),(350,186),-60)]:
        traverse(a,b,z,scene)
    walks=traverse((350,186),(350,450),-60,scene)+traverse((350,450),(550,450),-60,scene)
    for p in ((550,463.4,-59),(564.4,450,-59),(337.6,450,-59)):
        assert old.blocked(p,scene),("closed chamber wall",p)
    print("ALL LOWER FBX E2E PASS",len(hulls),"assets",walks,"lower-route samples",shaft(near),"shaft probes")
if __name__=="__main__":main()
