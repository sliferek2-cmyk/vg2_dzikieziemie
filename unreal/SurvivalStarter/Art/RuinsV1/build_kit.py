"""Generate original modular meshes, UCX hulls, FBX exports and real Blender preview."""
import bpy, math, sys, json, random
from pathlib import Path
from mathutils import Vector
HERE=Path(__file__).resolve().parent
sys.path.insert(0,str(HERE))
from surfaces import SURFACES, generate
from layout import MODULES, DEMO, ue_transform, validate_demo
OUT=Path(sys.argv[sys.argv.index("--")+1]).resolve()
OUT.mkdir(parents=True,exist_ok=True)
R=random.Random(44)

def reset():
    """Start with an empty scene, avoiding stock objects."""
    bpy.ops.object.select_all(action="SELECT"); bpy.ops.object.delete(use_global=False)

def material(name):
    """Connect authored texture maps to Blender's Principled shader."""
    m=bpy.data.materials.new(name);m.use_nodes=True
    n=m.node_tree.nodes; l=m.node_tree.links; bs=n.get("Principled BSDF")
    bs.inputs["Metallic"].default_value=.65 if name=="Iron" else 0
    for s,inp in [("D","Base Color"),("R","Roughness"),("N","Normal")]:
        im=n.new("ShaderNodeTexImage"); im.image=bpy.data.images.load(str(OUT/"Textures"/f"T_{name}_{s}.png"),check_existing=True)
        im.image.colorspace_settings.name="sRGB" if s=="D" else "Non-Color"
        if s=="N":
            # UE normal is DirectX; invert green only for Blender OpenGL preview.
            sep=n.new("ShaderNodeSeparateColor"); comb=n.new("ShaderNodeCombineColor")
            invert=n.new("ShaderNodeMath");invert.operation="SUBTRACT";invert.inputs[0].default_value=1
            l.new(im.outputs["Color"],sep.inputs[0]);l.new(sep.outputs[0],comb.inputs[0]);l.new(sep.outputs[1],invert.inputs[1]);l.new(invert.outputs[0],comb.inputs[1]);l.new(sep.outputs[2],comb.inputs[2])
            norm=n.new("ShaderNodeNormalMap");norm.inputs["Strength"].default_value=.5;l.new(comb.outputs[0],norm.inputs["Color"]);l.new(norm.outputs[0],bs.inputs[inp])
        else:l.new(im.outputs["Color"],bs.inputs[inp])
    return m

def planar_uv(obj):
    """Project UVs in metres per texture repeat using the dominant face axis."""
    mesh=obj.data; mesh.update(); uv=mesh.uv_layers.new(name="UVMap")
    for p in mesh.polygons:
        axis=max(range(3),key=lambda j:abs(p.normal[j]))
        inds=[j for j in range(3) if j!=axis]
        for i in p.loop_indices:
            v=mesh.vertices[mesh.loops[i].vertex_index].co
            uv.data[i].uv=(v[inds[0]]+obj.location[inds[0]]*.73,v[inds[1]]+obj.location[inds[1]]*.73)
    return obj

def finish(obj,mat,bevel):
    """Apply dimensions and bevel to actual mesh, then assign UVs/material."""
    bpy.context.view_layer.objects.active=obj
    bpy.ops.object.transform_apply(location=False,rotation=False,scale=True)
    if bevel:
        mod=obj.modifiers.new("Worn edges","BEVEL");mod.width=bevel;mod.segments=2
        bpy.ops.object.modifier_apply(modifier=mod.name)
    if mat:obj.data.materials.append(MATS[mat]);planar_uv(obj)
    return obj

def box(pos,size,mat=None,bevel=0):
    """Create one beveled cuboid or a convex collision primitive."""
    bpy.ops.mesh.primitive_cube_add(size=1,location=pos);o=bpy.context.object;o.dimensions=size
    return finish(o,mat,bevel)

def wedge(a,b,inner,outer,z,y,depth,mat=None,bevel=0):
    """Extruded radial voussoir with convex four-sided cross section."""
    pts=[(math.cos(t)*r,z+math.sin(t)*r) for t,r in [(a,inner),(a,outer),(b,outer),(b,inner)]]
    vs=[(x,y+d,h) for d in (-depth/2,depth/2) for x,h in pts]
    faces=[(3,2,1,0),(4,5,6,7),(0,1,5,4),(1,2,6,5),(2,3,7,6),(3,0,4,7)]
    me=bpy.data.meshes.new("Voussoir");me.from_pydata(vs,[],[tuple(reversed(f)) for f in faces]);me.update()
    o=bpy.data.objects.new("Voussoir",me);bpy.context.collection.objects.link(o)
    bpy.ops.object.select_all(action="DESELECT");o.select_set(True)
    return finish(o,mat,bevel)

