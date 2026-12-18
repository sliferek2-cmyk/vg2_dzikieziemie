"""Sample the combined weather and secondary animation pass."""
from PIL import Image,ImageDraw,ImageFont
import ctypes as ct,numpy as np,sys
lib=ct.CDLL('./duo.so')
lib.composite.argtypes=[ct.c_double,ct.c_void_p];lib.initmesh()
f=ImageFont.truetype('DejaVuSans-Bold.ttf',24)
s=ImageFont.truetype('DejaVuSans.ttf',19)
def render(i):
    """Advance the garment system and add a compact weather indicator."""
    t=i/24
    a=np.array(Image.open(f'ahead/{i}.jpg'))
    lib.composite(t,a.ctypes.data)
    z=np.interp(t,[0,3,6,9,12,16,19,22,24],[1.35,1.42,1.61,1.38,1.48,1.72,1.7,1.44,1.36]);y=218+(z-1.35)*235;im=Image.fromarray(a).crop((960-960/z,y,960+960/z,y+1080/z)).resize((1280,720),Image.Resampling.LANCZOS)
    d=ImageDraw.Draw(im,'RGBA')
    k=0 if t<2.2 else 1 if t<5.7 else 2 if t<8.5 else 3 if t<12.5 else 4 if t<18.5 else 5
    status=['Deszcz','Ulewa','Mróz','Śnieg','Zamieć','Odwilż'][k]
    temp=round(np.interp(t,[0,3,6,9,13,16,19,24],[7,4,0,-4,-9,-11,-1,6]))
    d.rounded_rectangle((28,24,313,83),radius=15,fill=(4,13,24,198))
    d.text((49,53),status,font=f,anchor='lm',fill='#f7f5ea')
    d.text((290,53),f'{temp:+}°C',font=s,anchor='rm',fill='#b5e3ff' if temp<=0 else '#ffcf88')
    return im
if __name__=='__main__':
    start=int(sys.argv[1])*144
    for i in range(max(0,start-42),start+144):
        frame=render(i)
        if i>=start:sys.stdout.buffer.write(frame.tobytes())
