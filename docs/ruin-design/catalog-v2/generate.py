"""Generate full-scale game-location plans from the 20 approved modular topologies.
R11 uses the already authored detailed design unchanged. No Unreal runtime.
"""
import json,math,itertools
from pathlib import Path
from collections import Counter
ROOT=Path(__file__).parent
TARGETS=[1100,1150,1250,1600,1250,1450,1100,1200,1550,1350,1500,1650,1400,1050,1550,1800,1600,1850,1900,1950]
THEMES=[
('Duchy strażników','Szczurołap z Boru','Upadły Kapitan','leśna stanica i palisady'),
('Zjawy pielgrzymów','Pusty Dzwonnik','Strażnik Relikwii','kaplice i krypty'),
('Spalone zjawy','Popielny Rządca','Pan Pogorzeliska','dwór i zabudowania'),
('Opancerzeni nieumarli','Porucznik Żelaznych Wrót','Generał Bez Twarzy','mury, dziedzińce i fort'),
('Szkielety grobowe','Trumniarz','Król Katakumb','grobowe galerie pod ziemią'),
('Kamienne golemy','Kamienny Akolita','Serce Sanktuarium','kamienne kręgi i kaplice'),
('Drapieżne gargulce','Skrzydlaty Strażnik','Władca Grani','zespół wież i tarasy na grani'),
('Zmutowane szczury','Młynarz Widmo','Pożeracz Mąki','wioska młynarska i kanały'),
('Widmowi strażnicy','Poborca Myta','Strażnik Przeprawy','fortyfikacje przeprawy i oba brzegi'),
('Strażnicy sarkofagów','Pochowany Rycerz','Dziedzic Grobowca','mauzolea i komory grobowe'),
('Skalne pełzacze','Ślepy Sztygar','Strażnik Głębin','kopalnia i szyby'),
('Umarli mnisi','Milczący Opat','Strażnik Klasztoru','opactwo, tarasy i cele'),
('Stworzenia wodne','Ślepy Pływak','Władca Głębokiej Wody','zbiorniki i suchy kanał inspekcyjny'),
('Zdziczali szabrownicy','Widmo Karczmarza','Król Podziemnego Traktu','karczma, stajnie i trakty'),
('Topielce','Zatopiony Rycerz','Władca Zalanej Strażnicy','półzalane umocnienia, suche obejścia'),
('Pancerne golemy','Strażnik Baszty','Kamienny Marszałek','forty na skale i galerie'),
('Widma skrybów','Zaginiony Archiwista','Strażnik Zakazanej Wiedzy','czytelnie, archiwa i skarbce'),
('Cienie labiryntu','Zbłąkany Tropiciel','Pan Labiryntu','labirynt, pętle i komory'),
('Umarli mieszkańcy','Strażnik Rynku','Władca Pogrzebanego Miasta','kwartały miasta i podziemne ulice'),
('Stworzenia zza portalu','Wysłannik Obcej Krainy','Strażnik Szczeliny','sanktuaria i próg innego świata')]
DIMS={'entrance':(18,16,5),'exit':(14,12,4),'corridor':(14,14,4),'room':(24,18,6),'cache':(14,12,4),'secret_cache':(10,8,3),'clue':(14,12,4),'portal':(24,24,8),'low_tunnel':(10,10,3),'shaft':(12,12,5),'safe_checkpoint':(22,18,5),'encounter':(24,20,6),'elite':(24,22,6),'miniboss':(28,26,9),'boss':(36,32,12),'boss_reward':(18,16,5)}
DIRS=((1,0),(-1,0),(0,1),(0,-1))
def reach(g,start):
    """Undirected graph reachability."""
    seen=set();todo=[start]
    while todo:
        n=todo.pop()
        if n not in seen:seen.add(n);todo+=list(g[n]-seen)
    return seen
def scaled_z(z):
    """Retain upper human-height floors; deepen underground levels."""
    return z*10 if z<0 else z
def trim(a,b,size):
    """Intersection of center line with rectangular room edge."""
    dx=b[0]-a[0];dy=b[1]-a[1]
    t=min(size[0]/(2*abs(dx)) if dx else math.inf,size[1]/(2*abs(dy)) if dy else math.inf)
    return [a[0]+t*dx,a[1]+t*dy,a[2]]
