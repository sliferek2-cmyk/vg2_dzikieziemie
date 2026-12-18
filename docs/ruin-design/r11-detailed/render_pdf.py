"""Generate a vector A3 architectural game-design booklet from the R11 data."""
import json,sys,math
from pathlib import Path
from reportlab.pdfgen import canvas
from reportlab.lib.pagesizes import A3,landscape
from reportlab.lib.colors import HexColor
from reportlab.pdfbase import pdfmetrics
from reportlab.pdfbase.ttfonts import TTFont
W,H=landscape(A3)
for n,f in [('D','DejaVuSans'),('B','DejaVuSans-Bold')]:pdfmetrics.registerFont(TTFont(n,f'/usr/share/fonts/truetype/dejavu/{f}.ttf'))
INK='#23332f'; PAPER='#f7f5ed'; MUTED='#63716b'; LINE='#d0d5cc'; GREEN='#4e8a70'; GOLD='#c49642'; RED='#b35a45'; BLUE='#4c8492'; PURPLE='#79558e'
ROOM={'entrance':GREEN,'exit':GREEN,'safe_checkpoint':GREEN,'shaft':BLUE,'encounter':RED,'elite':RED,'miniboss':PURPLE,'boss':PURPLE,'cache':GOLD,'secret_cache':GOLD,'boss_reward':GOLD,'junction':'#bcb29a'}
def color(c):return HexColor(c)
def text(c,x,y,s,size=12,b=False,col=INK):
    """Polish vector text."""
    c.setFont('B' if b else 'D',size);c.setFillColor(color(col));c.drawString(x,y,s)
def centered(c,x,y,s,size=11,b=False,col=INK):
    """Centered labels."""
    c.setFont('B' if b else 'D',size);c.setFillColor(color(col));c.drawCentredString(x,y,s)
def rect(c,x,y,w,h,fill,stroke=None):
    """Rectangular panel."""
    c.setFillColor(color(fill));c.setStrokeColor(color(stroke or fill));c.setLineWidth(.6);c.rect(x,y,w,h,fill=1,stroke=int(bool(stroke)))
def line(c,a,b,col=INK,w=1,dash=None):
    """Stylized connection and scale."""
    c.setStrokeColor(color(col));c.setLineWidth(w);c.setDash(dash or []);c.line(*a,*b);c.setDash([])
def title(c,n,heading,sub):
    """Common page header and footer."""
    rect(c,0,0,W,H,PAPER);text(c,28,H-29,'DZIKIE ZIEMIE  /  R11-MACRO  /  PROJEKT LOKACJI',10,True,GREEN)
    text(c,28,H-67,heading,27,True);text(c,28,H-91,sub,12,False,MUTED)
    line(c,(28,32),(W-28,32),LINE);text(c,28,16,'Projekt koncepcyjno-techniczny • bez testu fizyki i rozgrywki UE 5.9',9,False,MUTED)
    text(c,W-62,16,f'{n}/7',9,True,MUTED)
def plot(c,p,z,frame,ids,overview=False):
    """Draw all corridor centerlines and rooms at the same metric scale within one panel."""
    x,y,w,h=frame;rect(c,x,y,w,h,'#ffffff',LINE)
    rs=[r for r in p['rooms'] if r['xyz'][2]==z];ts=[t for t in p['tunnels'] if t['z']==z]
    minx=min(r['xyz'][0]-r['size_m'][0]/2 for r in rs)-30;maxx=max(r['xyz'][0]+r['size_m'][0]/2 for r in rs)+30
    miny=min(r['xyz'][1]-r['size_m'][1]/2 for r in rs)-30;maxy=max(r['xyz'][1]+r['size_m'][1]/2 for r in rs)+30
    if overview:minx,maxx,miny,maxy=-40,1550,-50,700
    padding=25 if overview else 55
    scale=min((w-2*padding)/(maxx-minx),(h-2*padding)/(maxy-miny))
    ox=x+w/2-(minx+maxx)*scale/2;oy=y+h/2-(miny+maxy)*scale/2
    P=lambda v:(ox+v[0]*scale,oy+v[1]*scale)
    for gx in range(math.ceil(minx/128)*128,math.floor(maxx/128)*128+1,128):
        line(c,P((gx,miny)),P((gx,maxy)),LINE,.35)
    for gy in range(math.ceil(miny/128)*128,math.floor(maxy/128)*128+1,128):line(c,P((minx,gy)),P((maxx,gy)),LINE,.35)
    for t in ts:
        col=GOLD if t['kind']=='secret' else (PURPLE if t['kind']=='boss_gate' else '#777c70')
        pts=t['centerline'];width=max(.75,t['clear_width_m']*scale)
        for a,b in zip(pts,pts[1:]):line(c,P(a),P(b),col,width,[3,2] if t['kind']=='secret' else [])
        for m in t['markers']:
            px,py=P(m['xyz']);c.setFillColor(color('#809b8c'));c.circle(px,py,1.5,stroke=0,fill=1)
    for r in rs:
        px,py=P(r['xyz']);rw,rh=[v*scale for v in r['size_m'][:2]]
        rect(c,px-rw/2,py-rh/2,rw,rh,ROOM[r['kind']])
        if not overview:
            # Number symbol at true center; point icon is deliberately larger than scaled room.
            c.setFillColor(color(ROOM[r['kind']]));c.setStrokeColor(color('#ffffff'));c.setLineWidth(.6);c.circle(px,py,8,fill=1,stroke=1)
            centered(c,px,py-3,str(ids[r['id']]),7.5,True,'#ffffff')
    text(c,x+12,y+h-21,f'{z} m',13,True)
    base=200 if overview else 100
    sx,sy=x+14,y+16;line(c,(sx,sy),(sx+base*scale,sy),INK,1.8);line(c,(sx,sy-3),(sx,sy+3),INK,1);line(c,(sx+base*scale,sy-3),(sx+base*scale,sy+3),INK,1)
    text(c,sx,sy+5,f'{base} m',8)
    text(c,x+w-35,y+14,'↑ N',9,True)
    return rs,ts
