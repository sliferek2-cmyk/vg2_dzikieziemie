"""Reimport all FBXs and validate full branch corridors, loop, narrow passage and cache collision."""
import sys,json,math
from pathlib import Path
sys.path.insert(0,str(Path(__file__).resolve().parent))
from secret_paths import LOWER,NETWORK,RUINS,LOWER_KIT,NETWORK_KIT,GALLERY_KIT,SHAFT_KIT
sys.path[:0]=[str(LOWER),str(NETWORK),str(RUINS)]
import test_network_fbx as old
from test_lower_fbx import traverse
import bpy
KIT=Path(sys.argv[sys.argv.index("--")+1])
M=json.loads((KIT/"manifest.json").read_text())
def load():
    """Verify mesh count, UCX count, UV and slot identities across all five kits."""
    out={}
    for namespace,path in (("secret",KIT),("lower",LOWER_KIT),("network",NETWORK_KIT),("shaft",SHAFT_KIT),("gallery",GALLERY_KIT)):
        for r in json.loads((path/"manifest.json").read_text())["meshes"]:
            old.clear();name=r["name"];bpy.ops.import_scene.fbx(filepath=str(path/"Meshes"/(name+".fbx")))
            objs=[o for o in bpy.context.scene.objects if o.type=="MESH"]
            vis=[o for o in objs if o.name==name];hs=[o for o in objs if o.name.startswith("UCX_"+name+"_")]
            assert len(vis)==1 and len(hs)==r["hulls"] and len(objs)==len(hs)+1,(namespace,name)
            assert vis[0].data.uv_layers and len(vis[0].data.materials)==len(r["materials"]),name
            out[namespace,name]=[(old.bounds(o),old.planes(o)) for o in hs]
    return out
def main():
    """Test actual UCX passages and transitions including previous T18 branch."""
    hulls=load();old.M=M;scene=old.prepare(hulls)
    z=-60;count=0
    paths=[[(350,186),(350,450),(200,450),(150,450)],
           [(350,226.25),(278,226.25),(278,340),(150,340),(150,450)],
           [(150,450),(150,520),(-50,520),(-50,650),(-251.5,650)],
           [(350,450),(550,450)]]
    for path in paths:
        for a,b in zip(path,path[1:]):count+=traverse(a,b,z,scene)
    for p in ((-100,650.97,z+1),(-100,650,z+2.55),(-50,660.5,z+1),(150,443.1,z+3.8)):
        assert old.blocked(p,scene),("missing solid",p)
    # Cache base is deliberately absent from static placement; test its authored hull.
    cache=hulls["secret","SM_R11CacheBase"];assert any(old.inside(poly,(0,0,.4)) for _,poly in cache)
    # The secret door uses the C++ blocker; static aperture must remain clear.
    assert not old.blocked((-64,650,z+1),scene)
    assert not old.blocked((-64.25,650,z+1),scene)
    for r in M["ore_nodes"]:
        x,y,z0=r["position_cm"];x/=100;y/=-100;z0/=100
        assert old.blocked((x,y,z0-.12),scene),("ore floor",x,y)
        for dx in (-.9,0,.9):
            for dy in (-.9,0,.9):
                assert not old.blocked((x+dx,y+dy,z0+.5),scene),("ore spawn clearance",x,y)
    print("ALL SECRET FBX E2E PASS",len(hulls),"assets",count,"route samples")
if __name__=="__main__":main()
