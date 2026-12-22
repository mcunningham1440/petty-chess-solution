"""Compare all counts except the independent machine's elapsed-clock readings."""
from pathlib import Path
from hashlib import sha256
assert __debug__
p=Path('phase7/safety/first')
q=Path('seal-results/ending')
def lines(p):return [x.split() for x in p.read_text().splitlines()]
def census(d):return [x[:-1] for x in lines(d/'counts')]
def clock(d):
 r=lines(d/'clock.log')
 return [x[:-1]for x in r[:-1]]+[r[-1]]
a=census(q);z=clock(q)
assert a==census(p) and len(a)==511 and len(set(x[0]for x in a))==511
assert z==clock(p) and len(z)==25
assert z[-1]=='PASS safety 511 classes 26697915890 legal 235947828879 replies 74683 clock cases'.split()
expect={x[0]:int(x[5])+int(x[6]) for x in a if int(x[5])+int(x[6])}
assert sum(expect.values())==74683
assert {x[1]:int(x[2])for x in z[:-1]if x[0]=='PASS'}==expect
for name,n in expect.items():
 raw=(q/(name+'.clock')).read_bytes()
 assert len(raw.splitlines())==n
 assert [sha256(raw).hexdigest(),name+'.clock'] in lines(p/'exceptions.sha')
print(*z[-1])
