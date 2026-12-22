// Cyclic safety synthesis. Based on Petty forest transactions and Microchess
// damped proof numbers. Never trust heuristics or TT data in verification.
#include "shared.h"
#include <sys/resource.h>
using namespace std;
constexpr unsigned inf=1u<<30;
struct PN{unsigned p,d;};
constexpr PN yes{0,inf},no{inf,0};
struct Reply {PN v; int need=INT_MAX;};
struct Entry {Key k;PN v;};
struct C {Move m; PN v; int rank;};
struct Stop{};
struct Solver{
    int u,v,bits=env("BITS",23),mode=env("MODE",1),damp=env("DAMP",0),eps=env("EPS",4),maxdepth=env("DEPTH",400);
    static constexpr bool win=false;
    int monotone=env("MONO",1), tbmax=env("TB_MAX",5),boost=env("BOOST",0);
    U added=0,tbcount=0;
    bool stopped=false;
    Shared& proved;
    struct Path {
        struct Mark{Key k;int d,prev;};
        int at[4096]{},len=0;
        Mark stack[1024];
        int find(Key k)const{
            for(int i=at[k.hash()&4095];i;i=stack[i].prev)if(stack[i].k==k)return stack[i].d;
            return -1;
        }
        void emplace(Key k,int d){auto &x=at[k.hash()&4095];stack[++len]={k,d,x};x=len;}
        void erase(Key k){at[k.hash()&4095]=stack[len--].prev;}
        void clear(){while(len)erase(stack[len].k);}
    }active;
    U limit=env("LIMIT",5000000),nodes=0,loops=0,high=0,gen=0;
    vector<Entry> cache;


