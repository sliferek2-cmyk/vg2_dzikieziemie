"""Exercise the full-screen HUD with the real v0.8 world and native renderer."""
from pathlib import Path
from playwright.sync_api import sync_playwright

ROOT = Path(__file__).parent


def draw(page, seconds=0):
    """Advance the authoritative clock and render the actual game's current frame."""
    page.evaluate('(seconds)=>{for(let i=0;i<Math.round(seconds*10);i++)G.tick(state,.1);view.dirty=true;view.draw(state,playerId,mode==="tool"?item:null,heading,state.time,null);refresh(true)}', seconds)


def assert_panel(page, selected, canvas_rect):
    """The active menu must overlay the unchanged scene without covering quick slots."""
    assert page.locator('#panel').is_visible()
    assert page.locator(f'[data-tab="{selected}"]').get_attribute('aria-expanded') == 'true'
    assert page.locator('#game').bounding_box() == canvas_rect
    panel = page.locator('#panel').bounding_box()
    bar = page.locator('#hotbar').bounding_box()
    assert panel['y'] + panel['height'] <= bar['y'], (panel, bar)


def run():
    """Check real menu navigation, inventory deltas, capacity, and responsive layout."""
    with sync_playwright() as pw:
        browser = pw.chromium.launch(executable_path='/usr/bin/chromium', args=['--no-sandbox','--disable-dev-shm-usage'])
        page = browser.new_page(viewport={'width':1440,'height':900}, device_scale_factor=1, offline=True)
        errors, requests = [], []
        page.on('pageerror', lambda e: errors.append(str(e)))
        page.on('request', lambda r: requests.append(r.url))
        page.set_default_timeout(12000)
        html = (ROOT/'Dzikie_Ziemie_Native.html').read_text(encoding='utf-8')
        shim = "<script>window.requestAnimationFrame=()=>0;Object.defineProperty(window,'localStorage',{configurable:true,value:{store:{},getItem(k){return this.store[k]??null},setItem(k,v){this.store[k]=String(v)}}});</script>"
        html = html.replace("!new URLSearchParams(location.search).has('cpu')", 'false', 1)
        page.set_content(html.replace('<head>', '<head>'+shim, 1), wait_until='domcontentloaded')
        page.wait_for_function('typeof view!=="undefined" && me()')
        rect = page.locator('#game').bounding_box()
        assert rect == {'x':0,'y':0,'width':1440,'height':900}, rect
        assert not page.locator('#panel').is_visible()
        assert page.evaluate('G.survival(state)&&G.stores(state).length===0&&Object.keys(state.npcs).length===0')
        assert not page.locator('#pickupFeed .pickup').count()
        # Midday presentation, with the original empty survival map and personal starter pack.
        page.evaluate("state.time=600;state.weatherIndex=Math.floor(state.time/38);state.weather='sun';view.yaw=0;view.firstPitch=-.025;setCamera('first')")
        draw(page)
        page.screenshot(path=str(ROOT/'HUD-world.png'))
        page.keyboard.press('i')
        assert_panel(page,'storage',rect)
        assert 'Nie masz magazynu' in page.locator('#side').inner_text()
        assert page.locator('#side .itemCard.equipment').count() == 6
        assert page.locator('#side .itemCard:not(.equipment)').count() == 3
        assert page.locator('#side .inventorySummary b').first.inner_text() == '3,3 / 60,0 kg'
        page.screenshot(path=str(ROOT/'HUD-inventory-start.png'))
        page.keyboard.press('w')
        assert not page.evaluate('pressed.has("w")')
        page.keyboard.press('Escape')
        assert not page.locator('#panel').is_visible()
        assert page.evaluate('item') == 'axe'
        page.keyboard.press('Tab')
        assert_panel(page,'storage',rect)
        page.locator('[data-open-tab="build"]').click()
        assert_panel(page,'build',rect)
        page.mouse.move(10,10)
        page.screenshot(path=str(ROOT/'HUD-build.png'))
        page.locator('#side button[data-item="storage"]').click()
        assert not page.locator('#panel').is_visible()
        assert page.evaluate('mode==="build"&&item==="storage"')
        # A controlled nearby encounter, using the actual F key and gathering rule.
        page.evaluate("(()=>{let [k,c]=Object.entries(state.cells).find(([k,c])=>c.node?.type==='bush'&&c.node.amount>0&&[[-1,0],[1,0],[0,-1],[0,1]].some(([dx,dy])=>{let [x,y]=k.split(',').map(Number);return G.walkable(state,x+dx,y+dy)}));let [x,y]=k.split(',').map(Number),[dx,dy]=[[-1,0],[1,0],[0,-1],[0,1]].find(([dx,dy])=>G.walkable(state,x+dx,y+dy));let a=me();a.x=x+dx;a.y=y+dy;a.path=[];a.pending=null;setCamera('first');view.yaw=Math.atan2(x-a.x,-(y-a.y));view.firstPitch=Math.atan2(height(x,y)+.32-(height(a.x,a.y)+.85),1);view.camera(a);window.testBush={x,y};})()")
        page.keyboard.press('0')
        assert page.evaluate('JSON.stringify(aimAt(0,0))===JSON.stringify(testBush)')
        page.keyboard.press('f')
        draw(page, .2)
        assert page.evaluate('me().pack.fiber>=3')
        assert page.locator('#pickupFeed').inner_text().find('Włókno')>=0
        page.screenshot(path=str(ROOT/'HUD-pickup.png'))
        print('PASS: full-screen canvas, keyboard menus, blocked movement while open, build selection and real gathering notification',flush=True)
        # Test fixture with a built warehouse and real ledgers; no changes to engine rules.
        page.evaluate("(()=>{let a=me();a.x=17;a.y=13;a.path=[];G.L.add(a.pack,{wood:10,stone:2,bark:3,stick:6,leaf:9},G.L.PACK_LIMIT);let err=G.command(state,playerId,{type:'act',mode:'build',item:'storage',x:17,y:12});if(err)throw Error(err);setCamera('third');view.yaw=0;})()")
        draw(page, 2)
        assert page.evaluate('G.cell(state,17,12).structure==="storage"')
        page.keyboard.press('i')
        assert_panel(page,'storage',rect)
        page.locator('#side button[data-action="transfer"][data-kind="food"][data-direction="deposit"][data-amount="8"]').click()
        draw(page)
        assert page.evaluate('state.stock.food===8&&me().pack.food===0')
        page.evaluate("document.querySelector('.storeColumn').scrollTop=0;document.querySelector('.inventoryColumn').scrollTop=0")
        page.mouse.move(10,10)
        page.screenshot(path=str(ROOT/'HUD-inventory.png'))
        page.locator('#side button[data-action="transfer"][data-kind="food"][data-direction="withdraw"][data-amount="8"]').click()
        draw(page)
        assert page.evaluate('state.stock.food===0&&me().pack.food===8')
        page.locator('#panelClose').click()
        assert not page.locator('#panel').is_visible()
        for size in [(1024,768),(390,844)]:
            page.set_viewport_size({'width':size[0],'height':size[1]})
            page.keyboard.press('i')
            assert_panel(page,'storage',page.locator('#game').bounding_box())
            assert page.evaluate('document.documentElement.scrollWidth===innerWidth')
            assert page.evaluate('Array.from(document.querySelectorAll("#hotbar button")).every(b=>{let r=b.getBoundingClientRect();return r.left>=0&&r.right<=innerWidth})')
            page.keyboard.press('Escape')
        # Codex's planned completely empty starter equipment must not show free tools.
        page.evaluate("me().tools=[];me().equipped=null;restoreToolMode();refresh(true)")
        assert page.locator('#hotbar button.slotEmpty:disabled').count() == 6
        page.keyboard.press('1')
        assert page.evaluate('mode==="interact"&&item===""')
        page.keyboard.press('i')
        assert page.locator('#side .itemCard.equipment').count() == 0
        page.keyboard.press('Escape')
        assert not errors, errors
        assert not [r for r in requests if r.startswith(('http://','https://'))],requests
        print('PASS: real warehouse transfer in both directions, menu close, desktop and narrow layout, empty tool slots and no external requests',flush=True)
        browser.close()


if __name__ == '__main__':
    run()
