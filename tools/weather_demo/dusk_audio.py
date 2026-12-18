"""Synthesize a stereo forest ambience with slow air swells and a distant drone."""
import numpy as np
from scipy.signal import butter,sosfilt
from scipy.io.wavfile import write
sr=44100
rng=np.random.default_rng(8149)
t=np.arange(32*sr)/sr
def band(a,b):
    """Band-pass a fresh deterministic gust and normalize its energy."""
    v=sosfilt(butter(3,[a,b],btype='bandpass',fs=sr,output='sos'),rng.normal(size=t.size))
    return v/v.std()
def swell(x):
    """Shape broad level changes across the glade."""
    return .44+.25*np.sin(.77*x)+.175*np.cos(1.38*x)+.105*np.sin(2.7*x-.8)
def hum(freq,phase):
    """A low bowed tone, slowly detuned and filtered by distance."""
    return np.sin(2*np.pi*freq*t+.65*np.sin(.52*t+phase)+phase)
def rise(start):
    """Sound of a distant rumble rising quickly, with a long diffuse tail."""
    u=np.maximum(0,t-start)
    return (1-np.exp(-2*u))*np.exp(-.53*u)
center=band(87,390)
bass=band(37,103)*(rise(2.1)+rise(17.5)+rise(26.2))
def channel(side):
    """Pan the leaf rustle across the listener, leaving the low tones centered."""
    level=swell(t-.44*side)
    noise=(.016*center+.015*band(140,650))*(.47+level)+.0065*band(1200,5200)*(.15+level)
    drone=.024*hum(73.42,.15*side)+.013*hum(110.05,.82*side)+.009*hum(146.95,1.1*side)
    return noise+.055*bass+drone*(.65+.28*np.cos(.36*t))
stereo=np.column_stack([channel(-1),channel(1)])
def export(seconds):
    """Fade both edges and verify headroom before PCM conversion."""
    v=stereo[:seconds*sr].copy()
    a=t[:len(v)]
    fade=np.clip(np.minimum(a/.85,(seconds-a)/1.45),0,1)
    v*=fade[:,None]
    assert np.isfinite(v).all() and .01<np.std(v)<.09 and np.max(np.abs(v))<.8
    write(f'ambient{seconds}.wav',sr,(v*32767).astype(np.int16))
for length in [12,32]:export(length)
