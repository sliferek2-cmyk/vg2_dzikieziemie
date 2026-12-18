"""Vector A3 ruin design catalog generated from validated design JSON."""
import json,sys,math
from pathlib import Path
from reportlab.pdfgen import canvas
from reportlab.lib.pagesizes import A3,landscape
from reportlab.lib.colors import HexColor
from reportlab.pdfbase import pdfmetrics
from reportlab.pdfbase.ttfonts import TTFont
pdfmetrics.registerFont(TTFont('D','/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf'))
pdfmetrics.registerFont(TTFont('DB','/usr/share/fonts/truetype/dejavu/DejaVuSans-Bold.ttf'))
W,H=landscape(A3)
PAPER='#faf8f2'; INK='#263b36'; MUTED='#69776e'; LINE='#cbd4c8'; WALL='#394b47'
COLORS={'entrance':'#d7e8d8','corridor':'#e9e3d2','room':'#f0eadd','cache':'#f2dfb6','secret_cache':'#f1d8b8',
        'clue':'#d9e8ea','portal':'#dcd5e8','low_tunnel':'#cbd7d1'}
GREEN='#3c775c'; BLUE='#3d7489'; GOLD='#bb8136'; SECRET='#ae643d'; PURPLE='#72558c'

def col(hexcode):
    """Use one consistent print-safe palette."""
    return HexColor(hexcode)

def txt(c,x,y,t,n=10,b=False,color=INK,align='left'):
    """Draw Polish labels in embedded fonts."""
    c.setFont('DB' if b else 'D',n);c.setFillColor(col(color))
    {'left':c.drawString,'center':c.drawCentredString,'right':c.drawRightString}[align](x,y,t)

def line(c,a,b,color=INK,width=.8,dash=None):
    """Vector line, optionally dashed."""
    c.setStrokeColor(col(color));c.setLineWidth(width);c.setDash(dash or [])
    c.line(*a,*b);c.setDash([])

def rect(c,x,y,w,h,fill,stroke=None,lw=.5):
    """Filled vector rectangle with optional outline."""
    c.setFillColor(col(fill));c.setStrokeColor(col(stroke or fill));c.setLineWidth(lw)
    c.rect(x,y,w,h,fill=1,stroke=int(stroke is not None))

def arrow(c,a,b,color=GREEN):
    """Direction marker; not a new game mechanic."""
    line(c,a,b,color,1.3);t=math.atan2(b[1]-a[1],b[0]-a[0])
    for ang in (-.6,.6):line(c,b,(b[0]-7*math.cos(t+ang),b[1]-7*math.sin(t+ang)),color,1.3)

def diamond(c,x,y,color=BLUE):
    """Clue/portal symbol."""
    p=c.beginPath();p.moveTo(x,y+5);p.lineTo(x+5,y);p.lineTo(x,y-5);p.lineTo(x-5,y);p.close()
    c.setFillColor(col(color));c.drawPath(p,fill=1,stroke=0)

def fmt(z):
    """Signed floor elevation relative to ground."""
    return (f'+{z}' if z>0 else str(z))+' m'

def symbols(c,x,y,t):
    """Icons centered in a cell for optional gameplay objects."""
    if t in ('cache','secret_cache'):rect(c,x-4,y-4,8,7,GOLD if t=='cache' else SECRET,INK,.5)
    elif t=='clue':diamond(c,x,y)
    elif t=='portal':diamond(c,x,y,PURPLE);c.setStrokeColor(col(PURPLE));c.circle(x,y,8,fill=0,stroke=1)
    elif t=='low_tunnel':txt(c,x,y-3,'N',8,True,BLUE,'center')

def bounds(v):
    """Shared local XY envelope of every floor for aligned prints."""
    return (1+max(c['xy'][0] for l in v['levels'] for c in l['cells']),1+max(c['xy'][1] for l in v['levels'] for c in l['cells']))

def edge(c,a,b,door=False,secret=False,external_entry=False):
    """Render a solid wall or a real 1.8 m doorway gap in a 3 m module."""
    if not door:
        line(c,a,b,WALL,2.1);return
    vx=b[0]-a[0];vy=b[1]-a[1]
    aa=(a[0]+vx*.2,a[1]+vy*.2);bb=(a[0]+vx*.8,a[1]+vy*.8)
    line(c,a,aa,WALL,2.1);line(c,bb,b,WALL,2.1)
    if secret:line(c,aa,bb,SECRET,2.0,[3,2])

