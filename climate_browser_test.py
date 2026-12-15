"""Exercise the actual seasonal renderer and HUD with an accelerated simulation clock."""
from pathlib import Path
import sys
from playwright.sync_api import sync_playwright

ROOT = Path(__file__).parent


def run(gpu=False):
    """Render each weather phase in the real offline game and check the visible terrain."""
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
        assert page.evaluate('state.climateMode===\"calendar\" && G.Climate.DAY_SECONDS===3600')
        page.evaluate("state.time=3600;G.syncClimate(state,false);refresh(true)")
        assert 'Dzień 2/40' in page.locator('#worldinfo').inner_text()
        assert page.evaluate('G.clock(state)===\"06:00\"')
        page.evaluate("state.time=36000;G.syncClimate(state,false);refresh(true)")
        assert 'Jesień' in page.locator('#worldinfo').inner_text()
        assert 'Dzień 11/40' in page.locator('#worldinfo').inner_text()
        assert page.evaluate('G.clock(state)===\"06:00\"')
        page.evaluate("state=G.createWorld({demo:true,climateMode:'trial'});G.join(state,playerId,'Tester');state.npcs={};setCamera('third');view.yaw=0;me().x=17;me().y=13")
        phases = [(150, 'sun', 'Lato', 'Dzień'), (450, 'rain', 'Jesień', 'Noc'),
                  (750, 'snow', 'Zima', 'Dzień'), (925, 'wind', 'Wiosna', 'Noc'),
                  (1000, 'wind', 'Wiosna', 'Noc'), (1350, 'sun', 'Lato', 'Dzień')]
        colors = []
        surface_counts = []
        for t, weather, season, day in phases:
            page.evaluate("""t=>{state.time=t;G.syncClimate(state,false);view.dirty=true;
                view.draw(state,playerId,null,heading,t,null);refresh(true)}""", t)
            assert page.locator('#rain').get_attribute('data-weather') == weather
            assert season in page.locator('#worldinfo').inner_text()
            assert day in page.locator('#worldinfo').inner_text()
            assert page.evaluate('view.visibleTriangles>100')
            surface_counts.append(page.evaluate("""()=>view.model.reduce((a,m)=>{for(const k of Object.keys(a))a[k]+=m.surfaceCounts[k];return a},{puddles:0,drifts:0,plants:0})"""))
            if gpu:
                assert page.evaluate('view.gl.getError()===0')
            else:
                assert page.evaluate('view.zbuffer.some(x=>x>0)')
            colors.append(page.evaluate("""()=>{const m=view.terrain;for(let i=0,k=0;i<m.a.length;i+=27,k++){
                if(m.tags[k]===1&&Math.round(m.a[i])===17&&Math.round(m.a[i+2])===13)return m.a[i+6];}throw Error('missing terrain sample');}"""))
            if t == 750:
                assert 'Śnieg 100%' in page.locator('#worldinfo').inner_text()
        assert surface_counts[1]['puddles'] > 0
        assert surface_counts[2]['drifts'] > 0
        assert surface_counts[4]['plants'] > 0
        assert surface_counts[5] == {'puddles': 0, 'drifts': 0, 'plants': 0}
        assert colors[2] > colors[0] + .25
        assert colors[3] > colors[4]
        assert abs(colors[5] - colors[0]) < 1e-6
        page.evaluate("state.time=750;G.syncClimate(state,false);save(true);startLocal(false);refresh(true)")
        assert 'Zima' in page.locator('#worldinfo').inner_text()
        page.evaluate("""()=>{me().x=17;me().y=13;me().path=[];me().clothingWetness=0;state.npcs={};
            for(let i=0;i<80;i++)G.tick(state,.25);refresh(true);}""")
        assert 'Wilgotne' in page.locator('#status').inner_text()
        assert page.evaluate('me().clothingWetness>0 && me().clothingWetness<25')
        page.evaluate("""()=>{state.time=975;G.syncClimate(state,false);for(let y=1;y<G.H-1;y++)for(let x=1;x<G.W-1;x++){
            const b=G.terrainBasin(x,y);if(b&&G.walkable(state,x,y)&&G.environment(state,x,y).puddleDepth>.03){me().x=x;me().y=y;me().path=[];G.tick(state,.25);refresh(true);return;}}throw Error('missing puddle');}""")
        assert 'Mokre' in page.locator('#status').inner_text() or 'Przemoczone' in page.locator('#status').inner_text()
        assert page.evaluate('me().clothingWetness>=25 && G.waterContact(state,me().x,me().y)>0')
        page.evaluate("""()=>{state.time=1290;G.syncClimate(state,false);view.dirty=true;view.draw(state,playerId,null,heading,1290,null);refresh(true);}""")
        assert page.evaluate('G.climateProfile(state).puddle===0 && G.climateProfile(state).basinShape===1')
        page.evaluate("""()=>{state.time=1350;G.syncClimate(state,false);view.dirty=true;view.draw(state,playerId,null,heading,1350,null);refresh(true);}""")
        assert page.evaluate('view.terrainGeometryKey===0 && G.climateProfile(state).basinShape===0')
        assert not errors, errors
        assert not [r for r in requests if r.startswith(('http://', 'https://'))], requests
        browser.close()


if __name__ == '__main__':
    run('--gpu' in sys.argv)
