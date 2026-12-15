"""Offline placement on all renderers. Simulate only the animation clock."""
from pathlib import Path
from playwright.sync_api import sync_playwright

ROOT = Path(__file__).parent


def exercise(browser, quality):
    """Project actual tiles, check a rejected placement and confirm a rotated wall."""
    p = browser.new_page(viewport={'width': 1100, 'height': 720}, offline=True)
    errors = []
    p.on('pageerror', lambda e: errors.append(str(e)))
    p.route('https://game.invalid/**', lambda r: r.fulfill(
        path=ROOT/'Dzikie_Ziemie.html', content_type='text/html'))
    p.add_init_script('window.requestAnimationFrame=()=>0')
    p.goto('https://game.invalid/?'+quality+'=1',wait_until='domcontentloaded')
    p.wait_for_function('typeof view!=="undefined"&&!!me()',polling=100,timeout=90000)
    p.locator('#localModeSelect').select_option('admin')
    p.locator('#joinBtn').click()
    p.keyboard.press('b')
    p.locator('#side [data-mode=build][data-item=wall]').first.click()
    p.evaluate('window.before=JSON.stringify(state)')
    for x in [15,18]:
        point = p.evaluate('x=>{view.camera(me());return view.project([x,height(x,13)+.03,13])}',x)
        p.mouse.move(point['x'],point['y'])
        p.evaluate('view.dirty=true;frame(200)')
        plan = p.evaluate('renderTarget()?.plan')
        assert plan and plan['x']==x and plan['y']==13 and bool(plan['error'])==(x==15),plan
        assert p.evaluate('before===JSON.stringify(state)')
        assert p.evaluate('!view.gl||view.gl.getError()===0')
        if x==15:
            p.mouse.click(point['x'],point['y'])
            assert p.evaluate('before===JSON.stringify(state)')
    if quality=='lite':
        p.evaluate("$('notice').hidden=true")
        p.screenshot(path='nature-preview.png')
    p.keyboard.press('r')
    assert p.evaluate('renderTarget().plan.cell.rot===1')
    p.mouse.click(point['x'],point['y'])
    assert p.evaluate("G.cell(state,18,13).structure==='wall'&&G.cell(state,18,13).rot===1")
    assert p.evaluate('!!renderTarget().plan.error')
    p.keyboard.press('0')
    assert p.evaluate('!renderTarget()?.plan')
    assert not errors,errors
    print('PASS placement',p.evaluate('view.backend'),flush=True)
    p.close()


if __name__=='__main__':
    with sync_playwright() as pw:
        browser=pw.chromium.launch(executable_path='/usr/bin/chromium',
            args=['--no-sandbox','--enable-unsafe-swiftshader','--use-angle=swiftshader'])
        for quality in ['cpu','native','lite']:
            exercise(browser,quality)
        browser.close()
