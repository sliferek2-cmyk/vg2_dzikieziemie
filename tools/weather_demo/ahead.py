"""Cache deterministic weather plates for the animated character pass."""
from PIL import Image
import ctypes as ct,sys
lib=ct.CDLL('./ahead.so')
lib.view.argtypes=[ct.c_double,ct.c_double,ct.c_int,ct.c_void_p]
assert lib.setup()==1000
buf=ct.create_string_buffer(1920*1080*3)
def plate(i):
    """Render a single time sample to a high quality image."""
    lib.view(i/24,0,3,buf)
    return Image.frombytes('RGB',(1920,1080),buf.raw)
if __name__=='__main__':
    for i in range(*map(int,sys.argv[1:])):plate(i).save(f'ahead/{i}.jpg',quality=95,subsampling=0)
