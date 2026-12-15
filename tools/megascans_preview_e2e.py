"""Verify the offline GLB preview in real Three.js using original synthetic geometry."""
import json
import struct
import subprocess
from pathlib import Path
from playwright.sync_api import sync_playwright

ROOT = Path(__file__).resolve().parents[1]
PRIVATE = ROOT / ".megascans-private"


def fixture():
    """Create an original tetrahedral test model, with embedded vertices and indices."""
    vertices = struct.pack("<12f", -0.5, 0, -0.5, 0.5, 0, -0.5, 0, 0, 0.5, 0, 0.6, 0)
    indices = struct.pack("<12H", 0, 1, 2, 0, 3, 1, 1, 3, 2, 2, 3, 0)
    binary = vertices + indices
    spec = {
        "asset": {"version": "2.0"}, "scene": 0, "scenes": [{"nodes": [0]}],
        "nodes": [{"mesh": 0}], "meshes": [{"primitives": [{"attributes": {"POSITION": 0}, "indices": 1, "material": 0}]}],
        "materials": [{"pbrMetallicRoughness": {"baseColorFactor": [0.4, 0.65, 0.3, 1], "roughnessFactor": 0.85}}],
        "buffers": [{"byteLength": len(binary)}],
        "bufferViews": [{"buffer": 0, "byteOffset": 0, "byteLength": len(vertices)}, {"buffer": 0, "byteOffset": len(vertices), "byteLength": len(indices)}],
        "accessors": [{"bufferView": 0, "componentType": 5126, "count": 4, "type": "VEC3", "min": [-0.5, 0, -0.5], "max": [0.5, 0.6, 0.5]},
                      {"bufferView": 1, "componentType": 5123, "count": 12, "type": "SCALAR"}],
    }
    encoded = json.dumps(spec).encode()
    encoded += b" " * ((-len(encoded)) % 4)
    chunks = struct.pack("<II", len(encoded), 0x4e4f534a) + encoded + struct.pack("<II", len(binary), 0x004e4942) + binary
    return struct.pack("<III", 0x46546c67, 2, 12 + len(chunks)) + chunks


def run():
    """Build and render in a disconnected browser, then verify replacement and fallback."""
    PRIVATE.mkdir(exist_ok=True)
    names = ["rock-forest", "rock-desert", "stump"]
    for name in names:
        if (PRIVATE / (name + ".glb")).exists():
            raise RuntimeError("Refusing to overwrite an existing licensed asset: " + name)
    if (PRIVATE / "preview.html").exists():
        raise RuntimeError("Refusing to overwrite an existing private preview")
    try:
        for name in names:
            (PRIVATE / (name + ".glb")).write_bytes(fixture())
        subprocess.run(["node", "tools/megascans-preview.cjs"], cwd=ROOT, check=True)
        with sync_playwright() as pw:
            browser = pw.chromium.launch(args=["--no-sandbox", "--use-gl=angle", "--use-angle=swiftshader", "--enable-unsafe-swiftshader"])
            page = browser.new_page(offline=True, viewport={"width": 960, "height": 640})
            errors, requests = [], []
            page.on("pageerror", lambda e: errors.append(str(e)))
            page.on("request", lambda r: requests.append(r.url))
            page.add_init_script("window.requestAnimationFrame=()=>0")
            page.goto((PRIVATE / "preview.html").as_uri() + "?online=1", wait_until="domcontentloaded")
            page.wait_for_function("typeof view!=='undefined' && view && view.scans", timeout=60000)
            page.wait_for_function("view.scans.models.size===3", timeout=60000)
            assert page.evaluate("!online && SAVE==='dzikie-ziemie-scans-preview-v1' && ADMIN_SAVE==='dzikie-ziemie-scans-admin-v1'")
            summary = page.evaluate("""() => {
              const demo=G.createWorld({demo:true});G.join(demo,'local');
              let forest,desert;
              for(let z=0;z<G.H;z++)for(let x=0;x<G.W;x++){if(G.water(x,z))continue;if(G.biome(x,z)==='desert')desert=[x,z];else if(G.biome(x,z)==='forest')forest=[x,z];}
              const [fx,fz]=forest,[dx,dz]=desert;
              const stump=[fx===0?1:fx-1,fz];
              demo.cells={};
              const rock=()=>({type:'rock',amount:G.ROCK.hits,regen:0});
              G.editCell(demo,fx,fz).node=rock();G.editCell(demo,dx,dz).node=rock();
              G.editCell(demo,...stump).node={type:'tree',amount:0,stage:'stump',regen:1000};
              view.dirty=true;view.draw(demo,'local',null,0,1,null);
              const before=view.scans.instances.map(m=>m.name).sort();
              const rendered=view.visibleTriangles>0;
              G.editCell(demo,fx,fz).node.amount-=1;
              view.sync(demo);
              const after=view.scans.instances.map(m=>m.name).sort();
              return {before,after,rendered,fallback:view.staticMesh.children.length>0,errors:view.scans.errors};
            }""")
            assert summary["before"] == sorted("megascans:" + name for name in names), summary
            assert summary["after"] == ["megascans:rock-desert", "megascans:stump"], summary
            assert summary["rendered"] and summary["fallback"] and not summary["errors"], summary
            assert not errors, errors
            assert not [r for r in requests if r.startswith(("http://", "https://"))], requests
            browser.close()
        print("PASS: actual Three.js GLB instances, procedural damage fallback, private save keys, offline rendering")
    finally:
        for name in names:
            (PRIVATE / (name + ".glb")).unlink(missing_ok=True)
        (PRIVATE / "preview.html").unlink(missing_ok=True)


if __name__ == "__main__":
    run()
