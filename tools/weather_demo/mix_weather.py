"""Synchronize stereo wind, precipitation and boot impacts with the R1 gait."""
import numpy as np
from scipy.io import wavfile
from scipy.signal import butter,sosfilt
r,a=wavfile.read('ambient32.wav')
t=np.arange(r*24)/r
rng=np.random.default_rng(42)
def noise(n,lo,hi):
    """Produce band-limited stereo noise with unit channel variance."""
    b=sosfilt(butter(3,[lo,hi],fs=r,btype='bandpass',output='sos'),rng.normal(size=(n,2)),axis=0)
    return b/b.std(axis=0)
assert np.allclose(noise(r,120,4000).std(axis=0),1)
wind=np.interp(t,[0,11,14,17,20,24],[.7,.8,1.7,1.6,.7,.5])
rain=np.interp(t,[0,1,4,4.7,6.6,21,23,24],[.23,.23,1,1,0,0,.2,.2])
mix=a[:len(t)]*wind[:,None]+noise(len(t),650,7500)*rain[:,None]*550
for start in np.r_[np.arange(10)*.5,5+np.arange(12)*.4,9.8+np.arange(28)*.5]:
    i=round(start*r)
    x=t[:int(.19*r)]
    hit=1900*np.sin(x*540)[:,None]+noise(len(x),230,4600 if start<6 or start>20 else 1600)*1250
    mix[i:i+len(x)]+=hit*(np.exp(-24*x)*np.minimum(1,x*320))[:,None]
mix*=np.interp(t,[0,.2,23.45,24],[0,1,1,0])[:,None]
assert mix.shape==(24*r,2) and np.abs(mix).max()<32767
wavfile.write('weather.wav',r,mix.astype('int16'))
