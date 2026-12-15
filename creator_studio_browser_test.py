"""Capture actual creator screens and test real controls in offline Chromium."""
import os
from pathlib import Path
from playwright.sync_api import sync_playwright

ROOT = Path(__file__).parent
OUTPUT = ROOT / "creator-preview"


def run():
    """Exercise all camera modes, appearance actions, saved state and responsive layout."""
    OUTPUT.mkdir(exist_ok=True)
    with sync_playwright() as pw:
        browser = pw.chromium.launch(args=["--no-sandbox", "--disable-dev-shm-usage"])
        context = browser.new_context(offline=True, viewport={"width": 1440, "height": 900}, device_scale_factor=1)
        page = context.new_page()
        page.add_init_script("window.requestAnimationFrame=()=>0")
        errors, requests = [], []
        page.on("pageerror", lambda e: errors.append(str(e)))
        page.on("request", lambda r: requests.append(r.url))
        page.goto((ROOT / "Dzikie_Ziemie_Native.html").as_uri() + "?cpu=1", wait_until="domcontentloaded")
        page.wait_for_function("typeof view!=='undefined' && view && !!me() && !document.getElementById('joinModal').hidden", polling=100, timeout=60000)
        canvas = page.locator("#portrait")
        assert page.locator("#creatorBody").get_attribute("aria-pressed") == "true"
        assert canvas.evaluate("(c)=>{let a=c.getContext('2d').getImageData(0,0,c.width,c.height).data;let y0=c.height,y1=0;for(let y=0;y<c.height;y++)for(let x=0;x<c.width;x++)if(a[(y*c.width+x)*4+3]){y0=Math.min(y0,y);y1=Math.max(y1,y)}return y0>10&&y1<c.height-10&&y1-y0>c.height*.65}")
        page.screenshot(path=str(OUTPUT / "01-sylwetka.png"))
        body = canvas.evaluate("(c)=>c.toDataURL()")
        page.locator("#creatorFace").click()
        assert page.locator("#creatorFace").get_attribute("aria-pressed") == "true"
        assert body != canvas.evaluate("(c)=>c.toDataURL()")
        page.screenshot(path=str(OUTPUT / "02-twarz.png"))
        rect = canvas.bounding_box()
        page.mouse.move(rect["x"]+rect["width"]/2, rect["y"]+rect["height"]/2)
        page.mouse.down()
        page.mouse.move(rect["x"]+rect["width"]/2+90,rect["y"]+rect["height"]/2,steps=6)
        page.mouse.up()
        assert int(page.locator("#rotate").input_value()) == 72
        canvas.focus()
        page.keyboard.press("ArrowRight")
        assert int(page.locator("#rotate").input_value()) == 87
        page.keyboard.press("Home")
        assert int(page.locator("#rotate").input_value()) == 0
        baseline = page.evaluate("chosenLook()")
        # Orthogonal presets must alter the real pixels, not just a label.
        page.locator("#creatorBody").click()
        frames = []
        for button, angle in [("creatorFront", 0), ("creatorProfile", 90), ("creatorBack", 180)]:
            page.locator("#"+button).click()
            assert int(page.locator("#rotate").input_value()) == angle
            assert page.locator("#"+button).get_attribute("aria-pressed") == "true"
            assert page.evaluate("chosenLook()") == baseline
            frames.append(canvas.evaluate("(c)=>c.toDataURL()"))
        assert len(set(frames)) == 3
        page.locator("#creatorFront").click()
        page.evaluate("Math.random=()=>.999")
        page.locator("#creatorRandom").click()
        assert page.evaluate("Object.entries(chosenLook()).every(([k,i])=>i===G.LOOK[k].length-1)")
        page.locator("#creatorReset").click()
        assert page.evaluate("chosenLook()") == baseline
        page.locator("#creatorBody").click()
        page.set_viewport_size({"width": 960, "height": 540})
        assert page.locator("#joinBtn").is_visible()
        assert page.locator("#joinBtn").evaluate("(e)=>e.getBoundingClientRect().bottom<=innerHeight")
        page.screenshot(path=str(OUTPUT / "03-maly-ekran.png"))
        page.set_viewport_size({"width": 390, "height": 844})
        page.locator("#joinBtn").scroll_into_view_if_needed()
        assert page.locator("#joinBtn").is_visible()
        assert page.evaluate("document.getElementById('joinModal').scrollWidth<=innerWidth+1")
        page.locator("#name").fill("Jodła")
        page.locator('select[aria-label="Fryzura"]').select_option(label="Kok")
        page.locator('button[aria-label="Odcień skóry 4"]').click()
        page.locator("#joinBtn").click()
        assert page.evaluate("me().name==='Jodła' && me().look.style===2 && me().look.skin===3")
        saved = page.evaluate("JSON.stringify(me().look)")
        # Reopening must restore the committed look. Unsaved preview choices are not a save.
        page.set_viewport_size({"width": 1440, "height": 900})
        page.locator("#localModeBtn").click()
        assert page.evaluate("JSON.stringify(chosenLook())===JSON.stringify(me().look)")
        page.locator("select[aria-label='Fryzura']").select_option(index=0)
        assert page.evaluate("JSON.stringify(me().look)") == saved
        page.locator("#creatorReset").click()
        assert page.evaluate("JSON.stringify(chosenLook())") == saved
        page.locator("#joinBtn").click()
        assert page.evaluate("JSON.stringify(me().look)") == saved
        assert not errors, errors
        assert not [r for r in requests if r.startswith(("http://","https://"))], requests
        context.close()
        browser.close()
        print("PASS: body and face framing, pointer and keyboard rotation, random/reset, small screens, saved appearance, offline")


if __name__ == "__main__":
    run()
