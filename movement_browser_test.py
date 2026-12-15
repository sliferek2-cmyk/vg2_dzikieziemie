"""Drive real keyboard events and a deterministic frame clock on a natural boulder."""
from pathlib import Path
from playwright.sync_api import sync_playwright

with sync_playwright() as pw:
    browser = pw.chromium.launch(executable_path='/usr/bin/chromium', args=['--no-sandbox','--enable-unsafe-swiftshader','--use-angle=swiftshader'])
    for renderer in ['cpu','native','lite']:
        page=browser.new_page(viewport={'width':960,'height':640},offline=True)
        page.route('https://game.invalid/**',lambda r:r.fulfill(path=Path(__file__).parent/'Dzikie_Ziemie.html',content_type='text/html'))
        page.add_init_script('window.requestAnimationFrame=()=>0')
        errors=[]
        page.on('pageerror',lambda e: errors.append(str(e)))
        page.goto('https://game.invalid/?'+renderer+'=1',wait_until='domcontentloaded')
        page.click('#joinBtn',timeout=90000)
        page.evaluate("me().x=20;me().y=15;view.yaw=0;setCamera('third');lastFrame=1000")
        page.keyboard.down('d')
        page.keyboard.press('Space')
        page.evaluate('frame(1100)')
        assert page.evaluate('Math.abs(me().x-20.25)<.00001&&me().lift>0&&me().walking')
        page.evaluate('frame(1400)')
        page.keyboard.up('d')
        page.evaluate('frame(1700);refresh(true)')
        assert page.evaluate("me().onRock&&Math.abs(me().x-21)<.001&&!me().walking&&$('poseInfo').textContent==='Na głazie'")
        page.evaluate("setCamera('first');frame(1800)")
        assert page.evaluate('view.camera(me()).eye[1]>height(21,15)+1.3')
        page.keyboard.down('a')
        page.evaluate('frame(2200)')
        page.keyboard.up('a')
        page.evaluate('frame(2600)')
        assert page.evaluate('!me().onRock&&me().lift===0&&Math.abs(me().x-20)<.001')
        page.keyboard.down('w')
        page.keyboard.down('a')
        page.evaluate('frame(2700)')
        assert page.evaluate('me().x<20&&me().y<15&&Math.abs(Math.hypot(me().x-20,me().y-15)-.25)<.001')
        assert not errors,errors
        print('PASS',renderer,'fractional motion, jump, landing, camera height, descent, diagonal',flush=True)
        page.close()
    browser.close()