def plan(c,v,level,box,scale):
    """Draw a floor-plan schematic with shared XY scale and connector reservations."""
    x,y,w,h=box;z=level['elevation_m'];cells={tuple(t['xy']):t['type'] for t in level['cells']}
    rect(c,x,y,w,h,'#ffffff',LINE,.8)
    txt(c,x+12,y+h-22,'Poziom '+fmt(z),15,True)
    txt(c,x+w-12,y+h-22,f'{len(cells)*9} m²*',9,False,MUTED,'right')
    line(c,(x+12,y+h-30),(x+w-12,y+h-30),LINE,.5)
    nx,ny=bounds(v);ox=x+(w-nx*scale)/2;oy=y+20+(h-62-ny*scale)/2
    for (a,b),t in cells.items():
        px=ox+a*scale;py=oy+b*scale
        rect(c,px,py,scale,scale,COLORS[t],LINE,.35)
        symbols(c,px+scale/2,py+scale/2,t)
    secret={frozenset((tuple(a),tuple(b))) for a,b in level['secret_edges']}
    for (a,b),t in cells.items():
        px=ox+a*scale;py=oy+b*scale
        ed=[((-1,0),(px,py),(px,py+scale)),((1,0),(px+scale,py),(px+scale,py+scale)),((0,-1),(px,py),(px+scale,py)),((0,1),(px,py+scale),(px+scale,py+scale))]
        for (dx,dy),p,q in ed:
            n=(a+dx,b+dy)
            if n not in cells:
                edge(c,p,q,door=(t=='entrance' and dx==-1))
            elif dx==1 or dy==1:
                hidden=frozenset(((a,b),n)) in secret
                if hidden or cells[n]!=t:edge(c,p,q,True,hidden)
        if t=='entrance':
            arrow(c,(px-13,py+scale/2),(px+6,py+scale/2))
            txt(c,px-9,py+scale/2+7,'WEJ.',7,True,GREEN,'center')
    for link in v['vertical_links']:
        if z not in (link['high_m'],link['low_m']):continue
        a,b=link['xy'];px=ox+a*scale;py=oy+b*scale
        if link['kind']=='stairs':
            ra,rb=link['stair_reserve_xy'];rx=ox+min(a,ra)*scale;ry=oy+min(b,rb)*scale
            rw=(abs(a-ra)+1)*scale;rh=(abs(b-rb)+1)*scale
            rect(c,rx+2,ry+2,rw-4,rh-4,'#a9c8b7',GREEN,.6)
            # dashed hatch denotes reserved footprint rather than built treads.
            if rw>rh:
                for j in range(1,8):line(c,(rx+j*rw/8,ry+3),(rx+j*rw/8,ry+rh-3),GREEN,.35)
            else:
                for j in range(1,8):line(c,(rx+3,ry+j*rh/8),(rx+rw-3,ry+j*rh/8),GREEN,.35)
        else:
            c.setFillColor(col('#ffffff'));c.setStrokeColor(col(BLUE));c.setLineWidth(1.2)
            c.circle(px+scale/2,py+scale/2,8,fill=1,stroke=1)
        txt(c,px+scale/2,py+scale/2-3,link['id'],8,True,INK,'center')
        txt(c,px+scale/2,py+scale/2+7,'↑' if z==link['low_m'] else '↓',8,True,INK,'center')
    line(c,(x+15,y+12),(x+15+scale,y+12),MUTED,1.4)
    for xx in (x+15,x+15+scale):line(c,(xx,y+9),(xx,y+15),MUTED,.65)
    txt(c,x+20+scale,y+9,'3 m',8,False,MUTED)
    arrow(c,(x+w-19,y+10),(x+w-19,y+27),MUTED);txt(c,x+w-19,y+30,'+Y',7,False,MUTED,'center')

def section(c,v,x,y,w,h):
    """Proportional vertical diagram showing real signed floor elevations and shaft lengths."""
    rect(c,x,y,w,h,'#ffffff',LINE,.8);txt(c,x+14,y+h-22,'Profil pionowy',15,True)
    txt(c,x+14,y+h-39,'Rzędne względem terenu (0 m)',9,False,MUTED)
    top=y+h-67;bottom=y+58
    lo=v['min_floor_m'];hi=v['max_floor_m']
    def zz(z):return bottom+(z-lo)/(max(3,hi-lo))*(top-bottom)
    terrain=zz(0)
    if terrain>bottom:rect(c,x+12,bottom,w-24,terrain-bottom,'#e7e2d6')
    line(c,(x+12,terrain),(x+w-12,terrain),GREEN,.9,[4,3])
    for l in v['levels']:
        z=l['elevation_m'];yy=zz(z)
        line(c,(x+45,yy),(x+w-20,yy),WALL,2)
        txt(c,x+39,yy-3,fmt(z),10,True,INK,'right')
        txt(c,x+w-18,yy+5,'TEREN' if z==0 else 'PIĘTRO' if z>0 else 'TUNEL',8,False,MUTED,'right')
    for ix,d in enumerate(v['vertical_links']):
        yy1=zz(d['high_m']);yy2=zz(d['low_m'])
        xx=x+65+(ix%2)*29;color=GREEN if d['kind']=='stairs' else BLUE
        line(c,(xx,yy1),(xx,yy2),color,2.0,[4,2] if d['kind']=='ladder' else None)
        txt(c,xx+5,(yy1+yy2)/2,d['id']+' '+('S' if d['kind']=='stairs' else 'D'),9,True,color)
        if d['rest_platform_m'] is not None:
            yy=zz(d['rest_platform_m']);line(c,(xx-5,yy),(xx+5,yy),BLUE,1.2)
            txt(c,xx+15,yy-9,'podest',7,False,BLUE)
    txt(c,x+14,y+35,'S – rezerwa schodów   D – szyb / drabina',8,False,MUTED)
    txt(c,x+14,y+20,'Nie jest przekrojem terenu ani modelem 3D.',8,False,MUTED)

