"""Vector catalog and raster index for all 20 full-scale ruin designs."""
import json,sys,math
from pathlib import Path
from reportlab.pdfgen import canvas
from reportlab.lib.pagesizes import A3,landscape
from reportlab.lib.colors import HexColor
from reportlab.pdfbase import pdfmetrics
from reportlab.pdfbase.ttfonts import TTFont
from PIL import Image,ImageDraw,ImageFont
W,H=landscape(A3)
for n,f in [('D','DejaVuSans'),('B','DejaVuSans-Bold')]:pdfmetrics.registerFont(TTFont(n,f'/usr/share/fonts/truetype/dejavu/{f}.ttf'))
PAPER='#f8f6ef';INK='#263a34';MUTED='#65766e';LINE='#d8ddd2';GREEN='#43816b';GOLD='#b98530';RED='#b05241';BLUE='#438398';PURPLE='#775493';GREY='#898878'
def typ(k):
    """Semantic map palette shared by renderers."""
    if k in ('entrance','exit','safe_checkpoint'):return GREEN
    if k=='shaft':return BLUE
    if k in ('encounter','elite'):return RED
    if k in ('boss','miniboss','portal'):return PURPLE
    if k in ('cache','secret_cache','boss_reward'):return GOLD
    return GREY
def mark(k):
    """Compact symbol; no labels for ordinary halls."""
    return {'entrance':'I','exit':'W','safe_checkpoint':'O','shaft':'V','boss':'B','miniboss':'M','secret_cache':'S','boss_reward':'N','portal':'P'}.get(k,'')
def rect(c,x,y,w,h,fill,stroke=None):
    """Draw panel."""
    c.setFillColor(HexColor(fill));c.setStrokeColor(HexColor(stroke or fill));c.setLineWidth(.6);c.rect(x,y,w,h,fill=1,stroke=int(bool(stroke)))
def txt(c,x,y,s,size=11,b=False,col=INK):
    """Draw Polish text."""
    c.setFont('B' if b else 'D',size);c.setFillColor(HexColor(col));c.drawString(x,y,s)
def center(c,x,y,s,size=9,b=False,col=INK):
    """Centered labels."""
    c.setFont('B' if b else 'D',size);c.setFillColor(HexColor(col));c.drawCentredString(x,y,s)
def line(c,a,b,col=INK,w=1,dash=None):
    """Route line."""
    c.setStrokeColor(HexColor(col));c.setLineWidth(w);c.setDash(dash or []);c.line(*a,*b);c.setDash([])
def bounds(v):
    """Use one consistent plan extent for every floor of a complex."""
    rs=v['rooms']
    return [min(r['xyz'][0] for r in rs)-65,max(r['xyz'][0] for r in rs)+65,min(r['xyz'][1] for r in rs)-65,max(r['xyz'][1] for r in rs)+65]
def panel(c,v,z,x,y,w,h,bnd):
    """Scaled room rectangles and route centerlines; colored symbols are enlarged."""
    rect(c,x,y,w,h,'#ffffff',LINE);txt(c,x+10,y+h-18,f'POZIOM {z:+d} m',12,True)
    lo,hi,bot,top=bnd;s=min((w-26)/(hi-lo),(h-49)/(top-bot))
    ox=x+w/2-(hi+lo)*s/2;oy=y+(h-12)/2-(bot+top)*s/2
    P=lambda v:(ox+s*v[0],oy+s*v[1])
    for gx in range(math.ceil(lo/128)*128,math.floor(hi/128)*128+1,128):line(c,P([gx,bot]),P([gx,top]),LINE,.28)
    for gy in range(math.ceil(bot/128)*128,math.floor(top/128)*128+1,128):line(c,P([lo,gy]),P([hi,gy]),LINE,.28)
    ts=[t for t in v['tunnels'] if t['z']==z]
    for t in ts:
        a,b=t['centerline'][0],t['centerline'][-1];col=GOLD if t['kind']=='secret' else PURPLE if t['kind']=='boss_gate' else GREY
        line(c,P(a),P(b),col,max(.95,t['clear_width_m']*s),[2,2] if t['kind']=='secret' else [])
    for r in v['rooms']:
        if r['xyz'][2]!=z:continue
        X,Y=P(r['xyz']);rw,rh=[i*s for i in r['size_m'][:2]];k=r['kind'];co=typ(k)
        rect(c,X-rw/2,Y-rh/2,rw,rh,co)
        m=mark(k);rad=4.4 if m else 2.4
        c.setFillColor(HexColor(co));c.setStrokeColor(HexColor('#ffffff'));c.setLineWidth(.45);c.circle(X,Y,rad,fill=1,stroke=1)
        if m:center(c,X,Y-2.2,m,6.1,True,'#ffffff')
    a=(x+12,y+12);line(c,a,(a[0]+200*s,a[1]),INK,1.3);txt(c,a[0],a[1]+4,'200 m',7)
    txt(c,x+w-105,y+10,f'{len(ts)} tras poziomych',7,False,MUTED)
