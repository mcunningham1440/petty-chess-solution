// Adapted from the local Los Alamos project, src/solve.h
#pragma once
// Does the defender have a strategy that avoids mate for d more enemy turns?
// A defensive checkmate or a stalemate is a success. No repetition cutoffs.
#include "leaf.h"
#include <iomanip>
#include <fstream>
#include <ctime>
using namespace la;

struct Key {
    U x,y;
    Key()=default;
    Key(const Board &b,bool turn){
        // 4 bit planes. The low three form codes 0=empty,1=P,..,6=K.
        U kings=bit(b.k[0])|bit(b.k[1]);
        U one=b.a[P]|b.a[I]|b.a[Q],two=b.a[N]|b.a[I]|kings,four=b.a[R]|b.a[Q]|kings;
        x=one|(two<<30)|(U(turn)<<60);
        y=four|(U(b.c[0])<<30);
    }
    U hash()const{
        U v=(x*0x9e3779b97f4a7c15ULL) ^ (y*0xc6a4a7935bd1e995ULL);
        return v^(v>>32);
    }
};
struct Entry{
    U x,y;
    int8_t bound;
    bool same(Key k)const{return x==k.x&&y==k.y;}
};
struct Table{
    std::vector<Entry> entries;
    U mask;
    explicit Table(int bits):entries(bits?(1ULL<<bits):0),mask(entries.size()-1){}
    Entry &at(Key k){return entries[k.hash()&mask];}
    int get(Key k,int d){
        auto &e=at(k);
        if(!e.same(k))return 0;
        return e.bound>=d?1:(e.bound<0&&-e.bound<=d?-1:0);
    }
    void put(Key k,int d,bool safe){
        auto &e=at(k);
        if(d+1>=std::abs(int(e.bound))||e.same(k))
            e={k.x,k.y,int8_t(safe?d:-d)};
    }
};
constexpr int val[7]={110,320,310,480,840,1500,0};
struct Stat {U att=0,def=0,hit=0,fail=0,tries=0,win=0;};
struct Stop{};
struct Search{
    Table tt;
    int style,cacheDepth;
    double deadline;
    U count=0,limit;
    std::ofstream book;
    int bookDepth=64;
    U recorded=0;
    template<int d>
    void save(const Board &b,int rem,Move move){
        if(rem>=bookDepth){
            book<<b.fen()<<" "<<d<<" "<<rem<<" "<<move.str()<<"\n";
            recorded++;
        }
    }
    Stat stats[64]{};
    int probeOffset=4,probeMax=6,probeStart=6;
    U probing=0,pcalls=0,probes=0,abortAt=~0ULL;
    struct Enough{};

