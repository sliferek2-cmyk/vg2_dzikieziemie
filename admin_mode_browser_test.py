"""Verify the real offline creator, Admin UI, survival isolation and timed construction."""
from pathlib import Path
import sys
from playwright.sync_api import sync_playwright, TimeoutError as PlaywrightTimeoutError

ROOT = Path(__file__).parent
QUALITY = sys.argv[1] if len(sys.argv) > 1 else 'cpu'
URL = (ROOT / 'Dzikie_Ziemie_Native.html').as_uri() + '?' + QUALITY + '=1'


def ready(page):
    """Wait for the actual game engine and initialized renderer."""
    # requestAnimationFrame is disabled for deterministic rendering; use timer polling.
    try:
        page.wait_for_function('typeof view!=="undefined" && !!me() && document.getElementById("loading").hidden && !document.getElementById("joinModal").hidden',
                               polling=100, timeout=60000)
    except PlaywrightTimeoutError:
        print('Startup diagnostic:', page.evaluate('({loading:document.getElementById("loading")?.textContent, backend:typeof view==="undefined"?null:view?.backend, asset:typeof view==="undefined"?null:view?.villagers?.error})'), flush=True)
        raise
    if QUALITY == 'lite' and page.evaluate('typeof VillagerVisual!=="undefined"'):
        assert page.evaluate('view.villagers?.ready===true'), 'Imported model must not silently fall back in Three.js'


def choose(page, kind):
    """Select a separate save via the real creator selector and enter the world."""
    page.locator('#localModeSelect').select_option(kind)
    page.locator('#joinBtn').click()
    assert page.evaluate('G.admin(state,me())') == (kind == 'admin')


def switch(page, kind):
    """Use the game-header switcher, not an injected mode flag."""
    page.locator('#localModeBtn').click()
    choose(page, kind)


def settle(page):
    """Advance the genuine routed command, not a direct build call."""
    page.evaluate('for(let i=0;i<200&&(me().pending||me().path.length);i++)G.tick(state,.1);refresh(true)')


def build(page, kind, x, y, grid=False):
    """Choose a real menu button and click the projected terrain or visible placement grid."""
    if page.locator('#gamePanel').is_hidden():
        page.keyboard.press('b')
    page.locator('[data-tab=build]').click()
    button = page.locator(f'#side button[data-mode="build"][data-item="{kind}"]')
    assert button.is_enabled()
    button.click()
    assert page.evaluate('view.cameraMode') == 'third'
    assert page.locator('#gamePanel').is_hidden()
    if grid:
        page.keyboard.press('b')
        assert page.locator('#gamePanel').is_visible()
        tile = page.locator(f'#adminPlacementGrid button[data-place-x="{x}"][data-place-y="{y}"]')
        assert 'free' in tile.get_attribute('class')
        tile.click()
    else:
        # Project the real terrain with the live camera. No call to clickAt, send or Game.build.
        point = page.evaluate('([x,y])=>{view.camera(me());const p=view.project([x,height(x,y)+.015,y]),r=canvas.getBoundingClientRect();return p&&[p.x+r.left,p.y+r.top]}', [x, y])
        assert point, (x, y)
        page.mouse.move(*point)
        page.mouse.click(*point)
        assert page.evaluate('me().pending?.mode==="build"'), page.locator('#notice').inner_text()
    settle(page)
    assert page.evaluate('([x,y,kind])=>G.cell(state,x,y).structure===kind && !me().lastError', [x, y, kind]), page.locator('#notice').inner_text()


