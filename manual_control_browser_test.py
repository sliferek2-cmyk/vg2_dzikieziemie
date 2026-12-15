"""Verify real mouse, keyboard and interaction in the complete offline application."""
from pathlib import Path
from playwright.sync_api import sync_playwright

ROOT = Path(__file__).parent


def click_tile(page, x, y):
    """Project a tile and verify the actual picking ray before sending a real mouse click."""
    point = page.evaluate("""([x,y])=>{view.camera(me());const r=canvas.getBoundingClientRect();
      for(const h of [.015,.1,.2,.4,.7]){const p=view.project([x,height(x,y)+h,y]);if(!p)continue;
      const t=aimAt(p.x,p.y,mode==='build'||mode==='demolish'||item==='hoe'||item==='shovel');
      if(t?.x===x&&t?.y===y&&p.x>0&&p.x<r.width&&p.y>0&&p.y<r.height){const el=document.elementFromPoint(p.x+r.left,p.y+r.top);if(el===canvas||el?.classList.contains('cross'))return [p.x+r.left,p.y+r.top];}}
      return null}""", [x,y])
    assert point, ('Unpickable tile',x,y)
    page.mouse.click(*point)


def advance(page):
    """Advance the real simulation and refresh the active camera."""
    page.evaluate('for(let i=0;i<25;i++)G.tick(state,.1);view.camera(me());view.dirty=true;view.draw(state,playerId,null,heading,state.time,null);refresh(true)')


def key_step(page, key):
    """Hold for 400 ms, check the intermediate fractional position, and release."""
    before = page.evaluate('me().x')
    page.keyboard.down(key)
    page.evaluate('moveKeys(lastMove+100);G.tick(state,.1)')
    assert abs(abs(page.evaluate('me().x') - before) - .25) < 1e-6
    page.evaluate('for(let i=0;i<3;i++){moveKeys(lastMove+100);G.tick(state,.1)}')
    page.keyboard.up(key)
    advance(page)


def exercise(browser, quality):
    """Ensure clicks never walk and a manual step allows the same nearby action."""
    page = browser.new_page(viewport={'width': 1440,'height': 900}, offline=True)
    errors = []
    page.on('pageerror', lambda e: errors.append(str(e)))
    page.add_init_script('window.requestAnimationFrame=()=>0')
    page.goto((ROOT/'Dzikie_Ziemie_Native.html').as_uri()+'?'+quality+'=1',wait_until='domcontentloaded')
    page.wait_for_function('typeof view!=="undefined"&&!!me()&&document.getElementById("loading").hidden&&!document.getElementById("joinModal").hidden', polling=100, timeout=60000)
    page.locator('#localModeSelect').select_option('admin')
    page.locator('#joinBtn').click()
    page.evaluate("pressed.clear();setCamera('third');view.yaw=0;view.pitch=.65;view.distance=5.2;selectMode('interact');view.camera(me())")
    advance(page)
    backend = page.evaluate('view.backend')
    assert {'cpu':'CPU','native':'WebGL 2','lite':'Three.js'}[quality] in backend,backend
    pos = page.evaluate('[me().x,me().y].map(v=>Number(v.toFixed(8)))')
    assert pos == [17,13], pos
    click_tile(page,18,13)
    advance(page)
    assert page.evaluate('[me().x,me().y].map(v=>Number(v.toFixed(8)))') == pos
    page.evaluate("hover={x:18,y:13}")
    page.keyboard.press('f')
    advance(page)
    assert page.evaluate('[me().x,me().y].map(v=>Number(v.toFixed(8)))') == pos
    # A distant actual resource cannot be collected or approached by clicking.
    stone = page.evaluate('me().pack.stone')
    click_tile(page,18,12)
    advance(page)
    assert page.evaluate('[me().x,me().y].map(v=>Number(v.toFixed(8)))') == pos
    assert page.evaluate('me().pack.stone') == stone
    # The east-side tiles are resource sites. Use the clear west-side tile in the
    # actual Admin map, without deleting resources, changing state or teleporting.
    page.evaluate("selectMode('build','woodtable')")
    target = {'x': 15, 'y': 13}
    assert page.evaluate('G.walkable(state,16,13)')
    assert page.evaluate('!G.buildError(state,me(),15,13,"woodtable")')
    assert page.evaluate('G.actionRangeError(state,me(),15,13).includes("WASD")')
    x,y=target['x'],target['y']
    before = page.evaluate('me().pack.wood')
    click_tile(page,x,y)
    advance(page)
    assert page.evaluate('([x,y])=>!G.cell(state,x,y).structure&&!me().pending&&!me().path.length',[x,y])
    assert page.evaluate('me().pack.wood') == before
    assert page.evaluate('[me().x,me().y].map(v=>Number(v.toFixed(8)))') == pos
    assert 'WASD' in page.locator('#notice').inner_text()
    key_step(page,'a')
    assert page.evaluate('[me().x,me().y].map(v=>Number(v.toFixed(8)))') == [16,13]
    assert page.evaluate('!G.actionRangeError(state,me(),15,13)')
    click_tile(page,x,y)
    advance(page)
    assert page.evaluate('([x,y])=>G.cell(state,x,y).structure==="woodtable"&&!me().path.length&&!me().pending',[x,y])
    assert page.evaluate('me().pack.wood') == before-3
    assert page.evaluate('[me().x,me().y].map(v=>Number(v.toFixed(8)))') == [16,13]
    page.keyboard.press('0')
    page.evaluate('t=>hover=t',target)
    page.keyboard.press('f')
    assert page.locator('#processingModal').is_visible()
    page.keyboard.press('Escape')
    key_step(page,'d')
    assert page.evaluate('[me().x,me().y].map(v=>Number(v.toFixed(8)))') == pos
    page.evaluate('t=>hover=t',target)
    page.keyboard.press('f')
    advance(page)
    assert page.locator('#processingModal').is_hidden()
    assert page.evaluate('[me().x,me().y].map(v=>Number(v.toFixed(8)))') == pos
    # The new menu must pause solo without reintroducing automatic motion.
    before_pause = page.evaluate('({time:state.time,pos:[me().x,me().y],wood:me().pack.wood})')
    page.keyboard.press('Escape')
    assert page.locator('#field').is_visible()
    assert page.evaluate('Field.active()&&!pressed.size')
    page.keyboard.down('a')
    page.evaluate('lastFrame=1000;frame(1300)')
    page.keyboard.up('a')
    assert page.evaluate('({time:state.time,pos:[me().x,me().y],wood:me().pack.wood})') == before_pause
    page.keyboard.press('Escape')
    assert page.locator('#field').is_hidden()
    assert page.evaluate('!Field.active()&&!pressed.size')
    key_step(page,'a')
    assert page.evaluate('[me().x,me().y].map(v=>Number(v.toFixed(8)))') == [16,13]
    assert page.evaluate('state.time') > before_pause['time']
    assert not errors, errors
    print('PASS manual mouse actions, WASD and solo pause/resume, '+backend,flush=True)
    page.close()


def run():
    """Cover native CPU, native WebGL and Głusza Three.js."""
    with sync_playwright() as pw:
        browser = pw.chromium.launch(executable_path='/usr/bin/chromium', args=['--no-sandbox','--disable-dev-shm-usage','--enable-unsafe-swiftshader','--use-angle=swiftshader'])
        for quality in ['cpu','native','lite']:
            exercise(browser, quality)
        browser.close()


if __name__ == '__main__':
    run()
