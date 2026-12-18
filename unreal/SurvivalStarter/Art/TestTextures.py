"""Portable texture and mocked editor-import tests; never claim an actual UE run."""
import importlib
import json
import math
import struct
import sys
import tempfile
import types
import unittest
import zlib
from pathlib import Path
from unittest.mock import patch
import GenerateTextures as g
import EquipmentLibrary as library


def decode_png(path):
    """Validate all CRCs and extract unfiltered RGB scanlines."""
    raw=Path(path).read_bytes()
    if raw[:8]!=b"\x89PNG\r\n\x1a\n": raise ValueError("Invalid PNG")
    pos=8; chunks=[]; size=None
    while pos<len(raw):
        length=struct.unpack(">I",raw[pos:pos+4])[0]
        kind=raw[pos+4:pos+8]; data=raw[pos+8:pos+8+length]
        if zlib.crc32(kind+data)&0xffffffff!=struct.unpack(">I",raw[pos+8+length:pos+12+length])[0]:
            raise ValueError("CRC mismatch")
        if kind==b"IHDR":
            w,h,depth,color,*_=struct.unpack(">IIBBBBB",data)
            assert w==h and depth==8 and color==2; size=w
        if kind==b"IDAT": chunks.append(data)
        pos+=length+12
    scan=zlib.decompress(b"".join(chunks)); stride=size*3+1
    assert len(scan)==size*stride and all(scan[y*stride]==0 for y in range(size))
    return size,b"".join(scan[y*stride+1:(y+1)*stride] for y in range(size))


class TextureTests(unittest.TestCase):
    """Verify deterministic original source images and periodic math."""
    def test_helpers(self):
        self.assertEqual(g.clamp_byte(-30),0)
        self.assertEqual(g.clamp_byte(400),255)
        self.assertEqual(g.clamp_byte(20.3),20)
        grid=g.noise_grid("seed",8)
        self.assertEqual(grid,g.noise_grid("seed",8))
        self.assertNotEqual(grid,g.noise_grid("other",8))
        self.assertAlmostEqual(g.noise_at(grid,.1,.2),g.noise_at(grid,1.1,-.8))
        self.assertAlmostEqual(g.periodic_distance(.9),.1)
        self.assertEqual(g.normal_pixels([.5]*64,8),bytes([128,128,255])*64)

    def test_render(self):
        for name in g.SURFACES:
            with self.subTest(name=name):
                a=g.render(name,32)
                self.assertEqual(a,g.render(name,32))
                self.assertEqual(len(a),3)
                for data in a:self.assertEqual(len(data),32*32*3)
                self.assertGreater(len(set(a[0])),10)
                self.assertGreater(min(a[1][2::3]),127)
                self.assertTrue(all(a[2][i]==a[2][i+1]==a[2][i+2] for i in range(0,len(a[2]),3)))
        with self.assertRaises(ValueError):g.render("Unknown")
        with self.assertRaises(ValueError):g.render("Bark",1)

    def test_icons(self):
        with tempfile.TemporaryDirectory() as temp:
            paths=g.generate_icons(temp)
            self.assertEqual(len(paths),34)
            pixels=[p.read_bytes() for p in paths]
            for i,raw in enumerate(pixels,1):
                self.assertEqual(raw,g.icon_png(i))
                self.assertEqual(struct.unpack(">IIBB",raw[16:26]),(128,128,8,6))
                self.assertTrue(raw.endswith(g.png_chunk(b"IEND",b"")))
            self.assertEqual(len(set(pixels)),34)
            with self.assertRaises(ValueError):g.icon_png(35)

    def test_png_e2e(self):
        with tempfile.TemporaryDirectory() as temp:
            paths=g.generate(temp,32)
            self.assertEqual(len(paths),51)
            for path in paths:
                size,pixels=decode_png(path)
                self.assertEqual(size,32)
                name=path.stem.split("_")[1]; suffix=path.stem.split("_")[2]
                self.assertEqual(pixels,g.render(name,32)[("D","N","R").index(suffix)])
            with self.assertRaises(ValueError):g.write_png(Path(temp)/"bad.png",8,b"wrong")