def common(c,no,title,sub):
    """Page header and footer."""
    rect(c,0,0,W,H,PAPER);txt(c,28,H-28,'DZIKIE ZIEMIE  /  KATALOG RUIN V2  /  1–2 KM',10,True,GREEN)
    txt(c,28,H-62,title,25,True);txt(c,28,H-86,sub,12,False,MUTED)
    line(c,(28,32),(W-28,32),LINE);txt(c,28,16,'Projekt układów • symbole powiększone; skala tras rzeczywista • nie jest to gotowy poziom UE',9,False,MUTED);txt(c,W-62,16,f'{no}/21',9,True,MUTED)
def legend(c,x,y):
    """Legend of color and letter symbols."""
    for i,(l,k) in enumerate([('I wejście / W wyjście','entrance'),('V szyb / schody','shaft'),('B boss / M miniboss / P portal','boss'),('S tajna skrytka / N nagroda','cache'),('O obóz / odpoczynek','safe_checkpoint'),('Strefa przeciwników','encounter')]):
        a=x+i%3*284;b=y-i//3*18;rect(c,a,b,10,10,typ(k));txt(c,a+15,b,l,9)
def profile(c,v,x,y,w,h):
    """Show vertical connections; equal spacing by floor, actual depth labels."""
    lv=v['metrics']['levels_m'];txt(c,x,y+h-11,'PROFIL PIONOWY',10,True)
    yy={z:y+h-27-i*(h-47)/max(1,len(lv)-1) for i,z in enumerate(lv)}
    for z,b in yy.items():
        txt(c,x,b-2,f'{z:+d} m',8,False,MUTED);line(c,(x+48,b),(x+w,b),LINE,.65)
    for i,shaft in enumerate(v['shafts']):
        a=x+61+i*(w-72)/max(1,len(v['shafts']))
        line(c,(a,yy[shaft['low_m']]),(a,yy[shaft['high_m']]),BLUE,2.4)
    txt(c,x,y+1,'Głębokości rzeczywiste; odstępy schematyczne.',7,False,MUTED)
def catalog_page(c,v,no):
    """All floor plans for one ruin, plus scale, boss and encounter schedule."""
    m=v['metrics'];a,b=m['extent_m'];common(c,no,f'{v["id"]}  {v["name"]}',f'{a/1000:.2f} × {b/1000:.2f} km obwiedni  |  {v["setting"]}')
    lv=m['levels_m'];maxcols=3 if len(lv)>4 else 2;rows=math.ceil(len(lv)/maxcols)
    area=(28,126,850,606);gap=8;w=(area[2]-(maxcols-1)*gap)/maxcols;h=(area[3]-(rows-1)*gap)/rows
    bnd=bounds(v)
    for i,z in enumerate(lv):
        col=i%maxcols;row=i//maxcols
        panel(c,v,z,area[0]+col*(w+gap),area[1]+(rows-1-row)*(h+gap),w,h,bnd)
    x=896;y=714;txt(c,x,y,'PARAMETRY',13,True)
    items=[('Kondygnacje',len(lv)),('Zakres posadzek',f'{min(lv):+d} / {max(lv):+d} m'),('Komnaty i węzły',m['rooms']),('Trasy poziome',m['tunnels']),('Suma tras',f'{m["corridor_m"]/1000:.2f} km'),('Punkty zainteresowania',m['poi']),('Szyby i schody / podesty',f'{m["shafts"]} / {m["landings"]}'),('Strefy wrogów',m['encounters']),('Skrytki i nagrody',m['caches']),('W tym tajne',m['secret_caches'])]
    y-=29
    for a,b in items:
        txt(c,x,y,a,10,False,MUTED);txt(c,x+164,y,str(b),10,True);line(c,(x,y-8),(W-28,y-8),LINE,.5);y-=26
    y-=15;txt(c,x,y,'PRZECIWNICY',13,True);y-=22;txt(c,x,y,v['theme'],10,False,RED);y-=28
    txt(c,x,y,'MINIBOSS',11,True,PURPLE);y-=19;txt(c,x,y,v['miniboss'],10);y-=27;txt(c,x,y,'BOSS GŁÓWNY',11,True,PURPLE);y-=19;txt(c,x,y,v['boss'],10)
    y-=35;txt(c,x,y,'Arena: 36 × 32 × 12 m',10,False,MUTED)
    y-=19;txt(c,x,y,'Brama nagrody po walce.',10,False,MUTED)
    y-=19;txt(c,x,y,'Powrót bez obowiązku walki.',10,False,MUTED)
    if v['id']=='R11':txt(c,x,y-28,'R11: zachowany projekt #93.',9,True,GREEN)
    profile(c,v,x,65,260,116)
    legend(c,30,87);txt(c,30,45,'Siatka 128 m: plan sektorów streamingu. Linia złota przerywana: sekret. Długość: suma tras między komnatami.',9,False,MUTED)
    c.showPage()
