"""Verify the original procedural actor, real appearance changes and shared in-game geometry."""
from pathlib import Path
from playwright.sync_api import sync_playwright

ROOT = Path(__file__).parent
OUTPUT = ROOT / "creator-preview"


def run():
    """Capture the actual offline creator and an actual Three.js scene with the same appearance."""
    OUTPUT.mkdir(exist_ok=True)
    with sync_playwright() as pw:
        browser = pw.chromium.launch(args=["--no-sandbox", "--disable-dev-shm-usage", "--use-gl=angle", "--use-angle=swiftshader", "--enable-unsafe-swiftshader"])
        context = browser.new_context(offline=True, viewport={"width":1440,"height":900}, device_scale_factor=1)
        page = context.new_page()
        page.add_init_script("window.requestAnimationFrame=()=>0")
        errors, requests = [], []
        page.on("pageerror", lambda e: errors.append(str(e)))
        page.on("request", lambda r: requests.append(r.url))
        page.goto((ROOT/"Dzikie_Ziemie_Native.html").as_uri()+"?lite=1", wait_until="domcontentloaded", timeout=120000)
        page.wait_for_function("typeof view!=='undefined' && view && !!me() && !document.getElementById('joinModal').hidden", polling=100, timeout=60000)
        assert page.evaluate("typeof VillagerVisual==='undefined' && typeof VillagerPack==='undefined'")
        assert page.evaluate("view.backend.includes('Three.js')"),page.evaluate("view.backend")
        canvas=page.locator("#portrait")
        page.locator("#name").fill("Wędrowiec")
        page.locator('select[aria-label="Zarost"]').select_option(index=0)
        page.locator('select[aria-label="Fryzura"]').select_option(index=1)
        page.locator('button[aria-label="Odcień skóry 2"]').click()
        page.locator('button[aria-label="Włosy 2"]').click()
        page.locator('button[aria-label="Strój 2"]').click()
        page.locator("#creatorBody").click()
        frames=[]
        for i,name in enumerate(["naturalna","smukla","atletyczna","masywna"]):
            page.locator('select[aria-label="Budowa ciała"]').select_option(index=i)
            frames.append(canvas.evaluate("(c)=>c.toDataURL()"))
            page.screenshot(path=str(OUTPUT/f"body-{name}.png"))
        assert len(set(frames))==4
        page.locator('select[aria-label="Budowa ciała"]').select_option(index=2)
        page.locator("#creatorFace").click()
        page.screenshot(path=str(OUTPUT/"face.png"))
        frames=[]
        for i in range(3):
            page.locator('select[aria-label="Twarz"]').select_option(index=i)
            frames.append(canvas.evaluate("(c)=>c.toDataURL()"))
        assert len(set(frames))==3
        page.locator('select[aria-label="Twarz"]').select_option(index=0)
        page.locator("#creatorProfile").click()
        page.screenshot(path=str(OUTPUT/"profile.png"))
        page.locator("#creatorFront").click()
        hair=[]
        for i in range(4):
            page.locator('select[aria-label="Fryzura"]').select_option(index=i)
            hair.append(canvas.evaluate("(c)=>c.toDataURL()"))
        assert len(set(hair))==4
        page.locator('select[aria-label="Fryzura"]').select_option(index=1)
        page.locator("#creatorBody").click()
        chosen=page.evaluate("chosenLook()")
        page.locator("#joinBtn").click()
        assert page.evaluate("me().look")==chosen
        page.evaluate("state.npcs={};state.cells={};view.distance=2.2;view.pitch=.08;setCamera('front');heading=Math.PI;state.time=1200;state.weather='sun';view.draw(state,playerId,'pick',heading,1,null)")
        assert page.evaluate("view.visibleTriangles>1000")
        page.screenshot(path=str(OUTPUT/"game.png"))
        assert page.evaluate("view.gl.getError()===0")
        assert not errors,errors
        assert not [r for r in requests if r.startswith(("http://","https://"))],requests
        print("PASS: actual procedural model, four body builds, face/hair geometry, saved appearance, Three.js gameplay and offline")
        context.close();browser.close()


if __name__=="__main__":
    run()
