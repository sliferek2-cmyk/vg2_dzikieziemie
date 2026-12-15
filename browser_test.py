"""Exercise the actual standalone native game, including the rendered world and UI."""
from pathlib import Path
from playwright.sync_api import sync_playwright, Error

ROOT = Path(__file__).parent


def click_tile(page, x, z, y_offset=0.025):
    """Use the real camera projection to click a world location in the UI."""
    coords = page.evaluate('([x,z,o])=>{const p=view.project([x,height(x,z)+o,z]);const r=canvas.getBoundingClientRect();return p&&[p.x+r.left,p.y+r.top]}', [x,z,y_offset])
    assert coords, (x,z)
    page.mouse.click(*coords)


def run():
    """Verify native rendering, offline use, tools, farming, construction and storage."""
    with sync_playwright() as pw:
        browser = pw.chromium.launch(executable_path='/usr/bin/chromium', args=['--no-sandbox','--disable-dev-shm-usage'])
        page = browser.new_page(viewport={'width': 1440, 'height': 900}, device_scale_factor=1, offline=True)
        errors, requests = [], []
        page.on('pageerror', lambda e: errors.append(str(e)))
        page.on('request', lambda r: requests.append(r.url))
        page.set_default_timeout(20000)
        direct = True
        try:
            page.goto((ROOT/'Dzikie_Ziemie_Native.html').as_uri()+'?cpu=1',wait_until='domcontentloaded')
        except Error as exc:
            if 'ERR_BLOCKED_BY_ADMINISTRATOR' not in str(exc):
                raise
            direct = False
            page.close()
            page = browser.new_page(viewport={'width': 1440, 'height': 900}, device_scale_factor=1, offline=True)
            page.on('pageerror', lambda e: errors.append(str(e)))
            page.on('request', lambda r: requests.append(r.url))
            page.set_default_timeout(10000)
            # The sandbox denies file navigation. Inject the identical page into
            # Chromium, with a small storage shim; no external resources are used.
            html = (ROOT/'Dzikie_Ziemie_Native.html').read_text(encoding='utf-8')
            storage = "<script>Object.defineProperty(window,'localStorage',{configurable:true,value:{store:{},getItem(k){return this.store[k]??null},setItem(k,v){this.store[k]=String(v)}}});</script>"
            html = html.replace("!new URLSearchParams(location.search).has('cpu')", 'false', 1)
            page.set_content(html.replace('<head>', '<head>'+storage, 1), wait_until='domcontentloaded')
        page.wait_for_function('typeof view!=="undefined" && view && frameCount>2')
        assert page.evaluate('view.backend.includes("CPU") && view.visibleTriangles>100 && view.zbuffer.some(x=>x>0)')
        stats=page.evaluate('({frameMs:Math.round(view.lastRenderMs),triangles:view.visibleTriangles})')
        page.screenshot(path=str(ROOT/'preview.png'),animations='disabled',timeout=20000)
        print('PASS: actual native CPU rendering, '+('local file' if direct else 'injected HTML, offline')+'; screenshot saved:',stats,flush=True)
        page.evaluate('state.npcs={}; view.dirty=true')
        page.locator('#hotbar button[data-item="hoe"]').click()
        click_tile(page,18,12)
        page.wait_for_function('G.cell(state,18,12).structure==="field"')
        page.locator('#hotbar button[data-item="rake"]').click()
        click_tile(page,18,12)
        page.wait_for_function('G.cell(state,18,12).raked===true')
        page.locator('[data-tab="farm"]').click()
        page.locator('#side').hover()
        page.locator('#side button[data-item="wheat"]').click()
        click_tile(page,18,12)
        page.wait_for_function('G.cell(state,18,12).crop?.type==="wheat"')
        page.locator('#hotbar button[data-item="bucket"]').click()
        click_tile(page,16,11,.4)
        page.wait_for_function('me().bucket===3')
        click_tile(page,18,12,.07)
        page.wait_for_function('me().bucket===2')
        print('PASS: hoe, rake, sowing, bucket fill and watering',flush=True)
        page.locator('[data-tab="build"]').click()
        page.locator('#side').hover()
        page.locator('#side button[data-item="floor"]').click()
        click_tile(page,18,13)
        page.wait_for_function('G.cell(state,18,13).floor===true')
        page.locator('#saveBtn').click()
        assert page.evaluate('localStorage.getItem(SAVE)!==null')
        if direct:
            page.reload(wait_until='domcontentloaded')
            page.wait_for_function('typeof view!=="undefined" && view && frameCount>1')
        else:
            page.evaluate('startLocal(false)')
        assert page.evaluate('G.cell(state,18,13).floor && G.cell(state,18,12).raked && me().bucket===2')
        assert not errors, errors
        assert not [r for r in requests if r.startswith(('http://','https://'))], requests
        print('PASS: construction, '+('real localStorage reload' if direct else 'save/restore with storage shim')+', no external HTTP requests',flush=True)
        browser.close()


if __name__=='__main__':
    run()
