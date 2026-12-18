"""Validate the new independent sleeve meshes across actual animation evaluation."""
import bpy,sys,json,math
from pathlib import Path
HERE=Path(__file__).resolve().parent
sys.path.insert(0,str(HERE))
from render_preview import set_clip

def sampled(mesh):
    """Return original evaluated vertex positions before testing deformation."""
    dep=bpy.context.evaluated_depsgraph_get();ev=mesh.evaluated_get(dep);m=ev.to_mesh()
    try:
        return [v.co.copy() for v in m.vertices]
    finally:ev.to_mesh_clear()

def main():
    """Check all four sleeves use correct arm bones, normalized weights and actual movement."""
    result={}
    for sex in ('female','male'):
        for side in ('l','r'):
            key=sex+'_tailored_'+side
            mesh=bpy.data.objects[key];rig=bpy.data.objects[sex+'_rig']
            assert mesh.modifiers['Skin'].object==rig
            for v in mesh.data.vertices:
                assert 1<=len(v.groups)<=2
                assert abs(sum(g.weight for g in v.groups)-1)<1e-5
                assert all(mesh.vertex_groups[g.group].name in ('upperarm_'+side,'lowerarm_'+side) for g in v.groups)
            set_clip('idle',1);before=sampled(mesh)
            set_clip('axe_chop_r_to_l',11);after=sampled(mesh)
            assert len(before)==len(after)
            assert all(math.isfinite(x) for v in after for x in v)
            moved=sum((a-b).length>.03 for a,b in zip(before,after))
            assert moved>len(before)*.75
            result[key]={'vertices':len(before),'moved_vertices':moved,'max_influences':2}
    (Path(bpy.data.filepath).parent/'TailoredSleeveE2E.json').write_text(json.dumps(result,indent=2))
    print('Four separate sleeve deformation tests PASS; no full collision or morph-compatibility claim')
if __name__=='__main__':main()
