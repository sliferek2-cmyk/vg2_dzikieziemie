"""Reimport exported FBX and check both skeleton/clip assets independently."""
import bpy,json,sys,hashlib
from pathlib import Path
KIT=Path(sys.argv[sys.argv.index("--")+1])
def load(path):
    """Start an empty scene and import a single exported file."""
    bpy.ops.wm.read_factory_settings(use_empty=True)
    bpy.ops.import_scene.fbx(filepath=str(path))
    return [o for o in bpy.context.scene.objects if o.type=="ARMATURE"]
def main():
    """Verify signatures, bone topology, mesh skin groups and an imported clip."""
    manifest=json.loads((KIT/"manifest.json").read_text())
    for name,digest in manifest["sha256"].items():
        assert hashlib.sha256((KIT/name).read_bytes()).hexdigest()==digest
    for sex in ("female","male"):
        d=KIT/sex;rigs=load(d/"SkeletalMesh.fbx");assert len(rigs)==1
        rig=rigs[0];topology={b.name:b.parent.name if b.parent else None for b in rig.data.bones}
        assert len(topology)==55 and topology["root"] is None
        mesh=[o for o in bpy.context.scene.objects if o.type=="MESH"];assert len(mesh)==1
        assert len(mesh[0].data.vertices)>=manifest["assets"][sex]["vertices"]
        assert all(g.name in topology for g in mesh[0].vertex_groups)
        rigs=load(d/"climb.fbx");assert len(rigs)==1;rig=rigs[0]
        assert {b.name:b.parent.name if b.parent else None for b in rig.data.bones}==topology
        a=rig.animation_data.action;assert a is not None
        assert abs((a.frame_range[1]-a.frame_range[0])-30)<1.1,(sex,a.frame_range)
        poses=[]
        for i in (0,15,30):
            bpy.context.scene.frame_set(int(a.frame_range[0]+i))
            poses.append(tuple(rig.pose.bones["grip_l"].head))
        assert (sum((x-y)**2 for x,y in zip(poses[0],poses[1])))>.0001
        assert max(abs(x-y) for x,y in zip(poses[0],poses[2]))<.001
        print("PASS",sex,"55 bones, skin groups, 30-frame interval and loop pose")
    print("ALL FBX REIMPORT PASS")
if __name__=="__main__":main()