class FakeObject:
    """Small property bag standing in for a UE reflected object."""
    def __init__(self):self.properties={}
    def set_editor_property(self,key,value):self.properties[key]=value


    def get_editor_property(self,key):
        """Read a reflected flag with Unreal's disabled default."""
        return self.properties.get(key,False)


class FakeTexture(FakeObject):
    """Texture stub for type checks."""


class FakeMaterial(FakeObject):
    """Material proxy with saved graph expressions."""
    def __init__(self):super().__init__();self.nodes=[]


class FakeEditor:
    """Minimal registry and graph API, deliberately not an Unreal execution environment."""
    def __init__(self,root):
        self.root=root;self.assets={};self.folders=set();self.saves=0;self.fail=False
        u=types.ModuleType("unreal")
        u.Texture2D=FakeTexture;u.MaterialInterface=FakeMaterial;u.Material=FakeMaterial
        u.AssetImportTask=FakeObject;u.MaterialFactoryNew=FakeObject
        u.MaterialExpressionTextureCoordinate=FakeObject;u.MaterialExpressionTextureSample=FakeObject;u.MaterialExpressionConstant=FakeObject;u.MaterialExpressionVertexColor=FakeObject
        u.TextureCompressionSettings=types.SimpleNamespace(TC_NORMALMAP="normal",TC_MASKS="mask")
        u.MaterialSamplerType=types.SimpleNamespace(SAMPLERTYPE_COLOR="color",SAMPLERTYPE_NORMAL="normal",SAMPLERTYPE_MASKS="mask")
        u.MaterialProperty=types.SimpleNamespace(MP_BASE_COLOR="base",MP_NORMAL="normal",MP_ROUGHNESS="roughness",MP_METALLIC="metallic")
        u.EditorAssetLibrary=types.SimpleNamespace(does_asset_exist=lambda p:p in self.assets,load_asset=self.assets.get,
            get_metadata_tag=lambda obj,key:obj.properties.get(key,""),
            set_metadata_tag=lambda obj,key,value:obj.properties.update({key:value}),
            does_directory_exist=lambda p:p in self.folders,make_directory=self.mkdir,save_loaded_asset=self.save)
        u.AssetToolsHelpers=types.SimpleNamespace(get_asset_tools=lambda:self)
        u.MaterialEditingLibrary=types.SimpleNamespace(create_material_expression=self.expression,
            connect_material_expressions=lambda *a:not self.fail,connect_material_property=lambda *a:not self.fail,
            recompile_material=lambda m:None)
        u.Paths=types.SimpleNamespace(project_saved_dir=lambda:str(root),convert_relative_path_to_full=lambda p:p)
        u.log=lambda message:None;self.module=u

    def mkdir(self,path):self.folders.add(path);return True
    def save(self,*args):self.saves+=1;return True
    def import_asset_tasks(self,tasks):
        for t in tasks:
            p=t.properties
            key=p["destination_path"]+"/"+p["destination_name"]
            if key in self.assets and not p["replace_existing"]:
                raise AssertionError(key)
            self.assets[key]=FakeTexture()
            p["imported_object_paths"]=[key]
    def create_asset(self,name,folder,*args):
        mat=FakeMaterial();self.assets[folder+"/"+name]=mat;return mat
    def expression(self,material,*args):
        expression=FakeObject();material.nodes.append(expression);return expression


