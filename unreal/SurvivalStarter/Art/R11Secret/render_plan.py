"""Render scaled lower-level route diagram directly from placed route metadata."""
import json,sys
from pathlib import Path
from PIL import Image,ImageDraw,ImageFont
def render(src,dst):
    """Show old route, actual revised branches, turns and hidden passage."""
    d=json.loads(src.read_text());im=Image.new("RGB",(1500,1000),"#192024");g=ImageDraw.Draw(im)
    f=ImageFont.truetype("DejaVuSans.ttf",21);s=ImageFont.truetype("DejaVuSans.ttf",17);h=ImageFont.truetype("DejaVuSans-Bold.ttf",34)
    g.text((54,30),"R11 • ROZWIDLENIE ŻYŁ I UKRYTY DEPOZYT",font=h,fill="#f3e5cb")
    g.text((54,82),"Poziom −90 m  /  plan z rzeczywistego manifestu",font=f,fill="#b7c8c0")
    def xy(x,y):
        """Map physical metres into diagram with a constant scale."""
        return (int(110+(x+250)*1.57),int(885-(y-180)*1.57))
    for k,(a,b) in d["lower_runs"].items():g.line((xy(*a),xy(*b)),fill="#727c81",width=9)
    for k,runs in d["secret_runs"].items():
        for a,b in runs:g.line((xy(*a),xy(*b)),fill="#d8905b" if k=="T16" else "#a5c7ac",width=7 if k=="T16" else 10)
        a,b=runs[len(runs)//2];x,y=xy((a[0]+b[0])/2,(a[1]+b[1])/2);g.text((x+10,y-20),k,font=s,fill="#eadfcd")
    for x,y in ((278,226.25),(278,340),(150,340),(150,520),(-50,520),(350,226.25)):
        xx,yy=xy(x,y);g.rectangle((xx-6,yy-6,xx+6,yy+6),fill="#a5c7ac")
    for x,y,w,dep,label in [(-250,650,10,8,"Depozyt"),(-50,650,28,20,"Komora minerałów"),(150,450,13,13,"Rozwidlenie"),(350,450,24,22,"Gniazdo"),(550,450,28,26,"Arena"),(350,180,12,12,"Szyb B")]:
        g.rectangle((xy(x-w/2,y+dep/2),xy(x+w/2,y-dep/2)),fill="#98704b",outline="#e9c88b",width=2)
        xx,yy=xy(x,y)
        if label=="Komora minerałów":g.text((xx+37,yy),label,font=f,anchor="lm",fill="#eddcba")
        elif label=="Rozwidlenie":g.text((xx-25,yy),label,font=f,anchor="rm",fill="#eddcba")
        elif label=="Gniazdo":g.text((xx+32,yy+33),label,font=f,anchor="lm",fill="#eddcba")
        else:g.text((xx,yy+36),label,font=f,anchor="mt",fill="#eddcba")
    x,y=xy(-64,650);g.line((x,y-13,x,y+13),fill="#ee7c68",width=4)
    g.text((x-6,y-23),"Sekret",font=s,fill="#ee9b87",anchor="ms")
    for i,(c,t) in enumerate((("#727c81","Wcześniejszy sektor"),("#a5c7ac","Nowe korytarze"),("#d8905b","Tajna odnoga"))):
        x=60+i*310;g.line((x,950,x+35,950),fill=c,width=6);g.text((x+45,938),t,font=s,fill="#e1e2d9")
    g.line((1220,950,1377,950),fill="#e8e4d7",width=3);g.text((1298,960),"100 m",font=s,anchor="mt",fill="#e8e4d7")
    im.save(dst)
if __name__=="__main__":render(Path(sys.argv[1]),Path(sys.argv[2]))
