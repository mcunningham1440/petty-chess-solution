"""Regenerate legal opening alternatives and require the proof for each referenced root."""
from pathlib import Path
import subprocess as sp,sys,tempfile,hashlib
sys.path.insert(0,'scripts')
from game import START,BOX,moves,fen
if not __debug__ or BOX:raise RuntimeError('Use ordinary Python and unset BOX')
p=Path('phase7/seal')
assert sys.argv[1].isalnum()
d=p/sys.argv[1]
flags=sys.argv[2:]
assert flags in [[],['--records'],['--partial']]
def rows(f):return [s.split() for s in Path(f).read_text().splitlines()]
def counts(f):
 a=Path(f).read_text().splitlines()[-1].split(' CPU ')[0].split()
 assert a[0]=='PASS' and a[1::2]=='roots distinct choices replies table terminal no_reply duplicate'.split()
 return tuple(map(int,a[2::2]))
def digest(f):return hashlib.sha256(Path(f).read_bytes()).hexdigest()
def python(*args):sp.run([sys.executable,'-B',*args],check=True,stdout=sp.DEVNULL)
def roots(f):
 r=rows(f)
 assert all(z[2:4]==['1','1']for z in r)
 b={z[1]for z in r}
 assert len(b)==len(r)>0
 return b
assert fen(START)=='qkbnr/ppppp/5/5/PPPPP/QKBNR'
# White's proof interchanges colors and reverses rank order. The initial array is invariant.
assert rows('phase5/whole/root.in')==[['1',fen(START),'1','1']]
python('phase5/whole/confirm.py')
python('phase7/stitch/check.py')
P={k:(h,int(n))for h,n,k in rows(d/'payloads')}
assert len(P)==len(rows(d/'payloads'))==len(rows(d/'jobs'))+1
paths={};actual=set();keys=set();tags=set()
for name,head,ref,hfile,key in rows(d/'jobs'):
 assert name not in tags and key not in keys
 tags.add(name);keys.add(key)
 a,b=[h for h,_ in rows(hfile)]
 assert key in P
 r=roots(head);v=counts(ref)
 assert v[0]==len(r) and v[1]>=v[0]
 if name=='white':
  assert str(head)=='phase5/whole/root.in' and ref=='phase5/whole/white.read'
 elif name=='four':
  assert head=='phase4/draw/one.in' and ref=='phase4/wave/black.read'
  assert P[key]==(rows('phase7/stitch/four.s3')[0][0],int(rows('phase7/stitch/four.s3')[0][1]))
 else:
  q=Path(head).parent
  assert str(q.parent) in ('phase6/whole','phase7/whole')
  assert name==q.name and head==str(q/'heads.in') and ref==str(q/'read')
  assert (q/'independent.pass').is_file()
  assert v==counts(q/'independent')==counts(q/'make')
  python(q.parent/'confirm.py',name)
  assert rows(q/'restore')[1:]==rows(q/'kit.sha')+rows(q/'tape.s3')
  assert key==str(q)+'.tape.zst'
  if name!='estate':paths[str(q)]=r
 if name!='four':assert P[key][0]==b
 if '--records' not in flags:
  log=Path('seal-results')/name
  assert rows(log.with_suffix('.ok'))==[[a,b,digest(head),digest(ref),P['common/zero.tar'][0]]]
  assert v==counts(log)
assert {'white','four','estate'}<=tags
assert set(P)==keys|{'common/zero.tar'}
paths['phase7/stitch']=roots('phase7/whole/manor/heads.in')
tree={}
def walk(t,b):
 for m,c in moves(b,len(t)%2):
  s=t+(m,)
  assert s not in tree;tree[s]=fen(c)
  if len(s)<3:walk(s,c)
walk((),START)
with tempfile.TemporaryDirectory()as tmp:
 exe=Path(tmp)/'three'
 sp.run(['c++','-O2','-std=c++17','phase7/whole/three.cpp','-o',exe],check=True)
 lines=sp.check_output([exe,fen(START)],text=True).splitlines()
 assert sorted(lines)==sorted(' '.join((*k,f))for k,f in tree.items())
assert len(tree)==513
first={k[0]for k in tree if len(k)==1}
assert len(first)==7
covered=0;unpaid=[];use=set()
for m in sorted(first):
 group=[l for l in rows(d/'branches') if l[0]==m]
 assert group
 if group[0][1]=='direct':
  row,=group
  _,_,label=row
  assert tree[m,] in paths[label];use.add(label)
 else:
  k=tuple(group[0][:2])
  assert k in tree
  expected={s for s in tree if len(s)==3 and s[:2]==k}
  assert expected and len(expected)==len(group)
  assert {tuple(l[:3])for l in group}==expected
  for w,x,y,f,label in group:
   assert tree[w,x,y]==f
   if label=='-':unpaid.append((w,x,y));continue
   assert f in paths[label];use.add(label)
 actual.update(map(tuple,group))
 left=sum(w==m for w,_,_ in unpaid)
 print(m,'unverified '+str(left) if left else 'covered')
 covered+=not left
assert len(actual)==len(rows(d/'branches')) and set(paths)==use
print('Opening coverage',covered,'of 7, missing continuations',len(unpaid),'tapes',len(tags))
if not flags:
 assert not unpaid and covered==7
 sp.run([sys.executable,'-B','phase7/safety/compare.py'],check=True)
print('PASS', 'records only' if '--records'in flags else 'partial replay' if '--partial'in flags else 'complete replay, both sides')

