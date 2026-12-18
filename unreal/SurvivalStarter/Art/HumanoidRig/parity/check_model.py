"""Compare portable morphs against actual C++ Fit formulas on sampled vertices."""
import random,subprocess,sys
from pathlib import Path
sys.path.insert(0,str(Path(__file__).resolve().parents[1]))
from profile_morphs import FIELDS,delta
ids=dict(zip(FIELDS,(2,3,4,5,6,7,15,16,17,18,19,20)))
rng=random.Random(741)
rows=[];expected=[]
for body,sex in enumerate(('female','male')):
    for field in FIELDS:
        for v in (-4,-2,2,4):
            for _ in range(50):
                point=(rng.uniform(-.45,.45),rng.uniform(-.22,.13),rng.uniform(0,1.6+.15*body))
                rows.append(f'{body} {ids[field]} {v} {point[0]*100} {-point[1]*100} {point[2]*100}')
                expected.append(delta(point,sex,field,v))
proc=subprocess.run([str(Path(__file__).with_name('model_probe'))],input='\n'.join(rows)+'\n',text=True,capture_output=True,check=True)
actual=[tuple(map(float,l.split())) for l in proc.stdout.splitlines()]
assert len(actual)==len(rows)
error=max(abs(a-b) for x,y in zip(actual,expected) for a,b in zip(x,y))
assert error<1e-10,error
print(f'Parity PASS: {len(rows)} profile samples, max difference {error:.3g} metres')
