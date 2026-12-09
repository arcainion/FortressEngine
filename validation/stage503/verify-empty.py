import re,sys
from pathlib import Path
side=int(sys.argv[1]);s=Path(sys.argv[2]).read_text()
def one(pattern):
    a=re.findall(pattern,s,re.M);assert len(a)==1,(pattern,a);return a[0]
a,c,w,ms,n,peak,total,ret=one(r"^STAIR_SCALE_PROFILE side=(\d+) cells=(\d+) workers=(\d+) ms=([\d.eE+-]+) calls=(\d+) peak_requested=(\d+) total_requested=(\d+) retained_requested=(\d+)$")
a,c,w,n,peak,total,ret=map(int,(a,c,w,n,peak,total,ret))
assert a==side and (c,w)=={32:(12288,10),128:(524288,100),256:(4194304,1000)}[side]
assert float(ms)>=0 and n>=5 and 0<peak<65536 and peak<=total and 0<=ret<=peak
assert f"EMPTY_ORACLE side={side} checkpoint=PASS journal=PASS history=PASS" in s
a,b,d=one(r"^CANONICAL side=(\d+) input_bytes=(\d+) output_bytes=(\d+) PASS$")
assert int(a)==side and min(int(b),int(d))>0
faults=re.findall(r"^STAIR_SCALE_FAULT side=(\d+) position=(\d+) rollback=PASS retry=PASS$",s,re.M)
assert all(int(a)==side for a,b in faults)
assert sorted(int(b) for a,b in faults)==(list(range(n)) if side==32 else sorted({0,n//2,n-1}))
if side==32: assert "JOURNAL_CAP side=32 unchanged=PASS" in s
assert f"PASS scaled stair publication side={side} faults={len(faults)} protected_rejection=allocation_free" in s
rss="not_measured" if len(sys.argv)>3 and sys.argv[3]=="msvc" else one(r"Maximum resident set size \(kbytes\):\s*(\d+)")
assert rss=="not_measured" or int(rss)>0
print(f"PASS verified bounded empty side={side} cells={c} workers={w} faults={len(faults)} peak={peak} rss_kib={rss}")
