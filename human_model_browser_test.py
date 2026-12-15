"""Offline character creator and real CPU / native WebGL 2 / Three.js regression."""
from pathlib import Path
from playwright.sync_api import sync_playwright

ROOT = Path(__file__).parent
ARTIFACTS = ROOT / 'character-model-artifacts'
STORAGE = """<script>window.requestAnimationFrame=()=>0;
Object.defineProperty(window,'localStorage',{configurable:true,value:{store:{},
getItem(k){if(!this.store[k]){const old=Game.createWorld({demo:true});
Game.join(old,'local');this.store[k]=JSON.stringify(old)}return this.store[k]},
setItem(k,v){this.store[k]=String(v)}}});</script>"""


def verify_frame(page, time, backend):
    """Render a real frame and reject an unexpected fallback or GL error."""
    frame = page.evaluate("""time=>{
      view.lastDraw=-999;view.draw(state,playerId,'axe',heading,time,null);
      return {backend:view.backend,triangles:view.visibleTriangles,
       glError:view.gl?view.gl.getError():0,
       cpuDepth:view.zbuffer?view.zbuffer.some(x=>x>0):null};
    }""", time)
    assert backend in frame['backend'] and frame['triangles'] > 100, frame
    assert frame['glError'] == 0, frame
    if backend == 'CPU':
        assert frame['cpuDepth'], frame


def exercise(browser, html, label, backend):
    """Customize the character, inspect its rotation and exercise actual game poses."""
    context = browser.new_context(viewport={'width': 1200, 'height': 820}, device_scale_factor=1, offline=True)
    page = context.new_page()
    page.set_default_timeout(60000)
    errors, requests = [], []
    page.on('pageerror', lambda error: errors.append(str(error)))
    page.on('request', lambda request: requests.append(request.url))
    try:
        page.set_content(html.replace('<head>', '<head>' + STORAGE, 1), wait_until='domcontentloaded')
        page.wait_for_function('typeof view!=="undefined" && !!view && !!me()', timeout=90000)
        assert backend in page.evaluate('view.backend'), page.evaluate('view.backend')
        portrait = page.locator('#portrait')
        assert page.evaluate("""()=>{
          const c=document.getElementById('portrait'),d=c.getContext('2d').getImageData(0,0,c.width,c.height).data;
          let opaque=0;for(let i=3;i<d.length;i+=4)if(d[i]===255)opaque++;
          return opaque>50000 && opaque<c.width*c.height;
        }""")
        before = portrait.evaluate('(c)=>c.toDataURL()')
        page.locator('select[aria-label="Fryzura"]').select_option(label='Kok')
        page.locator('select[aria-label="Twarz"]').select_option(label='Smukła')
        page.locator('select[aria-label="Zarost"]').select_option(label='Broda')
        page.locator('button[aria-label="Odcień skóry 4"]').click()
        changed = portrait.evaluate('(c)=>c.toDataURL()')
        assert changed != before
        page.locator('#rotate').evaluate("(e)=>{e.value='70';e.dispatchEvent(new Event('input',{bubbles:true}));}")
        assert portrait.evaluate('(c)=>c.toDataURL()') != changed
        portrait.screenshot(path=str(ARTIFACTS / (label + '-portrait-profile.png')))
        page.locator('#rotate').evaluate("(e)=>{e.value='0';e.dispatchEvent(new Event('input',{bubbles:true}));}")
        portrait.screenshot(path=str(ARTIFACTS / (label + '-portrait-front.png')))
        page.locator('#name').fill('Test anatomii')
        page.locator('#joinBtn').click()
        assert page.evaluate("me().name==='Test anatomii' && me().look.style===2 && me().look.face===2 && me().look.skin===3 && me().look.beard===2")
        page.evaluate("state.npcs={};view.distance=2.5;view.pitch=.08")
        page.locator('#cameraModes button[data-camera="front"]').click()
        assert page.evaluate('view.cameraMode==="front"')
        verify_frame(page, 1, backend)
        page.screenshot(path=str(ARTIFACTS / (label + '-standing.png')))
        page.keyboard.press('q')
        page.evaluate('G.tick(state,.3)')
        assert page.evaluate('me().bend===1')
        verify_frame(page, 2, backend)
        page.screenshot(path=str(ARTIFACTS / (label + '-crouch.png')))
        page.keyboard.press('q')
        page.evaluate('G.tick(state,.3)')
        page.keyboard.press('Space')
        page.evaluate('G.tick(state,.2)')
        assert page.evaluate('me().lift>0')
        verify_frame(page, 3, backend)
        page.evaluate('G.tick(state,.5)')
        assert page.evaluate('me().lift===0')
        page.locator('#cameraModes button[data-camera="third"]').click()
        verify_frame(page, 4, backend)
        page.screenshot(path=str(ARTIFACTS / (label + '-back.png')))
        page.locator('#cameraModes button[data-camera="first"]').click()
        verify_frame(page, 5, backend)
        assert page.evaluate("""()=>{
          const s={...state,players:{[playerId]:me()},npcs:{},cells:{}};
          return nativeActors(s,playerId,'axe',heading,0,null,null,'first').tags.length===0 &&
                 nativeActors(s,playerId,'axe',heading,0,null,null,'third').tags.length>1000;
        }""")
        page.screenshot(path=str(ARTIFACTS / (label + '-first-person.png')))
        assert not errors, errors
        assert not [url for url in requests if url.startswith(('http://', 'https://'))], requests
        print('PASS:', label, 'creator, profile, pose, actual renderer and offline', flush=True)
    finally:
        context.close()


def run():
    """Verify every supported production backend on the same standalone build."""
    ARTIFACTS.mkdir(exist_ok=True)
    html = (ROOT / 'Dzikie_Ziemie_Native.html').read_text(encoding='utf-8')
    cpu = html.replace("!new URLSearchParams(location.search).has('cpu')", 'false', 1)
    native = html.replace("!new URLSearchParams(location.search).has('native')", 'false', 1)
    assert cpu != html and native != html
    with sync_playwright() as pw:
        browser = pw.chromium.launch(executable_path='/usr/bin/chromium', args=[
            '--no-sandbox', '--disable-dev-shm-usage', '--use-gl=angle',
            '--use-angle=swiftshader', '--enable-unsafe-swiftshader',
        ])
        try:
            exercise(browser, cpu, 'cpu', 'CPU')
            exercise(browser, native, 'native-webgl2', 'WebGL 2')
            exercise(browser, html, 'three', 'Three.js')
        finally:
            browser.close()


if __name__ == '__main__':
    run()
