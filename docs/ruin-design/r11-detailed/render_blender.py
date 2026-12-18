"""Generate real-meter geometry and a separate illustrative 3D cutaway from R11 detail JSON."""
import bpy,sys,json,math
from mathutils import Vector
from pathlib import Path
src,out=sys.argv[sys.argv.index('--')+1:];dest=Path(out).resolve()
p=json.loads(Path(src).read_text());rooms={r['id']:r for r in p['rooms']}
COLORS={'safe_checkpoint':(.24,.48,.32,1),'entrance':(.24,.48,.32,1),'exit':(.24,.48,.32,1),'shaft':(.18,.44,.53,1),'cache':(.68,.46,.12,1),'secret_cache':(.68,.46,.12,1),'boss_reward':(.68,.46,.12,1),'boss':(.44,.22,.52,1),'miniboss':(.44,.22,.52,1),'elite':(.63,.25,.16,1),'encounter':(.63,.25,.16,1),'junction':(.42,.40,.32,1)}
ROCK=(.32,.29,.25,1);FLOOR=(.47,.42,.33,1);WOOD=(.35,.20,.10,1)
def cube(scene,name,loc,size,color,angle=0):
    """Reusable cuboid in meters; no mesh units conversion."""
    bpy.ops.mesh.primitive_cube_add(size=1,location=loc,rotation=(0,0,angle))
    obj=bpy.context.object;obj.name=name;obj.dimensions=size;obj.color=color
    return obj
def beam(scene,name,a,b,w,h,z,col):
    """Construct a rotated horizontal slab or wall between two endpoints."""
    dx=b[0]-a[0];dy=b[1]-a[1]
    return cube(scene,name,((a[0]+b[0])/2,(a[1]+b[1])/2,z),(math.hypot(dx,dy),w,h),col,math.atan2(dy,dx))
def wall_segments(scene,r):
    """Build perimeter walls except at projected door openings. Cutaway ceiling omitted."""
    x,y,z=r['xyz'];w,d,h=r['size_m']; rid=r['id']
    for axis,side in [(0,-1),(0,1),(1,-1),(1,1)]:
        dims=(w,d);half=dims[1-axis]/2;fixed=(x,y)[axis]+side*dims[axis]/2;gaps=[]
        for t in p['tunnels']:
            if rid not in (t['a'],t['b']):continue
            ep=t['centerline'][0] if t['a']==rid else t['centerline'][-1]
            other=t['centerline'][-1] if t['a']==rid else t['centerline'][0]
            if abs(ep[axis]-fixed)>.003:continue
            normal=abs(other[axis]-ep[axis])/math.dist(ep,other)
            gap=t['clear_width_m']/max(normal,.15)/2+.35
            v=ep[1-axis]-(x,y)[1-axis];gaps.append((max(-half,v-gap),min(half,v+gap)))
        if r['kind'] in ('entrance','exit') and axis==0 and side==(-1 if r['kind']=='entrance' else 1):gaps.append((-2.5,2.5))
        cursor=-half
        for lo,hi in sorted(gaps)+[(half,half)]:
            if lo>cursor+.02:
                mid=(cursor+lo)/2;length=lo-cursor
                loc=(fixed,y+mid,z+h/2) if axis==0 else (x+mid,fixed,z+h/2)
                size=(.38,length,h) if axis==0 else (length,.38,h)
                cube(scene,rid+' perimeter wall',loc,size,ROCK)
            cursor=max(cursor,hi)

def building(scene,r,hole=False):
    """Real-scale room floor and open-wall shell; door joins still need final authoring."""
    x,y,z=r['xyz'];w,d,h=r['size_m'];col=COLORS[r['kind']]
    if hole:
        for i in [-1,1]:
            cube(scene,r['id']+' shaft deck',(x+i*(w+8)/4,y,z-.2),((w-8)/2,d,.4),col)
            cube(scene,r['id']+' shaft deck',(x,y+i*(d+8)/4,z-.2),(8,(d-8)/2,.4),col)
    else:cube(scene,r['id']+' deck',(x,y,z-.2),(w,d,.4),col)
    for dx in [-1,1]:
        for dy in [-1,1]:
            cube(scene,r['id']+' corner pier',(x+dx*(w/2-.45),y+dy*(d/2-.45),z+h/2),(.9,.9,h),ROCK)
    wall_segments(scene,r)
    if r['kind']=='boss':
        for dx in [-10,10]:
            for dy in [-8,8]:cube(scene,'Arena pillar',(x+dx,y+dy,z+5),(2,2,10),ROCK)
    if r['kind'] in ('cache','secret_cache','boss_reward'):
        cube(scene,'Cache marker',(x,y,z+.5),(1.6,1,.95),WOOD)
