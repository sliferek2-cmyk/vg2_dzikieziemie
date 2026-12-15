"""Exercise the v0.8 survival UI using Chromium offline and actual input controls."""
from pathlib import Path
from playwright.sync_api import sync_playwright
ROOT = Path(__file__).parent


def run():
    """Start a clean world, build, transfer, capture and train an NPC; then save/restore."""
    with sync_playwright() as pw:
        browser = pw.chromium.launch(executable_path='/usr/bin/chromium', args=['--no-sandbox', '--disable-dev-shm-usage'])
        page = browser.new_page(viewport={'width': 1440, 'height': 900}, device_scale_factor=1, offline=True)
        errors, requests = [], []
        page.on('pageerror', lambda e: errors.append(str(e)))
        page.on('request', lambda r: requests.append(r.url))
        page.set_default_timeout(12000)
        html = (ROOT / 'Dzikie_Ziemie_Native.html').read_text(encoding='utf-8')
        shim = "<script>window.requestAnimationFrame=()=>0;Object.defineProperty(window,'localStorage',{configurable:true,value:{store:{},getItem(k){return this.store[k]??null},setItem(k,v){this.store[k]=String(v)}}});</script>"
        html = html.replace("!new URLSearchParams(location.search).has('cpu')", 'false', 1)
        html = html.replace('state=G.newExpedition()', 'state=G.createWorld()')
        page.set_content(html.replace('<head>', '<head>' + shim, 1), wait_until='domcontentloaded')
        page.wait_for_function('typeof view!=="undefined" && me()')
        page.locator('#joinBtn').click()

        def advance(seconds=0):
            """Advance the world clock deterministically, render and refresh the HUD."""
            page.evaluate('(seconds)=>{for(let i=0;i<Math.round(seconds*10);i++)G.tick(state,.1);view.dirty=true;view.draw(state,playerId,mode==="tool"?item:null,heading,state.time,null);refresh(true)}',seconds)

        def aim(x,y):
            """Aim the real first-person crosshair at a chosen target near the actor."""
            page.evaluate('([x,y])=>{const a=me();view.yaw=Math.atan2(x-a.x,-(y-a.y));view.firstPitch=Math.atan2(height(x,y)+.32-(height(a.x,a.y)+.85),Math.hypot(x-a.x,y-a.y));view.dirty=true;view.camera(a)}',[x,y])

        def click_tile(x,y):
            """Project a ground tile through the current third-person camera and click it."""
            point=page.evaluate('([x,y])=>{const p=view.project([x,height(x,y)+.03,y]),r=canvas.getBoundingClientRect();return p&&[r.left+p.x,r.top+p.y]}',[x,y])
            assert point,(x,y)
            page.mouse.click(*point)

        assert page.evaluate('G.survival(state)&&G.stores(state).length===0&&Object.keys(state.npcs).length===0')
        advance()
        assert page.evaluate('view.visibleTriangles>100&&view.zbuffer.some(x=>x>0)')
        page.locator('[data-tab="storage"]').click()
        assert page.locator('#side').inner_text().find('Nie masz magazynu')>=0
        page.screenshot(path=str(ROOT/'v08-start.png'))
        print('PASS: new survival start, empty settlement, real renderer',flush=True)
        # Seed construction resources only in this UI fixture. The engine E2E gathers them naturally.
        page.evaluate("G.L.add(me().pack,{wood:10,stone:2,fiber:2},G.L.PACK_LIMIT);me().x=17;me().y=13;me().path=[];setCamera('third');view.yaw=0")
        advance()
        page.locator('[data-tab="build"]').click()
        page.locator('#side button[data-item="storage"]').click()
        click_tile(17,12)
        advance(3)
        assert page.evaluate('G.cell(state,17,12).structure==="storage"&&me().pack.wood===3')
        page.locator('[data-tab="storage"]').click()
        page.locator('#side button[data-action="transfer"][data-kind="food"][data-direction="deposit"][data-amount="6"]').click()
        advance()
        assert page.evaluate('state.stock.food===6&&me().pack.food===0')
        page.screenshot(path=str(ROOT/'v08-storage.png'))
        page.locator('[data-tab="build"]').click()
        page.locator('#side button[data-item="bed"]').click()
        click_tile(16,13)
        advance(3)
        assert page.evaluate('G.cell(state,16,13).structure==="bed"')
        print('PASS: construction and physical storage transfer via UI',flush=True)
        # Relocate fixture to the encounter; actual F input executes the authoritative capture action.
        page.evaluate("me().x=18;me().y=4;me().path=[];me().pending=null;setCamera('first')")
        aim(18,3)
        page.keyboard.press('0')
        page.keyboard.press('f')
        advance(1)
        assert page.evaluate('me().escort?.name==="Mira"&&Object.keys(state.npcs).length===0')
        page.locator('[data-tab="settle"]').click()
        assert 'Mira' in page.locator('#side').inner_text()
        page.screenshot(path=str(ROOT/'v08-escort.png'))
        page.evaluate("me().x=17;me().y=13;me().path=[];me().pending=null;setCamera('first')")
        aim(16,13)
        page.keyboard.press('f')
        advance(1)
        assert page.evaluate('G.cell(state,16,13).trainee?.name==="Mira"&&!me().escort&&Object.keys(state.npcs).length===0')
        advance(30)
        assert page.evaluate('Object.keys(state.npcs).length===1&&Object.values(state.npcs)[0].name==="Mira"')
        page.locator('#saveBtn').click()
        page.evaluate('startLocal(false)')
        assert page.evaluate('G.survival(state)&&G.stores(state).length===1&&Object.keys(state.npcs).length===1')
        assert not errors,errors
        assert not [r for r in requests if r.startswith(('http://','https://'))],requests
        print('PASS: F capture, timed training, NPC roster, save/restore and zero external requests',flush=True)
        browser.close()


if __name__=='__main__':
    run()
