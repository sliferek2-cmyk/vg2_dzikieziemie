"""Offline Three.js renderer, journal, first tool, camera and save regression."""
from pathlib import Path
from manual_test_helpers import walk_to
from playwright.sync_api import sync_playwright


def run():
    """Drive the real journal, authoritatively advance travel and draw three frames."""
    with sync_playwright() as pw:
        browser = pw.chromium.launch(executable_path='/usr/bin/chromium',
            args=['--no-sandbox', '--enable-unsafe-swiftshader', '--use-angle=swiftshader'])
        p = browser.new_page(viewport={'width': 1300, 'height': 820}, offline=True)
        errors, requests = [], []
        p.on('pageerror', lambda e: errors.append(str(e)))
        p.on('request', lambda r: requests.append(r.url))
        p.set_default_timeout(120000)
        html = Path(__file__).with_name('Dzikie_Ziemie.html').read_text(encoding='utf-8')
        shim = """<script>window.requestAnimationFrame=()=>0;
        Object.defineProperty(window,'localStorage',{value:{data:{},getItem(k){return this.data[k]},setItem(k,v){this.data[k]=v}}});</script>"""
        p.set_content(html.replace('<head>', '<head>'+shim))
        p.locator('#joinBtn').click()
        assert p.evaluate("view.backend.includes('Three.js') && !me().tools.length && mode==='interact'")
        p.keyboard.press('j')
        for key in ['17,12', '18,12']:
            walk_to(p, *map(int, key.split(',')))
            p.locator('[data-quest=visit][data-key="'+key+'"]').click()
            p.evaluate('for(let i=0;i<20;i++)G.tick(state,.1);refresh(true)')
        p.locator('[data-quest=make][data-key=axe]').click()
        p.locator('#hotbar [data-item=axe]').click()
        assert p.evaluate("me().pack.wood===2 && me().equipped==='axe'")
        p.evaluate("save();startLocal();view.firstPitch=-.08;refresh(true)")
        assert p.evaluate("me().tools.includes('axe')&&mode==='tool'&&me().pack.stone===2")
        for camera in ['first', 'third', 'front']:
            p.evaluate('(mode)=>{setCamera(mode);frame(performance.now())}', camera)
            stats = p.evaluate('[view.backend, view.visibleTriangles, view.gl.getError(),view.lastRenderMs]')
            print(camera, stats, flush=True)
            assert stats[1] > 1000 and stats[2] == 0
            if camera == 'first':
                p.screenshot(path='wilderness-fpp.png')
        assert not errors, errors
        assert not [r for r in requests if r.startswith('http')], requests
        browser.close()


if __name__ == '__main__':
    run()
