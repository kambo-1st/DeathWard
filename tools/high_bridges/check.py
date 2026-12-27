import re,sys,struct,hashlib
from pathlib import Path
out=Path(sys.argv[1]) if len(sys.argv)>1 else Path(__file__).resolve().parents[2]/'docs/reports/high-bridges'
html=(out/'Compare.html').read_text()
seen=set()
heights=set()
for i,expected in enumerate([1,1,2,1,1,3]):
    log=(out/f'Checks/cap{i}.log').read_text()
    heights.add(re.search(r'^Height .+$',log,re.M)[0])
    assert log.count('Saved "')==3
    if i:
        spans=re.findall(r'^Span '+str(i)+r' length ([0-9.]+) boards (\d+) pitch ([0-9.]+)',log,re.M)
        assert len(spans)==expected
        assert all(.40<=float(s[2])<=.44 for s in spans)
        label=' + '.join(f'{float(s[0]):.1f}' for s in spans)+f' units · {sum(int(s[1]) for s in spans)} boards'
        assert label in html,label
        print('ABCDE'[i-1],label)
    for view in ['game','profile','plan']:
        f=out/f'Frames/{i}-{view}.png'
        assert f.name in log
        buf=f.read_bytes()
        assert buf[:8]==b'\x89PNG\r\n\x1a\n' and struct.unpack('>II',buf[16:24])==(1440,900)
        seen.add(hashlib.sha256(buf).hexdigest())
assert len(heights)==1 and len(seen)==18
print('PASS   Same plateau heights, 18 distinct captures and matching span data')
