"""Drive actual offline station and character controls in the combined stable release."""
from pathlib import Path
from playwright.sync_api import sync_playwright

ROOT = Path(__file__).parent


def run():
    """Verify real timed production, specialty UI, hydration, expiry and persistence."""
    with sync_playwright() as pw:
        browser = pw.chromium.launch(executable_path='/usr/bin/chromium', args=['--no-sandbox', '--disable-dev-shm-usage'])
        page = browser.new_page(viewport={'width': 1440, 'height': 900}, offline=True)
        errors, requests = [], []
        page.on('pageerror', lambda error: errors.append(str(error)))
        page.on('request', lambda request: requests.append(request.url))
        html = (ROOT / 'Dzikie_Ziemie_Native.html').read_text(encoding='utf-8')
        shim = """<script>window.requestAnimationFrame=()=>0;
        Object.defineProperty(window,'localStorage',{configurable:true,value:{store:{},
        getItem(k){return this.store[k]??null},setItem(k,v){this.store[k]=String(v)}}});</script>"""
        html = html.replace("!new URLSearchParams(location.search).has('cpu')", 'false', 1)
        page.set_content(html.replace('<head>', '<head>' + shim, 1), wait_until='domcontentloaded')
        page.wait_for_function('typeof view!=="undefined" && me()')
        page.locator('#joinBtn').click()
        page.evaluate("""()=>{
            const a=me();a.x=17;a.y=15;a.path=[];a.pending=null;a.xp=40;
            a.pack={...G.L.empty(),clay:4,raw_water:2,firewood:4,fiber:16,clean_water:1};
            a.thirst=30;
            for(const [x,y,id] of [[17,14,'stonetable'],[18,15,'furnace'],[17,16,'woodtable'],[16,15,'foodtable']]){
                const c=G.cell(state,x,y);
                if(c.site||c.structure||c.node||c.wanderer||G.water(x,y))throw Error('Occupied station fixture');
                G.editCell(state,x,y).structure=id;
            }refresh(true);
        }""")
        modal = page.locator('#processingModal')
        panel = page.locator('#gamePanel')
        assert panel.is_hidden()
        assert 'Nawodnienie' in page.locator('#status').inner_text()

        def station(x, y):
            """Open a workstation via the same interaction as F."""
            page.evaluate('([x,y])=>clickAt({x,y},true)', [x,y])
            assert modal.is_visible()

        def craft(recipe, count=1):
            """Click actual batch controls, then advance the real simulation in bounded ticks."""
            for _ in range(count - 1):
                modal.locator(f'button[data-p-action="plus"][data-recipe="{recipe}"]').click()
            modal.locator(f'button[data-p-action="make"][data-recipe="{recipe}"][data-count="{count}"]').click()
            page.wait_for_function('!processingBusy && G.Processing.orders(me()).length>0')
            page.evaluate("""()=>{for(let i=0;i<500&&G.Processing.orders(me()).length;i++)G.tick(state,.5);refresh(true)}""")
            page.evaluate("refreshProcessing()")
            take = modal.locator("button[data-p-action=take]:not([data-item])")
            if take.count() and take.is_enabled():
                take.click()
            assert page.evaluate('G.Processing.orders(me()).length') == 0

        def close_station():
            """Return from the station modal."""
            page.keyboard.press('Escape')
            assert not modal.is_visible()

        station(17,14)
        craft('prepare-clay',2)
        craft('shape-brick')
        craft('dry-brick')
        craft('shape-pot')
        craft('dry-pot')
        close_station()
        station(18,15)
        craft('fire-brick')
        craft('fire-pot')
        assert page.evaluate('[me().pack.brick,me().pack.ceramic]') == [2,1]
        close_station()
        station(17,16)
        craft('clean-fiber',4)
        craft('spin-thread',4)
        close_station()
        page.keyboard.press('k')
        assert panel.is_visible()
        page.locator('#side button[data-action="specialize"][data-item="textiles"]').click()
        page.wait_for_function('me().specialty==="textiles"')
        page.keyboard.press('Escape')
        assert panel.is_hidden()
        station(17,16)
        craft('twist-rope')
        craft('weave-cloth')
        assert page.evaluate('[me().pack.rope_q1,me().pack.cloth_q1]') == [1,1]
        close_station()
        page.evaluate('me().pack.fillet=2;G.Processing.syncFreshness(state,me().pack,me());refresh(true)')
        station(16,15)
        craft('meal-fish')
        craft('preserve-fish')
        close_station()
        page.keyboard.press('k')
        assert panel.is_visible()
        page.locator('#side button[data-action="drink"][data-item="clean_water"]').click()
        page.wait_for_function('me().pack.clean_water===0')
        assert page.evaluate('me().thirst') > 45
        page.evaluate('state.time+=200;G.Processing.ageWorld(G,state);refresh(true)')
        assert page.evaluate('[me().pack.fish_meal,me().pack.dried_fish,me().pack.spoiled_food]')[0:2] == [0,1]
        page.locator('#side button[data-action="eat-item"][data-item="dried_fish"]').click()
        page.wait_for_function('me().pack.dried_fish===0')
        page.locator('#side button[data-action="discard-spoiled"]').click()
        page.wait_for_function('me().pack.spoiled_food===0')
        assert page.evaluate("""()=>{const copy=G.upgradeWorld(JSON.parse(JSON.stringify(state)));
            return copy.players[me().id].specialty==='textiles'&&copy.players[me().id].pack.cloth_q1===1}""")
        page.evaluate('save(true);startLocal();refresh(true)')
        assert panel.is_hidden()
        assert page.evaluate('me().specialty==="textiles" && me().pack.cloth_q1===1 && me().thirst>0')
        assert 'Nawodnienie' in page.locator('#status').inner_text()
        assert not errors, errors
        assert not [r for r in requests if r.startswith('http')], requests
        print('PASS: ceramics, textiles, quality specialization, food preservation, hydration, actual controls and saved state.', flush=True)
        browser.close()


if __name__ == '__main__':
    run()
