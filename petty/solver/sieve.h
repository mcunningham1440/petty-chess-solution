#pragma once
#include <cstring>
#include <memory>
#include <array>
#include <map>
#include <deque>
#define LIB_RANK
// Derived from ../assistant1/cold.h by recycle.py
// Branch-ranked, one-sided safety proof search. Only exported policies count.
#include "hold.h"
#include <unordered_set>
#include <cstdlib>
using namespace la;
using namespace std;
template<typename T> using Map = unordered_map<Key,T,Hash,Same>;
int env(const char* key, int fallback) {return getenv(key)?atoi(getenv(key)):fallback;}
bool canHold6(const la::Board&,int);
// Optional input consists of explicit Black-to-move boundary positions.
struct Bank {
    bool share=false, after=false;
    int freeply=100;
    size_t maxok=10000000;
    unordered_set<Key,Hash,Same> exits;
    bool hit(Key k)const{return exits.count(k);}
    void offer(Key,Move){}
};
struct Solver {
    struct Tip {int move,easy,fast,eval,prob;};
    inline static Map<Tip> guide;
    Bank bank;
    int gate=env("GATE",4), margin=env("MARGIN",150), safe=env("SAFE",170),
        tax=env("TAX",3), probe=env("PROBE",3), order=env("ORDER",1),
        press=env("PRESS",0), forcing=env("CHECKS",0), minimum=env("MINIMUM",2);
    U screened=0,discounted=0,examined=0;
    static inline int worth(Move a,const Board&b){
        return val[b.type(a.to)]+val[a.as]-val[a.piece];
    }
    static inline int balance(const Board& b){
        int m=0;
        for(int i=P;i<=Q;i++)m+=val[i]*(pop(b.a[i]&b.c[B])-pop(b.a[i]&b.c[W]));
        return m;
    }
    static inline int space(const Board&b,int u){
        U area=king[b.k[u]]&~b.c[u],o=b.occ()^bit(b.k[u]);
        int n=0;
        while(area)n+=!b.attacked(1-u,take(area),o);
        return n;
    }
    // Negamax, current side's point of view. Use stand pat except under
    // check. The short horizon and omitted quiet moves are heuristics, never
    // answers. Stalemate is deliberately attractive to the Black prover.
    template<int u> int tactical(const Board& b,int m,int d,int lo,int hi){
        constexpr int v=1-u;
        if(!d)return m;
        bool forced=b.check(u);
        int best=forced?-30000:m;
        if(best>=hi)return best;
        lo=max(lo,best);
        Move a[capacity];int n=b.gen<u>(a);
        if(!n)return (forced||u==W)?-20000:20000;
        for(int i=0;i<n;i++){
            auto move=a[i];int gain=worth(move,b);
            if(!forced&&!gain&&(!forcing||d<3||!b.play(u,move).check(v)))continue;
            int next=m+gain;
            if(d>1)next=-tactical<v>(b.play(u,move),-next,d-1,-hi,-lo);
            best=max(best,next);
            if(best>=hi)return best;
            lo=max(lo,best);
        }
        return best;
    }

    int critical=env("CRITICAL",5), extra=env("LOOK",0);
    // White move and Black response including quiet moves. At that point
    // consider captures, promotions and check evasions for two more plies.
    template<int side> int settle(const Board& b,int m,int lo,int hi){
        constexpr int other=1-side;
        Move a[capacity]; int n=b.gen<side>(a);
        if(!n)return b.check(side)||side==W ? -20000 : 20000;
        int best=-30000;
        for(int i=0;i<n;i++){
            auto mv=a[i];
            int gain=worth(mv,b);
            int t=m+gain;
            int value;
            if constexpr(side==W)value=-settle<B>(b.play(side,mv),-t,-hi,-lo);
            else value=-tactical<W>(b.play(side,mv),-t,2,-hi,-lo);
            best=max(best,value);
            if(best>=hi)return best;
            lo=max(lo,best);
        }
        return best;
    }
    int assess(const Board&z,int material,int r){
        int score=-tactical<W>(z,-material,probe,-30000,30000);
        if(r>=critical&&extra){
            int deeper=extra==1 ? -tactical<W>(z,-material,4,-30000,30000)
                               : -settle<W>(z,-material,-30000,30000);
            // Preserve the original ranking contribution. Discount only
            // moves the deeper test rates below their optimistic estimate.
            score=min(score,deeper);
        }
        if(press)score+=press*(space(z,B)-space(z,W));
        return score;
    }

