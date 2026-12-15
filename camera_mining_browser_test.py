"""Exercise the actual v0.7 browser UI, cameras, tool selection and mining offline."""
from pathlib import Path
from playwright.sync_api import sync_playwright

ROOT = Path(__file__).parent


def run():
    """Use deterministic RAF/time to inspect real CPU-rendered game frames."""
    with sync_playwright() as pw:
        browser = pw.chromium.launch(executable_path='/usr/bin/chromium', args=['--no-sandbox', '--disable-dev-shm-usage'])
        page = browser.new_page(viewport={'width': 1366, 'height': 850}, device_scale_factor=1, offline=True)
        errors, requests = [], []
        page.on('pageerror', lambda e: errors.append(str(e)))
        page.on('request', lambda r: requests.append(r.url))
        page.set_default_timeout(12000)
        html = (ROOT / 'Dzikie_Ziemie_Native.html').read_text(encoding='utf-8')
        shim = "<script>window.requestAnimationFrame=()=>0;Object.defineProperty(window,'localStorage',{configurable:true,value:{store:{},getItem(k){if(!this.store[k]){const old=Game.createWorld({demo:true});Game.join(old,'local');this.store[k]=JSON.stringify(old)}return this.store[k]},setItem(k,v){this.store[k]=String(v)}}});</script>"
        html = html.replace("!new URLSearchParams(location.search).has('cpu')", 'false', 1)
        page.set_content(html.replace('<head>', '<head>' + shim, 1), wait_until='domcontentloaded')
        page.wait_for_function('typeof view!=="undefined" && me()')
        page.locator('#joinBtn').click()
        page.evaluate("state.time=600;state.weatherIndex=Math.floor(state.time/38);state.weather='sun';me().x=17;me().y=13;me().path=[];view.yaw=0;heading=Math.PI;view.dirty=true")

        def advance(seconds=0):
            """Advance the authoritative clock and draw the actual game canvas."""
            page.evaluate('(seconds)=>{for(let i=0;i<Math.round(seconds*10);i++)G.tick(state,.1);view.dirty=true;view.draw(state,playerId,mode==="tool"?item:null,heading,state.time,null);refresh(true)}', seconds)

        def capture(name):
            """Save an unmodified screenshot of the running game."""
            page.screenshot(path=str(ROOT / name), timeout=12000)

        assert page.evaluate('view.cameraMode') == 'first'
        advance()
        assert page.evaluate('view.visibleTriangles>100&&view.zbuffer.some(x=>x>0)')
        capture('v07-first-person.png')
        page.keyboard.press('c')
        assert page.evaluate('view.cameraMode') == 'front'
        advance()
        capture('v07-front-person.png')
        page.locator('[data-camera="third"]').click()
        assert page.evaluate('view.cameraMode') == 'third'
        advance()
        capture('v07-third-person.png')
        for number, name in enumerate(['axe', 'pick', 'shovel', 'hoe', 'rake', 'bucket'], 1):
            page.keyboard.press(str(number))
            assert page.evaluate('item') == name
            assert page.evaluate('me().equipped') == name
        page.locator('[data-camera="first"]').click()
        page.evaluate("state.npcs={};me().x=20;me().y=15;me().path=[];view.yaw=Math.PI/2;heading=Math.PI/2;view.firstPitch=Math.atan2(height(21,15)+.30-(height(20,15)+.85),1)")
        page.keyboard.press('2')
        advance()
        assert page.evaluate('aimAt(0,0)') == {'x': 21, 'y': 15}
        baseline = page.evaluate('state.stock.stone')
        rect = page.locator('#game').bounding_box()
        for remaining in [2, 1, 0]:
            page.mouse.click(rect['x'] + rect['width'] / 2, rect['y'] + rect['height'] / 2)
            advance(.1)
            assert page.evaluate('G.cell(state,21,15).node.amount') == remaining
            if remaining == 1:
                capture('v07-cracked-rock.png')
            if remaining == 0:
                assert page.evaluate('G.rockStage(G.cell(state,21,15).node)') == 'breaking'
                advance(.2)
                capture('v07-rock-breaking.png')
            else:
                advance(.5)
        advance(3)
        assert page.evaluate('G.rockStage(G.cell(state,21,15).node)') == 'rubble'
        assert page.evaluate('state.stock.stone') == baseline
        # Aim at a real fragment; the same first-person crosshair must resolve the original rock.
        page.evaluate("(()=>{const f=G.cell(state,21,15).node.fragments[0],a=me();view.yaw=Math.atan2(f.x-a.x,-(f.y-a.y));view.firstPitch=Math.atan2(f.z-(height(a.x,a.y)+.85),Math.hypot(f.x-a.x,f.y-a.y));view.camera(a)})()")
        advance()
        assert page.evaluate('aimAt(0,0)') == {'x': 21, 'y': 15}
        capture('v07-rock-rubble.png')
        page.keyboard.press('f')
        advance(.5)
        assert page.evaluate('G.rockStage(G.cell(state,21,15).node)') == 'depleted'
        assert page.evaluate('state.stock.stone') == baseline + 9
        assert not errors, errors
        assert not [r for r in requests if r.startswith(('http://', 'https://'))], requests
        print('PASS: actual camera controls, six equipped tools, FPP crosshair mining, moving fragments, settled debris and pickup; no external requests.', flush=True)
        browser.close()


if __name__ == '__main__':
    run()
