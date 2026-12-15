"""Verify the combined creator and the genuine CC0 rig; capture real browser screenshots."""
from pathlib import Path
from playwright.sync_api import sync_playwright

ROOT = Path(__file__).parent
OUTPUT = ROOT / "creator-preview"


def run():
    """Render the actual offline GLB, inspect camera and fixed-model capability."""
    OUTPUT.mkdir(exist_ok=True)
    with sync_playwright() as pw:
        browser = pw.chromium.launch(args=["--no-sandbox", "--disable-dev-shm-usage", "--use-gl=angle", "--use-angle=swiftshader", "--enable-unsafe-swiftshader"])
        context = browser.new_context(offline=True, viewport={"width": 1440, "height": 900}, device_scale_factor=1)
        page = context.new_page()
        page.add_init_script("window.requestAnimationFrame=()=>0")
        errors, requests = [], []
        page.on("pageerror", lambda e: errors.append(str(e)))
        page.on("request", lambda r: requests.append(r.url))
        page.goto((ROOT / "Dzikie_Ziemie_Native.html").as_uri() + "?lite=1", wait_until="domcontentloaded", timeout=120000)
        page.wait_for_function("typeof view!=='undefined' && view?.villagers?.ready && view.villagers.portraitEntry && !document.getElementById('joinModal').hidden", timeout=120000)
        assert page.evaluate("view.villagers.triangles>1000&&view.villagers.skins>0&&view.villagers.textures>0")
        assert page.locator("#creatorModelNote").is_visible()
        assert page.locator("#options").is_hidden()
        assert page.locator("#creatorRandom").is_disabled()
        canvas = page.locator("#portrait")
        first = canvas.evaluate("(c)=>c.toDataURL()")
        assert canvas.evaluate("(c)=>c.getContext('2d').getImageData(260,300,1,1).data[3]>0")
        page.screenshot(path=str(OUTPUT / "medieval-villager-sylwetka.png"))
        page.locator("#creatorFace").click()
        assert first != canvas.evaluate("(c)=>c.toDataURL()")
        page.screenshot(path=str(OUTPUT / "medieval-villager-twarz.png"))
        page.locator("#rotate").evaluate("(e)=>{e.value='-35';e.dispatchEvent(new Event('input',{bubbles:true}));}")
        page.screenshot(path=str(OUTPUT / "medieval-villager-profil.png"))
        page.locator("#creatorBody").click()
        page.set_viewport_size({"width": 960, "height": 540})
        assert page.locator("#joinBtn").evaluate("(e)=>e.getBoundingClientRect().bottom<=innerHeight")
        page.screenshot(path=str(OUTPUT / "medieval-villager-maly-ekran.png"))
        page.locator("#name").fill("Wędrowiec")
        page.locator("#joinBtn").click()
        assert page.evaluate("me().name==='Wędrowiec' && document.getElementById('joinModal').hidden")
        assert not errors, errors
        assert not [r for r in requests if r.startswith(("http://","https://"))], requests
        context.close()
        browser.close()
        print("PASS: genuine GLB, body/face cameras, fixed-look controls, rotation, responsive layout, offline")


if __name__ == "__main__":
    run()
