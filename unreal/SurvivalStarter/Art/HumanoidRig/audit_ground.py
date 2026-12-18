"""Measure actual deformed mesh lower bounds frame by frame, separately from bone targets."""
import bpy,sys,json
from pathlib import Path
HERE=Path(__file__).resolve().parent
sys.path.insert(0,str(HERE))
from rig_math import CLIPS
from render_preview import set_clip

def measure(mesh):
    """Return ground-relative minimum deformed vertex height in metres."""
    dep=bpy.context.evaluated_depsgraph_get();ev=mesh.evaluated_get(dep)
    result=ev.to_mesh()
    try:
        # The authored mesh has no rotation; use its actual evaluated world matrix anyway.
        return min((ev.matrix_world@v.co).z for v in result.vertices)
    finally:
        ev.to_mesh_clear()

def main():
    """Report penetration and positive clearance for every locomotion action."""
    records={}
    for clip in ('idle','walk','run','sprint','crouch_idle','crouch_walk','jump'):
        records[clip]={sex:[] for sex in ('female','male')}
        for frame in range(1,CLIPS[clip][0]+2):
            set_clip(clip,frame)
            for sex in records[clip]:
                records[clip][sex].append(round(measure(bpy.data.objects[sex]),5))
    result={clip:{sex:{'min_ground_m':min(values),'max_ground_m':max(values),
                       'frames_below_minus_2cm':sum(v<-.02 for v in values),
                       'frames_above_3cm':sum(v>.03 for v in values),'samples':values}
                       for sex,values in bodies.items()} for clip,bodies in records.items()}
    (Path(bpy.data.filepath).parent/'GroundAudit.json').write_text(json.dumps(result,indent=2))
    print('Ground audit complete, actual deformed vertices; no claim of foot lock')
if __name__=='__main__':main()
