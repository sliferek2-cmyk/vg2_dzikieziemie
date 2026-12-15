"""Exercise woodworking UI in the self-contained HTML; no internet required."""
from pathlib import Path
from playwright.sync_api import sync_playwright

ROOT = Path(__file__).parent


def run():
    """Build the real table, open its panel through F, and use all recipe buttons."""
    with sync_playwright() as pw:
        browser = pw.chromium.launch(executable_path='/usr/bin/chromium', args=['--no-sandbox', '--disable-dev-shm-usage'])
        page = browser.new_page(viewport={'width': 1440, 'height': 900}, offline=True)
        errors, requests = [], []
        page.on('pageerror', lambda e: errors.append(str(e)))
        page.on('request', lambda r: requests.append(r.url))
        html = (ROOT / 'Dzikie_Ziemie_Native.html').read_text(encoding='utf-8')
        shim = "<script>window.requestAnimationFrame=()=>0;Object.defineProperty(window,'localStorage',{configurable:true,value:{store:{},getItem(k){return this.store[k]??null},setItem(k,v){this.store[k]=String(v)}}});</script>"
        html = html.replace("!new URLSearchParams(location.search).has('cpu')", 'false', 1)
        page.set_content(html.replace('<head>', '<head>' + shim, 1), wait_until='domcontentloaded')
        page.wait_for_function('typeof view!=="undefined" && me()')

        def advance(seconds=0):
            """Advance authoritative world and redraw actual UI."""
            page.evaluate('(seconds)=>{for(let i=0;i<Math.round(seconds*10);i++)G.tick(state,.1);view.dirty=true;view.draw(state,playerId,mode==="tool"?item:null,heading,state.time,null);refresh(true)}', seconds)

        page.locator('[data-tab="forestry"]').click()
        assert 'Zbuduj stół drwala' in page.locator('#side').inner_text()
        # Seed only the browser fixture; the engine test gathers actual forest and rock resources.
        page.evaluate("G.L.add(me().pack,{wood:5,stone:2,branch:2},G.L.PACK_LIMIT);me().x=17;me().y=13;setCamera('third');view.yaw=0")
        advance()
        page.locator('[data-tab="build"]').click()
        page.locator('#side button[data-item="woodtable"]').click()
        point = page.evaluate('()=>{const p=view.project([17,height(17,12)+.03,12]),r=canvas.getBoundingClientRect();return p&&[r.left+p.x,r.top+p.y]}')
        assert point
        page.mouse.click(*point)
        advance(3)
        assert page.evaluate('G.cell(state,17,12).structure==="woodtable"&&me().pack.wood===2')
        page.keyboard.press('0')
        page.evaluate("setCamera('first');view.yaw=0;view.firstPitch=Math.atan2(height(17,12)+.55-(height(me().x,me().y)+.85),Math.hypot(17-me().x,12-me().y));view.dirty=true;view.camera(me())")
        page.keyboard.press('f')
        advance(1)
        assert page.locator('[data-tab="forestry"]').evaluate('(el)=>el.classList.contains("active")')
        for recipe in ['boards', 'fuel', 'sort']:
            button = page.locator(f'#side button[data-action="wood-process"][data-recipe="{recipe}"][data-count="1"]')
            button.click()
            advance()
        assert page.evaluate('me().pack.plank===3&&me().pack.firewood===4&&me().pack.stick===2&&me().pack.leaf===3&&me().pack.wood===0&&me().pack.branch===1')
        assert page.locator('#side button[data-recipe="boards"]').is_disabled()
        page.locator('#saveBtn').click()
        page.evaluate('startLocal(false)')
        assert page.evaluate('me().pack.plank===3&&me().pack.firewood===4&&G.cell(state,17,12).structure==="woodtable"')
        assert not errors, errors
        assert not [r for r in requests if r.startswith(('http://', 'https://'))], requests
        print('PASS: woodworking table construction, F, all recipe buttons, inventory, save and offline.', flush=True)
        browser.close()


if __name__ == '__main__':
    run()