def make_tunnel(k,a,b,kind):
    """Human-scale corridor and intermediate points no more than 100m apart."""
    p=trim(a['xyz'],b['xyz'],a['size_m']);q=trim(b['xyz'],a['xyz'],b['size_m'])
    length=math.dist(p,q);assert length>0
    count=max(1,math.ceil(length/100))
    pts=[[round(x+(y-x)*j/count,4) for x,y in zip(p,q)] for j in range(count+1)]
    if kind=='secret':w,h=1.8,2.4
    elif kind=='boss_gate':w,h=5,4.5
    elif 'low_tunnel' in (a['kind'],b['kind']):w,h=2.2,2.4
    elif p[2]>=0:w,h=5.5,0
    else:w,h=4.5,3.6
    # Low clearance occurs in a short choke point, not the entire hundreds-of-meters corridor.
    choke={'at_m':length/2,'length_m':4,'height_m':1.4} if 'low_tunnel' in (a['kind'],b['kind']) else None
    return {'id':f'T{k:03d}','a':a['id'],'b':b['id'],'kind':kind,'z':p[2],'clear_width_m':w,'clear_height_m':h,
            'centerline':pts,'length_m':round(length,3),'markers':[{'xyz':v,'feature':'punkt orientacyjny / zasób / wnęka'} for v in pts[1:-1]],'low_choke':choke}
def make_shaft(k,a,b):
    """Preserve alignment, subdivide tall shafts into 6m spans."""
    lo,hi=sorted([a['xyz'][2],b['xyz'][2]])
    return {'id':f'V{k:02d}','a':a['id'],'b':b['id'],'xy':a['xyz'][:2],'low_m':lo,'high_m':hi,
            'shaft_size_m':[8,8],'landings_m':list(range(lo+6,hi,6)),'design':'schody' if hi-lo<=6 else 'winda i sekcje drabin awaryjnych'}
def add_branch(nodes,edges,base,direction,kind,dist,name):
    """Place a localized optional side chamber in a free grid direction."""
    p=nodes[base];x,y,z=p['xyz'];dx,dy=direction
    rid=f'{kind}_{len(nodes):03d}'
    nodes[rid]={'id':rid,'xyz':[x+dx*dist,y+dy*dist,z],'kind':kind,'size_m':list(DIMS[kind]),'name':name,'enemy_plan':[]}
    edges.append((base,rid,'secret' if kind=='secret_cache' else 'boss_gate' if kind=='boss_reward' else 'walk'))
    return rid