def stone(pos,size):
    """Slightly irregular hewn stone with worn edges and mortar recesses."""
    o=box(pos,size,"Stone",min(.045,min(size)*.14))
    for v in o.data.vertices:
        v.co.x+=R.uniform(-.019,.019);v.co.y+=R.uniform(-.014,.014);v.co.z+=R.uniform(-.014,.014)
    return o

def masonry(x,y,width,height,depth,z0=0):
    """Staggered courses over a darker solid backing."""
    parts=[box((x,y,z0+height/2),(width,depth*.84,height),"Earth",.015)]
    rows=round(height/.34); h=height/rows
    for i in range(rows):
        cuts=[-width/2]+[q for q in [(-width/2+(j+(i%2)*.5)*.57) for j in range(1,10)] if -width/2+.11<q<width/2-.11]+[width/2]
        for a,b in zip(cuts,cuts[1:]):
            parts.append(stone((x+(a+b)/2,y,z0+(i+.5)*h),(b-a-.026,depth,h-.027)))
    return parts

def module(name):
    """Build matching detailed render parts and separate convex collision hulls."""
    v=[]; c=[]
    if name=="SM_Floor":
        v=[box((0,0,-.16),(4,4,.26),"Earth",.03)]
        for i in range(6):
            for j in range(6):
                v.append(stone(((i-2.5)*.66,(j-2.5)*.66,-.075),(.635,.635,.15)))
        c=[box((0,0,-.14),(4,4,.28))]
    elif name=="SM_Wall":
        v=masonry(0,0,4,3,.60);c=[box((0,0,1.5),(4,.55,3))]
    elif name=="SM_Arch":
        for x in (-1.6,1.6):
            v+=masonry(x,0,.8,2,.7);c.append(box((x,0,1),(.8,.65,2)))
        for i in range(11):
            a=i*math.pi/11;b=(i+1)*math.pi/11
            v.append(wedge(a+.012,b-.012,1.2,1.55,2,0,.70,"Stone",.024))
            c.append(wedge(a,b,1.2,1.55,2,0,.64))
    elif name=="SM_Support":
        for x in (-1.77,1.77):
            v.append(box((x,0,1.5),(.32,.43,3),"Wood",.055));c.append(box((x,0,1.5),(.32,.42,3)))
            v.append(box((x,0,.23),(.40,.47,.12),"Iron",.015))
        v.append(box((0,0,3.18),(4,.52,.44),"Wood",.065));c.append(box((0,0,3.18),(4,.52,.44)))
        for x in (-1.38,1.38):
            o=box((x,0,2.77),(.24,.32,1.04),"Wood",.035);o.rotation_euler.y=math.copysign(.65,x);v.append(o)
            o=box((x,0,2.77),(.24,.32,1.04));o.rotation_euler.y=math.copysign(.65,x);c.append(o)
    elif name=="SM_Tunnel":
        for x in (-2.15,2.15):
            side=masonry(0,0,4,1.65,.5)
            for o in side:
                p=o.location.copy();o.location=(x,p.x,p.z);o.rotation_euler.z=math.pi/2
            v+=side;c.append(box((x,0,.825),(.48,4,1.65)))
        for i in range(12):
            a=i*math.pi/12;b=(i+1)*math.pi/12
            for y in (-1.5,-.5,.5,1.5):
                v.append(wedge(a+.008,b-.008,1.90,2.32,1.32,y,.97,"Stone",.022))
            c.append(wedge(a,b,1.90,2.32,1.32,0,4))
    elif name=="SM_Stairs":
        for i in range(10):
            top=(i+1)*.15;y=-1.8+i*.4
            v.append(stone((0,y,top/2),(2.4,.4,top)))
            c.append(box((0,y,top/2),(2.4,.4,top)))
    elif name=="SM_Ladder":
        for x in (-.31,.31):v.append(box((x,0,1.5),(.10,.16,3),"Wood",.02))
        for i in range(10):v.append(box((0,0,.15+i*.3),(.72,.12,.08),"Wood",.014))
    elif name=="SM_Cache":
        v.append(box((0,0,.28),(1,.62,.56),"Wood",.045))
        for x in (-.35,.35):
            v.append(box((x,0,.57),(.14,.66,.08),"Iron",.014))
            v.append(box((x,-.32,.28),(.14,.055,.55),"Iron",.014))
        v.append(box((0,-.34,.39),(.19,.07,.17),"Iron",.018))
        c=[box((0,0,.31),(1,.66,.62))]
    elif name=="SM_Pillar":
        for i in range(8):
            w=.85 if i in (0,7) else .65
            v.append(stone((0,0,.2+i*.4),(w,w,.38)))
        c=[box((0,0,1.6),(.75,.75,3.2))]
    elif name=="SM_BrokenWall":
        # Broken, stepped silhouette, each section has its own solid hull.
        for i,h in enumerate((2.35,1.82,1.05,.72,1.42,2.05)):
            x=(i-2.5)*4/6;w=4/6
            v+=masonry(x,0,w,h,.60);c.append(box((x,0,h/2),(w,.54,h)))
    elif name=="SM_Rubble":
        for i in range(11):
            x=R.uniform(-.65,.65);y=R.uniform(-.45,.45);s=R.uniform(.15,.43)
            o=stone((x,y,s/2),(s*1.3,s,s));o.rotation_euler.z=R.uniform(0,6.28);v.append(o)
            o=box((x,y,s/2),(s*1.3,s,s));o.rotation_euler.z=v[-1].rotation_euler.z;c.append(o)
    return v,c

