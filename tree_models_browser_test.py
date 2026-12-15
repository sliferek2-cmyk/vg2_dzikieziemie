"""Render actual imported models in the full offline game and check the physical fall."""
from pathlib import Path
from playwright.sync_api import sync_playwright
from PIL import Image, ImageDraw

ROOT = Path(__file__).parent
PREVIEWS = ROOT / 'tree-previews'


def capture(page, name, specimen, angle=.8):
    """Aim the actual game camera at an existing specimen and save its canvas pixels."""
    data = page.evaluate("""({specimen,angle})=>{
      const {x,z}=specimen,h=G.treeLength(x,z),y=height(x,z),p=me(),d=h*1.38;
      p.x=x+.86*Math.cos(angle+Math.PI/2);p.y=z+.86*Math.sin(angle+Math.PI/2);p.path=[];
      view.cameraMode='third';
      view.camera=function(){
        const eye=[x+Math.cos(angle)*d,y+h*.59,z+Math.sin(angle)*d],
          target=[x,y+h*.57,z],forward=V.unit(V.sub(target,eye)),
          right=V.unit(V.cross(forward,[0,1,0])),up=V.cross(right,forward),
          lens=1/Math.tan(54*Math.PI/360);
        return this.cam={eye,forward,right,up,lens:[lens/(this.canvas.width/this.canvas.height),lens]};
      };
      const before=JSON.stringify(state);
      view.dirty=true;view.draw(state,playerId,null,0,state.time,null);
      const gl=view.gl,w=view.canvas.width,hpx=view.canvas.height,px=new Uint8Array(w*hpx*4),colors=new Set();
      gl.readPixels(0,0,w,hpx,gl.RGBA,gl.UNSIGNED_BYTE,px);
      for(let i=0;i<px.length;i+=4*41)colors.add(px[i]+','+px[i+1]+','+px[i+2]);
      return {backend:view.backend,triangles:view.visibleTriangles,colors:colors.size,error:gl.getError(),
              unchanged:before===JSON.stringify(state),instance:view.grove.instance(x+','+z),width:w,height:hpx};
    }""", {'specimen': specimen, 'angle': angle})
    assert data['error'] == 0 and data['unchanged'] and data['colors'] > 120, data
    assert data['triangles'] > 100 and data['width'] > 200, data
    print(name, data, flush=True)
    file = PREVIEWS / (name + '.png')
    page.locator('#game').screenshot(path=str(file))
    return file


def verify_pose(page, specimen):
    """Compare the actual instance matrix and up axis to the authoritative rigid body."""
    return page.evaluate("""({x,z})=>{
      const n=G.cell(state,x,z).node,pose=G.treePose(x,z,n),instance=view.grove.instance(x+','+z);
      if(!instance)return null;
      const m=instance.matrix,len=G.treeLength(x,z);
      return {stage:instance.stage,asset:instance.asset,
       baseError:Math.hypot(m[12]-pose.base[0],m[13]-pose.base[1],m[14]-pose.base[2]),
       axisError:Math.hypot(m[4]/len-pose.axis[0],m[5]/len-pose.axis[1],m[6]/len-pose.axis[2]),
       angle:pose.angle};
    }""", specimen)


