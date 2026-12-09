import re,sys
from pathlib import Path
mode=sys.argv[1];s=Path(sys.argv[2]).read_text()
p=re.findall(r"^STAIR_SCALE_PROFILE side=32 cells=12288 workers=10 ms=([\d.eE+-]+) calls=(\d+) peak_requested=(\d+) total_requested=(\d+) retained_requested=(\d+)$",s,re.M)
assert len(p)==1
ms,n,peak,total,ret=p[0];n,peak,total,ret=map(int,(n,peak,total,ret))
assert float(ms)>=0 and n>=5 and 0<peak<65536 and peak<=total and 0<=ret<=peak
assert "EMPTY_ORACLE side=32 checkpoint=PASS journal=PASS history=PASS" in s
assert "JOURNAL_CAP side=32 unchanged=PASS" in s
faults=re.findall(r"^STAIR_SCALE_FAULT side=32 position=(\d+) rollback=PASS retry=PASS$",s,re.M)
assert sorted(map(int,faults))==list(range(n))
old=4294967295 if mode=="omitted-max" else 0
assert f"PASS ledger mode={mode} faults={n} history=65536 omitted_before={old} omitted_after={min(old+1,4294967295)} journal_prefix=128 journal_growth=PASS warm_support=PASS" in s
print(f"PASS ledger verified mode={mode} exhaustive={n} peak={peak}")
