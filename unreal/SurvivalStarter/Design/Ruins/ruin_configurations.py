"""Twenty original modular ruin design layouts. Coordinates are local 3 m cells.
Design data only: not runtime UE geometry or terrain excavation.
"""
from collections import deque
import json
from pathlib import Path

TILE=3
# e entrance, h hall, r room, c cache, s secret cache, q clue, p portal,
# n low tunnel. A dot is no walkable cell. North/+Y is increasing row index.
TYPES={
    'e':'entrance','h':'corridor','r':'room','c':'cache','s':'secret_cache',
    'q':'clue','p':'portal','n':'low_tunnel',
}
# The original six archetypes are expanded as design proposals. Other fourteen are new.
# Elevation is the top of the walkable floor relative to ground level.
RAW=[
('Strażnica leśna','Lokalny posterunek z galerią i izbą strażnika',[(0,["ehhr","h..r","hhhc"]),(3,["..hr","..hc"])]),
('Kaplica w lesie','Nawa, zakrystia i krypta pod ołtarzem',[(0,["..c..","ehhhq","..r.."]),(-3,["..r..","..hhs","..n..","..c.."])]),
('Spalony dwór','Pokoje mieszkalne, piwnica i ukryty zapas',[(0,["ehhrr","h.c.r","hhhhh","..c.."]),(-3,["..r..","..hhh","..n.c","..s.."])]),
('Fort graniczny','Zewnętrzny obwód, galeria i magazyn pod fortem',[(0,["ehhrrr","h..r.c","hhhhhh","h.c..h","hhhhhh"]),(3,["...hrr","...h.c","...hhh"]),(-3,[".hhh..",".h.hhc",".rrr..","...q.."])]),
('Stare katakumby','Zejście do galerii grobowych i niszy pamięci',[(0,["ehr","..h"]),(-3,["..hhr","..h.c","..hhn","....q"]),(-6,["....h","..rhh","..n..","..s.."])]),
('Sanktuarium kamienia','Kaplica obwodowa prowadząca do dolnej sali',[(0,["..c..","ehhhq","..h.h","..hhh","....c"]),(-3,["..hhh","..h.h","..hhh","....q"]),(-6,["....h","...rr","...rq","...s."])]),
('Wieża obserwacyjna','Wąskie kondygnacje i podest na szczycie',[(0,["ehh","..r","..c"]),(3,[".rh",".hc"]),(6,[".hh",".rq"]),(9,[".rh",".h."])]),
('Ruiny młyna','Zachowana komora mechanizmu i tunel odpływowy',[(0,["ehrc","..h.","..rr"]),(-3,["..hhh","..n.h","....h","....c"]),(-6,["....h","..nhh","..s.."])]),
('Ufortyfikowany most','Dwie komory kontrolne, przejście pod nawierzchnią',[(0,["ehhhhhq","r.....r","hhhhhhr"]),(-3,["..hhhhh","..n...h","..c...q"])]),
('Grobowiec rodowy','Zejście z małego mauzoleum do dwóch krypt',[(0,["ehr","..q"]),(-3,["..hhh","..h.c","..hh.","...s."]),(-9,["..h..","..hhh","..c.q"])]),
('Stara kopalnia','Szyb główny oraz dwie bocznice wydobywcze',[(0,["ehhcr","..r.."]),(-3,["..hhhh","..n..c","..q..."]),(-9,["..h..","..hhh","..n.h","..c.q"]),(-15,["..h..","..n..","..hhh","..s.c"])]),
('Klasztor górski','Krużganki, cele, kaplica i piwnica pod sanktuarium',[(0,["ehhhrr","h....r","h.c..h","hhhhhh","...q.."]),(3,["....rr","....hc","....h."]),(-3,["...hhh","...h.c","...n..","...q.."])]),
('Podziemna cysterna','Zbiornik, obejście i kanał inspekcyjny',[(0,["ehrq","..h."]),(-3,["..hhhh","..h..h","..h..h","..hhhc"]),(-9,["..n..h","..n..h","..hhhh","..s..."])]),
('Karczma na trakcie','Piwnica z tajnym przejściem za magazynem',[(0,["ehrrc","h...r","hhhhh"]),(-3,["..hhh","..h.c","..hhn","....s"])]),
('Zatopiona strażnica','Wieża, krypty i głęboka sala inskrypcji (bez wody w projekcie)',[(0,["ehhrr","h..rc","hhhhh"]),(3,["...hr","...hc"]),(-3,[".hhhh",".n..h",".c..q"]),(-9,["....h","..nhh","..c.."])]),
('Twierdza na skale','Rozbudowana forteca z dwiema galeriami i przejściem pod murami',[(0,["ehhhrrr","h.....r","h.c...h","hhhhhhh","...q..."]),(3,["....hrr","....h.c","....hhh"]),(6,[".....hr",".....hc"]),(-3,[".hhhh..",".h..h..",".h..h..",".hhhc.."]),(-9,[".h...",".nhh.",".c.q."])]),
('Archiwum podziemne','Przedsionek, skrzydła dokumentów i skarbiec',[(0,["ehhq","..r."]),(-3,["..hhh","..h.h","..c.h","..hhh"]),(-6,["..hhhh","..h..h","..h..c","..hhhq"]),(-12,[".....h","...nhh","...c..","...s.."])]),
('Labirynt pod wzgórzem','Pętle, niski tunel, skrytki i bezpieczny powrót',[(0,["ehhr","..h."]),(-3,["..hhhhh","..h...h","..h.hhh","..hhh.c","....s.."]),(-9,["....hhh","....h.h","..hhh.h","..n...c","..q...."]),(-15,["..hhh..","..h.h..","..hhhhh","....h.c","....q.."])]),
('Miasto pod ruinami','Wielka sala, kilka pierścieni komunikacyjnych i skarbiec',[(0,["ehhhrr","h....r","hhhhhh"]),(3,["....hr","....hc"]),(-3,[".hhhhhh",".h....h",".h.rr.h",".hhh..h","...hhhh"]),(-9,[".hhhhhh",".h....h",".h....h",".hhhhhc","...q..."]),(-15,["...hhhh","...h..h","...hhhc","...s..."])]),
('Głębia portalu','Wielopoziomowe sanktuarium, finałowa komnata i opcjonalne nisze',[(0,["ehhrr","..h.q"]),(-3,["..hhhh","..h..c","..hhhq"]),(-6,["..hrhr","..h..h","..hhhh",".....s"]),(-12,["....hh","..nhhh","..c..q"]),(-18,["..hhhq","..h...","..hhhp","....s."])]),
]