    int horizon=env("PUBLISH",2),read=env("READ",3),assoc=env("ASSOC",1);
    int mobile=env("RELAX",0);
    U published=0;
    bool hit(Key k,int p){
        bool prev=bank.share;
        if(p>read)bank.share=false;
        bool out=bank.hit(k);
        bank.share=prev;return out;
    }
    void publish(const Board&,int){} // No shared cache in this build.
    int fixed=env("FORCE",0),delay=env("DELAY",0);
    int risk=env("RISK",0),hard=env("HARD",0),start=env("FIRST",0),far=env("FAR",12);
    void load(string path){
        string line,f,m;ifstream in(path);
        while(getline(in,line)){
            istringstream row(line);
            if(!(row>>f>>m))throw runtime_error("move");
            auto b=Board::parse(f);Tip tip{b.move(B,m).code(),500,500,0,0};
            row>>tip.easy>>tip.fast>>tip.eval>>tip.prob;
            guide[Key(b,B)]=tip;
        }
        if(!in.eof())throw runtime_error("file");
    }
    // A successful recursive call returns either closed, or the lowest-indexed
    // ancestor on which the success depends. Aborted work is always unknown.
    static constexpr int Closed=500, Fail=-1, Aborted=-2, MaxPly=88;
    using TT=uint64_t;
    // A denial requires the same tag and at least the requested rank.
    // The high 48 bits and the set index come from the key, leaving
    // the low 16 bits for rank and the current search epoch.
    static inline TT packed(Key k,uint32_t generation,int rank) {
        return (k.hash()&~TT(65535)) | TT(generation&255)<<8 | TT(rank+1);
    }
    struct Node { Move mv; int low; };
    struct Action { int s; Move m; };
    vector<TT> cache;uint32_t gen=0;
    // Reuse the generation bytes of each four-way denial bucket as
    // a 32-bit presence filter for the exact local strategy table.
    // Every new root starts with empty tables in the batch driver.
    static constexpr TT mask=TT(255)<<8;
    static int slotFor(U h){return (h>>41)&3;}
    static TT markFor(U h){return TT(1)<<(8+((h>>38)&7));}
    void present(Key k){
        U h=k.hash();
        cache[(h&(cache.size()-4))+slotFor(h)]|=markFor(h);
    }
    void deny(TT &e,TT value){
        // A descendant can have updated this byte during recursion.
        e=(e&mask)|(value&~mask);
    }

