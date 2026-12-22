// Bitboard move generator for small-board chess.
#pragma once
#include <algorithm>
#include <array>
#include <cassert>
#include <chrono>
#include <cmath>
#include <cstdint>
#include <cstdlib>
#include <iostream>
#include <sstream>
#include <stdexcept>
#include <string>
#include <vector>

namespace la {
using Bits=uint32_t;
inline bool box=false;
using U = uint64_t;
#ifndef WIDTH
#define WIDTH 4
#endif
constexpr int F=WIDTH,H=5,L=F*H;
constexpr Bits row=(1u<<F)-1,all=(1u<<L)-1,ends=row|(row<<(F*4));
inline bool doubles=F==4,passant=F==4;
constexpr int P=0,N=1,I=2,R=3,Q=4,K=5,E=6;
constexpr int W=0,B=1;
constexpr int capacity=192; // 9 non-kings with <= 17 targets (pawn <= 12), plus king
constexpr Bits bit(int s) { return 1u<<s; }
inline int lsb(U b) { return __builtin_ctzll(b); }
inline int pop(U b) { return __builtin_popcountll(b); }
inline bool multi(U b) { return (b&(b-1))!=0; }
template<typename T> inline int take(T& b) { int s=lsb(b); b&=b-1; return s; }
constexpr int file(int s){return s%F;}
constexpr int rank(int s){return s/F;}
constexpr int square(int f,int r) {return f<0||r<0||f>=F||r>=H?L:F*r+f;}
inline std::string coord(int s) { return std::string(1,'a'+file(s))+char('1'+rank(s)); }
inline double seconds(){using namespace std::chrono;return duration<double>(steady_clock::now().time_since_epoch()).count();}
struct Magic {
    U mask,mul,*ptr;
    int shift;
    U operator()(U occ) const {return ptr[((occ&mask)*mul)>>shift];}
};
inline Magic rook[30],diag[30];
inline U knight[30],king[30],pawn[2][30],between[30][30],line[30][30],storage[50000];
inline void init(){
    static bool done=false;
    if(done)return;
    done=true;
    U seed=931;
    auto rng=[&](){seed^=seed>>10;seed^=seed<<25;seed^=seed>>27;return seed*2685821657736338717ULL;};
    U *ptr=storage;
    for(int s=0;s<L;s++){
        for(int t=0;t<L;t++){
            int dx=file(t)-file(s),dy=rank(t)-rank(s),d=dx*dx+dy*dy;
            if(d==5)knight[s]|=bit(t);
            if(d>0&&d<=2)king[s]|=bit(t);
            if(d==2)pawn[dy<0][s]|=bit(t);
        }
        for(int b=0;b<2;b++){
            auto ray=[&](U occ,bool trim){
                U v=0;
                for(int dx=-1;dx<=1;dx++)for(int dy=-1;dy<=1;dy++){
                    if(abs(dx)+abs(dy)!=b+1)continue;
                    U path=0;
                    for(int t=s;;){
                        t=square(file(t)+dx,rank(t)+dy);
                        if(t==L)break;
                        if(trim&&square(file(t)+dx,rank(t)+dy)==L)break;
                        if(!trim&&!occ){
                            between[s][t]=path;
                            for(int m=-5;m<=5;m++){
                                int w=square(file(s)+dx*m,rank(s)+dy*m);
                                if(w!=L)line[s][t]|=bit(w);
                            }
                        }
                        path|=bit(t);
                        if(bit(t)&occ)break;
                    }
                    v|=path;
                }
                return v;
            };
            Magic &g=b?diag[s]:rook[s];
            g.ptr=ptr; g.mask=ray(0,true);
            int n=1<<pop(g.mask);g.shift=64-pop(g.mask);
            ptr+=n;
            assert(ptr<=storage+50000);
            U occ[256],atk[256],x=0;
            for(int i=0;i<n;i++){occ[i]=x;atk[i]=ray(x,false);x=(x-g.mask)&g.mask;}
            for(;;){
                U a=rng(),c=rng(),e=rng();g.mul=a&c&e;
                std::fill_n(g.ptr,n,0);
                bool ok=true;
                for(int i=0;i<n;i++){
                    U &v=g.ptr[(occ[i]*g.mul)>>g.shift];
                    if(v && v!=atk[i]){ok=false;break;}
                    v=atk[i];
                }
                if(ok)break;
            }
        }
    }
}
struct Move {
    uint8_t from,to,piece,as;
    Move()=default;
    Move(int f,int t,int p,int a):from(f),to(t),piece(p),as(a){}
    int code()const{return (from<<9)|(to<<3)|as;}
    std::string str()const{return coord(from)+coord(to)+(piece==as?"":std::string(1,"pnbrqk"[as]));}
};
struct Board {
    Bits c[2],a[5]; // occupancy and nonking types
    int k[2],ep;
    Bits occ()const{return c[0]|c[1];}
    Bits rq()const{return a[R]|a[Q];}
    Bits bq()const{return a[I]|a[Q];}
    int type(int s)const{
        U b=bit(s);
        if(b&a[P])return P;
        if(b&a[N])return N;
        if(b&a[I])return I;
        if(b&a[R])return R;
        if(b&a[Q])return Q;
        if(b&occ())return K;
        return E;
    }
    Board play(int u,Move m)const{
        Board z=*this;
        Bits f=bit(m.from),t=bit(m.to);
        z.c[u]^=f|t; z.c[1-u]&=~t;
        for(int i=0;i<5;i++)z.a[i]&=~(f|t);
        if(m.as==K)z.k[u]=m.to;
        else z.a[m.as]|=t;
        z.ep=0;
        if(m.piece==P && passant){
            if(ep && m.to==ep){
                Bits gone=bit(ep+(u?F:-F)); z.c[1-u]&=~gone; z.a[P]&=~gone;
            }else if(abs(int(m.to)-int(m.from))==F*2){
                int mid=(m.to+m.from)/2;
                if(pawn[u][mid]&z.pieces(1-u,P))z.ep=mid;
            }
        }
        return z;
    }
    Bits pieces(int u,int p)const{return p==K?bit(k[u]):a[p]&c[u];}
    U attackers(int u,int s,U o)const{
        return c[u]&((rook[s](o)&rq())|(diag[s](o)&bq())|(knight[s]&a[N])|(pawn[1-u][s]&a[P])|(king[s]&bit(k[u])));
    }
    bool attacked(int u,int s,U o)const{return attackers(u,s,o)!=0;}
    bool check(int u)const{return attacked(1-u,k[u],occ());}
    // All friendly pieces that block one friendly or enemy sliding line to s.
    U blockers(int u,int s,int sliderColor)const{
        U snipers=((rook[s](0)&rq())|(diag[s](0)&bq()))&c[sliderColor],v=0;
        while(snipers){
            U b=between[s][take(snipers)]&occ();
            if(!multi(b))v|=b;
        }
        return v&c[u];
    }
    // Generated moves are legal. Checks mode may include non-checks but
    // never omits a check. Any mode answers whether any legal move exists.
    template<int u,bool checks=false,bool any=false>
    int gen(Move *list)const{
        constexpr int v=1-u;
        U o=occ(),us=c[u],them=c[v];
        int s=k[u],t=k[v],n=0;
        U checkers=attackers(v,s,o);
        U dc=checks?blockers(u,t,u):0;
        U b=king[s]&~us;
        if(!checks||(dc&bit(s)))while(b){
            int x=take(b);
            if(!attacked(v,x,o^bit(s))){
                if(any)return 1;
                list[n++]=Move(s,x,K,K);
            }
        }
        if(ep && passant){
            U from=pawn[v][ep]&pieces(u,P);
            while(from){
                Move m(take(from),ep,P,P);
                if(!play(u,m).check(u)){
                    if(any)return 1;
                    list[n++]=m;
                }
            }
        }
        if(multi(checkers))return n;
        U target=checkers?(between[s][lsb(checkers)]|checkers):~us;
        U pins=blockers(u,s,v);
        for(int p=0;p<5;p++){
            U src=us&a[p]; if(!src)continue;
            U ch=all;
            if(checks){
                if(p==P)ch=pawn[v][t]|ends;
                if(p==N)ch=knight[t];
                if(p==I)ch=diag[t](o);
                if(p==R)ch=rook[t](o);
                if(p==Q)ch=rook[t](o)|diag[t](o);
                if(!ch&&!(src&dc))continue;
            }
            while(src){
                int f=take(src);
                U to;
                if(p==P){
                    constexpr int dir=u?-F:F;
                    to=(pawn[u][f]&them);
                    if(!(bit(f+dir)&o)){
                        to|=bit(f+dir);
                        if(doubles && rank(f)==(u?3:1))to|=bit(f+2*dir)&~o;
                    }
                }
                else if(p==N)to=knight[f];
                else if(p==I)to=diag[f](o);
                else if(p==R)to=rook[f](o);
                else to=rook[f](o)|diag[f](o);
                to&=target;
                if(pins&bit(f))to&=line[s][f];
                if(checks&&!(dc&bit(f)))to&=ch;
                if(p==P && (to&ends) && box){
                    for(int x=take(to);;x=take(to)){
                        for(int j=Q;j>=N;j--)if(!(us&a[j])){
                            if(any)return 1;
                            list[n++]=Move(f,x,P,j);
                        }
                        if(!to)break;
                    }
                    continue;
                }
                if(any&&to)return 1;
                while(to){
                    int x=take(to);
                    if(p==P&&(bit(x)&ends)){
                        list[n++]=Move(f,x,P,Q); list[n++]=Move(f,x,P,R); list[n++]=Move(f,x,P,I); list[n++]=Move(f,x,P,N);
                    }else list[n++]=Move(f,x,p,p);
                }
            }
        }
        return n;
    }
    int legal(int u,Move *list)const{return u?gen<B>(list):gen<W>(list);}
    bool any(int u)const{return u?gen<B,false,true>(nullptr):gen<W,false,true>(nullptr);}
    template<int u>
    bool mate1(Move *result=nullptr)const{
        Move m[capacity];int n=gen<u,true>(m);
        for(int i=n-1;i>=0;i--){
            auto z=play(u,m[i]);
            if(z.check(1-u)&&!z.gen<1-u,false,true>(nullptr)){
                if(result)*result=m[i];
                return true;
            }
        }
        return false;
    }
    std::string fen()const{
        std::string v;
        for(int y=4;y>=0;y--){
            int n=0;
            for(int x=0;x<F;x++){
                int s=F*y+x,p=type(s);
                if(p==E){n++;continue;}
                if(n){v+=char('0'+n);n=0;}
                v+=(c[0]&bit(s)?"PNBRQK":"pnbrqk")[p];
            }
            if(n)v+=char('0'+n);
            if(y)v+='/';
        }
        if(ep)v+="+"+coord(ep);
        return v;
    }
    static Board parse(const std::string &fen="rqkr/pppp/4/PPPP/RQKR"){
        Board b={};int x=0,y=4;b.k[0]=b.k[1]=-1;
        for(char ch:fen){
            if(ch==' ')break;
            if(ch=='+'){
                int i=fen.find('+');
                b.ep=square(fen.at(i+1)-'a',fen.at(i+2)-'1');
                if(b.ep>=L||rank(b.ep)!=2)throw std::runtime_error("bad ep");
                break;
            }
            if(ch=='/'){if(x!=F)throw std::runtime_error("fen width");x=0;y--;continue;}
            if(ch>='1'&&ch<='5'){x+=ch-'0';continue;}
            int u=ch>='a',p=std::string("PNBRQK").find(toupper(ch)),s=square(x++,y);
            if(s==L||p<0||(p==P&&(bit(s)&ends)))throw std::runtime_error("fen piece");
            b.c[u]|=bit(s);
            if(p==K){if(b.k[u]>=0)throw std::runtime_error("extra king");b.k[u]=s;}
            else b.a[p]|=bit(s);
        }
        if(x!=F||y||b.k[0]<0||b.k[1]<0||pop(b.c[0])>10||pop(b.c[1])>10)throw std::runtime_error("fen");
        return b;
    }
    Move move(int u,const std::string& name)const{
        Move m[capacity];int n=legal(u,m);
        for(int i=0;i<n;i++)if(m[i].str()==name)return m[i];
        throw std::runtime_error("illegal move "+name+" at "+fen());
    }
    Board after(int &u,const std::string& moves)const{
        Board b=*this;
        std::istringstream in(moves);
        for(std::string m;in>>m;u^=1)b=b.play(u,b.move(u,m));
        return b;
    }
};
}