class ImportTests(unittest.TestCase):
    """Exercise all import operations and idempotence through a mocked editor API."""
    def test_upgrade(self):
        """Fail on save errors and skip unrelated materials."""
        fake=FakeEditor(Path("."))
        with patch.dict(sys.modules,{"unreal":fake.module}):
            sys.modules.pop("ImportSurvivalArt",None)
            importer=importlib.import_module("ImportSurvivalArt")
            mat=FakeMaterial()
            importer.upgrade_instancing("Steel",mat)
            self.assertEqual(fake.saves,0)
            fake.module.EditorAssetLibrary.save_loaded_asset=lambda *a:False
            with self.assertRaises(RuntimeError):importer.upgrade_instancing("Leaves",mat)

    def test_import_e2e(self):
        with tempfile.TemporaryDirectory() as temp:
            fake=FakeEditor(Path(temp))
            with patch.dict(sys.modules,{"unreal":fake.module}):
                sys.modules.pop("ImportSurvivalArt",None)
                importer=importlib.import_module("ImportSurvivalArt")
                with patch.object(importer,"generate",lambda path:g.generate(path,32)), patch.object(importer,"forge_maps",lambda path,size:g.forge_maps(path,32)):
                    importer.main()
                    self.assertEqual(len(fake.assets),131)
                    self.assertTrue(fake.assets[importer.MATERIALS+"/M_AvatarV1"].properties["two_sided"])
                    stamp=Path(temp)/"SurvivalArtImport.json"
                    self.assertEqual(json.loads(stamp.read_text())["textures"],51)
                    self.assertEqual(len(importer.source_signature()),64)
                    key="used_with_instanced_static_meshes"
                    for name in ("Leaves","Bark","Stone","Ground","Grass"):
                        self.assertTrue(fake.assets[importer.MATERIALS+"/M_"+name].properties[key])
                    old=fake.assets[importer.MATERIALS+"/M_Bark"]
                    nodes=list(old.nodes)
                    old.properties[key]=False
                    # Simulate a previous install with untagged sprites.
                    for i in range(1,35):
                        fake.assets[f"{importer.TEXTURES}/T_Icon_{i}"].properties.clear()
                    before=fake.saves
                    importer.main()
                    self.assertTrue(old.properties[key])
                    self.assertEqual(old.nodes,nodes)
                    self.assertEqual(fake.saves,before+35)
                    saved=fake.saves
                    importer.main()
                    self.assertEqual(saved,fake.saves)
                    texture=fake.assets["/Game/SurvivalArt/Textures/T_Bark_N"]
                    self.assertFalse(texture.properties["srgb"])
                    self.assertEqual(texture.properties["compression_settings"],"normal")
                    del fake.assets["/Game/SurvivalArt/Materials/M_Bark"]
                    fake.fail=True
                    with self.assertRaises(RuntimeError):importer.main()
                    self.assertFalse(stamp.exists())