def corridor(scene,t):
    """Build continuous floor ribbon and two walls at specified clear width."""
    a,b=t['centerline'][0],t['centerline'][-1];w=t['clear_width_m'];z=t['z'];h=t['clear_height_m']
    beam(scene,t['id']+' floor',a,b,w,.4,z-.2,FLOOR)
    if not h:return
    dx=b[0]-a[0];dy=b[1]-a[1];l=math.hypot(dx,dy);nx=-dy/l;ny=dx/l
    for side in [-1,1]:
        shift=(w/2+.18)*side
        aa=(a[0]+nx*shift,a[1]+ny*shift);bb=(b[0]+nx*shift,b[1]+ny*shift)
        beam(scene,t['id']+' side wall',aa,bb,.36,h,z+h/2,ROCK)
    for m in t['markers']:
        x,y,_=m['xyz'];ang=math.atan2(dy,dx)
        for side in [-1,1]:
            cube(scene,'Timber frame',(x+nx*(w/2-.12)*side,y+ny*(w/2-.12)*side,z+h/2),(.25,.25,h),WOOD,ang)
        cube(scene,'Timber header',(x,y,z+h-.15),(.28,w,.28),WOOD,ang)
def shaft(scene,s):
    """Shaft corner structure and conceptual landings in their real coordinates."""
    x,y=s['xy'];lo,hi=s['low_m'],s['high_m']
    for dx in [-3.8,3.8]:
        for dy in [-3.8,3.8]:cube(scene,s['id']+' shaft upright',(x+dx,y+dy,(hi+lo)/2),(.34,.34,hi-lo),WOOD)
    for z in s['landings_m']:cube(scene,s['id']+' landing',(x+3.1,y,z), (1.5,7.6,.24),WOOD)
def setup(scene,camera,loc,target,scale):
    """Workbench presentation camera."""
    camera.location=loc;camera.rotation_euler=(Vector(target)-camera.location).to_track_quat('-Z','Y').to_euler()
    camera.data.type='ORTHO';camera.data.ortho_scale=scale;camera.data.clip_end=15000
    scene.camera=camera;scene.render.engine='BLENDER_WORKBENCH'
    s=scene.display.shading;s.light='STUDIO';s.color_type='OBJECT';s.show_shadows=True;s.show_cavity=True;s.cavity_type='BOTH';s.show_object_outline=False;s.background_type='WORLD'
    scene.world.color=(.075,.085,.09);scene.render.resolution_x=1800;scene.render.resolution_y=1100;scene.render.resolution_percentage=100;scene.display.render_aa='16'
def render(scene,path):
    """Write a PNG for review."""
    scene.render.image_settings.file_format='PNG';scene.render.filepath=str(path);bpy.ops.render.render(write_still=True)
def main():
    """Create real-scale model and smaller local preview, then exploded overview scene."""
    bpy.ops.object.select_all(action='SELECT');bpy.ops.object.delete(use_global=False)
    scene=bpy.context.scene;scene.name='R11 real scale (meters)';scene.unit_settings.system='METRIC';scene.unit_settings.scale_length=1
    upper={s['a'] if rooms[s['a']]['xyz'][2]>rooms[s['b']]['xyz'][2] else s['b'] for s in p['shafts']}
    for r in rooms.values():building(scene,r,r['id'] in upper)
    for t in p['tunnels']:corridor(scene,t)
    for s in p['shafts']:shaft(scene,s)
    bpy.ops.object.camera_add();cam=bpy.context.object
    setup(scene,cam,(1300,345,-75),(1250,400,-145),77)
    walls=[o for o in scene.objects if o.name.startswith('boss perimeter wall')]
    for o in walls:o.hide_render=True
    render(scene,dest/'Arena_3D.png')
    for o in walls:o.hide_render=False
    setup(scene,cam,(2150,-1800,1850),(750,325,-75),1850)
    # Save real meter geometry; preview has a separate illustrative scene generated below.
    bpy.ops.wm.save_as_mainfile(filepath=str(dest/'R11_Kopalnia_blockout.blend'))
    bpy.ops.object.select_all(action='SELECT');bpy.ops.object.delete(use_global=False)
    scene.name='Exploded schematic only'
    # Exaggerate route widths and height solely for legibility in the overview.
    Z={0:0,-30:-180,-90:-360,-150:-540}
    for r in rooms.values():
        x,y,z=r['xyz'];w,d,h=r['size_m'];cube(scene,r['id'],(x,y,Z[z]),(max(w,30),max(d,30),14),COLORS[r['kind']])
    for t in p['tunnels']:
        z=Z[t['z']];a,b=t['centerline'][0],t['centerline'][-1]
        beam(scene,t['id'],a,b,11,7,z, (.68,.46,.12,1) if t['kind']=='secret' else (.52,.55,.49,1))
    for s in p['shafts']:
        x,y=s['xy'];a,b=Z[s['low_m']],Z[s['high_m']]
        cube(scene,s['id'],(x,y,(a+b)/2),(12,12,b-a),(.18,.44,.53,1))
    bpy.ops.object.camera_add();cam=bpy.context.object;setup(scene,cam,(2200,-2100,1800),(750,325,-240),2050)
    render(scene,dest/'R11_Schemat_3D.png')
if __name__=='__main__':main()