def join_render(parts,name):
    """Merge visible meshes, preserving material slots, with origin at module snap point."""
    bpy.ops.object.select_all(action="DESELECT")
    for o in parts:o.select_set(True)
    bpy.context.view_layer.objects.active=parts[0];bpy.ops.object.join()
    o=bpy.context.object;o.name=name;o.data.name=name
    bpy.context.scene.cursor.location=(0,0,0);bpy.ops.object.origin_set(type="ORIGIN_CURSOR")
    return o

def export(name):
    """Export a named render mesh and numbered UCX convex hulls only."""
    v,c=module(name);o=join_render(v,name)
    bpy.ops.object.select_all(action="DESELECT");o.select_set(True)
    for i,h in enumerate(c):
        h.name=f"UCX_{name}_{i:02}";h.data.name=h.name;h.select_set(True)
    bpy.ops.export_scene.fbx(filepath=str(OUT/"Meshes"/f"{name}.fbx"),use_selection=True,
        axis_forward="-Y",axis_up="Z",apply_unit_scale=True,apply_scale_options="FBX_SCALE_UNITS",
        add_leaf_bones=False,object_types={"MESH"},path_mode="STRIP")
    record={"name":name,"hulls":len(c),"triangles":sum(len(p.vertices)-2 for p in o.data.polygons),"materials":[m.name for m in o.data.materials]}
    for h in c:bpy.data.objects.remove(h,do_unlink=True)
    o.hide_render=True;o.hide_set(True)
    return o,record

def lighting():
    """Add warm torchlike accents and cool ambient fill to the preview scene."""
    world=bpy.data.worlds.new("Overcast");world.use_nodes=True;world.node_tree.nodes["Background"].inputs[0].default_value=(.24,.30,.40,1);world.node_tree.nodes["Background"].inputs[1].default_value=.35;bpy.context.scene.world=world
    for pos,power,color,size in [((-3,-4,7),1800,(1,.83,.62),5),((4,7,6),2200,(.58,.73,1),6),((0,9,2.3),240,(1,.48,.16),1)]:
        d=bpy.data.lights.new("Area","AREA");d.energy=power;d.color=color;d.shape="DISK";d.size=size
        o=bpy.data.objects.new("Area",d);bpy.context.collection.objects.link(o);o.location=pos;o.rotation_euler=(Vector((0,5,1))-o.location).to_track_quat("-Z","Y").to_euler()

def render_preview(assets):
    """Render actual exported mesh geometry in a assembled test courtyard."""
    for name,p,yaw,_ in DEMO:
        src=assets[name];o=src.copy();o.data=src.data;bpy.context.collection.objects.link(o);o.hide_set(False);o.hide_render=False;o.location=p;o.rotation_euler.z=math.radians(yaw)
    box((1,5,-.42),(25,30,.25),"Earth",.05)
    lighting()
    d=bpy.data.cameras.new("Camera");o=bpy.data.objects.new("Camera",d);bpy.context.collection.objects.link(o);o.location=(12,-15,11);o.rotation_euler=(Vector((0,5,1))-o.location).to_track_quat("-Z","Y").to_euler();d.type="ORTHO";d.ortho_scale=22
    s=bpy.context.scene;s.camera=o;s.render.engine="CYCLES";s.cycles.samples=48;s.cycles.use_denoising=False;s.render.resolution_x=1440;s.render.resolution_y=1000;s.render.resolution_percentage=100;s.render.image_settings.file_format="PNG";s.render.filepath=str(OUT/"Podglad_ruin_Blender.png")
    bpy.ops.file.pack_all();bpy.ops.wm.save_as_mainfile(filepath=str(OUT/"RuinsV1.blend"))
    bpy.ops.render.render(write_still=True)

def main():
    """Generate resources and manifest, then render the same kit used for export."""
    global MATS
    reset();(OUT/"Meshes").mkdir(exist_ok=True);generate(OUT/"Textures");MATS={n:material(n) for n in SURFACES}
    assets={};records=[]
    for name in MODULES:
        assets[name],r=export(name);records.append(r)
    validate_demo()
    (OUT/"manifest.json").write_text(json.dumps({"schema":1,"modules":records,"demo":[{"mesh":n,"position_cm":ue_transform(p,y)[0],"yaw":ue_transform(p,y)[1],"collision":c} for n,p,y,c in DEMO]},indent=2))
    render_preview(assets)
if __name__=="__main__":main()
