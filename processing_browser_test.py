"""Exercise the real offline workstation window and batch controls in Chromium."""
from pathlib import Path
from playwright.sync_api import sync_playwright

ROOT = Path(__file__).parent


def run():
    """Open four different stations, click recipes and verify actual inventory."""
    with sync_playwright() as pw:
        browser = pw.chromium.launch(executable_path='/usr/bin/chromium', args=['--no-sandbox', '--disable-dev-shm-usage'])
        page = browser.new_page(viewport={'width': 1440, 'height': 900}, offline=True)
        errors = []
        page.on('pageerror', lambda e: errors.append(str(e)))
        html = (ROOT / 'Dzikie_Ziemie_Native.html').read_text(encoding='utf-8')
        shim = "<script>window.requestAnimationFrame=()=>0;Object.defineProperty(window,'localStorage',{configurable:true,value:{store:{},getItem(k){return this.store[k]??null},setItem(k,v){this.store[k]=String(v)}}});</script>"
        html = html.replace("!new URLSearchParams(location.search).has('cpu')", 'false', 1)
        page.set_content(html.replace('<head>', '<head>' + shim, 1), wait_until='domcontentloaded')
        page.wait_for_function('typeof view!=="undefined" && me()')
        page.locator('#joinBtn').click()
        # Seed test fixtures only; the engine test uses an actual expedition deposit.
        page.evaluate("""()=>{state=G.createWorld();G.join(state,playerId,'Tester');me().xp=40;me().x=17;me().y=13;Object.assign(me().pack,{wood:6,branch:2,plank:14});for(const [x,y,id] of [[17,12,'woodtable'],[18,13,'stonetable'],[17,14,'furnace'],[16,13,'waterfilter']])G.editCell(state,x,y).structure=id;refresh(true)}""")
        modal = page.locator('#processingModal')

        def open_station(x, y):
            """Invoke the same interaction used by F; retain actual click handlers."""
            page.evaluate('([x,y])=>clickAt({x,y},true)', [x, y])
            assert modal.is_visible()

        def craft(recipe, count=1):
            """Click a real batch button."""
            modal.locator(f'button[data-p-action="make"][data-recipe="{recipe}"][data-count="{count}"]').first.click()
            page.evaluate("""()=>{for(let i=0;i<200&&G.Processing.orders(me()).length;i++)G.tick(state,.5);refresh(true)}""")

        open_station(17, 12)
        modal.locator('button[data-p-action="plus"][data-recipe="boards"]').click()
        craft('boards', 2)
        assert page.evaluate('me().pack.plank') == 20
        craft('sort')
        assert page.evaluate('me().pack.leaf') == 3
        page.keyboard.press('Escape')
        assert not modal.is_visible()
        page.evaluate("me().pack={...G.L.empty(),stone:10,stoneblock:6};refresh(true)")
        open_station(18, 13)
        craft('blocks')
        assert page.evaluate('me().pack.stoneblock') == 7
        modal.locator('button[data-p-action="close"]').first.click()
        page.evaluate("me().pack={...G.L.empty(),iron:2,firewood:2};refresh(true)")
        open_station(17, 14)
        craft('iron-ingot')
        assert page.evaluate('me().pack.iron_ingot') == 2
        page.keyboard.press('Escape')
        page.evaluate("me().pack={...G.L.empty(),raw_water:2,sand:1,firewood:1};refresh(true)")
        open_station(16, 13)
        craft('purify')
        assert page.evaluate('me().pack.clean_water') == 2
        assert modal.locator('button[data-p-action="make"][data-recipe="purify"]').first.is_disabled()
        page.keyboard.press('Escape')
        assert not errors, errors
        print('PASS: all station windows, batch control, actual recipes, inventory and Escape.', flush=True)
        browser.close()


if __name__ == '__main__':
    run()
