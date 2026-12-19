"""Non-destructive sector index for all 20 V2 designs: no terrain carving or spawns."""
import gzip, json, math, sys
from pathlib import Path
from layout import ue_transform

def sector(pt, size):
    """Floor division includes negative coordinates and excludes upper boundary."""
    return [math.floor(pt[0]/size),math.floor(pt[1]/size)]

def split(a,b,size):
    """Split a 3D centerline at every XY sector boundary, preserving endpoints."""
    ts={0.,1.}
    for i in (0,1):
        if a[i]==b[i]:continue
        lo,hi=sorted((a[i],b[i]))
        for k in range(math.floor(lo/size)+1, math.ceil(hi/size)):
            t=(k*size-a[i])/(b[i]-a[i])
            if 0<t<1:ts.add(t)
    def point(t):
        """Interpolate along source segment."""
        return [a[i]+t*(b[i]-a[i]) for i in range(3)]
    times=sorted(ts)
    return [(point(x),point(y),sector(point((x+y)/2),size)) for x,y in zip(times,times[1:])]

def convert(p):
    """Use the same Blender-to-UE transform as module placement."""
    return ue_transform(p,0)[0]

def index(catalog):
    """Preserve room and shaft IDs and split corridor centerlines into sector pieces."""
    result=[]
    for v in catalog["variants"]:
        size=v["stream_sector_m"]; cells={}
        def cell(k):
            """Create a sector bucket in source XY coordinates."""
            return cells.setdefault(tuple(k),{"xy":k,"rooms":[],"segments":[],"shafts":[]})
        for r in v["rooms"]:
            cell(sector(r["xyz"],size))["rooms"].append({"id":r["id"],"kind":r["kind"],"center_cm":convert(r["xyz"]),"size_cm":[x*100 for x in r["size_m"]]})
        for t in v["tunnels"]:
            for a,b in zip(t["centerline"],t["centerline"][1:]):
                for p,q,k in split(a,b,size):
                    cell(k)["segments"].append({"id":t["id"],"from_cm":convert(p),"to_cm":convert(q),
                        "width_cm":t["clear_width_m"]*100,"height_cm":t["clear_height_m"]*100,"kind":t["kind"]})
        for s in v["shafts"]:
            cell(sector(s["xy"],size))["shafts"].append({"id":s["id"],"bottom_cm":convert([*s["xy"],s["low_m"]]),"top_cm":convert([*s["xy"],s["high_m"]]),"landings_cm":[z*100 for z in s["landings_m"]]})
        result.append({"id":v["id"],"name":v["name"],"sector_size_m":size,"sectors":[cells[k] for k in sorted(cells)]})
    if len(result)!=20 or len({v["id"] for v in result})!=20:raise ValueError("Expected 20 unique V2 variants")
    return {"schema":1,"status":"planning_index_only","units":"cm","variants":result}

def main():
    """Read plain or compressed catalog and write deterministic engine-space index."""
    src,dest=map(Path,sys.argv[1:]); opener=gzip.open if src.suffix==".gz" else open
    with opener(src,"rt",encoding="utf-8") as f: data=index(json.load(f))
    dest.write_text(json.dumps(data,ensure_ascii=False,separators=(",",":"))+"\n",encoding="utf-8")
if __name__=="__main__":main()
