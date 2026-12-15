"""Browser E2E for real picking, axe controls and physical tree rendering."""
from pathlib import Path
from playwright.sync_api import sync_playwright
ROOT=Path(__file__).parent


def run():
    """Use the same HTML as the downloadable game, without external requests."""
    with sync_playwright() as pw:
        browser=pw.chromium.launch(executable_path='/usr/bin/chromium',args=['--no-sandbox','--disable-dev-shm-usage'])
        page=browser.new_page(viewport={'width':1280,'height':800},device_scale_factor=1,offline=True)
        errors=[]; requests=[]
        page.on('pageerror',lambda e: errors.append(str(e)))
        page.on('request',lambda r: requests.append(r.url))
        page.set_default_timeout(30000)
        # Freeze the wall-clock RAF loop so that each real frame can be inspected
        # at a deterministic simulation time; the actual click handlers are unchanged.
        html=(ROOT/'Dzikie_Ziemie_Native.html').read_text(encoding='utf-8')
        shim="<script>window.requestAnimationFrame=()=>0;Object.defineProperty(window,'localStorage',{configurable:true,value:{store:{},getItem(k){if(!this.store[k]){const old=Game.createWorld({demo:true});Game.join(old,'local');this.store[k]=JSON.stringify(old)}return this.store[k]},setItem(k,v){this.store[k]=String(v)}}});</script>"
        html=html.replace("!new URLSearchParams(location.search).has('cpu')",'false',1)
        page.set_content(html.replace('<head>','<head>'+shim,1),wait_until='domcontentloaded')
        page.wait_for_function('typeof view!=="undefined" && me()')
        page.locator('#joinBtn').click()
        page.evaluate("setCamera('third')")
        page.evaluate("state.npcs={};me().x=18;me().y=10;me().path=[];view.yaw=0;view.dirty=true")
        page.locator('#hotbar button[data-item="axe"]').click()
        page.keyboard.press('l')
        page.keyboard.press('Escape')
        baseline=page.evaluate('({...state.stock})')

        def advance(seconds):
            """Advance only authoritative time; render one actual frame after it."""
            page.evaluate('(seconds)=>{for(let i=0;i<Math.ceil(seconds*10);i++)G.tick(state,.1);view.dirty=true;view.draw(state,playerId,mode===\"tool\"?item:null,heading,state.time,null);refresh(true)}',seconds)

        def click_tree():
            """Locate a projected point whose actual picking ray selects the tree."""
            point=page.evaluate('''()=>{const r=canvas.getBoundingClientRect(),n=G.cell(state,18,9).node,stage=G.treeStage(n),pose=G.treePose(18,9,n),pts=[];if(stage==='standing'){for(const h of [.12,.2,.4,.55,.8,1,1.3,1.5,2])pts.push([18,height(18,9)+h,9]);}else if(stage==='fallen'){for(let d=.22;d<G.treeLength(18,9)*n.amount/G.TREE.cuts;d+=.13){const p=V.add(pose.base,V.mul(pose.axis,d));pts.push(p,V.add(p,[0,.08,0]));}}if(Object.values(n.loot||{}).some(v=>v>0)){const [bx,bz]=G.treeLootOrigin(18,9,n),[dx,dz]=pose.dir;for(let u=.24;u<1.9;u+=.12)for(const v of [-.54,.48,.60]){const x=bx+dx*u-dz*v,z=bz+dz*u+dx*v;pts.push([x,height(x,z)+.12,z]);}}for(const z of [9,9.1,8.9])for(const x of [18,18.1,17.9])for(const h of [.08,.12,.2,.4,.55,.8,1])pts.push([x,height(x,z)+h,z]);for(const pt of pts){const p=view.project(pt);if(!p)continue;const t=view.pick(p.x,p.y,state);if(t?.x===18&&t?.y===9&&p.x>0&&p.x<r.width&&p.y>0&&p.y<r.height){const x=p.x+r.left,y=p.y+r.top;const el=document.elementFromPoint(x,y);if(el===canvas||el?.classList.contains('cross'))return[x,y];}}return null}''')
            assert point,'Tree not pickable'
            page.mouse.click(*point)

        advance(0)
        assert page.evaluate('view.visibleTriangles>100&&view.zbuffer.some(x=>x>0)')
        for remaining in [2,1]:
            click_tree();advance(1)
            assert page.evaluate('G.cell(state,18,9).node.amount')==remaining
        click_tree();advance(.3)
        assert page.evaluate("G.treeStage(G.cell(state,18,9).node)")== 'falling'
        assert page.evaluate("G.cell(state,18,9).node.physics.phase") in ['hinge','free']
        start_pose=page.evaluate('G.treePose(18,9,G.cell(state,18,9).node)')
        page.screenshot(path=str(ROOT/'physics-tipping.png'),timeout=8000)
        advance(.45)
        assert page.evaluate("G.cell(state,18,9).node.physics.phase")== 'free'
        mid_pose=page.evaluate('G.treePose(18,9,G.cell(state,18,9).node)')
        assert mid_pose['angle']>start_pose['angle'] and mid_pose['base']!=start_pose['base']
        page.screenshot(path=str(ROOT/'physics-falling.png'),timeout=8000)
        advance(2)
        assert page.evaluate("G.treeStage(G.cell(state,18,9).node)")=='fallen'
        assert page.evaluate("G.cell(state,18,9).node.physics.phase")== 'rest'
        assert page.evaluate("G.cell(state,18,9).node.physics.impacts")>0
        assert page.evaluate('TreePhysics.penetration(G.cell(state,18,9).node.physics)')<.005
        page.screenshot(path=str(ROOT/'physics-resting.png'),timeout=8000)
        for remaining in [2,1,0]:
            click_tree();advance(.7)
            assert page.evaluate('G.cell(state,18,9).node.amount')==remaining
        assert page.evaluate('state.stock.wood')==baseline['wood']
        page.screenshot(path=str(ROOT/'physics-materials.png'),timeout=8000)
        page.keyboard.press('0');click_tree();advance(.7)
        assert page.evaluate("G.treeStage(G.cell(state,18,9).node)")=='stump'
        for k,v in {'wood':3,'bark':3,'branch':3}.items():
            assert page.evaluate('(k)=>state.stock[k]',k)==baseline[k]+v,k
        assert not errors,errors
        assert not [r for r in requests if r.startswith(('http://','https://'))],requests
        print('PASS: real browser clicks, physical hinge/free/rest poses, terrain contact, tree picking, sectioning, raw resources, pickup, zero external requests.',flush=True)
        browser.close()


if __name__=='__main__':
    run()
