"""Verify the authentic embedded skinned model in a real, disconnected Chromium renderer."""
from pathlib import Path
from playwright.sync_api import sync_playwright

ROOT = Path(__file__).parent


def run():
    """Exercise creator, actual animation, actor replacement, camera switching and offline rendering."""
    with sync_playwright() as pw:
        browser = pw.chromium.launch(args=['--no-sandbox', '--disable-dev-shm-usage',
            '--use-gl=angle', '--use-angle=swiftshader', '--enable-unsafe-swiftshader'])
        context = browser.new_context(offline=True, viewport={'width': 1200, 'height': 820})
        page = context.new_page()
        page.add_init_script('window.requestAnimationFrame=()=>0')
        errors, requests = [], []
        page.on('pageerror', lambda e: errors.append(str(e)))
        page.on('request', lambda r: requests.append(r.url))
        try:
            page.goto((ROOT / 'Dzikie_Ziemie_Native.html').as_uri()+'?lite=1',wait_until='domcontentloaded',timeout=120000)
            page.wait_for_function('typeof view!=="undefined" && view && !!me() && document.getElementById("loading").hidden',polling=100,timeout=120000)
            info = page.evaluate("""()=>({backend:view.backend,ready:view.villagers?.ready,error:view.villagers?.error,
                triangles:view.villagers?.triangles,skins:view.villagers?.skins,textures:view.villagers?.textures,
                portrait:!!view.villagers?.portraitEntry})""")
            assert 'Three.js' in info['backend'] and info['ready'] and info['portrait'], info
            assert 1000 < info['triangles'] <= 120000 and info['skins'] and info['textures'], info
            portrait=page.locator('#portrait')
            initial=portrait.evaluate('(c)=>c.toDataURL()')
            page.locator('#rotate').evaluate("(e)=>{e.value='70';e.dispatchEvent(new Event('input',{bubbles:true}));}")
            assert initial!=portrait.evaluate('(c)=>c.toDataURL()')
            portrait.screenshot(path=str(ROOT/'villager-portrait.png'))
            page.locator('#joinBtn').click()
            page.evaluate("state.npcs={};state.cells={};view.distance=2.4;view.pitch=.08;setCamera('front');heading=Math.PI")
            result=page.evaluate("""()=>{
                const a=me(),v=view.villagers,before=JSON.stringify(state);
                view.draw(state,playerId,'axe',heading,1,null);
                const e=v.entries.get(playerId),count=view.visibleTriangles;
                if(!e)return {error:'no visible rig'};
                const q=e.hand.getWorldPosition(new GluszaThree.Vector3()).toArray();
                const path=a.path;a.path=[{x:a.x+1,y:a.y}];
                view.draw(state,playerId,'axe',heading,1.51,null);
                const e2=v.entries.get(playerId),p=e2.hand.getWorldPosition(new GluszaThree.Vector3()).toArray();
                a.path=path;
                return {same:e===e2,count,animated:q.some((x,i)=>Math.abs(x-p[i])>.0001),
                  state:before===JSON.stringify(state),gl:view.gl.getError(),model:e.root.name};
            }""")
            assert result.get('same') and result['animated'] and result['state'],result
            assert result['gl']==0 and result['count']>1000 and result['model']=='villager:player',result
            page.screenshot(path=str(ROOT/'villager-in-game.png'))
            page.evaluate("setCamera('first');view.draw(state,playerId,'axe',heading,2,null)")
            assert page.evaluate('!view.villagers.entries.has(playerId)')
            page.evaluate("setCamera('third');view.draw(state,playerId,'axe',heading,3,null)")
            assert page.evaluate('view.villagers.entries.has(playerId)')
            assert not errors,errors
            assert not [r for r in requests if r.startswith(('http://','https://'))],requests
            print('PASS: actual CC0 textures, skeleton, walk, camera, offline, state unchanged',info,result,flush=True)
        finally:
            context.close()
            browser.close()


if __name__ == '__main__':
    run()
