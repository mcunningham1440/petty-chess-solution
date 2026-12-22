"""Cross-check the start and all traversal totals."""
from pathlib import Path
import sys
d=Path('phase5/whole')
def check(good,why):
 if not good:raise ValueError(why)
def totals(p):
 s=Path(p).read_text().splitlines()[-1].split(' CPU ')[0].split()
 check(s[0]=='PASS' and s[1::2]=='roots distinct choices replies table terminal no_reply duplicate'.split(),'malformed totals')
 a=dict(zip(s[1::2],map(int,s[2::2])))
 check(a['roots']==1 and a['choices']>0 and a['replies']>a['choices'],'empty or wrong tree')
 return a
start='qkbnr/ppppp/5/5/PPPPP/QKBNR'
check((d/'root.in').read_text().split()==['1',start,'1','1'],'incorrect initial position')
a=totals(d/'white.read')
for f in [d/'white.make',d/'white.independent',*sys.argv[1:]]:check(a==totals(f),'replay totals differ for '+str(f))
print('PASS initial Petty array, one complete strategy, consistent totals',a)
