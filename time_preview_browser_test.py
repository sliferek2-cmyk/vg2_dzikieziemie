"""Exercise the actual time panel through clicks in CPU and WebGL 2 offline mode."""
from pathlib import Path
import sys
from playwright.sync_api import sync_playwright

ROOT = Path(__file__).parent

def run(gpu=False):
    """Check time control, actual rendering, saving and re-opening the real game."""
    with sync_playwright() as pw:
        args = ['--no-sandbox', '--disable-dev-shm-usage']
        if gpu:
            args += ['--use-gl=angle', '--use-angle=swiftshader', '--enable-unsafe-swiftshader']
        browser = pw.chromium.launch(executable_path='/usr/bin/chromium', args=args)
        page = browser.new_page(viewport={'width': 1200, 'height': 800}, offline=True)
        errors, requests = [], []
        page.on('pageerror', lambda e: errors.append(str(e)))
        page.on('request', lambda r: requests.append(r.url))
        html = (ROOT / 'Dzikie_Ziemie_Native.html').read_text(encoding='utf-8')
        shim = "<script>window.requestAnimationFrame=()=>0;Object.defineProperty(window,'localStorage',{configurable:true,value:{store:{},getItem(k){return this.store[k]??null},setItem(k,v){this.store[k]=String(v)}}});</script>"
        if not gpu:
            html = html.replace("!new URLSearchParams(location.search).has('cpu')", 'false', 1)
        page.set_content(html.replace('<head>', '<head>' + shim, 1), wait_until='domcontentloaded')
        page.wait_for_function('typeof view!=="undefined" && me()')
        assert page.evaluate('view.backend.includes("WebGL 2")' if gpu else 'view.backend.includes("CPU")')
        page.locator('#clockTestBtn').click()
        assert page.locator('#timeTestPanel').is_visible()
        assert page.locator('#timeTestRate').input_value() == '1'
        page.locator('#timeTestRate').select_option('3600')
        assert '10 s' in page.locator('#timeTestScale').inner_text()
        page.evaluate("lastFrame=1000;frame(1500);frame(2000);refresh(true)")
        assert 'Dzień 2/40' in page.locator('#worldinfo').inner_text()
        assert page.evaluate('state.time===1 && G.clock(state)==="06:00"')
        page.locator('#timeTestRate').select_option('0')
        page.evaluate("frame(2500);frame(3000);refresh(true)")
        assert page.evaluate('state.time===2 && G.clock(state)==="06:00"')
        page.locator('button[data-time-jump="season"]').click()
        assert 'Jesień' in page.locator('#worldinfo').inner_text()
        assert page.locator('#timeTestRate').input_value() == '1'
        assert page.evaluate('state.time===2 && state.climate.dayNumber===11')
        page.locator('button[data-time-jump="season"]').click()
        assert 'Zima' in page.locator('#worldinfo').inner_text()
        page.locator('button[data-time-jump="day"]').click()
        page.locator('button[data-time-jump="day"]').click()
        page.evaluate("view.dirty=true;view.draw(state,playerId,null,heading,4,null);refresh(true)")
        assert 'Śnieg 100%' in page.locator('#worldinfo').inner_text()
        assert page.evaluate('view.visibleTriangles>100')
        assert page.evaluate('view.gl.getError()===0' if gpu else 'view.zbuffer.some(x=>x>0)')
        page.locator('#timeTestRate').select_option('60')
        page.evaluate("save(true);startLocal(false);refresh(true)")
        assert page.locator('#timeTestRate').input_value() == '1'
        assert 'Zima' in page.locator('#worldinfo').inner_text()
        page.locator('#timeTestClose').click()
        assert not page.locator('#timeTestPanel').is_visible()
        assert page.locator('#clockTestBtn').get_attribute('aria-expanded') == 'false'
        assert not errors, errors
        assert not [r for r in requests if r.startswith(('http://', 'https://'))], requests
        browser.close()

if __name__ == '__main__':
    run('--gpu' in sys.argv)
