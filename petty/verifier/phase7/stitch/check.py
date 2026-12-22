"""Bind the original opening decisions to the exact input sets of two replayed strategies."""
from pathlib import Path
import sys,subprocess,tempfile
sys.path.insert(0,'scripts')
from game import START,fen,moves,legal,parse,BOX
assert __debug__ and not BOX
d=Path('phase7/whole');p=d/'manor';q=d/'estate';s=Path('phase7/stitch')
def rows(f):return [l.split()for l in f.read_text().splitlines()]
def heads(f):
 data=rows(f);assert data and all(k==v=='1' for i,b,k,v,*a in data)
 result={b for i,b,*a in data};assert len(result)==len(data)
 return result
def check(policy,frontier):
 assert len(policy)==len(dict(policy))
 A=dict(policy);todo=[];seen=set()
 for row in rows(p/'paths'):
  *seq,f,src=row
  assert len(seq)==3
  b=START
  for j,m in enumerate(seq):b=legal(b,j%2)[m]
  assert fen(b)==f
  if f not in seen:todo.append(f);seen.add(f)
 assert set(todo)==heads(p/'heads.in')
 assert not A.keys()&frontier
 hit=set();records=[]
 for f in todo:
  if f in frontier:hit.add(f);continue
  m=A[f];t=legal(parse(f),1)[m]
  C=list(moves(t,0))
  records.append(f'{f} {m} {fen(t)} {len(C)}')
  for w,u in C:
   g=fen(u);records.append(f'{f} {w} {g}')
   if g not in seen:todo.append(g);seen.add(g)
 assert hit==frontier and seen==hit|A.keys()
 with tempfile.TemporaryDirectory()as tmp:
  exe=Path(tmp)/'replies'
  subprocess.run(['c++','-O2','-std=c++17',s/'replies.cpp','-o',exe],check=True)
  data=''.join(f'{f} {m}\n' for f,m in policy)
  control=subprocess.check_output([exe],input=data,text=True).splitlines()
  assert sorted(control)==sorted(records)
 return len(policy),len(records)-len(policy),len(hit)
old=Path('phase4/draw/one.in')
oldroots=heads(old);assert oldroots=={'qkbnr/3pp/pp3/1P1P1/2P1P/QKBNR'}
newroots=heads(q/'heads.in');assert not newroots&oldroots
policy=rows(p/'actions');frontier=oldroots|newroots
print('legal decisions, replies, distinct exits',check(policy,frontier))
if sys.argv[1:]==['--structure']:
 for a,b in [(policy[1:],frontier),(policy,newroots),(policy,frontier-{next(iter(newroots))}),([policy[0]]+policy,frontier)]:
  try:check(a,b)
  except (KeyError,AssertionError):continue
  raise AssertionError('negative test accepted')
 print('Structure only. Rejected four broken joins.')
else:
 assert not sys.argv[1:]
 def counts(f):
  x=f.read_text().splitlines()[-1].split(' CPU ')[0]
  assert x.startswith('PASS roots 1 distinct ') and len(x.split())==17
  return x
 assert (s/'independent.pass').exists()
 assert counts(s/'independent')==counts(Path('phase4/wave/black.portable.log'))==counts(Path('phase4/wave/black.read'))
 assert rows(s/'four.s3')==[r for r in rows(Path('phase4/manifest'))if r[2]=='phase4/blackwave.tar']
 assert (q/'independent.pass').exists()
 assert rows(q/'restore')[1:]==rows(q/'kit.sha')+rows(q/'tape.s3')
 subprocess.run([sys.executable,'-B',d/'confirm.py','estate'],check=True)
 print('PASS Manor via Estate and phase 4')
