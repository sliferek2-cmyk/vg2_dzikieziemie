"""Exercise the actual offline expedition, workstation windows and timed queue."""
from pathlib import Path
from playwright.sync_api import sync_playwright

ROOT = Path(__file__).parent


def run():
    """Verify five stations, FIFO controls, real time progress and private inventory."""
    with sync_playwright() as pw:
        browser = pw.chromium.launch(executable_path='/usr/bin/chromium', args=['--no-sandbox', '--disable-dev-shm-usage'])
        page = browser.new_page(viewport={'width': 1440, 'height': 900}, offline=True)
        errors, requests = [], []
        page.on('pageerror', lambda e: errors.append(str(e)))
        page.on('request', lambda r: requests.append(r.url))
        html = (ROOT / 'Dzikie_Ziemie_Native.html').read_text(encoding='utf-8')
        shim = "<script>window.requestAnimationFrame=()=>0;Object.defineProperty(window,'localStorage',{configurable:true,value:{store:{},getItem(k){return this.store[k]??null},setItem(k,v){this.store[k]=String(v)}}});</script>"
        html = html.replace("!new URLSearchParams(location.search).has('cpu')", 'false', 1)
        page.set_content(html.replace('<head>', '<head>' + shim, 1), wait_until='domcontentloaded')
        page.wait_for_function('typeof view!=="undefined" && me()')
        page.locator('#joinBtn').click()
        # Preserve the actual expedition and journal; only seed fixtures on free tiles.
        page.evaluate("""()=>{
            if(!state.expedition)throw Error('Missing expedition');
            const a=me();
            a.x=17;a.y=15;a.path=[];a.pending=null;a.xp=40;
            a.pack={...G.L.empty(),wood:6,branch:2,plank:14};
            for(const [x,y,id] of [[17,14,'woodtable'],[18,15,'stonetable'],[17,16,'furnace'],[16,15,'waterfilter'],[17,17,'foodtable']]){
                const c=G.cell(state,x,y);
                if(c.site||c.structure||c.node||c.wanderer||G.water(x,y))throw Error('Occupied station fixture: '+x+','+y);
                G.editCell(state,x,y).structure=id;
            }
            refresh(true);
        }""")
        modal = page.locator('#processingModal')

        def open_station(x, y):
            """Invoke the same interaction used by F; retain actual click handlers."""
            page.evaluate('([x,y])=>clickAt({x,y},true)', [x, y])
            assert modal.is_visible()

        def action(name, recipe=None):
            """Locate a real station or queue control by its action and recipe."""
            selector = f'button[data-p-action="{name}"]'
            if recipe is not None:
                selector += f'[data-recipe="{recipe}"]'
            return modal.locator(selector).first

        def enqueue(recipe, count=1):
            """Click a real batch button and wait for its authoritative order."""
            modal.locator(f'button[data-p-action="make"][data-recipe="{recipe}"][data-count="{count}"]').first.click()
            page.wait_for_function('!processingBusy && G.Processing.orders(me()).length>0')

        def finish_queue():
            """Advance the real simulation in bounded half-second steps."""
            page.evaluate("""()=>{for(let i=0;i<200&&G.Processing.orders(me()).length;i++)G.tick(state,.5);refresh(true)}""")
            page.evaluate("refreshProcessing()")
            take = modal.locator("button[data-p-action=take]:not([data-item])")
            if take.count() and take.is_enabled():
                take.click()
            assert page.evaluate('G.Processing.orders(me()).length') == 0

        def craft(recipe, count=1):
            """Queue a recipe and advance it to completion."""
            enqueue(recipe, count)
            finish_queue()

        open_station(17, 14)
        action('max', 'boards').click()
        assert action('make', 'boards').get_attribute('data-count') == '6'
        action('min', 'boards').click()
        assert action('make', 'boards').get_attribute('data-count') == '1'
        action('plus', 'boards').click()
        enqueue('boards', 2)
        assert page.evaluate('[me().pack.wood,me().pack.plank]') == [6, 14]
        page.evaluate('G.tick(state,.5);refresh(true)')
        assert page.evaluate('G.Processing.orders(me())[0].elapsed') == .5
        assert modal.locator('progress').get_attribute('value') == '25'
        action('pause').click()
        page.evaluate('G.tick(state,.5);refresh(true)')
        assert page.evaluate('me().productionPaused && G.Processing.orders(me())[0].elapsed===.5')
        page.once('dialog', lambda d: d.accept('23'))
        action('target', 'boards').click()
        assert page.evaluate('G.Processing.orders(me()).map(q=>q.left)') == [2, 1]
        modal.locator('button[data-p-action="cancel"]').last.click()
        assert page.evaluate('G.Processing.orders(me()).map(q=>q.left)') == [2]
        action('pause').click()
        assert not page.evaluate('me().productionPaused')
        finish_queue()
        assert page.evaluate('[me().pack.wood,me().pack.plank]') == [4, 20]
        craft('sort')
        assert page.evaluate('me().pack.leaf') == 3
        page.keyboard.press('Escape')
        assert not modal.is_visible()
        page.evaluate("me().pack={...G.L.empty(),stone:10,stoneblock:6};refresh(true)")
        open_station(18, 15)
        craft('blocks')
        assert page.evaluate('me().pack.stoneblock') == 7
        action('close').click()
        page.evaluate("me().pack={...G.L.empty(),iron:2,firewood:2};refresh(true)")
        open_station(17, 16)
        craft('iron-ingot')
        assert page.evaluate('me().pack.iron_ingot') == 2
        page.keyboard.press('Escape')
        page.evaluate("me().pack={...G.L.empty(),raw_water:2,sand:1,firewood:1};refresh(true)")
        open_station(16, 15)
        craft('purify')
        assert page.evaluate('me().pack.clean_water') == 2
        assert action('make', 'purify').is_disabled()
        page.keyboard.press('Escape')
        page.evaluate("me().x=18;me().y=17;me().pack={...G.L.empty(),fish:2,firewood:2};refresh(true)")
        open_station(17, 17)
        craft('fillet')
        assert page.evaluate('[me().pack.fish,me().pack.fillet]') == [1, 2]
        craft('cook-fish')
        assert page.evaluate('[me().pack.fillet,me().pack.firewood,me().pack.food]') == [1, 1, 1]
        page.keyboard.press('Escape')
        assert not modal.is_visible()
        assert not errors, errors
        assert not [r for r in requests if r.startswith('http')], requests
        print('PASS: five station windows, FIFO, min/max, target, progress, pause/resume, cancel, actual inventory, food and Escape.', flush=True)
        browser.close()


if __name__ == '__main__':
    run()