def contact_sheet(files):
    """Arrange actual, unretouched game captures into a readable comparison sheet."""
    images = [Image.open(file).convert('RGB') for file in files]
    w, h = 620, 420
    sheet = Image.new('RGB', (2*w+24, 2*(h+42)+24), '#17221c')
    draw = ImageDraw.Draw(sheet)
    labels = ['SOSNA - Pine_4', 'LISCIASTE - CommonTree_5', 'PALMA - PalmTree_1', 'SCIETE DRZEWO - fizyka gry']
    for i, image in enumerate(images):
        x, y = 8+(i%2)*(w+8), 8+(i//2)*(h+42)
        image.thumbnail((w,h), Image.Resampling.LANCZOS)
        sheet.paste(image,(x+(w-image.width)//2,y+(h-image.height)//2))
        draw.text((x+10,y+h+10),labels[i],fill='#f4f3e8')
    sheet.save(ROOT/'tree-models-preview.png')


def run():
    """Require actual Three.js software WebGL2, imported texture readiness and offline operation."""
    PREVIEWS.mkdir(exist_ok=True)
    with sync_playwright() as pw:
        browser = pw.chromium.launch(executable_path='/usr/bin/chromium',
            args=['--no-sandbox','--disable-dev-shm-usage','--use-gl=angle','--use-angle=swiftshader','--enable-unsafe-swiftshader'])
        page = browser.new_page(viewport={'width': 1280,'height': 850},device_scale_factor=1,offline=True)
        page.set_default_timeout(60000)
        errors, requests = [], []
        page.on('pageerror', lambda e: errors.append(str(e)))
        page.on('request', lambda req: requests.append(req.url))
        html = (ROOT/'Dzikie_Ziemie_Native.html').read_text(encoding='utf-8')
        shim = """<script>window.requestAnimationFrame=()=>0;
        Object.defineProperty(window,'localStorage',{configurable:true,value:{store:{},
        getItem(k){if(!this.store[k]){const old=Game.createWorld({demo:true});Game.join(old,'local');this.store[k]=JSON.stringify(old)}return this.store[k]},
        setItem(k,v){this.store[k]=String(v)}}});</script>"""
        page.set_content(html.replace('<head>', '<head>'+shim, 1), wait_until='domcontentloaded')
        page.wait_for_function('typeof view!=="undefined" && me()')
        page.locator('#joinBtn').click()
        assert page.evaluate("view.backend.includes('Three.js')&&!!view.grove"), page.evaluate("view.backend")
        page.wait_for_function('view.grove.ready()')
        specimens = page.evaluate("""()=>{
          state.npcs={};state.time=600;state.weatherIndex=Math.floor(state.time/38);state.weather='sun';
          const found={};
          for(const [key,c] of Object.entries(state.cells)){
            if(G.treeStage(c.node)!=='standing')continue;
            const [x,z]=key.split(',').map(Number);
            if(x<3||x>G.W-4||z<3||z>G.H-4)continue;
            const type=TreeModels.assetFor(x,z).key;
            let nearby=0;
            for(let i=-2;i<=2;i++)for(let j=-2;j<=2;j++){
              if(i===0&&j===0)continue;
              const q=G.cell(state,x+i,z+j);
              if(q.node||q.structure||G.water(x+i,z+j))nearby++;
            }
            if(!found[type]||nearby<found[type].nearby)found[type]={x,z,nearby};
          }
          return found;
        }""")
        assert set(specimens)=={'pine','broadleaf','palm'},specimens
        files = []
        for name, angle in [('pine', .7), ('broadleaf', -.85), ('palm', .55)]:
            specimen = specimens[name]
            files.append(capture(page, name, specimen, angle))
            pose = verify_pose(page,specimen)
            assert pose and pose['asset']==name and pose['stage']=='standing' and pose['baseError']<1e-5 and pose['axisError']<1e-5, pose
        tree = specimens['broadleaf']
        page.evaluate("""({x,z})=>{
          const p=me();p.x=x+1;p.y=z;G.beginTreeFall(state,p,x,z,G.cell(state,x,z).node);
          for(let i=0;i<8;i++)G.tick(state,.1);
        }""",tree)
        capture(page,'falling',tree,-.85)
        pose = verify_pose(page,tree)
        assert pose and pose['stage']=='falling' and pose['angle']>0 and pose['baseError']<1e-5 and pose['axisError']<1e-5, pose
        page.evaluate("""({x,z})=>{for(let i=0;i<100&&G.treeStage(G.cell(state,x,z).node)==='falling';i++)G.tick(state,.1)}""",tree)
        files.append(capture(page,'fallen',tree,-.85))
        pose = verify_pose(page,tree)
        assert pose and pose['stage']=='fallen' and pose['baseError']<1e-5 and pose['axisError']<1e-5, pose
        result=page.evaluate("""({x,z})=>{
          const n=G.cell(state,x,z).node;
          n.amount=G.TREE.cuts-1;view.dirty=true;view.draw(state,playerId,null,0,state.time,null);
          const remaining=view.grove.instance(x+','+z),batches=[...view.grove.batches.values()];
          return {removed:!remaining,batches:batches.length,draws:batches.reduce((n,b)=>n+b.meshes.length,0),
            counts:batches.map(b=>[b.asset.key,b.count]),error:view.gl.getError()};
        }""",tree)
        assert result['removed'] and result['draws']==6 and result['error']==0,result
        assert not errors, errors
        assert not [url for url in requests if url.startswith(('http://','https://'))], requests
        print('PASS: actual Three.js, all three CC0 textures and meshes, six shared batches, standing/falling/fallen/sectioned, offline',result,flush=True)
        contact_sheet(files)
        browser.close()


if __name__ == '__main__':
    run()