def derive(v,index):
    """Expand former modular cells into a network of real-scale sector hubs."""
    cells={(c['xy'][0],c['xy'][1],l['elevation_m']):c['type'] for l in v['levels'] for c in l['cells']}
    xs,ys,zs=zip(*cells);span=max(max(xs)-min(xs),max(ys)-min(ys))
    pitch=round(TARGETS[index]/span,4)
    theme,mini,boss,setting=THEMES[index]
    nodes={};keys={};edges=[];secret_pairs=set();shaft_cells=set()
    for l in v['levels']:
        for aa,bb in l['secret_edges']:secret_pairs.add(frozenset(((*aa,l['elevation_m']),(*bb,l['elevation_m']))))
    for s in v['vertical_links']:
        for z in [s['high_m'],s['low_m']]:shaft_cells.add((*s['xy'],z))
    for j,(key,kind) in enumerate(sorted(cells.items(),key=lambda kv:(-kv[0][2],kv[0][0],kv[0][1])),1):
        x,y,z=key;rid=f'N{j:03d}';keys[key]=rid;kind='shaft' if key in shaft_cells else kind
        nodes[rid]={'id':rid,'xyz':[round(x*pitch,4),round(y*pitch,4),scaled_z(z)],'kind':kind,'size_m':list(DIMS[kind]),'name':f'{kind} {j}','enemy_plan':[],'source_cell':list(key)}
    for key,rid in keys.items():
        x,y,z=key
        for dx,dy in [(1,0),(0,1)]:
            k=(x+dx,y+dy,z)
            if k in keys:edges.append((rid,keys[k],'secret' if frozenset((key,k)) in secret_pairs else 'walk'))
    for s in v['vertical_links']:
        a=keys[(*s['xy'],s['high_m'])];b=keys[(*s['xy'],s['low_m'])];edges.append((a,b,'vertical'))
    # Set optional exits and encounters on existing nodes or empty directions. New branch
    # directions are reserved so no later branch collides with that corridor.
    used=set()
    def choose(level,kind,prefer_far=True):
        """Choose free side direction; prefer interior bounds to limit the footprint."""
        options=[]
        for key,rid in keys.items():
            x,y,z=key
            if z!=level or nodes[rid]['kind'] in ('secret_cache','portal','cache','low_tunnel','entrance','shaft'):continue
            for dx,dy in DIRS:
                if (x+dx,y+dy,z) in keys or (rid,dx,dy) in used:continue
                inside=(min(xs)<=x+dx*.2<=max(xs) and min(ys)<=y+dy*.2<=max(ys))
                options.append((int(inside),x+y if prefer_far else -x-y,rid,dx,dy))
        if not options:raise ValueError((v['id'],level,kind))
        _,_,rid,dx,dy=max(options);used.add((rid,dx,dy));return rid,(dx,dy)
    entrance=next(r for r in nodes.values() if r['kind']=='entrance')
    # The escape is a separate surface opening, not gated by bosses.
    base,d=choose(0,'exit');ex=add_branch(nodes,edges,base,d,'exit',55,'Wyjście alternatywne')
    base,d=choose(0,'safe_checkpoint',False);add_branch(nodes,edges,base,d,'safe_checkpoint',45,'Bezpieczny obóz')
    deep=min(zs) if min(zs)<0 else max(zs)
    # Both boss rooms branch off a regular route, and the final reward is beyond the boss only.
    base,d=choose(deep,'boss');br=add_branch(nodes,edges,base,d,'boss',68,boss);nodes[br]['enemy_plan']=[boss]
    rew=add_branch(nodes,edges,br,d,'boss_reward',44,'Skarbiec bossa')
    # Reserve same local direction at hub and take different anchor/direction for miniboss.
    base,d=choose(deep,'miniboss');mr=add_branch(nodes,edges,base,d,'miniboss',48,mini);nodes[mr]['enemy_plan']=[mini]
    if not any(n['kind']=='secret_cache' for n in nodes.values()):
        base,d=choose(deep,'secret_cache');add_branch(nodes,edges,base,d,'secret_cache',42,'Tajna skrytka')
    for lev in sorted(set(zs)):
        candidates=[n for n in nodes.values() if n['xyz'][2]==scaled_z(lev) and n['kind'] in ('corridor','room')]
        for j,r in enumerate(candidates):
            if j%max(2,len(candidates)//4)==0:
                r['kind']='elite' if j and j%4==0 else 'encounter';r['size_m']=list(DIMS[r['kind']]);r['enemy_plan']=[theme]
    tunnels=[];shafts=[]
    for a,b,kind in edges:
        if kind=='vertical':shafts.append(make_shaft(len(shafts)+1,nodes[a],nodes[b]))
        else:tunnels.append(make_tunnel(len(tunnels)+1,nodes[a],nodes[b],kind))
    return {'id':v['id'],'name':v['name'],'setting':setting,'theme':theme,'miniboss':mini,'boss':boss,
            'source':'catalog_v1_topology','target_center_span_m':TARGETS[index],
            'rooms':list(nodes.values()),'tunnels':tunnels,'shafts':shafts,'stream_sector_m':128}
def r11(data):
    """Preserve detailed R11 geometry and metadata as authored in PR93."""
    return {'id':'R11','name':'Stara kopalnia','setting':THEMES[10][3],'theme':THEMES[10][0],'miniboss':THEMES[10][1],'boss':THEMES[10][2],
            'source':'R11-DETAILED unchanged','target_center_span_m':1500,'rooms':data['rooms'],'tunnels':data['tunnels'],'shafts':data['shafts'],'stream_sector_m':128}
def metrics(p):
    """Compute actual bounding dimensions of chamber footprints and total connection lengths."""
    rs=p['rooms'];bounds=[(min(r['xyz'][k]-r['size_m'][k]/2 for r in rs),max(r['xyz'][k]+r['size_m'][k]/2 for r in rs)) for k in (0,1)]
    dims=[round(b-a,1) for a,b in bounds];levels=sorted({r['xyz'][2] for r in rs},reverse=True)
    return {'extent_m':dims,'levels_m':levels,'rooms':len(rs),'tunnels':len(p['tunnels']),'shafts':len(p['shafts']),
            'corridor_m':round(sum(t['length_m'] for t in p['tunnels'])),'poi':sum(len(t['markers']) for t in p['tunnels']),
            'landings':sum(len(s['landings_m']) for s in p['shafts']),
            'encounters':sum(bool(r['enemy_plan']) for r in rs),'caches':sum(r['kind'] in ('cache','secret_cache','boss_reward') for r in rs),
            'secret_caches':sum(r['kind']=='secret_cache' for r in rs)}
def overlaps(a,b):
    """Check room footprint overlap on the same elevation."""
    if a['xyz'][2]!=b['xyz'][2]:return False
    return all(abs(a['xyz'][k]-b['xyz'][k])<(a['size_m'][k]+b['size_m'][k])/2 for k in (0,1))
def proper_cross(a,b,c,d):
    """Detect strict crossings of two planar centerlines."""
    def orient(p,q,r):return (q[0]-p[0])*(r[1]-p[1])-(q[1]-p[1])*(r[0]-p[0])
    return orient(a,b,c)*orient(a,b,d)<0 and orient(c,d,a)*orient(c,d,b)<0
def validate(p):
    """Verify all locations, optional secrets, boss reward gate, shafts, scale and reachability."""
    rs={r['id']:r for r in p['rooms']};m=metrics(p);assert len(rs)==len(p['rooms'])
    assert 1000<=max(m['extent_m'])<=2000,(p['id'],m['extent_m'])
    assert not any(overlaps(a,b) for a,b in itertools.combinations(p['rooms'],2)),p['id']
    for a,b in itertools.combinations(p['tunnels'],2):
        if a['z']==b['z'] and not {a['a'],a['b']}&{b['a'],b['b']}:
            assert not proper_cross(a['centerline'][0],a['centerline'][-1],b['centerline'][0],b['centerline'][-1]),(p['id'],a['id'],b['id'])
    g={r:set() for r in rs};normal={r:set() for r in rs};escape={r:set() for r in rs}
    for t in p['tunnels']:
        a,b=rs[t['a']],rs[t['b']];assert a['xyz'][2]==b['xyz'][2]==t['z']
        assert 1.8<=t['clear_width_m']<=6
        pts=t['centerline'];assert all(0<math.dist(x,y)<=100.001 for x,y in zip(pts,pts[1:])),(p['id'],t['id'])
        assert math.dist(pts[0],trim(a['xyz'],b['xyz'],a['size_m']))<.002
        assert math.dist(pts[-1],trim(b['xyz'],a['xyz'],b['size_m']))<.002
    for s in p['shafts']:
        a,b=rs[s['a']]['xyz'],rs[s['b']]['xyz'];assert a[:2]==b[:2]==s['xy']
        levels=[s['low_m']]+s['landings_m']+[s['high_m']]
        assert all(0<q-r<=6 for r,q in zip(levels,levels[1:]))
        assert {levels[0],levels[-1]}=={a[2],b[2]}
    for e in p['tunnels']+p['shafts']:
        a,b=e['a'],e['b'];g[a].add(b);g[b].add(a)
        if e.get('kind') not in ('secret','boss_gate'):
            normal[a].add(b);normal[b].add(a)
            if not any(rs[n]['kind'] in ('boss','miniboss') for n in (a,b)):escape[a].add(b);escape[b].add(a)
    entry,=[r for r in rs if rs[r]['kind']=='entrance']
    exits={r for r in rs if rs[r]['kind']=='exit'};assert exits and exits<=reach(escape,entry)
    assert reach(g,entry)==set(rs)
    assert {r for r in rs if rs[r]['kind'] not in ('secret_cache','boss_reward')}<=reach(normal,entry)
    assert all(r not in reach(normal,entry) for r in rs if rs[r]['kind']=='boss_reward')
    assert all(r not in reach(normal,entry) for r in rs if rs[r]['kind']=='secret_cache')
    assert sum(r['kind']=='boss' for r in rs.values())==sum(r['kind']=='miniboss' for r in rs.values())==1
    assert all(not r['enemy_plan'] for r in rs.values() if r['kind'] in ('safe_checkpoint','entrance','exit'))
    return m
def generate(old,mine):
    """Produce all 20 layouts and attach verified metrics."""
    plans=[]
    for i,v in enumerate(old['variants']):
        p=r11(mine) if v['id']=='R11' else derive(v,i)
        p['metrics']=validate(p);plans.append(p)
    assert len(plans)==20
    return {'schema_version':2,'status':'design_only_not_ue_runtime','units':'meters','variants':plans,
            'rule':'Human-scale rooms; former modular cells are sector hubs, not scaled rooms. Underground elevations ×10; above-ground floors at original elevations. Surface paths/upper terraces require terrain authoring.'}
if __name__=='__main__':
    import sys
    p=generate(json.loads((ROOT/'source_catalog.json').read_text()),json.loads((ROOT/'source_r11.json').read_text()))
    Path(sys.argv[1]).write_text(json.dumps(p,ensure_ascii=False,separators=(',',':'))+'\n')
    for v in p['variants']:print(v['id'],v['metrics'])
