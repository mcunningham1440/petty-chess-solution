"""Independent 5x6 reference. Boards are strings of 30 cells, a1 first."""
import os
BOX = 'BOX' in os.environ
def parse(f):
    ranks=f.split()[0].split('/')
    assert len(ranks)==6
    b=''.join(''.join('.'*int(t) if t.isdigit() else t for t in row) for row in reversed(ranks))
    assert len(b)==30 and b.count('k')==b.count('K')==1
    return b
START = parse('qkbnr/ppppp/5/5/PPPPP/QKBNR')
def fen(b):
    rows=[]
    for y in range(5,-1,-1):
        t=b[5*y:5*y+5]
        for j in range(5,0,-1):t=t.replace('.'*j,str(j))
        rows.append(t)
    return '/'.join(rows)
squares=[chr(97+s%5)+str(s//5+1) for s in range(30)]
index={s:i for i,s in enumerate(squares)}
def rays(s,steps,slide):
    for dx,dy in steps:
        r=[]
        for k in range(1,6 if slide else 2):
            x=s%5+k*dx;y=s//5+k*dy
            if not(0<=x<5 and 0<=y<6):break
            r.append(x+5*y)
        if r:yield r
ortho=[(1,0),(-1,0),(0,1),(0,-1)]
diag=[(1,1),(-1,1),(1,-1),(-1,-1)]
knight=[(x,y) for x in range(-2,3) for y in range(-2,3) if abs(x*y)==2]
def paths(steps,slide=False):
    return [list(rays(s,steps,slide)) for s in range(30)]
R=paths(ortho,True);B=paths(diag,True);N=paths(knight);K=paths(diag+ortho)
routes={'k':K,'q':paths(diag+ortho,True),'r':R,'b':B,'n':N}
P=[paths([(-1,y),(1,y)]) for y in (1,-1)]
# Ray from the moving king to a possible enemy attacker.
def construct(u):
    rays=[]
    for s in range(30):
        rays.append([(r,a.lower() if not u else a) for a,lines in
                     [('P',P[u]),('N',N),('K',K),('BQ',B),('RQ',R)] for r in lines[s]])
    return rays
danger=[construct(u) for u in (0,1)]
def check(b,u):
    for r,enemy in danger[u][b.index('Kk'[u])]:
        for t in r:
            if b[t]!='.':
                if b[t] in enemy:return True
                break
    return False
def moves(b,u):
    mine='kqrbnp' if u else 'KQRBNP'
    for s,p in enumerate(b):
        if p not in mine:continue
        pawn=p in 'Pp'
        if pawn:
            targets=[r[0] for r in P[u][s] if b[r[0]] not in mine+'.']
            to=s+(-5 if u else 5)
            if b[to]=='.':targets.append(to)
        else:
            targets=[]
            for r in routes[p.lower()][s]:
                for t in r:
                    if b[t] not in mine:targets.append(t)
                    if b[t]!='.':break
        for t in targets:
            promo=pawn and (t<5 or t>=25)
            for a in (mine[1:-1] if promo else p):
                if promo and BOX and a in b:continue
                z=list(b);z[s]='.';z[t]=a;z=''.join(z)
                if not check(z,u):yield squares[s]+squares[t]+(a.lower() if promo else ''),z
def legal(b,u):
    return dict(moves(b,u))
def line(seq,start=START,u=0):
    b=start
    for m in seq.split():
        yield b,u
        b=legal(b,u)[m];u=1-u
    yield b,u
def play(seq,*args):
    return list(line(seq,*args))[-1]
if __name__=='__main__':
    import sys
    b,u=play(' '.join(sys.argv[1:]))
    for i in reversed(range(6)):print(i+1,*b[5*i:5*i+5])
    print('  a b c d e')
    print(fen(b),'wb'[u],*legal(b,u))
