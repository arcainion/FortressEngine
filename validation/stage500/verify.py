import re,sys
from pathlib import Path
side=int(sys.argv[1])
s=Path(sys.argv[2]).read_text()
p=re.findall(r"^STAIR_SCALE_PROFILE side=(\d+) cells=(\d+) workers=(\d+) ms=([\d.eE+-]+) calls=(\d+) peak_requested=(\d+) total_requested=(\d+) retained_requested=(\d+)$",s,re.M)
assert len(p)==1
a,c,w,ms,n,peak,total,ret=p[0]
a,c,w,n,peak,total,ret=map(int,(a,c,w,n,peak,total,ret))
assert a==side and (c,w)=={32:(12288,10),128:(524288,100),256:(4194304,1000)}[side]
assert float(ms)>=0 and n>1 and 0<peak<=total and 0<=ret<=peak
canonical=re.findall(r"^CANONICAL side=(\d+) input_bytes=(\d+) output_bytes=(\d+) PASS$",s,re.M)
assert len(canonical)==1 and int(canonical[0][0])==side and min(map(int,canonical[0][1:]))>0
faults=re.findall(r"^STAIR_SCALE_FAULT side=(\d+) position=(\d+) rollback=PASS retry=PASS$",s,re.M)
assert all(int(a)==side for a,b in faults)
assert sorted(int(b) for a,b in faults)==sorted({0,n//2,n-1})
assert f"PASS scaled stair publication side={side} faults={len(faults)} protected_rejection=allocation_free" in s
rss=re.findall(r"Maximum resident set size \(kbytes\):\s*(\d+)",s)
assert len(rss)==1 and int(rss[0])>0
print(f"PASS verified side={side} cells={c} workers={w} sampled_faults={len(faults)} whole_process_peak_rss_kib={rss[0]}")
