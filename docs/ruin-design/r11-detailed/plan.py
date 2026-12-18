"""Generate detailed design coordinates from the approved macro graph; no UE runtime."""
import json, math
from pathlib import Path
from collections import Counter
ROOT=Path(__file__).parent
NAMES={
'entry':'Brama górnicza','yard':'Opuszczona osada','shaft_a_top':'Szyb A - wlot','exit':'Wyjście awaryjne',
'shaft_a_bottom':'Szyb A - dno','gallery':'Galeria żelaza','workshop':'Magazyn i warsztat','junction':'Węzeł transportowy',
'guard':'Posterunek elity','shaft_b_top':'Szyb B - wlot','escape_gallery':'Chodnik ewakuacyjny','escape_shaft':'Szyb D - dno',
'shaft_b_bottom':'Szyb B - dno','lower_junction':'Rozwidlenie żył','ore_cave':'Komora minerałów','ore_cache':'Ukryty depozyt',
'nest':'Gniazdo stworzeń','foreman':'Arena Ślepego Sztygara','rest':'Punkt odpoczynku','shaft_c_top':'Szyb C - wlot',
'shaft_c_bottom':'Szyb C - dno','deep_junction':'Węzeł Otchłani','deep_gallery':'Galeria głębin','relic':'Ukryty relikt',
'arena_approach':'Przedsionek sanktuarium','boss':'Arena Strażnika Głębin','reward':'Komora nagrody'}
DIMS={'entrance':(18,16,5),'exit':(14,12,5),'safe_checkpoint':(22,18,5),'shaft':(12,12,5),
      'encounter':(28,20,7),'cache':(18,14,4),'junction':(13,13,4),'elite':(24,22,6),
      'secret_cache':(10,8,3),'miniboss':(28,26,9),'boss':(36,32,12),'boss_reward':(18,16,5)}
ENCOUNTERS={'gallery':['Szczury jaskiniowe','Górnicy widma'],'guard':['Elitarny Górnik widmo'],
'ore_cave':['Skalne pełzacze'],'nest':['Elitarny Opancerzony pełzacz'],'foreman':['Ślepy Sztygar'],
'deep_gallery':['Cienie Otchłani'],'boss':['Strażnik Głębin']}
POIS=['podpory / światło','odnoga serwisowa','żyły minerałów','ruiny wózka','punkt orientacyjny']
def distance(p,q):
    """Euclidean metric in meters."""
    return math.dist(p,q)
def trim(p,q,dim):
    """Intersect the center-to-center segment with its room's rectangle."""
    dx,dy=q[0]-p[0],q[1]-p[1]
    t=min(dim[0]/(2*abs(dx)) if dx else math.inf,dim[1]/(2*abs(dy)) if dy else math.inf)
    return [p[0]+t*dx,p[1]+t*dy,p[2]]
def subsections(p,q,limit=100):
    """Split the corridor into equally spaced physical sections."""
    count=max(1,math.ceil(distance(p,q)/limit))
    return [[round(a+(b-a)*i/count,4) for a,b in zip(p,q)] for i in range(count+1)]
def make_plan(macro):
    """Translate sector graph into sized rooms, connectors, landings and gameplay markers."""
    rooms=[]
    for n in macro['nodes']:
        ident=n['id']; kind=n['kind']
        dims=list(DIMS[kind])
        if ident=='yard':dims=[64,42,6]
        r=dict(n,name=NAMES[ident],size_m=dims,enemy_plan=ENCOUNTERS.get(ident,[]),
               safe=kind in ('entrance','exit','safe_checkpoint'))
        rooms.append(r)
    byid={r['id']:r for r in rooms}
    tunnels=[];shafts=[]
    for i,(a,b,kind) in enumerate(macro['edges'],1):
        p,q=byid[a],byid[b]
        if kind=='vertical':
            low,high=sorted([p['xyz'][2],q['xyz'][2]])
            shafts.append(dict(id=f'V{len(shafts)+1}',a=a,b=b,xy=p['xyz'][:2],low_m=low,high_m=high,
                               shaft_size_m=[8,8],lift_clear_m=[3.5,3.5],walkway_clear_m=1.5,
                               landings_m=list(range(low+6,high,6)),design='winda + sekcje drabin awaryjnych; podesty co 6 m'))
            continue
        pa=trim(p['xyz'],q['xyz'],p['size_m']); pb=trim(q['xyz'],p['xyz'],q['size_m'])
        pts=subsections(pa,pb)
        width,height=(1.8,2.4) if kind=='secret' else (4.5,3.6)
        if p['xyz'][2]==0:width,height=6,0
        if kind=='boss_gate':width,height=5,4.5
        markers=[dict(xyz=pt,feature=POIS[(i+j)%len(POIS)]) for j,pt in enumerate(pts[1:-1],1)]
        tunnels.append(dict(id=f'T{i:02d}',a=a,b=b,kind=kind,z=pa[2],clear_width_m=width,
                            clear_height_m=height,centerline=pts,length_m=round(distance(pa,pb),3),
                            markers=markers,door='boss_clear' if kind=='boss_gate' else ('secret' if kind=='secret' else 'open')))
    return dict(id='R11-DETAILED',status='design_only',units='meters',rooms=rooms,tunnels=tunnels,shafts=shafts,
                stream_sector_m=128,grid_origin=[-64,-64],target_center_span_m=[1500,650],depth_m=150,
                notes=['Room sizes are inner design dimensions; floor extents may exceed center span.',
                       'Corridors are straight authored centerlines; excavation, corner mesh joins, walls, collision, navmesh and streaming remain pending.',
                       'Bosses and monsters are design placeholders, not instantiated AI.'])
