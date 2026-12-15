"""Exercise the actual in-game switches, saves, world creation and renderer replacement."""
from pathlib import Path
from playwright.sync_api import sync_playwright

with sync_playwright() as pw:
    browser = pw.chromium.launch(executable_path='/usr/bin/chromium', args=['--no-sandbox','--use-angle=swiftshader','--enable-unsafe-swiftshader'])
    page = browser.new_page(viewport={'width':1280,'height':800},offline=True)
    page.set_default_timeout(12000)
    page.route('https://game.invalid/**',lambda r:r.fulfill(path=Path(__file__).parent/'Dzikie_Ziemie.html',content_type='text/html'))
    errors=[]
    page.on('pageerror',lambda err:errors.append(str(err)))
    page.goto('https://game.invalid/?cpu=1')
    page.fill('#name','Bór')
    page.click('#joinBtn')
    page.evaluate('window.hero=me();me().pack.wood=8')
    page.click('#adminBtn')
    page.click('#toggleAdmin')
    assert page.evaluate('me()===hero&&me().name==="Bór"&&G.admin(state,hero)&&me().pack.wood===1000')
    page.fill('#adminClock','23:30')
    page.select_option('#adminSpeed','0')
    page.select_option('#adminWeather','rain')
    page.click('#field section .gold')
    assert page.evaluate('G.clock(state)==="23:30"&&state.weather==="rain"&&save(true)&&JSON.parse(localStorage.getItem(SAVE)).players.local.pack.wood===8')
    page.click('#adminBtn')
    page.click('#toggleAdmin')
    assert page.evaluate('me()===hero&&me().pack.wood===8&&!G.admin(state,hero)')
    for q in ['lite','high','native','cpu']:
        page.evaluate("Field.open('video')")
        page.select_option('#pref-quality',q)
        page.click('#applyVideo')
        page.wait_for_function('!Field.active()')
        page.wait_for_function('canvas.width>0&&me()===hero&&document.querySelector("#game")===canvas')
        assert page.evaluate('JSON.parse(localStorage.getItem("dz-field-v1")).cfg.quality')==q
        assert page.evaluate({'lite':'view.lite','high':'view.high','native':'view instanceof NativeGPU','cpu':'view instanceof NativeCPU'}[q])
        print(q,page.evaluate('[view.backend,canvas.width]'),flush=True)
    page.evaluate("Field.open('save')")
    page.get_by_text('Nowa gra',exact=True).click()
    page.get_by_text('Potwierdź',exact=True).click()
    page.wait_for_selector('#joinModal',state='visible')
    assert page.evaluate('state.seed>0&&me()!==hero&&me().pack.wood===0&&JSON.parse(localStorage.getItem(SAVE+".1")).players.local.pack.wood===8')
    page.click('#joinBtn')
    seed=page.evaluate('state.seed')
    page.reload()
    page.wait_for_function('typeof state!=="undefined"&&!!state')
    assert page.evaluate('state.seed')==seed
    assert not errors,errors
    print('PASS solo admin, weather, renderer replacement, new game and backup')
    browser.close()
