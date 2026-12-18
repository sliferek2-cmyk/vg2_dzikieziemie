"""Diagnostic-only test of removing disconnected bulky sleeve overlays."""
import bpy,sys,numpy as np
from pathlib import Path
HERE=Path(__file__).resolve().parent
sys.path.insert(0,str(HERE))
from refine_sleeves import sleeve_island
from build_rig import mesh_islands
from render_preview import set_clip

def main():
    """Compare underlying fitted arm geometry to the overlay-heavy version."""
    out=HERE/'sleeve_study';out.mkdir(exist_ok=True)
    mat=bpy.data.materials.new('Hidden QA overlay');mat.use_nodes=True
    nt=mat.node_tree;nt.nodes.clear();t=nt.nodes.new('ShaderNodeBsdfTransparent');o=nt.nodes.new('ShaderNodeOutputMaterial')
    nt.links.new(t.outputs[0],o.inputs['Surface'])
    for sex in ('female','male'):
        mesh=bpy.data.objects[sex];rig=bpy.data.objects[sex+'_rig']
        points=np.array([v.co[:] for v in mesh.data.vertices]);hidden=set()
        for ids in mesh_islands(mesh):
            if sleeve_island(points,ids,rig):hidden.update(ids)
        mesh.data.materials.append(mat);index=len(mesh.data.materials)-1
        for p in mesh.data.polygons:
            if all(i in hidden for i in p.vertices):p.material_index=index
    scene=bpy.context.scene;scene.cycles.samples=16;scene.cycles.use_denoising=False
    for clip,frame in [('idle',1),('axe_chop_r_to_l',11),('pick_down',15)]:
        set_clip(clip,frame);scene.render.filepath=str(out/('hidden_'+clip+'.png'))
        bpy.ops.render.render(write_still=True)
if __name__=='__main__':main()
