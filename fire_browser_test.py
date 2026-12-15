"""Exercise actual fire construction, controls, weather and renderers in the portable game."""
from pathlib import Path
import sys
from playwright.sync_api import sync_playwright

ROOT = Path(__file__).parent

def run(gpu=False):
    """Use actual button events and authoritative ticks; no network or renderer mocks."""
    with sync_playwright() as pw:
        args = ['--no-sandbox', '--disable-dev-shm-usage']
        if gpu:
            args += ['--use-gl=angle', '--use-angle=swiftshader', '--enable-unsafe-swiftshader']
        browser = pw.chromium.launch(executable_path='/usr/bin/chromium', args=args)
        page = browser.new_page(viewport={'width': 1200, 'height': 800}, offline=True)
        errors, requests = [], []
        page.on('pageerror', lambda e: errors.append(str(e)))
        page.on('request', lambda r: requests.append(r.url))
        html = (ROOT / 'Dzikie_Ziemie_Native.html').read_text(encoding='utf-8')
        shim = "<script>window.requestAnimationFrame=()=>0;Object.defineProperty(window,'localStorage',{configurable:true,value:{store:{},getItem(k){return this.store[k]??null},setItem(k,v){this.store[k]=String(v)}}});</script>"
        if not gpu:
            html = html.replace("!new URLSearchParams(location.search).has('cpu')", 'false', 1)
        page.set_content(html.replace('<head>', '<head>' + shim, 1), wait_until='domcontentloaded')
        page.wait_for_function('typeof view!=="undefined" && me()')
        assert page.evaluate('view.backend.includes("WebGL 2")' if gpu else 'view.backend.includes("CPU")')
        page.evaluate("""()=>{state=G.createWorld({climateMode:'trial'});G.join(state,playerId,'Tester');state.npcs={};
          me().x=17;me().y=13;Object.assign(me().pack,{wood:8,stone:12,stick:4,clay:6,egg:3});
          for(const [x,y,id] of [[18,13,'campfire'],[17,12,'oven']]){
           delete G.editCell(state,x,y).node;const err=G.build(state,me(),x,y,id);if(err)throw Error(err);
          }setCamera('third');view.yaw=0;refresh(true)}""")
        page.locator('button[data-tab="fire"]').click()
        def click(action, x=18, recipe=None):
            """Click an action of the intended fire station."""
            selector = f'button[data-fire="{action}"][data-x="{x}"]'
            if recipe:
                selector += f'[data-recipe="{recipe}"]'
            page.locator(selector).click()
        click('fuel')
        click('fuel')
        click('ignite')
        click('produce', recipe='roast')
        click('fuel', 17)
        click('ignite', 17)
        click('produce', 17, 'brick')
        assert page.evaluate('G.cell(state,18,13).fire.lit && G.cell(state,17,12).fire.lit')
        assert page.evaluate("""()=>{const c=G.cell(state,18,13),m=new NativeMesh();fireStructure(m,18,13,c);return m.tags.includes(11)&&m.a.every(Number.isFinite)}""")
        page.evaluate("""()=>{G.tick(state,.5);state.time=330;G.syncClimate(state,false);
           for(let i=0;i<104;i++)G.tick(state,.25);
           view.dirty=true;view.draw(state,playerId,null,heading,356,null);refresh(true)}""")
        assert 'Zgaszone' in page.locator('#side').inner_text()
        assert 'Wstrzymane' in page.locator('#side').inner_text()
        assert page.evaluate("""()=>{const c=G.cell(state,18,13),m=new NativeMesh();fireStructure(m,18,13,c);
          return !c.fire.lit && c.fire.moisture===100 && c.fire.job.progress>0 && c.fire.job.progress<20 &&
           !m.tags.includes(11) && G.cell(state,17,12).fire.lit}""")
        assert page.locator('button[data-fire="ignite"][data-x="18"]').is_disabled()
        page.evaluate("""()=>{const err=G.build(state,me(),18,13,'roof');if(err)throw Error(err);
          for(let i=0;i<160;i++)G.tick(state,.25);refresh(true)}""")
        assert page.evaluate('G.cell(state,18,13).fire.moisture<=15')
        click('ignite')
        page.evaluate("""()=>{for(let i=0;i<80;i++)G.tick(state,.25);refresh(true)}""")
        assert page.evaluate('G.Fire.output(G.cell(state,18,13).fire).food===2')
        click('collect')
        click('collect', 17)
        assert page.evaluate('G.cell(state,18,13).fire.job===null && me().pack.brick===2')
        page.evaluate("save(true);startLocal(false);refresh(true);view.dirty=true;view.draw(state,playerId,null,heading,400,null)")
        assert page.evaluate('G.cell(state,18,13).fire.lit && me().pack.brick===2')
        assert page.evaluate('view.visibleTriangles>100')
        assert page.evaluate('view.gl.getError()===0' if gpu else 'view.zbuffer.some(x=>x>0)')
        assert not errors, errors
        assert not [r for r in requests if r.startswith(('http://','https://'))], requests
        print('PASS fire: real buttons, wet fuel, rain extinguishes, roof dries, production resumes, closed oven, save, renderer')
        browser.close()

if __name__ == '__main__':
    run('--gpu' in sys.argv)
