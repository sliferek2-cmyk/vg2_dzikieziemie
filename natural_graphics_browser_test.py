"""Native graphics E2E: real offline Canvas CPU and WebGL 2 frames."""
from pathlib import Path
import argparse
from playwright.sync_api import sync_playwright

ROOT = Path(__file__).parent


def render_scene(page, specimen, gpu):
    """Render a deterministic world frame beside a real generated tree."""
    return page.evaluate(
        """({specimen,gpu})=>{
          const {x,z}=specimen,p=me();p.x=x;p.y=z+2.6;p.path=[];
          state.npcs={};
          view.yaw=0;view.pitch=.20;view.distance=2.9;view.dirty=true;
          view.draw(state,playerId,null,0,state.time,null);
          const canvas=view.canvas,w=canvas.width,h=canvas.height;
          let pixels;
          if(gpu){
            const gl=view.gl;
            if(!gl)throw Error('WebGL 2 not active');
            pixels=new Uint8Array(w*h*4);
            gl.readPixels(0,0,w,h,gl.RGBA,gl.UNSIGNED_BYTE,pixels);
            if(gl.getError()!==gl.NO_ERROR)throw Error('WebGL error');
          }else{
            if(view.gl)throw Error('CPU not active');
            pixels=view.ctx.getImageData(0,0,w,h).data;
            if(!view.zbuffer.some(v=>v>0))throw Error('Empty depth buffer');
          }
          const colors=new Set();
          for(let i=0;i<pixels.length;i+=4*31)colors.add(pixels[i]+','+pixels[i+1]+','+pixels[i+2]);
          return {triangles:view.visibleTriangles,colors:colors.size,width:w,height:h,
                  backend:view.backend};
        }""",
        {"specimen": specimen, "gpu": gpu},
    )


def run(gpu=False):
    """Exercise all crown families, real renderer frames and physical tree fall."""
    with sync_playwright() as pw:
        args = ['--no-sandbox', '--disable-dev-shm-usage']
        if gpu:
            args += ['--use-gl=angle', '--use-angle=swiftshader', '--enable-unsafe-swiftshader']
        browser = pw.chromium.launch(executable_path='/usr/bin/chromium', args=args)
        page = browser.new_page(viewport={'width': 1280, 'height': 800}, offline=True)
        page.set_default_timeout(30000)
        errors, requests = [], []
        page.on('pageerror', lambda e: errors.append(str(e)))
        page.on('request', lambda req: requests.append(req.url))
        html = (ROOT / 'Dzikie_Ziemie_Native.html').read_text(encoding='utf-8')
        shim = """<script>window.requestAnimationFrame=()=>0;
        Object.defineProperty(window,'localStorage',{configurable:true,value:{store:{},
        getItem(k){return this.store[k]??null},setItem(k,v){this.store[k]=String(v)}}});
        </script>"""
        if not gpu:
            html = html.replace("!new URLSearchParams(location.search).has('cpu')", 'false', 1)
        page.set_content(html.replace('<head>', '<head>' + shim, 1),
                         wait_until='domcontentloaded')
        page.wait_for_function('typeof view!=="undefined" && me()')
        page.evaluate("state.npcs={};state.time=28;state.weatherIndex=0;state.weather='sun'")
        specimens = page.evaluate("""()=>{
          const found={};
          for(const [key,c] of Object.entries(state.cells)){
            if(c.node?.type!=='tree')continue;
            const [x,z]=key.split(',').map(Number);
            if(x<2||x>G.W-3||z<3||z>G.H-5)continue;
            const b=G.biome(x,z),type=b==='forest'?
                (G.hash(x,z,81)<.55?'conifer':'broadleaf'):b;
            if(!found[type])found[type]={x,z,type};
          }
          return found;
        }""")
        assert set(specimens) == {'conifer', 'broadleaf', 'desert', 'jungle'}, specimens
        backend = 'gpu' if gpu else 'cpu'
        for species, specimen in specimens.items():
            frame = render_scene(page, specimen, gpu)
            assert frame['triangles'] > 100 and frame['colors'] > 100, frame
            assert frame['width'] > 200 and frame['height'] > 100, frame
            page.screenshot(path=str(ROOT / f'natural-{backend}-{species}.png'))
            print(f'{backend} {species}: {frame}', flush=True)

        tree = {'x': 13, 'z': 14}
        render_scene(page, tree, gpu)
        start = page.evaluate("""()=>{
          const p=me(),c=G.cell(state,13,14);
          p.x=14;p.y=14;G.beginTreeFall(state,p,13,14,c.node);
          return G.treePose(13,14,c.node);
        }""")
        page.evaluate("for(let i=0;i<8;i++)G.tick(state,.1)")
        middle = page.evaluate("G.treePose(13,14,G.cell(state,13,14).node)")
        assert middle['angle'] > start['angle']
        render_scene(page, tree, gpu)
        page.screenshot(path=str(ROOT / f'natural-{backend}-falling.png'))
        page.evaluate("""for(let i=0;i<80&&G.treeStage(G.cell(state,13,14).node)==='falling';i++)G.tick(state,.1)""")
        assert page.evaluate("G.treeStage(G.cell(state,13,14).node)") == 'fallen'
        assert page.evaluate("TreePhysics.penetration(G.cell(state,13,14).node.physics)") < .005
        render_scene(page, tree, gpu)
        page.screenshot(path=str(ROOT / f'natural-{backend}-fallen.png'))
        assert not errors, errors
        assert not [url for url in requests if url.startswith(('http://', 'https://'))], requests
        browser.close()
        print(f'PASS: {backend} four crown families, falling/resting geometry, actual rendered pixels, offline.', flush=True)


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--gpu', action='store_true', help='Require native WebGL 2, no CPU fallback')
    run(parser.parse_args().gpu)