class EquipmentLibraryTests(unittest.TestCase):
    """Check exported original and third-party geometry without requiring Unreal."""
    def test_box(self):
        """Every box has eight vertices and six faces, with valid one-based indices."""
        lines=library.box_obj([(0,0,0,1,1,1)]).splitlines()
        self.assertEqual(sum(v.startswith("v ") for v in lines),8)
        faces=[[int(x.split("/")[0]) for x in v.split()[1:]] for v in lines if v.startswith("f ")]
        self.assertEqual(len(faces),6)
        self.assertEqual(library.proxy_mtl().count("newmtl "),5)
        self.assertIn("usemtl Timber",library.box_obj([(0,0,0,1,1,1)],("Timber",),"box.mtl"))
        with self.assertRaises(ValueError):library.box_obj([(0,0,0,1,1,1)],())
        self.assertTrue(all(len(f)==4 and min(f)>=1 and max(f)<=8 for f in faces))
    def test_export_e2e(self):
        """All twenty-nine models contain actual vertices/faces; repeat export is deterministic."""
        with tempfile.TemporaryDirectory() as temp:
            paths=library.export(temp)
            self.assertEqual(len(paths),29)
            self.assertEqual(len({p.name for p in paths}),29)
            before={p.name:p.read_bytes() for p in paths}
            for p in paths:
                lines=p.read_text().splitlines()
                self.assertTrue(any(v.startswith("v ") for v in lines),p.name)
                self.assertTrue(any(v.startswith("f ") for v in lines),p.name)
            self.assertTrue((Path(temp)/"LICENSE-SOURCES.txt").is_file())
            self.assertEqual(before,{p.name:p.read_bytes() for p in library.export(temp)})


    def test_tool_geometry(self):
        """Shaped low-poly tools have valid triangles, named materials and nonzero bounds."""
        for name in ("StoneAxe","StonePickaxe","StoneHammer","WoodenShovel","WoodenHoe","StoneMace","Torch","WoodenStaff"):
            verts,faces=library.tool_geometry(name)
            self.assertGreaterEqual(len(verts),700)
            self.assertIn("usemtl Leather",library.tool_obj(name))
            self.assertTrue(all(1<=i<=len(verts) for _,face in faces for i in face))
            self.assertIn("usemtl Timber",library.tool_obj(name))
            self.assertTrue(all(len(line.split())==4 for line in library.tool_obj(name).splitlines() if line.startswith("f ")))
        self.assertIsNone(library.tool_obj("not_a_tool"))

    def test_forge_maps(self):
        """Check nonempty PBR channels for each new surface."""
        with tempfile.TemporaryDirectory() as temp:
            files=g.forge_maps(temp,32)
            self.assertEqual(len(files),21)
            for path in files:
                size,data=decode_png(path)
                self.assertEqual(size,32)
                self.assertGreater(len(set(data)),1)

    def test_forge_meshes(self):
        """Exercise all OBJ sweeps, matching UV indices and material assignments."""
        with tempfile.TemporaryDirectory() as temp:
            paths=library.forge_export(temp)
            self.assertEqual(len(paths),25)
            for path in paths:
                lines=path.read_text().splitlines()
                self.assertEqual(path.read_text(),library.forge_obj(path.stem[3:-3]))
                count=sum(line.startswith("v ") for line in lines)
                self.assertEqual(count,sum(line.startswith("vt ") for line in lines))
                self.assertGreater(count,30)
                for line in lines:
                    if line.startswith("usemtl "):self.assertIn(line.split()[1],g.FORGE)
                    if line.startswith("f "):
                        for pair in line.split()[1:]:
                            v,uv=map(int,pair.split("/"))
                            self.assertTrue(0<v<=count and uv==v)
            with self.assertRaises(ValueError):library.forge_obj("missing")

    def test_glade(self):
        """Check all scene meshes for deterministic output and valid face indices."""
        for name in library.LAND:
            data=library.landscape_obj(name)
            self.assertEqual(data,library.landscape_obj(name))
            lines=data.splitlines()
            n=sum(line.startswith("v ") for line in lines)
            self.assertGreater(n,30)
            for line in lines:
                if line.startswith("f "):
                    self.assertTrue(all(0<int(v.split("/")[0])<=n for v in line.split()[1:]))

    def test_camera_grip(self):
        """Check topology, UV indices and the signed bounds used by the UE adapter."""
        for sleeve in (False,True):
            obj=library.grip_mesh(sleeve)
            self.assertEqual(obj,library.grip_mesh(sleeve))
            lines=obj.splitlines()
            points=[tuple(map(float,l.split()[1:])) for l in lines if l.startswith("v ")]
            self.assertEqual(len(points),sum(l.startswith("vt ") for l in lines))
            self.assertGreater(len(points),600)
            for line in lines:
                if line.startswith("f "):
                    for pair in line.split()[1:]:
                        v,uv=map(int,pair.split("/"))
                        self.assertTrue(v==uv and 0<v<=len(points))
            x,y,z=zip(*points)
            if sleeve:
                self.assertEqual(max(z)-min(z),41)
                self.assertIn("usemtl Cord",obj)
            else:
                self.assertLess(max(x)+min(x),0)
                self.assertGreater(max(y)+min(y),0)
                self.assertLess(max(z)+min(z),0)
                self.assertAlmostEqual(max(x)-min(x),15.18953)
                self.assertEqual(obj.count("usemtl Hide"),6)

    def test_blender_optional(self):
        """Missing executables, unsuccessful jobs and existing artist files are safe."""
        import subprocess
        with tempfile.TemporaryDirectory() as temp:
            folder=Path(temp)
            exe=folder/"blender.exe"
            self.assertIn("unavailable",library.prepare_armory(folder,exe))
            exe.touch()
            with patch("subprocess.run",side_effect=subprocess.TimeoutExpired("blender",120)):
                self.assertIn("failed",library.prepare_armory(folder,exe))
            with patch("subprocess.run"):
                self.assertIn("no scene",library.prepare_armory(folder,exe))
            scene=folder/("Armory-"+library.source_signature()[:12]+".blend")
            scene.write_bytes(b"artist edits")
            self.assertIn("Preserving",library.prepare_armory(folder,exe))
            self.assertEqual(scene.read_bytes(),b"artist edits")

    def test_blender_scene_e2e(self):
        """Export to a spaced path and use a second Blender process to validate the saved project."""
        import subprocess
        import shutil
        exe=shutil.which("blender")
        if not exe:
            self.skipTest("Blender not installed on PATH")
        with tempfile.TemporaryDirectory(prefix="Armory test ") as temp:
            folder=Path(temp)
            library.forge_export(folder/"EquipmentSources"/"Canonical")
            result=library.prepare_armory(folder,Path(exe))
            self.assertIn("Blender saved",result)
            target=next(folder.glob("*.blend"))
            checks=("import bpy; objects=bpy.data.objects; "
                    f"assert set(objects.keys())==set({library.FORGE_NAMES!r}); "
                    "assert all(o.type=='MESH' and len(o.data.polygons)>0 for o in objects); "
                    "assert 1.4<objects['FlintSpear'].dimensions.z<1.5")
            subprocess.run([exe,"--background","--disable-autoexec",str(target),"--python-exit-code","1",
                            "--python-expr",checks],check=True,timeout=120)

    def test_static_mesh_mock(self):
        """Actual asset names, class verification, idempotency and stale marker rejection."""
        with tempfile.TemporaryDirectory() as temp:
            fake=FakeEditor(Path(temp))
            class FakeMesh(FakeObject):pass
            fake.module.StaticMesh=FakeMesh
            def import_tasks(tasks):
                for task in tasks:
                    props=task.properties
                    name=Path(props["filename"]).stem
                    fake.assets[props["destination_path"]+"/"+name]=FakeMesh()
            fake.import_asset_tasks=import_tasks
            stamp=Path(temp)/"SurvivalEquipmentImport.json"
            with patch.dict(sys.modules,{"unreal":fake.module}):
                self.assertEqual(library.import_session(temp),29)
                record=json.loads(stamp.read_text())
                self.assertEqual(record["signature"],library.source_signature())
                self.assertEqual(tuple(record["names"]),library.expected_names())
                for name in library.DETAILED:
                    self.assertIn("/Game/SurvivalArt/EquipmentLibrary/SM_"+name+"_D2",fake.assets)
                for part in ("RightGrip","GripSleeve"):
                    self.assertIn("/Game/SurvivalArt/EquipmentLibrary/SM_"+part+"_G1",fake.assets)
                for name in library.FORGE_NAMES:
                    self.assertIn("/Game/SurvivalArt/EquipmentLibrary/SM_"+name+"_F3",fake.assets)
                before=dict(fake.assets)
                self.assertEqual(library.import_session(temp),29)
                self.assertEqual(before,fake.assets)
                # Replacing a model with a wrong class must fail, not preserve a false success marker.
                fake.assets[next(iter(fake.assets))]=FakeTexture()
                with self.assertRaises(RuntimeError):library.import_session(temp)
                self.assertFalse(stamp.exists())


if __name__=="__main__":
    unittest.main(verbosity=2)
