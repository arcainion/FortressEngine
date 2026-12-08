from pathlib import Path
import importlib.util
spec=importlib.util.spec_from_file_location('audit',Path(__file__).with_name('audit-windows-evidence.py'))
a=importlib.util.module_from_spec(spec); spec.loader.exec_module(a)
base=100*1024**2; limit=64*1024**2
samples=[(cycle,base+i*1024**2,base//2+i) for i,cycle in enumerate(list(range(10,101,10))+[101])]
def log(s):
    peak=max(x[1] for x in s); final=s[-1][1]
    return '\n'.join(f'WINDOWS_MEMORY_SAMPLE cycle={c} privateBytes={p} workingSetBytes={w}' for c,p,w in s)+f'\nWINDOWS_MEMORY_SMOKE_PASS samples=11 baselinePrivateBytes={s[0][1]} peakPrivateBytes={peak} finalPrivateBytes={final} growthBytes={peak-s[0][1]} limitBytes={limit}\n'
assert a.memory_evidence(log(samples))['status']=='PASS'
assert a.memory_evidence('privateBytesBefore=0 privateBytesAfter=0')['status']=='NOT_QUALIFIED'
for name,text in [('missing',log(samples[:-1])),('zero',log([(10,0,1)]+samples[1:])),('out-of-order',log([samples[1],samples[0]]+samples[2:])),('excessive',log(samples[:-1]+[(101,base+limit+1,base)])),('inconsistent',log(samples).replace('samples=11','samples=10'))]:
    try: a.memory_evidence(text)
    except ValueError: print('REJECTED',name)
    else: raise AssertionError(name)
print('PASS: one synthetic valid sample set, five invalid sets, historical zero-reading status; no Windows runtime execution')
