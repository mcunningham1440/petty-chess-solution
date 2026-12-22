// Adapted from the local Los Alamos project, src/leaf.h
#pragma once
#include "chess.h"
namespace la {
// Specialized mate-in-one test. Generate geometrically possible
// checks, then test safety of both kings in the resulting board.
template<int u>
bool threat(const Board &b){
    constexpr int v=1-u;
    const U us=b.c[u],them=b.c[v],o=us|them;
    int t=b.k[v];
    U orth=rook[t](o),diagonal=diag[t](o);
    U blockers=0;
    U snipers=((rook[t](0)&b.rq())|(diag[t](0)&b.bq()))&us;
    while(snipers){
        U betweenBits=between[t][take(snipers)]&o;
        if(!multi(betweenBits))blockers|=betweenBits&us;
    }
    auto wins=[&](int from,int dest,int p,int to){
        auto z=b.play(u,Move(from,dest,p,to));
        return z.check(v)&&!z.check(u)&&!z.gen<v,false,true>(nullptr);
    };
    U src=us&b.a[Q];
    while(src){
        int s=take(src);
        U moves=(rook[s](o)|diag[s](o))&~us&((blockers&bit(s))?all:orth|diagonal);
        while(moves)if(wins(s,take(moves),Q,Q))return true;
    }
    src=us&b.a[R];
    while(src){
        int s=take(src);
        U moves=rook[s](o)&~us&((blockers&bit(s))?all:orth);
        while(moves)if(wins(s,take(moves),R,R))return true;
    }
    src=us&b.a[I];
    while(src){
        int s=take(src);
        U moves=diag[s](o)&~us&((blockers&bit(s))?all:diagonal);
        while(moves)if(wins(s,take(moves),I,I))return true;
    }
    src=us&b.a[N];
    while(src){
        int s=take(src);
        U moves=knight[s]&~us&((blockers&bit(s))?all:knight[t]);
        while(moves)if(wins(s,take(moves),N,N))return true;
    }
    U dest=pawn[v][t]|ends;
    src=us&b.a[P];
    // Source masks for one forward step and two capture directions.
    src&=blockers|(u==W?((dest|(dest<<1)|(dest>>1))>>5):((dest|(dest<<1)|(dest>>1))<<5));
    while(src){
        int s=take(src);
        U moves=((pawn[u][s]&them)|(bit(s+(u?-5:5))&~o))&((blockers&bit(s))?all:dest);
        while(moves){
            int x=take(moves);
            if(bit(x)&ends){
                for(int j=Q;j>=N;j--)if((!box||!b.pieces(u,j))&&wins(s,x,P,j))return true;
            }else if(wins(s,x,P,P))return true;
        }
    }
    if(blockers&bit(b.k[u])){
        int s=b.k[u];U moves=king[s]&~us;
        while(moves)if(wins(s,take(moves),K,K))return true;
    }
    return false;
}
// One legal defense often suffices. Try an inexpensive pseudo-legal
// move, then revert to full enumeration on check, pin or failure.
template<int d>
bool lastTurn(const Board &b){
    constexpr int a=1-d;
    U us=b.c[d],them=b.c[a],o=us|them;
    auto tryOne=[&](int s,int x,int p){
        Board z=b.play(d,Move(s,x,p,(p==P&&(bit(x)&ends))?Q:p));
        return !z.check(d)&&!threat<a>(z);
    };
    // Pawn move or move of a slider.
    U push=(d==W?((us&b.a[P])<<5):((us&b.a[P])>>5))&~o;
    if(push && (!box||!(push&ends))){
        int x=lsb(push);
        if(tryOne(x+(d?5:-5),x,P))return true;
    }else if(U src=us&b.rq()){
        int s=lsb(src);
        int p=b.type(s);
        U moves=(rook[s](o)|(p==Q?diag[s](o):0))&~us;
        if(moves&&tryOne(s,lsb(moves),p))return true;
    }
    Move m[capacity];int n=b.gen<d>(m);
    if(!n)return !b.check(d);
    for(int i=n-1;i>=0;i--)if(!threat<a>(b.play(d,m[i])))return true;
    return false;
}
}