def cover(c,vs):
    """Index page with all metrics."""
    common(c,1,'Biblioteka 20 dużych kompleksów ruin','Wymiary obwiedni poziomej, a nie powiększone modele drzwi i postaci.')
    x=[30,350,525,650,760,875,1000];y=722
    rect(c,28,y-10,W-56,32,INK)
    for a,t in zip(x,['Lokacja','Wymiary (km)','Poziomy','Głębokość','Trasy (km)','Wrogowie','Skrytki']):txt(c,a,y,t,12,True,'#ffffff')
    for i,v in enumerate(vs):
        m=v['metrics'];a,b=m['extent_m'];yy=690-i*29
        if i%2==0:rect(c,28,yy-7,W-56,27,'#eeeee5')
        for j,t in enumerate([v['id']+'  '+v['name'],f'{a/1000:.2f} × {b/1000:.2f}',str(len(m['levels_m'])),f'{max(0,-min(m["levels_m"]))} m',f'{m["corridor_m"]/1000:.2f}',str(m['encounters']),str(m['caches'])]):txt(c,x[j],yy,t,11,j==0)
    txt(c,30,82,'Każdy kompleks: miniboss, boss główny, opcjonalne skrytki, osobne wyjście bez walki.',12,True,GREEN)
    txt(c,30,60,'R11 zachowuje szczegółowe dane kopalni; reszta rozwija oryginalne układy modułowe.',11,False,MUTED)
    c.showPage()
def png_index(vs,dest):
    """Collage of ground and deepest or highest floor, same layout scales within each card."""
    out=Image.new('RGB',(2200,1840),PAPER);d=ImageDraw.Draw(out)
    def font(n,b=False):return ImageFont.truetype('/usr/share/fonts/truetype/dejavu/DejaVuSans'+('-Bold' if b else '')+'.ttf',n)
    d.text((24,16),'DZIKIE ZIEMIE  •  20 DUŻYCH KOMPLEKSÓW RUIN',font=font(37,True),fill=INK)
    d.text((25,64),'Skala 1–2 km • poziom terenu oraz skrajna kondygnacja • pełne rzuty w PDF',font=font(20),fill=MUTED)
    for i,v in enumerate(vs):
        X=20+i%4*546;Y=105+i//4*342;m=v['metrics'];d.rounded_rectangle((X,Y,X+535,Y+330),radius=10,fill='white',outline=LINE,width=2)
        d.text((X+13,Y+12),v['id']+'  '+v['name'],font=font(21,True),fill=INK)
        d.text((X+13,Y+40),f'{max(m["extent_m"])/1000:.2f} km | {len(m["levels_m"])} poziomy | {min(m["levels_m"]):+d}…{max(m["levels_m"]):+d} m',font=font(16),fill=MUTED)
        levels=[0,min(m['levels_m']) if min(m['levels_m'])<0 else max(m['levels_m'])]
        lo,hi,bot,top=bounds(v)
        for j,z in enumerate(levels):
            x=X+8+j*263;y=Y+81;w=254;h=233;s=min((w-20)/(hi-lo),(h-30)/(top-bot));ox=x+w/2-(hi+lo)*s/2;oy=y+h/2+(bot+top)*s/2
            P=lambda p:(ox+p[0]*s,oy-p[1]*s)
            d.text((x+4,y),f'{z:+d} m',font=font(14,True),fill=GREEN)
            for t in v['tunnels']:
                if t['z']==z:d.line([P(t['centerline'][0]),P(t['centerline'][-1])],fill=GOLD if t['kind']=='secret' else GREY,width=2)
            for r in v['rooms']:
                if r['xyz'][2]==z:
                    a,b=P(r['xyz']);rad=4 if mark(r['kind']) else 2;d.ellipse((a-rad,b-rad,a+rad,b+rad),fill=typ(r['kind']))
    out.save(dest)
def main():
    """Generate the verified 21-page A3 catalog and raster overview."""
    src,pdf,png=sys.argv[1:];vs=json.loads(Path(src).read_text())['variants']
    c=canvas.Canvas(pdf,pagesize=(W,H));c.setTitle('Dzikie Ziemie - katalog ruin V2');cover(c,vs)
    for i,v in enumerate(vs,2):catalog_page(c,v,i)
    c.save();png_index(vs,png)
if __name__=='__main__':main()
