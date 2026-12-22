"""Cross-check the independently replayed roots against actual opening moves."""
from pathlib import Path
import sys
sys.path.insert(0,'scripts')
from game import START,legal,fen,BOX
assert not BOX and __debug__
p=Path('phase7/whole')/sys.argv[1]
seen=set()
for row in map(str.split,open(p/'paths')):
 *moves,b,tag=row
 assert len(moves)%2==1
 t=START
 for j,m in enumerate(moves):t=legal(t,j%2)[m]
 assert fen(t)==b;seen.add(b)
heads=[b for i,b,k,v in map(str.split,open(p/'heads.in'))if k==v=='1']
assert seen==set(heads) and len(heads)==len(seen)
def verified(k):
 r=(p/k).read_text().splitlines()[-1]
 assert r.startswith('PASS roots %d distinct '%len(seen))
 a=r.split(' CPU ')[0]
 assert len(a.split())==17
 return a
assert verified('make')==verified('read')==verified('independent')
dig,n,obj=(p/'tape.s3').read_text().split()
assert dig==(p/'digests').read_text().splitlines()[-1].split()[0] and int(n)>0 and obj==f'phase7/whole/{p.name}.tape.zst'
print(p.name,verified('read'))