    unordered_map<Key,int,Hash> hints;
    vector<pair<Key,unsigned short>> dep;
    double start=seconds();
    Solver(int who,Shared& source):u(who),v(1-u),proved(source),cache(1ULL<<bits){}
    Entry& slot(Key k){return cache[k.hash()&(cache.size()-1)];}
    static int material(const Board&b,int t){
        return pop(b.pieces(t,P))+3*pop((b.a[N]|b.a[I])&b.c[t])+5*pop(b.pieces(t,la::R))+9*pop(b.pieces(t,Q));
    }
    bool bare(const Board&b){return !win && b.c[v]==bit(b.k[v]);}
    void save(Key k,int m){added+=proved.add(k,m);}
    inline int terminal(const Board& b,int t,Key k){
        if(bare(b))return 1;
        if(pop(b.occ())<=tbmax){
            auto w=tb::probe(b,t);
            if(w!=2){tbcount++;return (u==t?w:-w)>=0?1:-1;}
        }
        return proved.get(k)>=0?1:0;
    }
    template<int t,bool us> Reply step(const Board& b,int h,unsigned pt,unsigned dt){
        Key k(b,us);
        if(int end=terminal(b,t,k))return {end>0?yes:no};
        if(auto it=active.find(k);it>=0){loops++;return win?Reply{no}:Reply{yes,it};}
        if(h>=maxdepth)return {no};
        if(++nodes>limit)throw Stop{};
        high=max(high,U(h));
        if(false)cerr<<"nodes "<<nodes<<" proved "<<proved.installed.load()<<" height "<<high<<" path "<<h<<" loops "<<loops<<" seconds "<<seconds()-start<<" at "<<b.fen()<<endl;
        size_t base=dep.size();
        active.emplace(k,h);
        auto r=explore<t,us>(b,k,h,pt,dt);
        active.erase(k);
        if(r.v.p)dep.resize(base);
        else if(r.need>=h){
            for(size_t i=base;i<dep.size();i++)save(dep[i].first,dep[i].second);
            dep.resize(base);r.need=INT_MAX;
        }
        return r;
    }
    template<int t,bool us> Reply explore(const Board& b,Key k,int h,unsigned pt,unsigned dt){
        constexpr int s=1-t;
        Entry& tag=slot(k);
        Move ms[capacity];int n=b.gen<t>(ms);
        if(!n){
            if(!us?(!win||b.check(t)):(!win&&!b.check(t))){save(k,0);return{yes};}
            tag={k,no};return{no};
        }
        int hint=-1;
        if(us&&!hints.empty()){auto l=hints.find(k);if(l!=hints.end())hint=l->second;}
        C opts[capacity];int size=0,need=INT_MAX;
        gen+=n;
        for(int i=0;i<n;i++){
            auto m=ms[i];Board z=b.play(t,m);
            Key ck(z,!us);
            PN x{1,1};int order=0;
            bool chk=z.check(s);
            if(int end=terminal(z,s,ck))x=end>0?yes:no;
            else if(auto it=active.find(ck);it>=0){
                loops++;
                if(!win){need=min(need,it);x=yes;}else x=no;
            }else if(auto &e=slot(ck);e.k==ck)x=e.v;
            else {
                int gain=val[b.type(m.to)]+val[m.as]-val[m.piece];
                order=gain+chk*600;
                if constexpr(us){
                    Move reply[capacity];int nr=z.gen<s>(reply);
                    if(!nr)x=(chk||!win)?yes:no;
                    else if(z.mate1<s>())x=no;
                    else{
                        int risk=z.attacked(s,m.to,z.occ())?val[m.as]:0;
                        if(risk&&z.attacked(t,m.to,z.occ()))risk/=2;
                        order-=risk;
                        if(mode==1){
                            bool threat=!chk&&z.mate1<t>();
                            int premium=chk?0:(threat?1:gain>=250?3:10);
                            if(risk>gain+170)premium+=chk?2:6;
                            x.p=(nr+1)/2+premium;
                            order+=threat*700;
                        }else{
                            int diff=material(z,t)-material(z,s);
                            x.p=chk?1:max(1,nr/2+max(0,-diff)*2+(risk>gain+170)*3);
                            x.d=max(1,4+diff+chk*3);
                            if(mode>=3){
                                int safe=0;
                                int lossMax=0;
                                for(int j=0;j<nr;j++){
                                    auto r=reply[j];
                                    int value=val[z.type(r.to)]+val[r.as]-val[r.piece];
                                    if(value>0&&z.attacked(t,r.to,z.occ()))value-=min(value,val[r.as]);
                                    lossMax=max(lossMax,value);safe+=value>75;
                                }
                                int score=diff-lossMax/105;
                                bool thr=!chk&&z.mate1<t>();
                                x.p=max(1,(nr+1)/2+max(0,-score)*3+min(safe,4)-(chk?1:0));
                                if(thr)x.p=max(1,(int)x.p/3);
                                x.d=max(1,6+score+chk*4+thr*4);
                                order+=thr*800-lossMax;
                            }
                        }
                    }
                }else{
                    Move fin;
                    if(z.mate1<s>(&fin)){save(ck,fin.code());x=yes;}
                    else if(mode==1)x.d=chk?1:2;
                    else{
                        int diff=material(z,s)-material(z,t);
                        x.d=chk?1:max(1,6+diff);x.p=1+max(0,-diff)+chk*2;
                    }
                }
                if(x.p&&x.d&&m.code()==hint){x.p=1;order+=10000;}
            }
            if(!x.p){
                if(us){
                    if(need==INT_MAX)save(k,m.code());else dep.emplace_back(k,m.code());
                    return {yes,need};
                }
                continue;
            }
            if(!x.d){
                if(!us){tag={k,no};return {no};}
                continue;
            }
            opts[size++]={m,x,order};
        }
        while(size){
            unsigned first=inf,second=inf,mx=0;U sum=0;
            int rank=INT_MIN,best=0;
            for(int i=0;i<size;i++){
                C& c=opts[i];unsigned a=us?c.v.p:c.v.d,d=us?c.v.d:c.v.p;
                sum+=d;mx=max(mx,d);
                if(a<first||(a==first&&c.rank>rank)){second=first;first=a;best=i;rank=c.rank;}
                else second=min(second,a);
            }
            auto &c=opts[best];
            unsigned agg=min<U>(inf-1,mx+max<U>(size-1,damp?(sum-mx)/damp:0));
            PN now=us?PN{first,agg}:PN{agg,first};
            if(now.p>=pt||now.d>=dt){
                tag={k,now};return{now};
            }
            unsigned a=min(us?pt:dt,second+1+(eps?second/eps:0));
            unsigned q=(us?dt:pt)-agg+(us?c.v.d:c.v.p);
            auto r=step<s,!us>(b.play(t,c.m),h+1,us?a:q,us?q:a);
            if(!r.v.p){
                need=min(need,r.need);
                if(us){
                    if(need==INT_MAX)save(k,c.m.code());else dep.emplace_back(k,c.m.code());
                    return {yes,need};
                }
            }else if(!r.v.d){
                if(!us){tag={k,no};return {no};}
            }else{
                if(monotone){
                    if(monotone==1||us)r.v.p=max(r.v.p,c.v.p);
                    if(monotone==1||!us)r.v.d=max(r.v.d,c.v.d);
                }
                if(c.v.p==r.v.p&&c.v.d==r.v.d){
                    // A stale estimate can make a branch immediately bounce.
                    // Increase its effort estimate to let other branches run.
                    auto& j=us?r.v.p:r.v.d;
                    j=min(inf-1,j+1+(j>>4));
                }
                c.v=r.v;continue;
            }
            opts[best]=opts[--size];
        }
        if(us){tag={k,no};return {no};}
        if(need==INT_MAX)save(k,0);else dep.emplace_back(k,0);
        return{yes,need};
    }
    bool go(const Board& b,int t){
        nodes=high=loops=gen=added=tbcount=0;
        try{
            return !(t?(u?step<1,true>(b,0,inf,inf):step<1,false>(b,0,inf,inf)):(u?step<0,false>(b,0,inf,inf):step<0,true>(b,0,inf,inf))).v.p;
        }catch(Stop&){active.clear();dep.clear();return false;}
    }
};
