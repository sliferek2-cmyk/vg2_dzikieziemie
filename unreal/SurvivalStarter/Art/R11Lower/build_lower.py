"""Export four new enclosed room/shell modules and render an actual shaft section."""
import sys,json,math
from pathlib import Path
ROOT=Path(__file__).resolve().parent;sys.path.insert(0,str(ROOT))
from lower_paths import NETWORK,NETWORK_KIT,SHAFT_KIT,GALLERY
sys.path.insert(0,str(NETWORK))
import build_network as n
from lower_layout import ROOMS,assembly
import bpy
b=n.b;m=n.m;OUT=n.OUT
def shell(h,door):
    """Rock perimeter and roof; no slab over the lift or ladder apertures."""
    a=([],[]);n.add(a,n.shift(m.slab(12,12,True),(0,0,h)))
    for side,p,yaw in (("S",(0,-6,0),180),("N",(0,6,0),0),("W",(-6,0,0),90),("E",(6,0,0),-90)):
        if side!=door:n.wall(a,12,h,p,yaw);continue
        for sign in (-1,1):
            t=math.radians(yaw);n.wall(a,3.75,h,(p[0]+sign*4.125*math.cos(t),p[1]+sign*4.125*math.sin(t),0),yaw)
        n.wall(a,4.5,h-3.6,(p[0],p[1],3.6),yaw)
    return a
def module(name):
    """Create new shells and two cavern rooms, with arena perimeter alcoves."""
    if name=="SM_R11BTopShell":return shell(7.5,"W")
    if name=="SM_R11BBottomShell":
        # Lower ring lies outside the 8m shaft; roof only on outer strips to avoid blocking lift.
        a=([],[])
        for side,p,yaw in (("S",(0,-6,0),180),("N",(0,6,0),0),("W",(-6,0,0),90),("E",(6,0,0),-90)):
            if side!="N":n.wall(a,12,5,p,yaw);continue
            for sign in (-1,1):n.wall(a,3.75,5,(sign*4.125,6,0),0)
            n.wall(a,4.5,1.4,(0,6,3.6),0)
        for x in (-5,5):n.add(a,n.shift(m.slab(2,12,True),(x,0,5)))
        for y in (-5,5):n.add(a,n.shift(m.slab(8,2,True),(0,y,5)))
        return a
    if name in ROOMS:
        _,w,d,h,doors=ROOMS[name];a=n.room(w,d,h,doors)
        # Heavy natural piers at the sides, keep the traversable middle free.
        for x in (-w/2+2.2,w/2-2.2):
            for y in (-d/2+4,d/2-4):
                for i in range(4):a[0].append(m.rock((x,y,.6+i*.78),(1.2,1.1,.8),"Rock",3))
                a[1].append(b.box((x,y,1.55),(1.65,1.65,3.1)))
        return a
    raise ValueError(name)
def imported(name):
    """Load real prior FBX visual mesh, remove imported hull objects, restore PBR slots."""
    before=set(bpy.data.objects);bpy.ops.import_scene.fbx(filepath=str(SHAFT_KIT/"Meshes"/(name+".fbx")))
    objs=set(bpy.data.objects)-before
    o=next(o for o in objs if o.name==name or o.name.startswith(name+"."))
    for other in objs-{o}:bpy.data.objects.remove(other,do_unlink=True)
    for slot in o.material_slots:
        key=slot.material.name.split(".")[0]
        if key in b.MATS:slot.material=b.MATS[key]
    o.hide_set(True);o.hide_render=True
    return o
def preview(assets,data):
    """Render a cutaway of B's actual 60m geometry, not an Unreal screenshot."""
    sources={}
    for r in data["placements"]:
        x,y,z=r["xyz"]
        if not (abs(x-350)<=8 and abs(y-180)<=8 and r["kit"] in ("shaft","lower")):continue
        name=r["mesh"]
        if r["kit"]=="shaft":
            if name not in sources:sources[name]=imported(name)
            src=sources[name]
        else:
            if name not in assets:continue
            src=assets[name]
        o=src.copy();o.data=src.data;bpy.context.collection.objects.link(o);o.hide_set(False);o.hide_render=False;o.location=(x-350,y-180,z+60);o.rotation_euler.z=math.radians(r["yaw_deg"])
        if ("Wall" in name and (x>350 or y<180)) or name.endswith("Shell"):o.hide_render=True
    src=imported("SM_LiftCabin");o=src.copy();o.data=src.data;bpy.context.collection.objects.link(o);o.hide_set(False);o.hide_render=False;o.location=(0,0,31)
    b.box((0,0,47.5),(.055,.055,30),"Iron",.003)
    for z in range(2,63,6):m.point_light("Shaft lantern",(3.15,-3,z),850,(1,.66,.35))
    s=bpy.context.scene
    world=bpy.data.worlds.new("Shaft ambient");world.use_nodes=True;world.node_tree.nodes["Background"].inputs[1].default_value=.55;s.world=world
    for z in (8,24,40,56):
        lamp=bpy.data.lights.new("Section fill","AREA");lamp.energy=1800;lamp.size=10
        ob=bpy.data.objects.new("Section fill",lamp);bpy.context.collection.objects.link(ob);ob.location=(10,-16,z)
        from mathutils import Vector
        ob.rotation_euler=(Vector((0,0,z))-ob.location).to_track_quat("-Z","Y").to_euler()
    s.camera=m.camera("Shaft_B_section",(45,-75,45),(0,0,32),ortho=74)
    s.render.engine="CYCLES";s.cycles.samples=32;s.cycles.use_denoising=False;s.render.resolution_x=850;s.render.resolution_y=1100;s.render.resolution_percentage=100
    s.render.filepath=str(OUT/"R11_Shaft_B.png")
    for im in list(bpy.data.images):
        if im.source=="FILE" and not Path(bpy.path.abspath(im.filepath)).is_file():bpy.data.images.remove(im)
    bpy.ops.file.pack_all();bpy.ops.wm.save_as_mainfile(filepath=str(OUT/"R11_Lower.blend"));bpy.ops.render.render(write_still=True)
    # Independent interior of the actual arena model, without the cutaway lamps.
    for obj in bpy.context.scene.objects:obj.hide_render=True
    src=assets["SM_R11Foreman"];o=src.copy();o.data=src.data;bpy.context.collection.objects.link(o);o.hide_set(False);o.hide_render=False;o.location=(0,0,0)
    for p,power,color in [((-8,-7,4),1300,(1,.55,.25)),((8,7,5),1700,(.58,.72,1)),((8,-7,4),1000,(1,.55,.25)),((-8,7,3),1000,(.8,.7,1))]:m.point_light("Arena light",p,power,color)
    s.camera=m.camera("Foreman chamber",(-11,-5,1.8),(7,3,2.1),22)
    s.render.resolution_x=1100;s.render.resolution_y=720;s.render.filepath=str(OUT/"R11_Foreman.png");bpy.ops.render.render(write_still=True)
def main():
    """Generate source assets and full lower-sector manifest."""
    b.reset();b.OUT=OUT;(OUT/"Meshes").mkdir(exist_ok=True)
    m.generate(OUT/"Textures");b.MATS={k:b.material(k) for k in m.MATERIALS};b.module=module
    assets={};records=[]
    for name in ("SM_R11BTopShell","SM_R11BBottomShell",*ROOMS):assets[name],r=b.export(name);records.append(r)
    data=assembly(json.loads((NETWORK_KIT/"manifest.json").read_text()),records)
    (OUT/"manifest.json").write_text(json.dumps(data,indent=2));preview(assets,data)
if __name__=="__main__":main()