def metrics(plan):
    """Return exact counts and represented corridor lengths for reporting."""
    return dict(rooms=len(plan['rooms']),tunnels=len(plan['tunnels']),shafts=len(plan['shafts']),
                corridor_m=round(sum(t['length_m'] for t in plan['tunnels'])),
                poisson_markers=sum(len(t['markers']) for t in plan['tunnels']),
                landings=sum(len(s['landings_m']) for s in plan['shafts']),
                enemy_zones=sum(bool(r['enemy_plan']) for r in plan['rooms']),
                kinds=dict(Counter(r['kind'] for r in plan['rooms'])))
def reach(graph,start):
    """Graph reachability for escape and reward validation."""
    seen=set();todo=[start]
    while todo:
        n=todo.pop()
        if n not in seen:seen.add(n);todo+=list(graph[n]-seen)
    return seen
def validate(plan):
    """Verify room clearance, segment continuity, shaft landings and gated topology."""
    rooms={r['id']:r for r in plan['rooms']}
    assert len(rooms)==len(plan['rooms'])
    assert sorted(set(r['xyz'][2] for r in rooms.values()))==[-150,-90,-30,0]
    graph={r:set() for r in rooms};normal={r:set() for r in rooms};escape={r:set() for r in rooms}
    for r in rooms.values():
        assert min(r['size_m'])>=2.4
        if r['safe']:assert not r['enemy_plan']
    for t in plan['tunnels']:
        p,q=rooms[t['a']],rooms[t['b']]
        assert p['xyz'][2]==q['xyz'][2]==t['z']
        assert min(t['clear_width_m'],max(2.4,t['clear_height_m']))>=1.8
        pts=t['centerline'];assert len(pts)>=2
        assert distance(pts[0],trim(p['xyz'],q['xyz'],p['size_m']))<.001
        assert distance(pts[-1],trim(q['xyz'],p['xyz'],q['size_m']))<.001
        assert all(0<distance(a,b)<=100.001 for a,b in zip(pts,pts[1:]))
        assert abs(sum(distance(a,b) for a,b in zip(pts,pts[1:]))-t['length_m'])<.002
    for s in plan['shafts']:
        p,q=rooms[s['a']]['xyz'],rooms[s['b']]['xyz']
        assert p[:2]==q[:2]==s['xy']
        levels=[s['low_m']]+s['landings_m']+[s['high_m']]
        assert all(0<b-a<=6 for a,b in zip(levels,levels[1:]))
        assert {levels[0],levels[-1]}=={p[2],q[2]}
    for e in plan['tunnels']+plan['shafts']:
        a,b=e['a'],e['b'];graph[a].add(b);graph[b].add(a)
        if e.get('kind') not in ('secret','boss_gate'):
            normal[a].add(b);normal[b].add(a)
            if not any(rooms[n]['kind'] in ('boss','miniboss') for n in (a,b)):
                escape[a].add(b);escape[b].add(a)
    assert reach(graph,'entry')==set(rooms)
    assert 'exit' in reach(escape,'entry') and 'exit' in reach(escape,'arena_approach')
    assert all(r['id'] not in reach(normal,'entry') for r in rooms.values() if r['kind']=='boss_reward')
    assert rooms['boss']['size_m']==[36,32,12]
    return metrics(plan)
if __name__=='__main__':
    import sys
    p=make_plan(json.loads((ROOT/'r11_macro.json').read_text()))
    print(validate(p))
    Path(sys.argv[1]).write_text(json.dumps(p,ensure_ascii=False,indent=2)+'\n')
