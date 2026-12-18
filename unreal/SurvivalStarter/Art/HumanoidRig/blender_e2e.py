"""Reopen the generated scene, inspect skinning and poses, then roundtrip FBX."""
import bpy, json, math, sys
from pathlib import Path
from mathutils import Vector
HERE=Path(__file__).resolve().parent
sys.path.insert(0,str(HERE))
from rig_math import CLIPS
from profile_morphs import morph_names

def weights(mesh):
    """Check all vertices carry 1–4 normalized deform influences."""
    for v in mesh.data.vertices:
        assert 1<=len(v.groups)<=4
        assert abs(sum(g.weight for g in v.groups)-1)<1e-5
        assert all(g.weight>=0 for g in v.groups)

def use(rig,sex,clip,f):
    """Activate the selected rig-specific action at a known frame."""
    rig.animation_data.action=bpy.data.actions[f'{sex}_{clip}']
    bpy.context.scene.frame_set(f)
    bpy.context.view_layer.update()
    return rig.pose.bones['grip_r'].head.copy()

def inspect_scene():
    """Verify all 38 clips, loop closure, contact markers and directional paths."""
    report={}
    for sex in ('female','male'):
        mesh=bpy.data.objects[sex];rig=bpy.data.objects[sex+'_rig']
        assert len(rig.data.bones)==55
        assert mesh.modifiers['Humanoid Skin'].object==rig
        weights(mesh)
        assert set(k.name for k in mesh.data.shape_keys.key_blocks)=={'Basis',*morph_names()}
        # Every profile slider must move actual mesh vertices, not only exist by name.
        basis=mesh.data.shape_keys.key_blocks['Basis']
        for name in morph_names():
            morph=mesh.data.shape_keys.key_blocks[name]
            assert any((k.co-v.co).length>1e-5 for k,v in zip(morph.data,basis.data)),(sex,name)
        results={}
        for clip,(duration,contact,loop) in CLIPS.items():
            first=use(rig,sex,clip,1)
            mid=use(rig,sex,clip,(contact or duration//4)+1)
            end=use(rig,sex,clip,duration+1)
            if loop:assert (first-end).length<1e-4,(sex,clip,first,end)
            act=rig.animation_data.action
            assert act.frame_range[0]==1 and act.frame_range[1]==duration+1
            if contact:assert act.pose_markers.get('CONTACT').frame==contact+1
            for b in rig.pose.bones:
                assert all(math.isfinite(v) for row in b.matrix for v in row)
            results[clip]={'mid_grip_delta_m':round((mid-first).length,4)}
        # Real pose direction: from character's right (-X) toward its left (+X).
        for clip,axis,sign in [('slash_r_to_l',0,1),('slash_l_to_r',0,-1),
                               ('slash_up',2,1),('slash_down',2,-1),('chop_down',2,-1),('pick_down',2,-1),('axe_chop_r_to_l',0,1),('sickle_sweep',0,1)]:
            duration,contact,_=CLIPS[clip]
            wind=use(rig,sex,clip,round(duration*.34)+1)
            hit=use(rig,sex,clip,contact+1)
            change=(hit-wind)[axis]
            assert sign*change>.10,(sex,clip,change)
            results[clip]['directed_travel_m']=round(change,4)
        # Supporting hand target follows the lower grip on the same tool shaft.
        grip_errors={}
        for clip in ('chop_down','pick_down','shovel','axe_chop_r_to_l','hoe_pull'):
            errors=[]
            for frame in range(1,CLIPS[clip][0]+2):
                use(rig,sex,clip,frame)
                right=rig.pose.bones['grip_r'];left=rig.pose.bones['grip_l']
                axis=(right.tail-right.head).normalized()
                errors.append((left.head-(right.head-axis*.15)).length)
            grip_errors[clip]={'max_error_m':round(max(errors),4),'mean_error_m':round(sum(errors)/len(errors),4)}
            assert max(errors)<.025,(sex,clip,max(errors))
        # Mesh deforms with the skeleton (not merely a floating skeleton).
        use(rig,sex,'chop_down',12)
        dep=bpy.context.evaluated_depsgraph_get();ev=mesh.evaluated_get(dep)
        verts=ev.to_mesh()
        assert len(verts.vertices)==len(mesh.data.vertices)
        moved=sum((a.co-b.co).length>.03 for a,b in zip(verts.vertices,mesh.data.vertices))
        assert moved>len(mesh.data.vertices)*.08,(sex,moved)
        assert all(math.isfinite(v) for a in verts.vertices for v in a.co)
        ev.to_mesh_clear()
        report[sex]={'bones':len(rig.data.bones),'vertices':len(mesh.data.vertices),'moved_vertices':moved,'clips':results,'support_grip':grip_errors}
    return report

def roundtrip(root):
    """Import each skeletal FBX and directional animation into a clean scene."""
    result={}
    for sex in ('female','male'):
        files=[root/sex/'SkeletalMesh.fbx']+[root/sex/(name+'.fbx') for name in CLIPS]
        result[sex]={}
        for path in files:
            bpy.ops.wm.read_factory_settings(use_empty=True)
            bpy.ops.import_scene.fbx(filepath=str(path),use_anim=True)
            rigs=[o for o in bpy.data.objects if o.type=='ARMATURE']
            assert len(rigs)==1,(path,rigs)
            rig=rigs[0]
            assert len(rig.data.bones)==55,(path,len(rig.data.bones))
            if 'SkeletalMesh' in path.name:
                meshes=[o for o in bpy.data.objects if o.type=='MESH']
                assert len(meshes)==1
                assert len(meshes[0].vertex_groups)>=50
                weights(meshes[0])
                assert set(k.name for k in meshes[0].data.shape_keys.key_blocks)=={'Basis',*morph_names()},path
            else:
                assert len(bpy.data.actions)>=1
                assert any(a.frame_range[1]-a.frame_range[0]>=CLIPS[path.stem][0]-1 for a in bpy.data.actions)
            result[sex][path.name]='PASS'
    return result

def main():
    """Write report only after the actual Blender E2E and FBX import finish."""
    root=Path(bpy.data.filepath).parent
    report={'scene':inspect_scene(),'fbx_roundtrip':roundtrip(root)}
    (root/'E2E.json').write_text(json.dumps(report,indent=2))
    print(f'HUMANOID E2E PASS: {len(CLIPS)*2} action checks and {(len(CLIPS)+1)*2} FBX roundtrips')
if __name__=='__main__':main()