def run():
    """Exercise all user-visible mode transitions with actual localStorage and Chromium."""
    with sync_playwright() as pw:
        browser = pw.chromium.launch(executable_path='/usr/bin/chromium', args=['--no-sandbox', '--disable-dev-shm-usage', '--use-gl=angle', '--use-angle=swiftshader', '--enable-unsafe-swiftshader'])
        page = browser.new_page(viewport={'width': 1440, 'height': 900}, offline=True)
        page.add_init_script('window.requestAnimationFrame=()=>0')
        errors, requests = [], []
        page.on('pageerror', lambda e: errors.append(str(e)))
        page.on('request', lambda r: requests.append(r.url))
        page.goto(URL, wait_until='domcontentloaded')
        ready(page)
        backend = page.evaluate('view.backend')
        assert {'cpu':'CPU','native':'WebGL 2','lite':'Three.js'}[QUALITY] in backend, backend
        assert page.locator('#localModeSelect').input_value() == 'survival'
        assert page.evaluate('G.L.weight(me().pack)') == 0
        choose(page, 'survival')
        assert page.locator('#adminSupply').is_hidden()
        page.evaluate('G.receive(state,me(),{kind:"wood",amount:7});save(true);refresh(true)')
        assert page.evaluate('me().pack.wood') == 7
        switch(page, 'admin')
        assert page.locator('#adminSupply').is_visible()
        assert 'ADMIN / TEST' in page.locator('#worldinfo').inner_text()
        assert 'Nawodnienie' in page.locator('#status').inner_text()
        assert page.evaluate('Object.keys(G.Processing.MOD_RECIPES).length===19&&me().pack.brick_q2===1000&&me().pack.thread===1000')
        assert page.evaluate('Object.keys(G.L.WEIGHTS).every(k=>me().pack[k]===1000)&&me().tools.length===Object.keys(G.TOOLS).length')
        assert page.evaluate('G.packLimit(state,me())===Infinity')
        page.keyboard.press('i')
        assert page.locator('#gamePanel').is_visible()
        assert 'bez limitu (Admin)' in page.locator('#side').inner_text()
        page.keyboard.press('b')
        assert page.locator('[data-tab=build]').evaluate("b=>b.classList.contains('active')")
        # In the original revision FPP ignored the click position. New selection must change camera.
        assert page.evaluate('view.cameraMode') == 'first'
        build(page, 'woodtable', 17, 14)
        assert page.evaluate('me().pack.wood') == 997
        page.evaluate('clickAt({x:17,y:14},true)')
        modal = page.locator('#processingModal')
        assert modal.is_visible()
        assert 'bez limitu (Admin)' in modal.inner_text()
        modal.locator('button[data-p-action=make][data-recipe=boards][data-count="1"]').first.click()
        page.wait_for_function('!processingBusy&&G.Processing.orders(me()).length===1', polling=100, timeout=60000)
        page.evaluate('G.tick(state,.5);refresh(true)')
        assert page.evaluate('[me().pack.wood,me().pack.plank]') == [997, 1000]
        page.evaluate('for(let i=0;i<3;i++)G.tick(state,.5);refresh(true)')
        assert page.evaluate('[me().pack.wood,me().pack.plank]') == [996, 1003]
        modal.locator('button[data-p-action=make][data-recipe=twist-rope][data-count="1"]').first.click()
        page.wait_for_function('!processingBusy&&G.Processing.orders(me()).length===1', polling=100, timeout=60000)
        page.evaluate('for(let i=0;i<100&&G.Processing.orders(me()).length;i++)G.tick(state,.5);refresh(true)')
        assert page.evaluate('me().pack.rope===1000+G.Processing.RECIPES["twist-rope"].output.rope&&me().pack.thread===1000-G.Processing.RECIPES["twist-rope"].input.thread&&me().practice.textiles===1')
        page.keyboard.press('Escape')
        build(page, 'stonewall', 18, 13, grid=True)
        # Blocked placement is clickable for explanation, but never spends or queues anything.
        page.locator('#adminPlacementGrid button[data-place-x="17"][data-place-y="12"]').click()
        assert 'przeszkod' in page.locator('#notice').inner_text().lower()
        assert page.evaluate('!me().pending && !G.cell(state,17,12).structure')
        page.locator('#side button[data-mode=build][data-item=roof]').click()
        page.keyboard.press('b')
        page.locator('#adminPlacementGrid button[data-place-x="16"][data-place-y="14"]').click()
        assert 'podparcia' in page.locator('#notice').inner_text()
        assert page.evaluate('!me().pending')
        page.locator('#adminSupply').click()
        page.wait_for_function('me().pack.wood===1000', polling=100, timeout=60000)
        assert page.evaluate('me().pack.plank') == 1003
        switch(page, 'survival')
        assert page.locator('#adminSupply').is_hidden()
        assert page.evaluate('me().pack.wood===7&&!G.cell(state,17,14).structure&&G.packLimit(state,me())===600')
        switch(page, 'admin')
        assert page.evaluate('me().pack.plank===1003&&G.cell(state,17,14).structure==="woodtable"&&G.cell(state,18,13).structure==="stonewall"')
        page.locator('#saveBtn').click()
        page.reload(wait_until='domcontentloaded')
        ready(page)
        assert page.locator('#localModeSelect').input_value() == 'survival'
        assert page.evaluate('me().pack.wood') == 7
        choose(page, 'admin')
        assert page.evaluate('me().pack.plank===1003&&G.cell(state,17,14).structure==="woodtable"')
        # A normal save remains intact and the admin marker is never written to it.
        assert page.evaluate('JSON.parse(localStorage.getItem(SAVE)).players.local.pack.wood===7&&!JSON.parse(localStorage.getItem(SAVE)).adminSandbox')
        assert page.evaluate('JSON.parse(localStorage.getItem(ADMIN_SAVE)).adminSandbox===true')
        # Online URL must hide the selector before joining any server.
        page.goto(URL + '&online=1', wait_until='domcontentloaded')
        page.wait_for_function('typeof view!=="undefined"&&!!view&&document.getElementById("loading").hidden&&document.getElementById("localModeChoice").hidden', polling=100, timeout=60000)
        assert page.locator('#localModeChoice').is_hidden()
        assert page.locator('#localModeBtn').is_hidden()
        assert page.locator('#adminSupply').is_hidden()
        assert page.evaluate('switchLocalMode("admin")===false')
        assert not errors, errors
        assert not [r for r in requests if r.startswith(('http:', 'https:'))], requests
        print('PASS '+backend+': real terrain mouse click, placement grid, blocked tile feedback, timed FIFO, restock, separate persistent saves, LAN disabled, offline.', flush=True)
        browser.close()


if __name__ == '__main__':
    run()
