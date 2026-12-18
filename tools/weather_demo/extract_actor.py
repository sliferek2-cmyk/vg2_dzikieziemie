"""Sample the game's evaluated R1 walking and running meshes in armature space."""
import bpy,numpy as np
from mathutils import Vector
s=bpy.context.scene
o=bpy.data.objects['male']
r=o.parent
with open('walker.bin','wb') as f:
    for j in range(54):
        s.frame_set(j+1 if j<30 else 121+j-30)
        mesh=o.evaluated_get(bpy.context.evaluated_depsgraph_get()).data
        if not j:
            mesh.calc_loop_triangles()
            faces=np.array([(*p.vertices,p.material_index) for p in mesh.loop_triangles],np.int32)
            n=len(mesh.vertices)
            np.array([n,len(faces)],np.int32).tofile(f);faces.tofile(f)
            print(n,len(faces),o.matrix_local,[tuple(round(x,2) for x in m.diffuse_color) for m in o.data.materials])
        v=np.empty(n*3,np.float32);mesh.vertices.foreach_get('co',v)
        assert np.isfinite(v).all()
        v.tofile(f)
        points=np.array([r.pose.bones[name].head[:] for name in ['upperarm_l','upperarm_r','neck_01','pelvis','foot_l','foot_r']],np.float32)
        points.tofile(f)
        if j==0:print(points,v.reshape(-1,3).min(0),v.reshape(-1,3).max(0))
