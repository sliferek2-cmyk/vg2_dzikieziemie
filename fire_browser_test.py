"""Test fire station actions and pickup through real game controls."""
from pathlib import Path
from playwright.sync_api import sync_playwright

with sync_playwright() as pw:
    browser=pw.chromium.launch(executable_path='/usr/bin/chromium', args=['--no-sandbox'])
    p=browser.new_page(viewport={'width':1280,'height':800},offline=True)
    p.route('https://game.invalid/**',lambda r:r.fulfill(path=Path(__file__).parent/'Dzikie_Ziemie.html',content_type='text/html'))
    p.add_init_script('window.requestAnimationFrame=()=>0')
    errors=[]
    p.on('pageerror',lambda e: errors.append(str(e)))
    p.goto('https://game.invalid/?cpu=1')
    p.click('#joinBtn')
    p.evaluate("G.toggleAdmin(state,true);refresh(true)")
    p.keyboard.press('b')
    p.click('#side [data-mode=build][data-item=oven]')
    p.keyboard.press('b')
    p.click('#adminPlacementGrid [data-place-x="17"][data-place-y="14"]')
    p.keyboard.press('Escape')
    p.keyboard.press('e')
    p.click('[data-op=fuel]')
    p.click('[data-op=ignite]')
    p.click('[data-op=produce][data-recipe=roast]')
    assert p.evaluate("G.cell(state,17,14).fire.job.recipe==='roast'")
    p.keyboard.press('Escape')
    p.evaluate('me().x=19;for(let i=0;i<42;i++)G.tick(state,.5);me().x=17;refresh(true)')
    assert p.evaluate('G.cell(state,17,14).products.food===2')
    p.keyboard.press('e')
    before=p.evaluate('me().pack.food')
    p.click('[data-p-action=take][data-item=food]')
    assert p.evaluate('me().pack.food')==before+2
    assert not errors,errors
    browser.close()
    print('PASS oven, ignition, background heating, food pickup')