def page(c,v):
    """Assemble one A3 sheet containing all levels, vertical profile and legend."""
    rect(c,0,0,W,H,PAPER)
    txt(c,30,H-30,'DZIKIE ZIEMIE / KATALOG NOWYCH KONFIGURACJI',11,True,GREEN)
    txt(c,30,H-64,v['id']+'  '+v['name'],26,True)
    txt(c,30,H-86,v['description'],11,False,MUTED)
    n=len(v['levels']);loot=sum(i['type'] in ('cache','secret_cache') for l in v['levels'] for i in l['cells'])
    sec=sum(len(l['secret_edges']) for l in v['levels'])
    txt(c,W-30,H-40,f"{n} {'POZIOMY' if n<5 else 'POZIOMÓW'}  |  {fmt(v['min_floor_m'])} do {fmt(v['max_floor_m'])}",12,True,INK,'right')
    txt(c,W-30,H-61,f'{loot} skrytek  •  {sec} ukrytych przejść',11,False,MUTED,'right')
    txt(c,W-30,H-81,'KONCEPCJA DO IMPLEMENTACJI / NIE GOTOWA MAPA UE',9,True,SECRET,'right')
    x0=30;y0=104;top=H-104;h=top-y0;profile=227;gap=10;area=W-60-profile-gap
    cols=2 if n in (2,4) else 3;rows=(n+cols-1)//cols
    pw=(area-gap*(cols-1))/cols;ph=(h-gap*(rows-1))/rows
    nx,ny=bounds(v);s=min(54,(pw-48)/nx,(ph-62)/ny)
    for j,l in enumerate(v['levels']):
        xx=x0+(j%cols)*(pw+gap);yy=top-(1+j//cols)*ph-(j//cols)*gap
        plan(c,v,l,(xx,yy,pw,ph),s)
    # Empty slot on odd-level multi-row pages: dimensional assumptions.
    if n==5:
        xx=x0+2*(pw+gap);yy=y0
        rect(c,xx,yy,pw,ph,'#f1f3eb',LINE,.7)
        txt(c,xx+13,yy+ph-22,'Założenia konstrukcyjne',13,True)
        for i,t in enumerate(['Siatka 3 × 3 m','Prześwit drzwi 1,80 × 2,40 m','Tunel niski: 1,40 m wysokości','Szyb do 6 m z podestem co 3 m','Schody: rezerwa 2 modułów','Teren i kolizje do wykonania']):
            txt(c,xx+13,yy+ph-49-22*i,t,10,False,MUTED)
    section(c,v,W-30-profile,y0,profile,h)
    yy=82
    rect(c,30,yy-4,12,10,COLORS['corridor'],LINE);txt(c,48,yy-2,'Komunikacja',8.5)
    rect(c,135,yy-4,12,10,COLORS['room'],LINE);txt(c,153,yy-2,'Komnata',8.5)
    symbols(c,237,yy,'cache');txt(c,248,yy-2,'Skrytka',8.5)
    line(c,(320,yy),(338,yy),SECRET,2,[3,2]);txt(c,343,yy-2,'Tajne drzwi',8.5)
    symbols(c,437,yy,'clue');txt(c,448,yy-2,'Wskazówka',8.5)
    symbols(c,545,yy,'portal');txt(c,558,yy-2,'Portal',8.5)
    rect(c,625,yy-4,12,10,COLORS['low_tunnel'],LINE);txt(c,643,yy-2,'N = niski tunel',8.5)
    rect(c,760,yy-4,13,10,'#a9c8b7',GREEN);txt(c,780,yy-2,'V = połączenie pionowe',8.5)
    line(c,(30,65),(W-30,65),LINE,.65)
    txt(c,30,45,'* Powierzchnia nominalna modułów, przed odjęciem murów. Głębokość oznacza posadzkę względem poziomu terenu.',9,False,MUTED)
    txt(c,30,29,'Dane projektowe JSON • 20/20 układów spójnych w grafie • brak testu fizyki, wykopu, drabin i kolizji w UE.',8.5,False,MUTED)
    txt(c,W-30,29,'Rysunek modułowy / skala poglądowa',8.5,False,MUTED,'right')
    c.showPage()

def main():
    """Load verified catalog and create 20 printable vector pages."""
    src,dest=sys.argv[1:]
    data=json.loads(Path(src).read_text(encoding='utf-8'));c=canvas.Canvas(dest,pagesize=(W,H))
    c.setTitle('Dzikie Ziemie - 20 konfiguracji ruin')
    for v in data['variants']:page(c,v)
    c.save()

if __name__=='__main__':main()
