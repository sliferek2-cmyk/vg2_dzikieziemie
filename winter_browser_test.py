"""Exercise real admin weather controls and snow rendering on all backends."""
from pathlib import Path
from playwright.sync_api import sync_playwright

with sync_playwright() as pw:
    browser = pw.chromium.launch(executable_path='/usr/bin/chromium', args=['--no-sandbox','--use-angle=swiftshader','--enable-unsafe-swiftshader'])
    page = browser.new_page(viewport={'width':1280,'height':800},offline=True)
    page.set_default_timeout(75000)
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
    page.fill('#adminClock','12:00')
    page.select_option('#adminSpeed','0')
    page.select_option('#adminWeather','snow')
    assert page.input_value('#adminSeason')=='winter'
    page.click('#field section .gold')
    for q in ['cpu','native','lite','high']:
        if q!='cpu':
            page.evaluate("Field.open('video')")
            page.select_option('#pref-quality',q)
            page.click('#applyVideo')
            page.wait_for_function('!Field.active()')
        page.wait_for_function('view.terrainClimateKey?.startsWith("winter:1:")&&document.querySelector("#worldinfo").innerText.includes("Śnieg")')
        page.wait_for_function("view.streams ? view.streams.get(13)?.visible : view.actors?.tags.includes(13)")
        assert page.evaluate('me()===hero&&G.clock(state)==="12:00"&&G.environment(state,17,13).frozen')
        print('PASS snow',q,page.evaluate('view.backend'),flush=True)
    page.click('#adminBtn')
    page.select_option('#adminSeason','spring')
    page.select_option('#adminWeather','auto')
    page.click('#field section .gold')
    page.wait_for_function('view.terrainClimateKey?.startsWith("spring:")&&!view.streams.get(13)?.visible')
    assert not errors,errors
    browser.close()
