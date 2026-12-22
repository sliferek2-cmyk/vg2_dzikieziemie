"""Generate exact lower route diagram and vertical profile from the manifest."""
from PIL import Image,ImageDraw,ImageFont
import json,sys
from pathlib import Path
def render(src,dst):
    """Show newly built T18/T19 in metre scale and V3's 11 real landings."""
    d=json.loads(src.read_text());im=Image.new("RGB",(1250,750),"#192024");g=ImageDraw.Draw(im)
    f=ImageFont.truetype("DejaVuSans.ttf",21);s=ImageFont.truetype("DejaVuSans.ttf",17);h=ImageFont.truetype("DejaVuSans-Bold.ttf",32)
    g.text((40,27),"R11 • SZYB B I POZIOM −90 m",font=h,fill="#f3e5cb")
    g.text((40,77),"Nowy sektor 427 m korytarzy / zjazd 60 m",font=f,fill="#b7c8c0")
    def xy(x,y):
        """Fixed metre scale on the plan."""
        return (int(180+(x-350)*1.95),int(670-(y-180)*1.95))
    for k,(a,b) in d["lower_runs"].items():
        g.line((xy(*a),xy(*b)),fill="#afc7ac",width=10)
        x,y=xy((a[0]+b[0])/2,(a[1]+b[1])/2);g.text((x+13,y-25),k,font=s,fill="#e8e4d7")
    for x,y,w,dep,label in ((350,180,12,12,"Szyb B"),(350,450,24,22,"Gniazdo"),(550,450,28,26,"Arena Sztygara")):
        a,b=xy(x-w/2,y+dep/2),xy(x+w/2,y-dep/2)
        g.rectangle((a,b),fill="#94704a",outline="#e9c88b",width=2)
        xx,yy=xy(x,y);g.text((xx,yy+40),label,font=f,anchor="mt",fill="#eddcba")
    g.line((800,118,800,715),fill="#3e4a4b",width=2)
    g.text((845,130),"PRZEKRÓJ V3",font=f,fill="#f3e5cb")
    x0=940;yt=205
    g.rectangle((x0,yt,x0+100,yt+450),outline="#b2b9ae",width=3)
    for i in range(11):
        y=yt+i*45
        g.line((x0,y,x0+32,y),fill="#deb578",width=4);g.line((x0+68,y,x0+100,y),fill="#deb578",width=4)
        g.text((x0-18,y),f"{-30-i*6} m",font=s,anchor="rm",fill="#e7dfd1")
    g.line((x0+50,yt,x0+50,yt+450),fill="#95b5c8",width=3)
    g.rectangle((x0+34,yt+230,x0+66,yt+260),outline="#d5dde0",fill="#5d7788",width=2)
    g.text((x0+115,yt+220),"Winda",font=s,fill="#bccfd8")
    g.text((x0+115,yt+270),"Drabina",font=s,fill="#deb578")
    g.text((844,685),"11 podestów • co 6 m",font=f,fill="#f3e5cb")
    im.save(dst)
if __name__=="__main__":render(Path(sys.argv[1]),Path(sys.argv[2]))