    // Exact for Black keys only. At least 20 index bits are implicit in
    // (bucket number, probe number, y, quotient). A slot has no fingerprint.
    struct Store {
        static constexpr U M=(U(1)<<60)-1, Q=(U(1)<<40)-1;
        struct Record {
            U a,b;
            int low()const{int z=a>>56;return z==255?Closed:z;}
            void setlow(int z){
                assert(z==Closed||z==254||(z>=0&&z<MaxPly));
                a=(a&((U(1)<<56)-1))|(U(z==Closed?255:z)<<56);
            }
            Move mv()const{return Move(a>>40&31,a>>45&31,a>>50&7,a>>53&7);}
            void put(U q,U tag,Node v){
                Move m=v.mv;
                assert(m.from<32&&m.to<32&&m.piece<8&&m.as<8);
                a=q|(U(m.from)<<40)|(U(m.to)<<45)|(U(m.piece)<<50)|(U(m.as)<<53);
                b=tag;setlow(v.low);
            }
        };
        struct alignas(64) Bucket{Record slots[4];};
        static_assert(sizeof(Bucket)==64);
        int bits;
        vector<Bucket> data;
        Map<Record> more;
        size_t count=0;
        Store():bits(env("POW",20)){
            if(bits<20||bits>28)throw runtime_error("bad quotient size");
            data.resize(size_t(1)<<bits);
        }
        // The product by an odd integer modulo 2^60 and the final shift-XOR
        // are bijections on x's lower 60 bits for fixed y.
        static inline U mix(Key k){
            if((k.x>>60)!=1||k.y>>60)throw runtime_error("bad quotient key");
            U h=(k.x*0x9e3779b97f4a7c15ULL ^ k.y*0xc6a4a7935bd1e995ULL)&M;
            return h^(h>>30);
        }
        static inline U step(U q,U y){return (q^(y>>24)^(q>>20))|1;}
        Record* find(Key k){
            U h=mix(k),q=h>>bits;
            for(U t=1;t<=14;t++,h+=step(q,k.y)){
                U tag=k.y|(t<<60);
                auto& bucket=data[h&(data.size()-1)];
                for(auto& r:bucket.slots){
                    if(r.b==tag&&(r.a&Q)==q)return &r;
                    if(!r.b)return nullptr;
                }
            }
            auto it=more.find(k);
            return it==more.end()?nullptr:&it->second;
        }
        static Record* end(){return nullptr;}
        void emplace(Key k,Node v){
            U h=mix(k),q=h>>bits;
            ++count;dirty=true;
            for(U t=1;t<=14;t++,h+=step(q,k.y)){
                auto& bucket=data[h&(data.size()-1)];
                for(auto& r:bucket.slots)if(!r.b||r.b>>60==15){
                    r.put(q,k.y|(t<<60),v);return;
                }
            }
            more[k].put(0,0,v);
        }
        void erase(Key k){
            auto r=find(k);
            if(!r)throw runtime_error("pending delete");
            if(!r->b)more.erase(k);
            else r->b=U(15)<<60; // a hole would terminate a probe prematurely
            --count;
        }
        Record& at(Key k){auto p=find(k);assert(p);return *p;}
        void clear(){
            if(count||!more.empty()||dirty){
                memset(data.data(),0,sizeof(Bucket)*data.size());
                more.clear();
            }
            count=0;dirty=false;
        }
        bool dirty=false;
        size_t size()const{return count;}
    };
    Store ok;
    vector<Key> pending;
    // The only place a recursive choice can be consumed is an opponent
    // reply frame. Preserve the current post-move board at each such frame.
    Board active[MaxPly];
    struct Pin {Key key;Move mv;int low;};
    vector<Pin> keep;
    int keeper=env("KEEPER",1200000),sweeps=env("SWEEPS",1000);
    U rounds=0,reclaimed=0,pinned=0,peakPins=0,withCycles=0;
    static constexpr int Mark=254;
    static Board original(Key key){
        constexpr U mask=(U(1)<<30)-1;
        U a=key.x&mask,b=(key.x>>30)&mask,c=key.y&mask;
        Board t{};
        t.c[W]=(key.y>>30)&mask;
        t.c[B]=(a|b|c)&~U(t.c[W]);
        t.a[P]=a&~(b|c);
        t.a[N]=b&~(a|c);
        t.a[I]=a&b&~c;
        t.a[R]=c&~(a|b);
        t.a[Q]=a&c&~b;
        U kings=b&c&~a;
        for(int u:{W,B}){
            U k=kings&t.c[u];
            if(!k||multi(k))throw runtime_error("sweep king");
            t.k[u]=lsb(k);
        }
        if(!Same{}(Key(t,B),key))throw runtime_error("sweep key");
        return t;
    }
    bool pin(Key k,size_t cap){
        auto it=ok.find(k);
        if(it==ok.end()||it->low()==Mark)return true;
        if(keep.size()>=cap)return false;
        keep.push_back({k,it->mv(),it->low()});
        it->setlow(Mark);
        return true;
    }
    bool pinReplies(const Board& z,size_t cap){
        if(pop(z.occ())<=6)return true;
        Move m[capacity];int n=z.gen<W>(m);
        for(int i=0;i<n;i++)
            if(!pin(Key(z.play(W,m[i]),B),cap))return false;
        return true;
    }
    bool collect(int p){
        if(sweeps<=0||rounds>=U(sweeps)||keeper<=0)return false;
        size_t cap=min<size_t>(keeper,bank.maxok*3/4);
        if(!cap)return false;
        keep.clear();
        if(keep.capacity()<cap)keep.reserve(cap);
        bool fit=true;
        // No caller holds an ok pointer across a recursive choose. Temporarily
        // mark exact hits, preserving their original dependency indices here.
        for(auto k:pending)if(!pin(k,cap)){fit=false;break;}
        for(int i=0;i<p&&fit;i++)fit=pinReplies(active[i],cap);
        for(size_t i=0;i<keep.size()&&fit;i++){
            auto entry=keep[i];
            fit=pinReplies(original(entry.key).play(B,entry.mv),cap);
        }
        peakPins=max<U>(peakPins,keep.size());
        if(!fit){
            // No room for the complete live strategy. Roll back all marks.
            for(auto &entry:keep)ok.at(entry.key).setlow(entry.low);
            return false;
        }
        rounds++;pinned+=keep.size();reclaimed+=ok.size()-keep.size();
        if(!pending.empty())withCycles++;
        ok.clear();
        for(auto &entry:keep){present(entry.key);ok.emplace(entry.key,Node{entry.mv,entry.low});}
        return true;
    }
    int due=env("DUE",0),at=env("THRESHOLD",5),favor=env("FAVOR",420),lookBank=env("LOOKBANK",0);
    U rated=0,possibilities=0,done=0,adjusted=0,affected=0;
    int interest(const Board& z,int m,int r,int p,int &cost,int &numerator,int &amount){
        Move moves[capacity];
        int n=z.gen<W>(moves);
        ++rated;possibilities+=n;
        amount=n;
        cost=n;numerator=0;
        int missing=0;
        Move remain[capacity];
        for(int i=0;i<n;i++){
            Move w=moves[i];
            auto t=z.play(W,w);
            Key k(t,B);
            auto q=ok.find(k);
            if(q&&q->low()==Closed){++done;continue;}
            if(lookBank&&(pop(t.occ())<=6?canHold6(t,B):hit(k,p))){++done;continue;}
            remain[missing++]=w;
        }
        if(missing==n)return assess(z,m,r);
        cost=missing;
        numerator=band(n)-band(missing)+int(!missing);
        ++adjusted;
        if(!(due&2)||!missing)return assess(z,m,r);
        int bound=z.check(W)?30000:m;
        for(int j=0;j<missing;j++){
            auto w=remain[j];
            auto t=z.play(W,w);
            int v=m-worth(w,z);
            // Evaluate only the White replies which still need answers.
            bound=min(bound,tactical<B>(t,v,1,-30000,bound));
            if(r>=critical&&extra)bound=min(bound,tactical<B>(t,v,3,-30000,bound));
        }
        return bound;
    }
    Key path[MaxPly];
    U pathbits[MaxPly+1]={};
    int lock=env("LOCK",0), lockply=env("LOCKPLY",0), readonly=env("FROZEN",0);
    U passes=0,skips=0,hardstops=0;
    int budget=clamp(env("LOCKBITS",21),15,26);
    vector<TT> rejected=vector<TT>(lock?1ULL<<budget:1);