def neighbors(p):
    """Four orthogonal grid neighbors."""
    x,y=p
    return ((x-1,y),(x+1,y),(x,y-1),(x,y+1))

def cells(rows):
    """Convert ASCII layer to coordinate/type dictionary, rejecting unknown symbols."""
    result={}
    for y,row in enumerate(rows):
        for x,t in enumerate(row):
            if t=='.':continue
            if t not in TYPES:raise ValueError(f'unknown cell {t}')
            result[x,y]=t
    return result

def reach(graph,start):
    """Breadth-first reachability across ordinary or vertical edges."""
    done={start};q=deque([start])
    while q:
        for v in graph[q.popleft()]:
            if v not in done:done.add(v);q.append(v)
    return done

def vertical_options(a,b,used,gap):
    """Enumerate aligned standing-height connector footprints, preferring stairs."""
    allowed={'h','r'}
    common={p for p in a.keys() & b.keys() if a[p] in allowed and b[p] in allowed}
    free=sorted(common-used)
    if gap==3:
        for p in free:
            for n in neighbors(p):
                if n in common and n not in used:yield p,'stairs',n
    for p in free:yield p,'ladder',None

def allocate_links(levels,maps,used,index=0):
    """Backtrack to avoid a stair reservation blocking the next shaft."""
    if index==len(levels)-1:return []
    high,low=levels[index:index+2];gap=high-low
    for p,kind,reserve in vertical_options(maps[high],maps[low],used[high]|used[low],gap):
        reserved={p} if reserve is None else {p,reserve}
        for z in (high,low):used[z].update(reserved)
        later=allocate_links(levels,maps,used,index+1)
        if later is not None:
            return [{'id':f'V{index+1}','high_m':high,'low_m':low,'xy':list(p),'kind':kind,
                     'stair_reserve_xy':list(reserve) if reserve else None,
                     'rest_platform_m':high-3 if gap>3 else None}]+later
        for z in (high,low):used[z].difference_update(reserved)
    return None

