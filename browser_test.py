"""Deterministic Chromium regression for the offline UI, farming, construction and storage."""
from pathlib import Path
from manual_test_helpers import walk_to
from playwright.sync_api import sync_playwright

ROOT = Path(__file__).parent


def click_tile(page, x, z, y_offset=0.025):
    """Use actual camera projection and real mouse input, not a direct engine call."""
    walk_to(page, x, z)
    point = page.evaluate("""([x,z,o])=>{
      view.camera(me());const r=canvas.getBoundingClientRect();
      const p=view.project([x,height(x,z)+o,z]);
      if(!p)return {error:'behind camera'};
      const ground=mode==='build'||mode==='demolish'||item==='hoe'||item==='shovel';
      const pick=aimAt(p.x,p.y,ground);
      const el=document.elementFromPoint(p.x+r.left,p.y+r.top);
      return {coords:[p.x+r.left,p.y+r.top],pick,canvas:el===canvas,
              element:el?.id||el?.tagName,actor:[me().x,me().y],mode,item};
    }""", [x, z, y_offset])
    # A geometric ray alone does not guarantee a real click reaches the game.
    assert point.get('canvas') and point.get('pick') == {'x': x, 'y': z}, point
    page.mouse.click(*point['coords'])


def run():
    """Exercise the complete farming chain with deterministic elapsed time."""
    with sync_playwright() as pw:
        browser = pw.chromium.launch(executable_path='/usr/bin/chromium', args=['--no-sandbox', '--disable-dev-shm-usage'])
        page = browser.new_page(viewport={'width': 1440, 'height': 900}, device_scale_factor=1, offline=True)
        errors, requests = [], []
        page.on('pageerror', lambda e: errors.append(str(e)))
        page.on('request', lambda r: requests.append(r.url))
        page.set_default_timeout(12000)
        html = (ROOT / 'Dzikie_Ziemie_Native.html').read_text(encoding='utf-8')
        storage = "<script>window.requestAnimationFrame=()=>0;Object.defineProperty(window,'localStorage',{configurable:true,value:{store:{},getItem(k){if(!this.store[k]){const old=Game.createWorld({demo:true});Game.join(old,'local');this.store[k]=JSON.stringify(old)}return this.store[k]},setItem(k,v){this.store[k]=String(v)}}});</script>"
        html = html.replace("!new URLSearchParams(location.search).has('cpu')", 'false', 1)
        page.set_content(html.replace('<head>', '<head>' + storage, 1), wait_until='domcontentloaded')
        page.wait_for_function('typeof view!=="undefined" && me() && !document.getElementById("joinModal").hidden', polling=100, timeout=60000)
        page.locator('#name').fill('Jodła')
        page.locator('select[aria-label="Fryzura"]').select_option(label='Kok')
        page.locator('button[aria-label="Odcień skóry 4"]').click()
        assert page.evaluate("document.getElementById('portrait').getContext('2d').getImageData(260,260,1,1).data[3]===255")
        page.locator('#joinBtn').click()
        assert page.evaluate("me().name==='Jodła' && me().look.style===2 && me().look.skin===3")
        page.keyboard.press('q')
        page.evaluate('G.tick(state,.3)')
        assert page.evaluate('me().bend===1')
        page.keyboard.press('q')
        page.evaluate('G.tick(state,.3)')
        page.keyboard.press('Space')
        page.evaluate('G.tick(state,.3)')
        assert page.evaluate('me().lift>.5')
        page.evaluate('G.tick(state,.5)')
        assert page.evaluate('me().lift===0')
        print('PASS: creator, profile, crouch, jump and landing', flush=True)
        page.evaluate("state.npcs={};setCamera('third')")

        def advance(seconds=0):
            """Advance the game clock, then draw one frame using its actual renderer."""
            page.evaluate('(seconds)=>{for(let i=0;i<Math.round(seconds*10);i++)G.tick(state,.1);view.dirty=true;view.draw(state,playerId,mode==="tool"?item:null,heading,state.time,null);refresh(true)}', seconds)

        advance()
        assert page.evaluate('view.backend.includes("CPU") && view.visibleTriangles>100 && view.zbuffer.some(x=>x>0)')
        print('PASS: native CPU rendering, injected offline HTML', flush=True)
        page.locator('#hotbar button[data-item="hoe"]').click()
        click_tile(page, 18, 12)
        advance(2)
        assert page.evaluate('G.cell(state,18,12).structure==="field"')
        page.locator('#hotbar button[data-item="rake"]').click()
        click_tile(page, 18, 12)
        advance(2)
        assert page.evaluate('G.cell(state,18,12).raked===true')
        page.keyboard.press('u')
        page.locator('#side button[data-item="wheat"]').click()
        click_tile(page, 18, 12)
        advance(2)
        assert page.evaluate('G.cell(state,18,12).crop?.type==="wheat"')
        page.locator('#hotbar button[data-item="bucket"]').click()
        click_tile(page, 16, 11, .4)
        advance(3)
        assert page.evaluate('me().bucket===3')
        click_tile(page, 18, 12, .07)
        advance(3)
        assert page.evaluate('me().bucket===2')
        print('PASS: hoe, rake, sowing, bucket fill and watering', flush=True)
        page.keyboard.press('b')
        page.locator('#side button[data-item="floor"]').click()
        # Explicit movement ends north of the floor. Facing north would project
        # the southern tile onto the bottom hotbar (y=856 at 1440x900).
        # Turn the real TPP camera toward it, then use an actual mouse click.
        walk_to(page, 18, 13)
        page.evaluate('view.yaw=Math.PI;view.pitch=.28;view.camera(me())')
        before = page.evaluate('({wood:state.stock.wood,pos:[me().x,me().y]})')
        assert page.evaluate('!G.buildError(state,me(),18,13,"floor")')
        click_tile(page, 18, 13)
        advance(3)
        assert page.evaluate('G.cell(state,18,13).floor===true'), page.locator('#notice').inner_text()
        assert page.evaluate('state.stock.wood') == before['wood'] - 3
        assert page.evaluate('[me().x,me().y]') == before['pos']
        assert page.evaluate('!me().path.length&&!me().pending')
        page.locator('#saveBtn').click()
        assert page.evaluate('localStorage.getItem(SAVE)!==null')
        page.evaluate('startLocal(false)')
        assert page.evaluate('G.cell(state,18,13).floor && G.cell(state,18,12).raked && me().bucket===2')
        assert not errors, errors
        assert not [r for r in requests if r.startswith(('http://', 'https://'))], requests
        print('PASS: construction, save/restore with storage shim, no external HTTP requests', flush=True)
        browser.close()


if __name__ == '__main__':
    run()
