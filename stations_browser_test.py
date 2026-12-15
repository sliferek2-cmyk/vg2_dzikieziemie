"""Build and use each workstation in solo through the real keyboard and UI."""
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
    p.keyboard.press('b')
    p.click('#side [data-item=wall]')
    p.keyboard.press('Escape')
    assert p.evaluate("mode==='interact'&&!Field.active()&&!renderTarget()")
    p.keyboard.press('Escape')
    assert p.evaluate('Field.active()')
    p.keyboard.press('Escape')
    for kind,recipe,output in [('woodtable','boards','plank'),('stonetable','blocks','stoneblock'),
                               ('furnace','copper-ingot','copper_ingot'),('waterfilter','purify','clean_water'),
                               ('foodtable','fillet','fillet'),('workshop',None,'tool'),('well','fill',None),('pen',None,None)]:
        p.evaluate("startLocal(true);G.toggleAdmin(state,true);refresh(true)")
        p.keyboard.press('b')
        p.click('#side [data-mode=build][data-item='+kind+']')
        p.keyboard.press('b')
        p.click('#adminPlacementGrid [data-place-x="17"][data-place-y="14"]')
        assert p.evaluate('G.cell(state,17,14).structure')==kind
        p.keyboard.press('Escape')
        assert p.evaluate("!Field.active()&&mode==='interact'&&$('gamePanel').hidden")
        assert p.locator('#stationAction').is_visible()
        p.evaluate("setCamera('first');hover=null")
        p.keyboard.press('e')
        assert p.locator('#processingModal').is_visible(),kind
        if output:
            before=p.evaluate('k=>me().pack[k]',output)
        if recipe:
            p.locator('[data-p-action=make][data-recipe="'+recipe+'"]').first.click()
            assert p.evaluate('G.Processing.orders(me()).length')==1
            p.evaluate('for(let i=0;i<40&&G.Processing.orders(me()).length;i++)G.tick(state,.5)')
            assert not p.evaluate('G.Processing.orders(me()).length')
            if kind=='well':
                assert p.evaluate('me().bucket')==3
        elif kind=='workshop':
            p.click('[data-p-action=workshop]')
            p.click('[data-p-action=order]')
            assert p.evaluate('state.orders')==1
        else:
            p.click('[data-p-action=pen-interact]')
            assert p.evaluate('G.cell(state,17,14).pen.feed')>0
        if output:
            p.evaluate('refreshProcessing()')
            assert p.locator('.proc-output>div>*').count()==10
            assert p.evaluate('k=>me().pack[k]',output)==before
            p.click('[data-p-action=take][data-item="'+output+'"]')
            assert p.evaluate('k=>me().pack[k]',output)>before
        p.keyboard.press('Escape')
        print('PASS',kind,flush=True)
    assert not errors,errors
    browser.close()