def build(index,raw):
    """Create horizontal doors, secret niches and aligned vertical connectors."""
    name,desc,defs=raw;maps={z:cells(rows) for z,rows in defs}
    levels=sorted(maps,reverse=True)
    links=allocate_links(levels,maps,{z:set() for z in maps})
    if links is None:raise ValueError('no aligned, disjoint vertical route')
    ls=[]
    for z in levels:
        cc=maps[z];secrets=[]
        for p,t in cc.items():
            if t=='s':
                adjacent=[n for n in neighbors(p) if n in cc]
                if len(adjacent)!=1:raise ValueError(f'secret cell must be a dead end: {name} {z} {p} {adjacent}')
                secrets.append([list(p),list(adjacent[0])])
        ls.append({'elevation_m':z,'cells':[{'xy':list(p),'type':TYPES[t]} for p,t in sorted(cc.items())],
                   'secret_edges':secrets})
    return {'id':f'R{index:02d}','name':name,'description':desc,'tile_m':TILE,
            'levels':ls,'vertical_links':links,'min_floor_m':min(levels),'max_floor_m':max(levels)}

def validate(config):
    """Reject disconnected routes, overlapping connector reservations, invalid secret edges and depths."""
    levels=config['levels'];table={l['elevation_m']:{tuple(c['xy']):c['type'] for c in l['cells']} for l in levels}
    nodes={(z,*p) for z,cc in table.items() for p in cc}
    graph={p:set() for p in nodes};ordinary={p:set() for p in nodes}
    entries=[(z,*p) for z,cc in table.items() for p,t in cc.items() if t=='entrance']
    assert len(entries)==1 and entries[0][0]==0 and entries[0][1]==0
    secret=set()
    for l in levels:
        z=l['elevation_m']
        for a,b in l['secret_edges']:
            secret.add(frozenset(((z,*a),(z,*b))))
    for z,x,y in nodes:
        a=(z,x,y)
        for u,v in neighbors((x,y)):
            b=(z,u,v)
            if b in nodes:
                graph[a].add(b)
                if frozenset((a,b)) not in secret:ordinary[a].add(b)
    occupied=set()
    for link in config['vertical_links']:
        h,l=link['high_m'],link['low_m'];p=tuple(link['xy'])
        assert 0<h-l<=6
        assert (link['kind']=='stairs') == (link['stair_reserve_xy'] is not None)
        assert link['rest_platform_m']==(h-3 if h-l>3 else None)
        for z in (h,l):
            for q in (p,tuple(link['stair_reserve_xy']) if link['stair_reserve_xy'] else None):
                if q is None:continue
                key=(z,*q);assert key in nodes and key not in occupied
                assert table[z][q] in ('corridor','room')
                occupied.add(key)
        a,b=(h,*p),(l,*p)
        for g in (graph,ordinary):g[a].add(b);g[b].add(a)
    assert reach(graph,entries[0])==nodes,(config['name'],'unreachable',nodes-reach(graph,entries[0]))
    required={n for n in nodes if table[n[0]][n[1:]]!='secret_cache'}
    assert required<=reach(ordinary,entries[0]),(config['name'],'blocked required route',required-reach(ordinary,entries[0]))
    assert any(t in ('cache','secret_cache') for cc in table.values() for t in cc.values())
    assert config['min_floor_m']==min(table) and config['max_floor_m']==max(table)
    return len(nodes),len(secret)

def generate():
    """Generate and validate the 20 unique design configurations."""
    result=[];shapes=set()
    for i,raw in enumerate(RAW,1):
        try:
            item=build(i,raw);counts=validate(item)
        except Exception as exc:
            raise RuntimeError(f'Configuration {i} {raw[0]}: {exc}') from exc
        shape=tuple((l['elevation_m'],tuple(tuple(c['xy']) for c in l['cells'])) for l in item['levels'])
        assert shape not in shapes;shapes.add(shape)
        print(item['id'],item['name'],len(item['levels']),item['min_floor_m'],counts)
        result.append(item)
    assert len(result)==20 and len(shapes)==20
    return {'schema_version':1,'status':'design_only_not_ue_runtime','units':'meters','module_rules':{'grid_tile_m':3,'nominal_wall_thickness_m':0.28,'door_width_m':1.8,'door_height_m':2.4,'low_tunnel_clearance_m':1.4,'stair_reservation_length_m':6,'max_ladder_span_m':6,'design_note':'Stair reserve indicates both endpoint floors; collision and functional climbing not tested. Deep layouts require authored terrain excavation.'},'variants':result}

if __name__=='__main__':
    dest=Path(__import__('sys').argv[1])
    dest.write_text(json.dumps(generate(),ensure_ascii=False,indent=2)+'\n',encoding='utf-8')
