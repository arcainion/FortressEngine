import re,sys
from pathlib import Path
side=int(sys.argv[1]);mode=sys.argv[2];s=Path(sys.argv[3]).read_text()
def one(pattern):
    a=re.findall(pattern,s,re.M);assert len(a)==1,(pattern,a);return a[0]
a,m,c,w,ms,n,peak,total,ret=one(r"^STAIR_SCALE_PROFILE side=(\d+) mode=(\w+) cells=(\d+) workers=(\d+) ms=([\d.eE+-]+) calls=(\d+) peak_requested=(\d+) total_requested=(\d+) retained_requested=(\d+)$")
a,c,w,n,peak,total,ret=map(int,(a,c,w,n,peak,total,ret))
assert a==side and m==mode and (c,w)=={32:(12288,10),128:(524288,100),256:(4194304,1000)}[side]
assert float(ms)>=0 and n>1 and 0<peak<=total and 0<=ret<=peak
a,m,ms0,n0,p0,t0=one(r"^COPY_PROFILE side=(\d+) mode=(\w+) ms=([\d.eE+-]+) calls=(\d+) peak_requested=(\d+) total_requested=(\d+)$")
assert int(a)==side and m==mode and float(ms0)>=0 and int(n0)>0 and 0<peak<int(p0)<=int(t0)
assert f'ISOLATED_ORACLE side={side} mode={mode} checkpoint=PASS' in s
assert f'POST_DELIVERY_CANONICAL side={side} mode={mode} PASS' in s
assert "CAP_RECYCLE count=32 peers=29 footprint_recycle=PASS" in s
a,b,d=one(r"^CANONICAL side=(\d+) input_bytes=(\d+) output_bytes=(\d+) PASS$")
assert int(a)==side and min(int(b),int(d))>0
faults=re.findall(r"^STAIR_SCALE_FAULT side=(\d+) position=(\d+) rollback=PASS retry=PASS$",s,re.M)
assert all(int(a)==side for a,b in faults)
assert sorted(int(b) for a,b in faults)==(list(range(n)) if side==32 else sorted({0,n//2,n-1}))
a,m,uid,dest,steps=one(r"^ORE_DELIVERY side=(\d+) mode=(\w+) uid=(\d+) dest=(\d+) steps=(\d+) carried=1 audit=PASS active_rejection=allocation_free$")
assert int(a)==side and m==mode and int(uid)>0 and 0<int(dest)<c and 0<int(steps)<80
assert f"PASS occupied stair publication side={side} mode={mode} faults={len(faults)} protected_rejection=allocation_free" in s
rss="not_measured" if len(sys.argv)>4 and sys.argv[4]=="msvc" else one(r"Maximum resident set size \(kbytes\):\s*(\d+)")
assert rss=="not_measured" or int(rss)>0
print(f"PASS verified occupied side={side} mode={mode} cells={c} workers={w} faults={len(faults)} copy_peak={p0} transaction_peak={peak} rss_kib={rss}")
