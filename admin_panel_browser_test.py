"""Regression: Admin's entire resource catalog must not hide building controls."""
from pathlib import Path
import sys
from playwright.sync_api import sync_playwright

ROOT = Path(__file__).parent
SIZES = [(1920,1080),(1440,900),(1280,720),(1366,600),(960,540),(800,450),(390,844)]


def open_admin(browser, html, width, height):
    """Start the actual offline page with deterministic manual simulation ticks."""
    page = browser.new_page(viewport={'width': width, 'height': height}, offline=True)
    errors = []
    page.on('pageerror', lambda error: errors.append(str(error)))
    shim = """<script>window.requestAnimationFrame=()=>0;
    window.desktopGame={api:async()=>{},home:()=>{}};
    Object.defineProperty(window,'localStorage',{configurable:true,value:{store:{},
    getItem(k){return this.store[k]??null},setItem(k,v){this.store[k]=String(v)}}});</script>"""
    html = html.replace("!new URLSearchParams(location.search).has('cpu')", 'false', 1)
    page.set_content(html.replace('<head>', '<head>' + shim, 1), wait_until='domcontentloaded')
    page.wait_for_function('typeof view!=="undefined"&&!!me()')
    page.locator('#localModeSelect').select_option('admin')
    page.locator('#joinBtn').click()
    assert page.evaluate('G.admin(state,me())')
    assert page.evaluate('Object.keys(G.L.WEIGHTS).every(k=>me().pack[k]===1000)')
    return page, errors


def layout(page):
    """Measure actual clipping, not Playwright's visibility flag."""
    return page.evaluate("""()=>{const p=$('gamePanel'),r=$('resources'),s=$('side');
        const pr=p.getBoundingClientRect(),rr=r.getBoundingClientRect(),sr=s.getBoundingClientRect();
        return {panelTop:pr.top,panelBottom:pr.bottom,resourcesHeight:rr.height,
                resourcesCount:r.children.length,sideTop:sr.top,sideBottom:sr.bottom,
                sideHeight:sr.height,panelScroll:p.scrollTop,resourcesScroll:r.scrollTop,
                sideScroll:s.scrollTop};}""")


def assert_layout(page):
    """Require both scroll regions to fit in the panel without hidden ancestor scrolling."""
    m=layout(page)
    assert m['resourcesCount'] >= 70, m
    assert m['resourcesHeight'] <= 129, m
    assert m['sideHeight'] >= 100, m
    assert m['panelTop'] <= m['sideTop'] < m['sideBottom'] <= m['panelBottom'] + 1, m
    assert m['panelScroll'] == 0, m
    return m


def click_visible(page, selector):
    """Use actual mouse hit-testing and wheel scrolling inside the content area only."""
    for _ in range(12):
        point = page.evaluate("""selector=>{const el=document.querySelector(selector);if(!el)return null;
            const r=el.getBoundingClientRect(),s=$('side').getBoundingClientRect();
            const x=r.left+r.width/2,y=r.top+r.height/2;
            const hit=document.elementFromPoint(x,y);
            return {x,y,sideX:s.left+s.width/2,sideY:s.top+s.height/2,
                    clickable:!!hit&&el.contains(hit)&&!el.disabled,
                    delta:y<s.top?-180:180};}""",selector)
        assert point, selector
        if point['clickable']:
            page.mouse.click(point['x'],point['y'])
            return
        page.mouse.move(point['sideX'],point['sideY'])
        page.mouse.wheel(0,point['delta'])
        page.wait_for_timeout(120)
    raise AssertionError('No user-clickable button: '+selector)


def exercise(browser, html, width, height):
    """Choose a building and place it with real mouse input at each window size."""
    page,errors=open_admin(browser,html,width,height)
    try:
        page.keyboard.press('c')
        page.keyboard.press('c')
        assert page.evaluate('view.cameraMode==="third"&&view.pitch<.65')
        page.keyboard.press('b')
        first=assert_layout(page)
        # Scroll supplies; refreshing the HUD must not move or clip the controls below.
        resources=page.locator('#resources').bounding_box()
        page.mouse.move(resources['x']+resources['width']/2,resources['y']+resources['height']/2)
        page.mouse.wheel(0,300)
        page.wait_for_function("$('resources').scrollTop>0", polling=50, timeout=3000)
        before=layout(page)
        page.evaluate('refresh(true)')
        after=assert_layout(page)
        assert after['resourcesScroll']==before['resourcesScroll'] and after['sideScroll']==before['sideScroll'], (before,after)
        click_visible(page,'#side [data-mode=build][data-item=woodtable]')
        assert page.evaluate("mode==='build'&&item==='woodtable'&&view.cameraMode==='third'&&view.pitch===.65&&view.distance===5.2&&$('gamePanel').hidden")
        page.keyboard.press('b')
        assert_layout(page)
        tile='#adminPlacementGrid [data-place-x="17"][data-place-y="14"]'
        assert 'free' in page.locator(tile).get_attribute('class')
        click_visible(page,tile)
        assert page.evaluate('!me().pending&&!me().path.length')
        page.evaluate('for(let i=0;i<200&&(me().pending||me().path.length);i++)G.tick(state,.1);refresh(true)')
        assert page.evaluate('G.cell(state,17,14).structure==="woodtable"&&me().pack.wood===997&&!me().lastError')
        assert_layout(page)
        assert not errors, errors
        print(f'PASS {width}x{height}: {first["resourcesCount"]} resource stacks, {first["resourcesHeight"]:.0f}px summary, {first["sideHeight"]:.0f}px usable build panel; real wheel and mouse construction.',flush=True)
    finally:
        page.close()


def run():
    """Run the regression on the generated game or an explicitly supplied local page."""
    html=Path(sys.argv[1] if len(sys.argv)>1 else ROOT/'Dzikie_Ziemie_Native.html').read_text(encoding='utf-8')
    with sync_playwright() as pw:
        browser=pw.chromium.launch(executable_path='/usr/bin/chromium',args=['--no-sandbox','--disable-dev-shm-usage'])
        for width,height in SIZES:
            exercise(browser,html,width,height)
        browser.close()


if __name__=='__main__':
    run()