    Search(int bits,int style,int cacheDepth,double secs,U limit):tt(bits),style(style),cacheDepth(cacheDepth),deadline(seconds()+secs),limit(limit){}
    template<int d>
    int score(const Board &b,Move m,int rem){
        constexpr int a=1-d;
        int cap=val[b.type(m.to)],promo=val[m.as]-val[m.piece];
        int s=cap+promo;
        auto z=b.play(d,m);
        bool check=z.check(a);
        U take=z.attackers(a,m.to,z.occ());
        int exposed=0;
        if(take){
            int cost=val[m.as];
            if(z.attacked(d,m.to,z.occ())){
                int min=val[K];
                for(int p=P;p<=Q;p++)if(z.a[p]&take){min=val[p];break;}
                cost=std::max(0,cost-min);
            }
            exposed=cost;
        }
        s-=exposed;
        if(style==0)return s+check*350;
        if(check){
            Move r[capacity];int n=z.gen<a>(r);
            if(!n)return 100000;
            s+=(style==1?1000:580)-55*n;
        }else{
            s-=15*(m.as==K);
            if(m.as!=K){
                U attacks=m.as==P?pawn[d][m.to]:m.as==N?knight[m.to]:m.as==I?diag[m.to](z.occ()):rook[m.to](z.occ())|(m.as==Q?diag[m.to](z.occ()):0ULL);
                s+=pop(attacks&z.c[a])*17;
                s+=pop(attacks&king[z.k[a]])*16;
                if(attacks&z.pieces(a,Q))s+=110;
            }
        }
        if(style>=2&&rem>=3){
            if(z.pieces(d,Q)&~bit(m.to)){
                int sq=lsb(z.pieces(d,Q)&~bit(m.to));
                if(z.attacked(a,sq,z.occ()))s-=check?125:430;
            }
        }
        return s;
    }
    template<int a>
    bool attack(const Board &b,int rem){
        constexpr int d=1-a;
        stats[rem].att++;
        count++;
        if((count&0x7ffff)<256&&(count>=limit||seconds()>=deadline))throw Stop{};
        if(count>=abortAt)throw Enough{};
        if(rem==1)return !threat<a>(b);
        if(rem==2){
            Move m[capacity];int n=b.gen<a>(m);
            for(int i=n-1;i>=0;i--){
                count++;
                if(!lastTurn<d>(b.play(a,m[i])))return false;
            }
            return true;
        }
        bool cache=!tt.entries.empty()&&rem>=cacheDepth;
        Key key(b,true);
        if(cache)if(int x=tt.get(key,rem)){stats[rem].hit++;return x==1;}
        Move m[capacity];int n=b.gen<a>(m);
        for(int i=n-1;i>=0;i--){
            if(!defend<d>(b.play(a,m[i]),rem-1)){
                if(cache)tt.put(key,rem,false);
                return false;
            }
        }
        if(cache)tt.put(key,rem,true);
        return true;
    }
    template<int d>
    bool defend(const Board &b,int rem){
        constexpr int a=1-d;
        Stat &st=stats[rem];st.def++;
        if(rem==0)return !b.check(d)||b.any(d);
        bool cache=!tt.entries.empty()&&rem>=cacheDepth;
        Key key(b,false);
        if(cache)if(int x=tt.get(key,rem)){st.hit++;return x==1;}
        Move m[capacity];int n=b.gen<d>(m);
        bool result=false;
        if(n==0)result=!b.check(d);
        else if(rem==1||n==1){
            for(int i=n-1;i>=0;i--){
                st.tries++;
                if(attack<a>(b.play(d,m[i]),rem)){save<d>(b,rem,m[i]);result=true;break;}
            }
        }else{
            int s[capacity];
            for(int i=0;i<n;i++)s[i]=score<d>(b,m[i],rem);
            if(!probing && rem>=probeStart){
                // Estimate work to survive a shorter horizon before committing.
                // An inconclusive probe changes ordering only.
                int depth=std::max(2,std::min(probeMax,rem-probeOffset));
                U start=count;
                U best=~0ULL;
                int pick=-1;
                probing=1;
                pcalls++;
                for(int i=0;i<n;i++){
                    int j=std::max_element(s+i,s+n)-s;
                    std::swap(m[i],m[j]);std::swap(s[i],s[j]);
                    U before=count;
                    bool ok=false;
                    abortAt=best==~0ULL?best:before+best;
                    try{ok=attack<a>(b.play(d,m[i]),depth);}catch(Enough&){}
                    abortAt=~0ULL;
                    if(ok&&count-before<best){best=count-before;pick=i;}
                    if(best<=1)break;
                }
                probing=0;
                probes+=count-start;
                if(pick>=0)s[pick]=1000000;
            }
            for(int i=0;i<n;i++){
                int j=std::max_element(s+i,s+n)-s;
                Move candidate=m[j];
                m[j]=m[i];s[j]=s[i];
                st.tries++;
                if(attack<a>(b.play(d,candidate),rem)){save<d>(b,rem,candidate);result=true;break;}
            }
        }
        if(!result)st.fail++;
        if(cache)tt.put(key,rem,result);
        return result;
    }
};
