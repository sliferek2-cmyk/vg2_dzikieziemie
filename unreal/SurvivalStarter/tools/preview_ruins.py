"""Render actual C++ box geometry offline in Blender; not an Unreal gameplay screenshot.

Usage: blender -b -t 4 --python preview_ruins.py -- geometry.csv output_directory
"""
import bpy
import csv
import sys
from pathlib import Path
from mathutils import Vector

NAMES = ("Watchtower", "Chapel", "Manor", "Fort", "Catacomb", "Sanctuary")
COLORS = ((.40,.43,.38,1), (.31,.18,.09,1), (.48,.27,.12,1))

def load_geometry(path):
    """Read the portable generator's CSV grouped by variant."""
    groups = [[] for _ in NAMES]
    with open(path, newline="", encoding="utf-8") as file:
        for record in csv.reader(file):
            variant, x,y,z,dx,dy,dz,material = map(int,record)
            groups[variant].append((Vector((x/100,y/100,z/100)), Vector((dx/200,dy/200,dz/200)), material))
    return groups

def mesh_group(boxes, group):
    """Build one mesh per material, matching the engine's axis-aligned cube instances."""
    verts, faces = [], []
    for center, half, material in boxes:
        if material != group:
            continue
        i = len(verts)
        for x,y,z in ((-1,-1,-1),(1,-1,-1),(1,1,-1),(-1,1,-1),(-1,-1,1),(1,-1,1),(1,1,1),(-1,1,1)):
            verts.append(tuple(center+Vector((x*half.x,y*half.y,z*half.z))))
        faces.extend(tuple(i+j for j in face) for face in
                     ((0,3,2,1),(4,5,6,7),(0,1,5,4),(1,2,6,5),(2,3,7,6),(3,0,4,7)))
    if not verts:
        return
    mesh=bpy.data.meshes.new("RuinMesh")
    mesh.from_pydata(verts,[],faces)
    mesh.update()
    obj=bpy.data.objects.new("Ruin",mesh)
    bpy.context.collection.objects.link(obj)
    obj.color=COLORS[group]

def render_variant(boxes, name, output):
    """Frame one complete variant at identical viewing angle with solid-mode lighting."""
    bpy.ops.object.select_all(action="SELECT")
    bpy.ops.object.delete(use_global=False)
    for group in range(len(COLORS)):
        mesh_group(boxes,group)
    low=Vector(tuple(min(p[i]-h[i] for p,h,_ in boxes) for i in range(3)))
    high=Vector(tuple(max(p[i]+h[i] for p,h,_ in boxes) for i in range(3)))
    center=(low+high)/2
    distance=max(high-low)
    bpy.ops.object.camera_add(location=center+Vector((-1.4,-1.7,1.9))*distance)
    camera=bpy.context.object
    camera.rotation_euler=(center-camera.location).to_track_quat("-Z","Y").to_euler()
    camera.data.type="ORTHO"
    camera.data.ortho_scale=distance*1.52
    scene=bpy.context.scene
    scene.camera=camera
    scene.render.engine="BLENDER_WORKBENCH"
    shading=scene.display.shading
    shading.light="STUDIO"
    shading.color_type="OBJECT"
    shading.show_shadows=True
    shading.show_cavity=True
    shading.cavity_type="BOTH"
    shading.show_object_outline=True
    shading.background_type="WORLD"
    scene.world.color=(.075,.075,.075)
    scene.render.resolution_x=720
    scene.render.resolution_y=540
    scene.render.resolution_percentage=100
    scene.render.image_settings.file_format="PNG"
    scene.render.filepath=str(output/(name+".png"))
    bpy.ops.render.render(write_still=True)

def main():
    """Generate six clearly labelled per-variant offline previews."""
    source,out=sys.argv[sys.argv.index("--")+1:]
    out=Path(out).resolve()
    out.mkdir(parents=True,exist_ok=True)
    for name,boxes in zip(NAMES,load_geometry(source)):
        render_variant(boxes,name,out)

if __name__=="__main__":
    main()