def legend(c,x,y):
    """Map symbol definitions."""
    text(c,x,y,'LEGENDA',10,True,MUTED)
    for i,(label,col) in enumerate([('Bezpieczne',GREEN),('Szyb',BLUE),('Wrogowie',RED),('Boss / miniboss',PURPLE),('Skrytki',GOLD),('Węzeł',ROOM['junction'])]):
        xx=x+(i%3)*130; yy=y-20-19*(i//3)
        rect(c,xx,yy,10,10,col);text(c,xx+15,yy,label,9)
def cover(c,p,ids):
    """Four congruent overview maps and headline dimensions."""
    title(c,1,'Stara Kopalnia — cztery poziomy','Pełnoskalowe ruiny | 1500 × 650 m rozpiętości środków sektorów | do 150 m głębokości')
    for i,z in enumerate([0,-30,-90,-150]):
        plot(c,p,z,(28+(i%2)*573,375-(i//2)*289,565,278),ids,True)
    legend(c,30,68)
    text(c,530,68,'27 komnat   •   25 tras   •   4 szyby   •   26 podestów   •   7 stref wrogów',11,True)
    text(c,530,50,'5,117 km korytarzy między krawędziami komnat; symbole planu bez ścian.',9,False,MUTED)
    c.showPage()
def floor_page(c,p,z,n,ids,heading,sub):
    """Single floor with a scaled route map and readable room schedule."""
    title(c,n,heading,sub)
    rs,ts=plot(c,p,z,(28,124,810,600),ids)
    x=854;y=705; text(c,x,y,'POMIESZCZENIA / STREFY',14,True);y-=29
    for r in rs:
        sx,sy,sz=r['size_m'];rect(c,x,y-2,20,19,ROOM[r['kind']]);centered(c,x+10,y+3,str(ids[r['id']]),9,True,'#ffffff')
        text(c,x+28,y+5,r['name'],11,True);text(c,x+28,y-10,f'{sx} × {sy} × {sz} m',10,False,MUTED)
        if r['enemy_plan']:text(c,x+28,y-24,r['enemy_plan'][0],9,False,RED);y-=45
        else:y-=37
    text(c,x,170,f'{len(rs)} komnat   /   {len(ts)} odcinków',10,True)
    text(c,x,151,f'{sum(t["length_m"] for t in ts):.0f} m tras między komnatami',10,False,MUTED)
    legend(c,30,103);text(c,500,91,'Złota linia przerywana = tajne przejście. Kropki = punkty zainteresowania.',9,False,MUTED)
    text(c,500,73,'Siatka 128 m = proponowane sektory ładowania, nie gotowy streaming.',9,False,MUTED);c.showPage()
def section_page(c,p):
    """Accurately scaled vertical shafts with landing ticks and data."""
    title(c,6,'Przekrój pionowy i szyby','Głębokość posadzki względem wejścia; drabiny awaryjne i windy pozostają do implementacji.')
    x0=78;y0=190;scale=3.0
    for d in [0,-30,-90,-150]:
        y=y0+(d+150)*scale;line(c,(x0,y),(800,y),LINE,1);text(c,28,y-4,f'{d} m',10,True)
    for i,s in enumerate(p['shafts']):
        x=190+i*175;hi=y0+(s['high_m']+150)*scale;lo=y0+(s['low_m']+150)*scale
        rect(c,x-13,lo,26,hi-lo,'#d7e5df',BLUE)
        line(c,(x,lo),(x,hi),BLUE,2)
        for d in s['landings_m']:
            y=y0+(d+150)*scale;line(c,(x-13,y),(x+13,y),GREEN,1)
        label={'shaft_a_top':'A','shaft_b_top':'B','shaft_c_top':'C','escape_shaft':'D'}.get(s['a'],'D')
        centered(c,x,hi+13,f'SZYB {label}',12,True)
        centered(c,x,lo-17,f'{s["high_m"]-s["low_m"]} m',10)
    rect(c,850,180,310,465,'#ffffff',LINE)
    text(c,866,618,'STANDARD SZYBU',15,True)
    for j,s in enumerate(['Przekrój światła: 8 × 8 m','Winda: 3,5 × 3,5 m','Droga awaryjna: min. 1,5 m','Podest co 6 m','26 podestów łącznie','Drabiny z animacją wspinania','Wyjście D bez walki z bossem','Blokada upadku i test kolizji']):
        text(c,866,584-35*j,s,12,False,MUTED if j>4 else INK)
    text(c,28,104,'Ważne: rysunek przedstawia pionowe połączenia, nie rozrysowaną konstrukcję mechanizmu windy.',11,False,MUTED)
    c.showPage()
def arena(c):
    """Draw the boss arena at metric scale with marked functional zones."""
    title(c,7,'Strażnik Głębin — arena główna','Wymiary wewnętrzne 36 × 32 × 12 m | oznaczenia są projektem mechaniki, nie gotowym AI.')
    x,y=100,148;sc=15
    rect(c,x,y,36*sc,32*sc,'#e6e3d8',INK)
    for xx in range(0,37,4):line(c,(x+xx*sc,y),(x+xx*sc,y+32*sc),LINE,.5)
    for yy in range(0,33,4):line(c,(x,y+yy*sc),(x+36*sc,y+yy*sc),LINE,.5)
    for xx,yy in [(8,8),(28,8),(8,24),(28,24)]:rect(c,x+(xx-1)*sc,y+(yy-1)*sc,2*sc,2*sc,'#777a70')
    c.setStrokeColor(color(PURPLE));c.setFillColor(color('#d6c6df'));c.circle(x+18*sc,y+16*sc,5*sc,fill=1,stroke=1);centered(c,x+18*sc,y+16*sc-5,'BOSS',14,True,PURPLE)
    rect(c,x-24,y+14*sc,24,4*sc,GREEN);rect(c,x+36*sc,y+14*sc,26,4*sc,GOLD)
    text(c,x-21,y+18*sc+8,'Wejście',10,True,GREEN);text(c,x+36*sc-6,y+18*sc+8,'Nagroda',10,True,GOLD)
    line(c,(x,y-22),(x+36*sc,y-22),INK,1);centered(c,x+18*sc,y-40,'36 m',12)
    line(c,(x-43,y),(x-43,y+32*sc),INK,1);c.saveState();c.translate(x-53,y+16*sc);c.rotate(90);centered(c,0,0,'32 m',11);c.restoreState()
    rect(c,747,148,410,480,'#ffffff',LINE)
    text(c,767,596,'ZASADY WALKI I POWROTU',15,True)
    for i,(head,body) in enumerate([
        ('01  Przedsionek', 'Bezpieczny punkt przed wejściem.'),
        ('02  Arena', 'Filary i wolne przestrzenie do uników.'),
        ('03  Boss', 'Czytelne fazy; animacje do opracowania.'),
        ('04  Brama nagrody', 'Otwiera się po zaliczeniu walki.'),
        ('05  Powrót', 'Wyjście niezależne od nagrody i bossa.'),
        ('06  Stan świata', 'Zapis i autorytatywna nagroda w LAN.')]):
        yy=555-i*64;text(c,767,yy,head,12,True);text(c,767,yy-20,body,11,False,MUTED)
    c.showPage()
def main():
    """Generate seven sheets."""
    p=json.loads(Path(sys.argv[1]).read_text());ids={r['id']:i+1 for i,r in enumerate(p['rooms'])}
    c=canvas.Canvas(sys.argv[2],pagesize=(W,H));c.setTitle('R11 - Stara Kopalnia')
    cover(c,p,ids)
    for n,z,head,sub in [(2,0,'Poziom 0 m — osada i wejścia','Punkt przygotowania, szyb A i osobne wyjście D, rozmieszczone w terenie.'),(3,-30,'Poziom −30 m — galerie transportowe','Pierwsze strefy wrogów, warsztat i droga ewakuacji.'),(4,-90,'Poziom −90 m — kopalnia głęboka','Minerały, gniazda, tajny depozyt, opcjonalny miniboss i szyb C.'),(5,-150,'Poziom −150 m — Otchłań','Ukryty relikt, przedsionek, arena i komora nagrody.')]:floor_page(c,p,z,n,ids,head,sub)
    section_page(c,p);arena(c);c.save()
if __name__=='__main__':main()