    U nodes=0,hits=0,terms=0,refs=0,loops=0,limit=0;
    int highest=0,style=env("STYLE",0),top=env("TOP",16);
    int deadlines=0;
    int reuse=env("REUSE",1),bypass=env("FREE",0),tame=env("TAME",0),warm=env("WARM",0);
    U shared=0,freeHits=0;
    Solver(int bits):cache(1ULL<<bits),deadlines(env("CUTTIME",0)){}
    void rollback(size_t mark) {
        while(pending.size()>mark){ok.erase(pending.back()); pending.pop_back();}
    }
    void commit(size_t mark) {
        for(size_t i=mark;i<pending.size();i++){
           auto &node=ok.at(pending[i]);node.setlow(Closed);if(horizon<0&&!readonly)bank.offer(pending[i],node.mv());
        }
        pending.resize(mark);
    }

    // widths[k] is the number of replies exempt from rank r-k-1.
    // The most difficult reply may use full rank, as in the reference.
    array<int,32> widths=[](){
        array<int,32>a{};
        a[0]=1;
        int t=env("CURVE",0);
        for(int k=1;k<32;k++){
            int n=a[k-1];
            a[k]=min(4095,t==1?2*n:t==2?(k==1?2:n+a[k-2]):t==3?(k==1?5:2*n+2):2*n+1);
        }
        return a;
    }();
    int jump=env("JUMP",0);
    U advanced=0,exceeded=0,wallhits=0;
    static constexpr int Infinite=150;
    int miss(int q)const{return -3-min(q,Infinite);}
    int need(int answer,int r)const{return answer<-2?-3-answer:r+1;}
    int width(int r)const{return widths[min(31,r)];}
    int band(int n)const{int k=0;while(n>widths[k])++k;return k;}
    template<int u>
    int tryMove(const Board& z,int r,int p){
        if(pop(z.occ())<=6)return canHold6(z,1-u)?Closed:miss(Infinite);
        constexpr int v=1-u;
        Key key(z,0);
        // The stock denial hash has structured collisions near the top
        // bit planes. Mix the two coordinates separately for this cache.
        U h=key.x*0x9e3779b97f4a7c15ULL;
        U f=key.y*0xc6a4a7935bd1e995ULL;
        h^=(f<<29)|(f>>35);
        h^=h>>32;
        TT &slot=rejected[h&(rejected.size()-1)];
        TT baseline=(h&~TT(65535)) | TT(gen&255)<<8 | TT(1);
        ++passes;
        if(lock && p>=lockply && (slot^baseline)<256 && int(slot&255)>r){++skips;return miss(int(slot&255));}
        // Black may abandon an attempted move, but must still account for
        // every legal White reply to any move kept for export. Cache only
        // refuted attempts. Nothing from this cache can pass a position.
        auto refuse=[&](int floor,bool stable=false)->int{
            int threshold=(stable||jump)?min(Infinite,floor)-1:r;
            if(lock && p>=lockply && (lock!=2 || stable)){
                if(threshold>r)++hardstops;
                slot=baseline+threshold;
            }
            return miss(floor);
        };
        if(bank.after&&hit(key,p))return Closed;
        Move m[capacity];int n=z.gen<v>(m);
        if(!n)return Closed; // opponent mated or stalemated
        int len=0, bound=width(r),best=Closed;
        // If there is no current mating threat, postponing the mate test
        // is a speed heuristic. We still verify every retained continuation.
        bool prune=p>=mobile&&(style&1)&&n>bound&&!z.check(v)&&!threat<u>(z);
        bool audit=(due&4)&&r>=at;
        if(prune&&!audit)return refuse(band(n),true);
        if(n>1 && (style&2) && threat<v>(z))return refuse(Infinite,true);
        for(int i=n-1;i>=0;i--){
            Board t=z.play(v,m[i]);
            if(pop(t.occ())<=6){
                if(canHold6(t,u))continue;
                return refuse(Infinite,true);
            }
            bool immediate=threat<u>(t);terms++;
            if(immediate)continue;
            if((bypass&&p<=bypass)||audit){
                Key k(t,u);auto it=ok.find(k);
                if(it!=ok.end()&&it->low()==Closed){freeHits++;continue;}
            }
            if((bank.freeply>=p||(audit&&lookBank))&&hit(Key(t,u),p))continue;
            if(len==bound)return refuse(r+1);
            if(len<n-1-i)m[n-1-len]=m[i];
            len++;
        }
        if(!len)return Closed;
        // Release all but 2^k-1 at cost r-k for successively smaller k.

        active[p]=z;
        Move *a=m+n-len;
        if(hard&&p<far&&len>1&&!guide.empty()){
            int order[capacity];bool hit=false;
            for(int i=0;i<len;i++){
                auto it=guide.find(Key(z.play(v,a[i]),u));
                if(it==guide.end()){order[i]=0;continue;}
                const auto&h=it->second;hit=true;
                order[i]=hard*(1000-h.easy)+((1000-h.fast)/6)-h.eval/8;
            }
            if(hit){
                for(int i=1;i<len;i++){
                    int j=i;
                    while(j&&order[j]>order[j-1]){
                        swap(a[j],a[j-1]);swap(order[j],order[j-1]);j--;
                    }
                }
                if(risk>0&&r>=risk&&order[0]>hard*700){
                    int result=choose<u>(z.play(v,a[0]),r,p+1);
                    if(result<0)return result;
                    best=min(best,result);
                    ++a;--len;
                    if(!len)return best;
                }
            }
        }
        for(int k=band(len);k>=0&&len;k--) {
            int allowed=k?widths[k-1]:0;
            if(len<=allowed)continue;
            int hard=0,smallest=Infinite;
            // The (allowed+1)-st hardest reply needs k extra ranks. For
            // soundness of a positive search we may only use this to reject
            // the action. No estimate is allowed to bypass any reply.
            for(int i=0;i<len;i++){
                auto t=z.play(v,a[i]);
                int result=choose<u>(t,r-k,p+1);
                if(result==Aborted)return Aborted;
                if(result<0){
                    int q=need(result,r-k);
                    if(jump&&q>r){++exceeded;return refuse(q);}
                    smallest=min(smallest,q);
                    if(++hard>allowed)return refuse(smallest+k);
                    a[hard-1]=a[i];
                } else best=min(best,result);
            }
            len=hard;
        }
        return best;
    }
    template<int u>
    int choose(const Board& b,int r,int p){
        if(pop(b.occ())<=6)return canHold6(b,u)?Closed:miss(Infinite);
        constexpr int v=1-u;
        if(b.c[v]==bit(b.k[v]))return Closed;
        Key key(b,u);
        U code=key.hash();
        TT* slots=&cache[code&(cache.size()-4)];
        auto known=(slots[slotFor(code)]&markFor(code))?ok.find(key):nullptr;
#ifdef CHECK_SIEVE
        if(known!=ok.find(key))throw runtime_error("missed exact policy");
#endif
        if(known!=ok.end()){refs++;shared++;return known->low();}
        U bitpath=U(1)<<(key.hash()>>58);
        if(pathbits[p]&bitpath)for(int i=p-1;i>=0;i--)if(Same{}(key,path[i])){loops++;return i;}
        TT target=packed(key,0,r);
        int which=0,priority=1000;
        for(int z=0;z<4;z++){
            TT item=slots[z]&~mask;
            if((item^target)<256){
                if(item>=target){hits++;return miss(int(item&255));}
                which=z;break;
            }
            int value=item?int(item&255):-1;
            if(value<priority){which=z;priority=value;}
        }
        TT &e=slots[which];
        if(hit(key,p))return Closed;
        if(p>=MaxPly)return Fail;
        if(nodes>=limit||(ok.size()>bank.maxok&&!collect(p)))return Aborted;
        if((++nodes&16383)==0&&deadlines&&time(nullptr)>=deadlines)throw Stop{};
        pathbits[p+1]=pathbits[p]|bitpath;path[p]=key;highest=max(highest,p);
        int suggested=-1;
        if(p<far&&!guide.empty()){
          auto h=guide.find(key);if(h!=guide.end())suggested=h->second.move;
        }
        Move ms[capacity];bool checksOnly=(style&4)&&!r&&(!(tame&1)||!b.check(u));
        int n=checksOnly?b.gen<u,true>(ms):b.gen<u>(ms);
        if(checksOnly&&!n) {
            if(!b.check(u)&&!b.any(u))return Closed;
            deny(e,target);
            return Fail;
        }
        if(!n){if(!b.check(u))return Closed;if(jump)deny(e,packed(key,0,Infinite-1));return miss(Infinite);}
        Action opts[capacity];
        for(int i=0;i<n;i++){
            auto m=ms[i];auto z=b.play(u,m);
            int gain=val[b.type(m.to)]+val[m.as]-val[m.piece];
            int check=z.check(v);
            bool pick=m.code()==suggested;
            if(suggested>=0&&p<fixed&&!pick){opts[i]={-99999,m};continue;}
            if(!check) {
                if((!r&&(style&4)&&(tame&1)&&n>1)||checksOnly||((style&8)&&r<=1&&n>1&&!threat<u>(z))||
                    ((style&16)&&r<=2&&n>1&&gain<260&&!threat<u>(z))||
                    ((style&32)&&r<=3&&n>1&&!gain&&!threat<u>(z))) {
                    opts[i]={-99999,m}; continue;
                }
            }
            int hang=z.attacked(v,m.to,z.occ())?val[m.as]:0;
            int s=gain+check*1350-hang/2;
            if(tame&2){
                if(check){
                    Move replies[capacity];int count=z.gen<v>(replies);
                    s+=count==0?10000:count==1?350:count==2?80:-80;
                }else if(gain>=260||r>=2){
                    s+=threat<u>(z)?((tame&4)?1450:600):0;
                }
            }
            opts[i]={s+(pick?4000:0),m};
        }
        // High ranks only. Move scores and discounts are attached by move
        // identity and travel with the original selection-sort permutation.
        uint8_t penalty[capacity];
        int openMoves[capacity],earned[capacity],whole[capacity],debt=capacity;
        bool screen=r>=gate&&r>minimum&&n>1;
        if(screen){
            screened++;
            int material=balance(b),best=-30000,score[capacity];
            for(int i=0;i<n;i++){
                penalty[i]=0;
                if(opts[i].s<-9999)continue;
                Move m=opts[i].m;
                if((due&11)&&r>=at){
                    score[i]=interest(b.play(u,m),material+worth(m,b),r,p,openMoves[i],earned[i],whole[i]);
                    if(earned[i])debt=min(debt,openMoves[i]);
                }else score[i]=assess(b.play(u,m),material+worth(m,b),r);
                examined++;
                best=max(best,score[i]);
            }
            int edge=min(best-margin,safe);
            for(int i=0;i<n;i++){
                if(opts[i].s<-9999)continue;
                int gap=edge-score[i];
                if(gap>0){
                    penalty[i]=min(tax,1+gap/170);
                    discounted++;
                }
                if(order)opts[i].s+=order*clamp(score[i]-best,-1500,0);
                if(r>=at&&(due&11)){
                    if(due&1)opts[i].s+=favor*earned[i];
                    if((due&8)&&debt<=2&&openMoves[i]>=max(5,debt*3)&&!penalty[i]){
                        penalty[i]=1;affected++;
                    }
                }
            }
        }
        int floorNext=(r<1||((style&56)&&r<4))?r+1:Infinite;
        size_t mark=pending.size();
        for(int i=0;i<n;i++){
            int j=i;
            for(int h=i+1;h<n;h++)if(opts[h].s>opts[j].s)j=h;
            if(opts[j].s<-9999)break;
            Move m=opts[j].m;opts[j]=opts[i];
            Board z=b.play(u,m);
            int cut=suggested>=0&&m.code()!=suggested?delay:0;
            if(screen){
                cut=max(cut,min(r-minimum,int(penalty[j])));
                penalty[j]=penalty[i];
            }
            if(r<cut){floorNext=min(floorNext,cut);continue;}
            int result=tryMove<u>(z,r-cut,p);
            if(result>=0){
                if(result>=p){
                    commit(mark);present(key);ok.emplace(key,Node{m,Closed});if(horizon<0&&!readonly)bank.offer(key,m);else if(p<=horizon)publish(b,0);return Closed;
                }
                // Every uncommitted child may rely on this entire pending
                // subtree, including a dependency in another sibling. It is
                // unsafe to expose a deeper historical index after returning.
                for(size_t h=mark;h<pending.size();h++)ok.at(pending[h]).setlow(result);
                pending.push_back(key);
                present(key);ok.emplace(key,Node{m,result});return result;
            }
            rollback(mark);
            if(result==Aborted)return Aborted;
            if(jump){
                int q=need(result,r-cut);
                int bound=q+cut;
                if(screen&&extra&&r<critical)bound=max(q,min(bound,critical));
                floorNext=min(floorNext,bound);
            }
        }
        int next=jump ? min(Infinite,max(floorNext,r+1)):r+1;
        if(next>r+1)++advanced;
        if(next==Infinite)++wallhits;
        deny(e,packed(key,0,next-1));
        return miss(next);
    }
    template<int u>
    int go(const Board& b,U cap,int R){
        if(!pending.empty())throw runtime_error("pending across roots");
        if(probe<1||probe>5||minimum<0||tax<0||tax>30||margin<0||press<0||press>200||order<0||order>4)
            throw runtime_error("invalid risk settings");
        if(!warm)++gen;
        if(!reuse||ok.size()>2000000)ok.clear();
        pending.clear();nodes=hits=terms=refs=loops=highest=0;limit=cap;
        Move mate;if(b.mate1<u>(&mate)){if(!readonly)bank.offer(Key(b,u),mate);return 0;}
        for(int r=start;r<=R;r++){
            int outcome=choose<u>(b,r,0);
            if(outcome>=0){if(outcome!=Closed||!pending.empty())throw runtime_error("open");return r;}
            if(outcome==Aborted)return -2;
        }
        return -1;
    }
};
