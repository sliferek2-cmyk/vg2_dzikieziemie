"""Native AA browser E2E: real CPU pixels, WebGL multisampling, resolve and resize."""
from pathlib import Path
import argparse
from playwright.sync_api import sync_playwright

ROOT = Path(__file__).parent


def run(gpu=False):
    """Render the same immutable game scene twice, with edge filtering off and on."""
    with sync_playwright() as pw:
        args = ['--no-sandbox', '--disable-dev-shm-usage']
        if gpu:
            args += ['--use-gl=angle', '--use-angle=swiftshader', '--enable-unsafe-swiftshader']
        browser = pw.chromium.launch(executable_path='/usr/bin/chromium', args=args)
        page = browser.new_page(viewport={'width': 1000, 'height': 720}, offline=True)
        page.set_default_timeout(45000)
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
        result = page.evaluate("""gpu=>{
          const p=me();p.x=18;p.y=11.2;p.path=[];state.npcs={};
          state.time=28;state.weatherIndex=0;state.weather='sun';
          view.yaw=0;view.pitch=.13;view.distance=2.7;
          if(Boolean(view.gl)!==gpu)throw Error('Incorrect native renderer selected');
          const beforeState=JSON.stringify(state);
          // Read the actual resolved framebuffer; no synthetic image replaces the renderer.
          const read=()=>{
            const {width:w,height:h}=view.canvas;
            if(!gpu)return new Uint8Array(view.ctx.getImageData(0,0,w,h).data);
            const gl=view.gl,pixels=new Uint8Array(w*h*4);
            gl.readPixels(0,0,w,h,gl.RGBA,gl.UNSIGNED_BYTE,pixels);
            if(gl.getError()!==gl.NO_ERROR)throw Error('WebGL readPixels error');
            return pixels;
          };
          const draw=enabled=>{
            view.antialias=enabled;view.dirty=true;
            view.draw(state,playerId,null,0,state.time,null);
            return read();
          };
          const before=draw(false),after=draw(true);
          let changed=0,delta=0,colors=new Set();
          for(let i=0;i<before.length;i+=4){
            const d=Math.abs(before[i]-after[i])+Math.abs(before[i+1]-after[i+1])+Math.abs(before[i+2]-after[i+2]);
            changed+=d>0?1:0;delta+=d;
            if(i%124===0)colors.add(after[i]+','+after[i+1]+','+after[i+2]);
          }
          window.aaPreviousTexture=view.aaTarget?.texture;
          const gl=view.gl;
          return {pixels:before.length/4,changed,delta,colors:colors.size,
            unchanged:beforeState===JSON.stringify(state),triangles:view.visibleTriangles,
            samples:gpu?view.aaTarget?.samples:null,
            target:gpu?Boolean(view.aaTarget):Boolean(view.aaBuffer),
            maxSamples:gpu?gl.getParameter(gl.MAX_SAMPLES):null,
            width:view.canvas.width,height:view.canvas.height,
            noError:!gpu||gl.getError()===gl.NO_ERROR};
        }""", gpu)
        assert result['target'] and result['noError'] and result['unchanged'], result
        assert result['triangles'] > 100 and result['colors'] > 100, result
        assert 0 < result['changed'] < result['pixels'] * .75, result
        if gpu:
            assert result['samples'] in (0, 2, 4), result
            assert result['samples'] <= result['maxSamples'], result
        print(f'AA frame: {result}', flush=True)
        backend = 'gpu' if gpu else 'cpu'
        page.screenshot(path=str(ROOT / f'native-aa-{backend}.png'))
        page.set_viewport_size({'width': 840, 'height': 600})
        resized = page.evaluate("""gpu=>{
          view.dirty=true;view.draw(state,playerId,null,0,state.time,null);
          const {width:w,height:h}=view.canvas;
          return {width:w,height:h,buffer:gpu?view.aaTarget.w===w&&view.aaTarget.h===h:
            view.aaBuffer.length===w*h*4,
            released:!gpu||!view.gl.isTexture(window.aaPreviousTexture),
            noError:!gpu||view.gl.getError()===view.gl.NO_ERROR};
        }""", gpu)
        assert resized['buffer'] and resized['released'] and resized['noError'], resized
        assert (resized['width'], resized['height']) != (result['width'], result['height']), resized
        assert not errors, errors
        assert not [url for url in requests if url.startswith(('http://', 'https://'))], requests
        browser.close()
        print(f'PASS: {backend} AA affects only a subset of real frame pixels, preserves game state, resizes and works offline.', flush=True)


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--gpu', action='store_true', help='Require actual WebGL 2')
    run(parser.parse_args().gpu)
