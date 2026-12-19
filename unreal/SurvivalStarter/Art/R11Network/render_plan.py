"""Produce a scaled plan derived from the exact authored manifest."""
import json,sys
from pathlib import Path
from PIL import Image,ImageDraw,ImageFont
def render(src,dst):
    """Draw the loop, three rooms, connection to shaft and capped frontier."""
    d=json.loads(src.read_text());im=Image.new("RGB",(1500,780),"#151c22");g=ImageDraw.Draw(im)
    font=ImageFont.truetype("DejaVuSans.ttf",21);big=ImageFont.truetype("DejaVuSans-Bold.ttf",34);small=ImageFont.truetype("DejaVuSans.ttf",17)
    def xy(x,y):
        """Convert metres to plan coordinates at fixed scale."""
        return (int(105+(x+150)*2.52),int(637-y*2.52))
    def room(x,y,w,h,label,side="above"):
        """Draw true room bounds and an out-of-room legible label."""
        a=xy(x-w/2,y+h/2);b=xy(x+w/2,y-h/2);g.rectangle((a,b),fill="#94704a",outline="#e9c88b",width=2)
        xx,yy=xy(x,y);g.text((xx,yy-43 if side=="above" else yy+30),label,font=small,fill="#f7e3bd",anchor="ms" if side=="above" else "mt")
    g.text((60,32),"R11 / STARA KOPALNIA — POZIOM −30 m",font=big,fill="#f2e7d4")
    g.text((60,83),"Plan montażowy • pętla eksploracji • odcinek T04–T09",font=font,fill="#a9b5b9")
    for key,(a,b) in d["runs"].items():
        g.line((xy(*a),xy(*b)),fill="#b7c8b3",width=12)
        x=(a[0]+b[0])/2;y=(a[1]+b[1])/2
        xx,yy=xy(x,y);g.text((xx+15,yy-24),key,font=small,fill="#deded0")
    for a,b in [((-144,0),(-136,0)),((-26,0),(-14,0)),((14,0),(26,0)),((0,10),(0,22))]:g.line((xy(*a),xy(*b)),fill="#d2a35f",width=12)
    room(-150,0,12,12,"Szyb A / winda", "below");room(0,0,28,20,"Galeria","below")
    room(0,180,18,14,"Warsztat / skrytka");room(200,0,24,22,"Komnata straży","below");room(200,180,13,13,"Węzeł")
    x,y=xy(344,180);g.line((x,y-12,x,y+12),fill="#e47867",width=5);g.text((x,y-22),"Zamknięte dojście",font=small,fill="#f6aa9b",anchor="ms")
    g.text((x,y+20),"Szyb B — kolejny etap",font=small,fill="#f6aa9b",anchor="mt")
    for i,c,t in [(0,"#b7c8b3","Nowy tunel"),(1,"#d2a35f","Poprzednie moduły"),(2,"#94704a","Komnaty")]:
        x=65+i*235;g.line((x,730,x+30,730),fill=c,width=8);g.text((x+40,718),t,font=small,fill="#dce1df")
    x,y=xy(230,-36);g.line((x,y,x+252,y),fill="#e9e9dc",width=3);g.text((x+126,y+13),"100 m",font=small,anchor="mt",fill="#e9e9dc")
    im.save(dst)
if __name__=="__main__":render(Path(sys.argv[1]),Path(sys.argv[2]))
