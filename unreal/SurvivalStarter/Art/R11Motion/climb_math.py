"""In-place climbing cycle: two 30 cm rungs per 60 cm travelled."""
import math
CYCLE=.60
def smooth(t):
    """Cubic ease for the released half of a cycle."""
    t=max(0.,min(1.,t))
    return t*t*(3-2*t)
def limb(phase,offset,base):
    """Rung-relative height and release distance; planted limb stays in world space."""
    q=(phase+offset)%1.
    swing=max(0.,2*q-1)
    return base-CYCLE*q+CYCLE*smooth(swing),.085*math.sin(math.pi*swing),q<.5
def phase(cm):
    """Animation time in a one-second baked clip based on actual travel."""
    return (cm/60)%1
