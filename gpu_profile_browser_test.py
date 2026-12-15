"""Exercise the Ultra render path under SwiftShader with a simulated adapter string."""
from pathlib import Path
from playwright.sync_api import sync_playwright

with sync_playwright() as pw:
    browser = pw.chromium.launch(executable_path='/usr/bin/chromium', args=[
        '--no-sandbox', '--enable-unsafe-swiftshader', '--use-angle=swiftshader'])
    page = browser.new_page(viewport={'width': 960, 'height': 640}, offline=True)
    errors = []
    page.on('pageerror', lambda e: errors.append(str(e)))
    page.on('console', lambda m: errors.append(m.text) if m.type == 'error' else None)
    page.route('https://game.invalid/**', lambda r: r.fulfill(
        path=Path(__file__).with_name('Dzikie_Ziemie.html'), content_type='text/html'))
    page.add_init_script("""window.requestAnimationFrame=()=>0;
      const orig=WebGL2RenderingContext.prototype.getParameter;
      WebGL2RenderingContext.prototype.getParameter=function(id){
        if(id===0x9246)return 'TEST NVIDIA GeForce RTX 4060';
        return orig.call(this,id);
      };""")
    page.goto('https://game.invalid/',wait_until='domcontentloaded')
    page.wait_for_function('typeof view!=="undefined"&&!!me()',polling=100,timeout=90000)
    page.locator('#joinBtn').click()
    page.evaluate("view.firstPitch=-.08;frame(performance.now())")
    stats = page.evaluate("""[view.profile,canvas.width,canvas.height,view.visibleTriangles,
      view.gl.getError(),view.sun.shadow.map.width,view.gl.getContextAttributes().powerPreference]""")
    print(stats,flush=True)
    assert stats[0]['ultra'] and stats[1:3]==[1200,800] and stats[3]>1000
    assert stats[4:]==[0,3072,'high-performance']
    page.screenshot(path='gpu-ultra.png')
    page.evaluate("Field.open('video')")
    assert 'RTX 4060' in page.locator('#field section section p').last.inner_text()
    assert not errors, errors
    browser.close()
