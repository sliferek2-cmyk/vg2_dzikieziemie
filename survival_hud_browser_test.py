"""Real offline Chromium HUD regression, using the existing game and renderers."""
from pathlib import Path
from manual_test_helpers import walk_to
from playwright.sync_api import sync_playwright

ROOT = Path(__file__).parent
SHIM = """<script>window.requestAnimationFrame=()=>0;
Object.defineProperty(window,'localStorage',{configurable:true,value:{store:{},getItem(k){return this.store[k]??null},setItem(k,v){this.store[k]=String(v)}}});</script>"""


def exercise(browser, width, height, cpu):
    """Check layout, input isolation, real quest/tool flow and hover-independent actor geometry."""
    page = browser.new_page(viewport={'width': width, 'height': height}, offline=True)
    errors, requests = [], []
    page.on('pageerror', lambda e: errors.append(str(e)))
    page.on('request', lambda r: requests.append(r.url))
    page.set_default_timeout(120000)
    html = (ROOT / 'Dzikie_Ziemie_Native.html').read_text(encoding='utf-8')
    if cpu:
        html = html.replace("!new URLSearchParams(location.search).has('cpu')", 'false', 1)
    page.set_content(html.replace('<head>', '<head>' + SHIM, 1))
    page.locator('#joinBtn').click()
    panel, game = page.locator('#gamePanel'), page.locator('#game')
    assert panel.is_hidden()
    assert page.locator('#questSummary').is_visible()
    assert page.locator('#hotbar button[data-item="axe"]').is_disabled()
    assert page.locator('#hotbar button[data-item="axe"] svg').count() == 0
    assert page.locator('#resources').is_hidden()
    bounds = game.bounding_box()
    assert bounds == {'x': 0, 'y': 0, 'width': width, 'height': height}, bounds
    page.evaluate("view.dirty=true;view.draw(state,playerId,null,heading,state.time,null)")
    assert page.evaluate("view.visibleTriangles>100")
    assert page.evaluate("(()=>{const a=nativeActors(state,playerId,null,heading,0,null,null,'first').a,b=nativeActors(state,playerId,null,heading,0,{x:18,y:13},null,'first').a;return a.length===b.length&&a.every((v,i)=>v===b[i])})()")
    page.evaluate("hover={x:0,y:0};labels();refresh(true)")
    assert page.locator('#labels .target').count() == 0
    if width >= 1000:
        page.screenshot(path=str(ROOT / ('hud-cpu.png' if cpu else 'hud-three.png')))
    page.keyboard.press('j')
    assert panel.is_visible()
    assert page.locator('#side h2').inner_text() == 'Zapomniane przejście'
    assert game.bounding_box() == bounds
    assert page.locator('#panelBtn').get_attribute('aria-expanded') == 'true'
    page.keyboard.down('w')
    assert page.evaluate("!pressed.has('w')")
    page.keyboard.up('w')
    before = page.evaluate('state.time')
    page.evaluate('G.tick(state,.5);refresh(true)')
    assert page.evaluate('state.time') > before
    for key in ['17,12', '18,12']:
        walk_to(page, *map(int, key.split(',')))
        page.locator('[data-quest=visit][data-key="'+key+'"]').click()
        page.evaluate('for(let i=0;i<20;i++)G.tick(state,.1);refresh(true)')
    page.locator('[data-quest=make][data-key=axe]').click()
    assert page.locator('#hotbar button[data-item="axe"]').is_enabled()
    page.keyboard.press('Escape')
    assert panel.is_hidden()
    page.locator('#hotbar button[data-item="axe"]').click()
    assert page.evaluate("me().equipped==='axe'&&mode==='tool'")
    page.keyboard.press('b')
    assert panel.is_visible() and page.locator('#side h2').inner_text() == 'Budowanie'
    page.locator('#side [data-mode=build][data-item=storage]').click()
    assert panel.is_hidden() and page.evaluate("mode==='build'&&item==='storage'")
    assert game.bounding_box() == bounds
    page.keyboard.press('Tab')
    assert panel.is_visible() and page.locator('#side h2').inner_text() == 'Ekwipunek i magazyny'
    assert page.locator('#resources').is_visible()
    page.locator('[data-camera=third]').click()
    assert page.evaluate("view.cameraMode==='third'")
    page.locator('#closePanel').click()
    assert panel.is_hidden()
    page.keyboard.press('c')
    assert page.evaluate("view.cameraMode==='first'")
    page.keyboard.press('0')
    page.evaluate("hover={x:0,y:0};refresh(true);notice('Próba');noticeUntil=1;frame(10)")
    assert page.locator('#notice').is_hidden()
    assert game.bounding_box() == bounds
    page.locator('#panelBtn').click()
    assert panel.is_visible()
    if width >= 1000:
        page.screenshot(path=str(ROOT / ('hud-panel-cpu.png' if cpu else 'hud-panel-three.png')))
    page.locator('#closePanel').click()
    page.locator('#helpBtn').click()
    assert page.locator('#help').is_visible()
    page.locator('#closeHelp').click()
    assert page.locator('#help').is_hidden()
    assert not errors, errors
    assert not [r for r in requests if r.startswith(('http://','https://'))], requests
    print(f'PASS: {width}x{height}, {page.evaluate("view.backend")}, full canvas, panel, controls, quest, equipment, no world outline and offline', flush=True)
    page.close()


def run():
    """Exercise native CPU and software WebGL Three.js at desktop and compact sizes."""
    with sync_playwright() as pw:
        browser = pw.chromium.launch(executable_path='/usr/bin/chromium',
            args=['--no-sandbox','--disable-dev-shm-usage','--enable-unsafe-swiftshader','--use-angle=swiftshader'])
        for width, height, cpu in [(1440,900,True),(390,844,True),(1440,900,False)]:
            exercise(browser,width,height,cpu)
        browser.close()


if __name__ == '__main__':
    run()
