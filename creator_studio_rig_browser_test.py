"""Verify every visible customizer on the authentic CC0 rig, including tool proportions."""
from pathlib import Path
from playwright.sync_api import sync_playwright

ROOT = Path(__file__).parent
OUTPUT = ROOT / "creator-preview"


def run():
    """Compare actual rendered frames, verify saved look, and capture all real tools."""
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
        page.wait_for_function("typeof view!=='undefined' && view?.villagers?.ready && view.villagers.portraitEntry && !document.getElementById('joinModal').hidden", timeout=120000, polling=100)
        info = page.evaluate("()=>({triangles:view.villagers.triangles,masks:view.villagers.design.counts,skin:view.villagers.skins})")
        assert info["triangles"] > 1000 and info["skin"] > 0 and min(info["masks"]) > 100, info
        canvas = page.locator("#portrait")

        def frame():
            """Hash the actual 2D copy of the Three.js canvas."""
            return canvas.evaluate("(c)=>c.toDataURL()")

        def change(selector, option):
            """Change a visible selector and demand different real rendered pixels."""
            before=frame()
            page.locator(selector).select_option(str(option))
            assert before != frame(), selector

        def swatch(label, n):
            """Choose a palette swatch and verify visible pixel changes."""
            before=frame()
            page.locator(f'button[aria-label="{label} {n}"]').click()
            assert before != frame(), label

        assert page.locator("#options").is_visible()
        assert page.locator("#creatorRandom").is_enabled()
        page.locator("#name").fill("Aldren")
        assert page.locator("#creatorIdentity").inner_text() == "Aldren"
        page.locator("#creatorBody").click()
        page.locator('select[aria-label="Budowa ciała"]').select_option("0")
        page.screenshot(path=str(OUTPUT / "01-naturalna-sylwetka.png"))
        change('select[aria-label="Budowa ciała"]',3)
        page.screenshot(path=str(OUTPUT / "02-masywna-sylwetka.png"))
        change('select[aria-label="Budowa ciała"]',1)
        swatch("Kolor płaszcza",3)
        page.screenshot(path=str(OUTPUT / "03-smukla-sylwetka.png"))
        page.locator('[data-creator-tab="1"]').click()
        page.locator('select[aria-label="Kształt twarzy"]').select_option("0")
        page.screenshot(path=str(OUTPUT / "04-twarz-naturalna.png"))
        change('select[aria-label="Kształt twarzy"]',1)
        change('select[aria-label="Szczęka"]',2)
        change('select[aria-label="Nos"]',2)
        swatch("Odcień skóry",4)
        page.screenshot(path=str(OUTPUT / "05-twarz-rysy.png"))
        page.locator('[data-creator-tab="2"]').click()
        change('select[aria-label="Fryzura"]',1)
        swatch("Kolor włosów",4)
        page.screenshot(path=str(OUTPUT / "05-twarz-krotkie-loki.png"))
        change('select[aria-label="Fryzura"]',2)
        page.screenshot(path=str(OUTPUT / "06-twarz-zaczesane.png"))
        change('select[aria-label="Fryzura"]',3)
        page.screenshot(path=str(OUTPUT / "07-twarz-bujne-loki.png"))
        before=frame()
        page.locator("#rotate").evaluate("(e)=>{e.value='-35';e.dispatchEvent(new Event('input',{bubbles:true}));}")
        assert before!=frame()
        page.screenshot(path=str(OUTPUT / "08-profil.png"))
        assert page.evaluate("view.villagers.portraitEntry.entry.design.key===AvatarDesign.key(chosenLook())")
        chosen=page.evaluate("chosenLook()")
        page.locator("#creatorBody").click()
        page.set_viewport_size({"width":960,"height":540})
        assert page.locator("#joinBtn").evaluate("(e)=>e.getBoundingClientRect().bottom<=innerHeight")
        page.set_viewport_size({"width":1440,"height":900})
        page.locator("#joinBtn").click()
        assert page.evaluate("me().name==='Aldren' && document.getElementById('joinModal').hidden")
        assert page.evaluate("me().look")==chosen
        page.evaluate("state.npcs={};state.cells={};view.distance=2.1;view.pitch=.08;setCamera('front');heading=Math.PI;state.time=600;state.weather='sun'")
        results=page.evaluate("""()=>{
          const a=me(),v=view.villagers;
          view.draw(state,playerId,'pick',heading,1,null);
          const e=v.entries.get(playerId),T=GluszaThree;
          const idle=e.phase==='idle'&&e.idle?.length>0;
          const sameRig=e.design.mesh.isSkinnedMesh;
          const pose=e.model.getObjectByName('RightFoot').getWorldPosition(new T.Vector3());
          const other=e.model.getObjectByName('LeftFoot').getWorldPosition(new T.Vector3());
          const feetDelta=Math.abs(pose.y-other.y);
          const wrist=e.hand.getWorldPosition(new T.Vector3()),grip=e.hand.localToWorld(e.grip.clone()),head=e.model.getObjectByName('Head').getWorldPosition(new T.Vector3());
          const tools={};
          for(const id of ['axe','pick','shovel','hoe','rake','bucket']){
           const mesh=new NativeMesh();v.heldTool(mesh,e,heading,id,a);
           let min=[Infinity,Infinity,Infinity],max=[-Infinity,-Infinity,-Infinity];
           for(let k=0;k<mesh.a.length;k+=9)for(let j=0;j<3;j++){min[j]=Math.min(min[j],mesh.a[k+j]);max[j]=Math.max(max[j],mesh.a[k+j]);}
           tools[id]={span:Math.hypot(...max.map((x,j)=>x-min[j])),top:max[1],head:head.y};
          }
          return {key:e.design.key,expected:AvatarDesign.key(a.look),grip:wrist.distanceTo(grip),tools,idle,sameRig,feetDelta};
        }""")
        assert results["key"]==results["expected"],results
        assert results["grip"]<.14 and results["idle"] and results["sameRig"] and results["feetDelta"]<.065,results
        assert all(t["span"]<.85 and t["top"]<t["head"]+.025 for t in results["tools"].values()),results
        page.screenshot(path=str(OUTPUT / "09-kilof-w-grze.png"))
        page.evaluate("view.draw(state,playerId,'axe',heading,1,null)")
        page.screenshot(path=str(OUTPUT / "10-siekiera-w-grze.png"))
        assert not errors,errors
        assert not [r for r in requests if r.startswith(("http://","https://"))],requests
        print("PASS: real geometry, texture changes, body, face, hair, saved look, tool dimensions, offline",info,results,flush=True)
        context.close();browser.close()


if __name__=="__main__":
    run()
