"""Centimetre-scale pine for the valley. The OBJ uses the same Y-up basis as GladePine."""
from pathlib import Path
import math as m
import random


def pine_obj(seed=821):
    """Emit a tapered stem and asymmetric limbs with folded sprays of needles."""
    r=random.Random(seed)
    out=['mtllib Pine82.mtl','o SM_GladePine82','usemtl Bark','s 1']
    count=0

    def vertex(x,y,z,u,v):
        """Keep position and UV indices identical. UE flips the OBJ vertical axis."""
        nonlocal count
        count+=1
        out.extend((f'v {x:.4f} {z:.4f} {-y:.4f}',f'vt {u:.5f} {1-v:.5f}'))
        return count

    def face(*ids):
        """Emit an indexed facet with explicit tangent coordinates."""
        out.append('f '+' '.join(f'{i}/{i}' for i in ids))

    def stem(z):
        """Small, smooth lean with a fixed base at the harvest pivot."""
        return (3*m.sin(z*.012),.012*z)

    prev=[]
    for z,rad in [(0,15),(15,12),(83,10),(172,8),(253,6),(350,3.8),(426,.8)]:
        row=[]
        cx,cy=stem(z)
        for i in range(15):
            a=2*m.pi*i/14
            radius=rad*(1+.055*m.cos(5*a))
            row.append(vertex(cx+radius*m.cos(a),cy+radius*m.sin(a),z,i/14,-z/128))
        if prev:
            for i in range(14):
                face(prev[i],prev[i+1],row[i+1],row[i])
        prev=row

    sprays=[]
    for layer in range(13):
        t=layer/12
        z=126+23*layer
        cx,cy=stem(z)
        branches=9-layer//4
        for j in range(branches):
            angle=2*m.pi*j/branches+layer*2.39996+r.uniform(-.17,.17)
            c,s=m.cos(angle),m.sin(angle)
            length=(102-84*t**1.55)*r.uniform(.78,1.14)
            drop=length*(.46-.87*t+r.uniform(-.16,.12))
            start=z+r.uniform(-10,10)
            roll=r.uniform(-.35,.35)
            prev=[]
            for step in (0,.42,.8,1.):
                x,y=cx+length*step*c,cy+length*step*s
                h=start-drop*step-9*(1-t)*m.sin(m.pi*step)
                width=(2.25-1.6*step)*(1-.48*t)
                row=[]
                for k in range(4):
                    f=2*m.pi*k/3
                    row.append(vertex(x-width*m.cos(f)*s,y+width*m.cos(f)*c,h+width*m.sin(f),k/3,step))
                if prev:
                    for k in range(3):
                        face(prev[k],prev[k+1],row[k+1],row[k])
                prev=row
            for k in range(5):
                step=.13+.171*k
                x,y=cx+length*step*c,cy+length*step*s
                h=start-drop*step-9*(1-t)*m.sin(m.pi*step)
                scale=(1-.41*t)*(1-.24*step)
                for side in (-1,1):
                    a=angle+side*(1.12-.49*step+r.uniform(-.18,.18))
                    size=r.uniform(31,50)*scale
                    sprays.append((x,y,h,a,size,scale*r.uniform(12,18),
                                   size*(.43-.78*t+side*roll+r.uniform(-.12,.25)),r.uniform(-.43,.43)))
            sprays.append((cx+length*.72*c,cy+length*.72*s,start-drop*.72,angle,
                           length*.32+19,13-5*t,drop*.29-8,r.uniform(-.6,.6)))
    for i in range(12):
        a=i*2.4
        x,y=stem(393+i*2)
        sprays.append((x,y,393+i*2,a,r.uniform(7,15),7,-r.uniform(18,30),.1))
    out.extend(('usemtl Needles','s off'))
    for x,y,z,angle,length,width,drop,roll in sprays:
        c,s=m.cos(angle),m.sin(angle)
        phase=r.randrange(16)
        rows=[]
        for step in (0.,.55,1.):
            row=[]
            for side in (-1,0,1):
                offset=side*width
                h=z-drop*step-abs(side)*width*.36+roll*offset-3*m.sin(m.pi*step)
                row.append(vertex(x+length*step*c-offset*s,y+length*step*s+offset*c,h,
                                  phase+.5+side*.499,.001+.998*step))
            if rows:
                for i in (0,1):
                    face(rows[-1][i],row[i],row[i+1],rows[-1][i+1])
            rows.append(row)
    return '\n'.join(out)+'\n'


def export_obj(folder):
    """Write reproducible mesh sources for Unreal Interchange."""
    folder=Path(folder)
    folder.mkdir(exist_ok=True,parents=True)
    (folder/'Pine82.mtl').write_text('newmtl Bark\nKd 0.21 0.12 0.07\nnewmtl Needles\nKd 0.08 0.31 0.13\n',encoding='ascii')
    path=folder/'SM_GladePine82.obj'
    path.write_text(pine_obj(),encoding='ascii')
    return path
