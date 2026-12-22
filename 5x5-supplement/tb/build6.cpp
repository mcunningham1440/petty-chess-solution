#include "tb6.h"
#include <atomic>
#include <mutex>
#include <thread>
using namespace tb;
using namespace std;
static mutex logLock;
struct Build {
    Layout &l;
    vector<Byte> val,rem;
    vector<Id> batch[3];
    int peak=0;
    uint64_t legal=0,wins=0,losses=0,draws=0,mates=0;
    explicit Build(Layout &x):l(x),val(l.size,255),rem(l.size){}
    void mark(Id i,int height) {
        if(height>=254 && l.n<4) throw runtime_error("rank overflow "+l.name);
        val[i]=min(height,252+(height&1));
        peak=max(peak,height);
        batch[height%3].push_back(i);
    }
    void seed(Id id,const Board &b) {
        int u=id&1;
        if(b.check(1-u)) return;
        ++legal;
        val[id]=254;
        Move m[capacity];
        int n=b.legal(u,m);
        if(n==0) {
            if(b.check(u)) { mark(id,0); ++mates; }
            return;
        }
        int need=n;
        for(int i=0;i<n;i++) if((b.c[1-u]&bit(m[i].to)) || m[i].as!=m[i].piece) {
            auto z=b.play(u,m[i]);
            int score=tb::probe(z,1-u);
            if(score==2) throw runtime_error("unavailable child "+l.name+" "+z.fen());
            if(score==-1) { mark(id,1); return; }
            need-=score==1;
        }
        if(!need) mark(id,2);
        else rem[id]=need;
    }
    void update(Id i,int h) {
        if(val[i]!=254) return;
        if(!(h&1)) mark(i,h+1);
        else {
            if(!rem[i]) throw runtime_error("underflow "+l.name);
            if(--rem[i]==0) mark(i,h+1);
        }
    }
    void propagate(Id id,int h) {
        Board b;
        if(!l.decode(id,b)) throw runtime_error("invalid queue entry");
        int turn=id&1, mover=1-turn;
        Bits occ=b.occ();
        auto &pairs=*l.pairs;
        int pair=pairs.kp[b.k[0]][b.k[1]];
        Id no_kings=(id^1)-2*pair;
        for(auto &edge:pairs.reverse[pair][mover]) {
            if(occ&bit(edge.from)) continue;
            Id rest=edge.unmap?l.extras(b,edge.unmap,false)+mover:no_kings;
            update(rest+2*edge.parent,h);
        }
        for(int j=0;j<l.n;) {
            int idPiece=l.men[j];
            if(idPiece/5!=mover) { ++j;continue; }
            int p=idPiece%5;
            Bits pieces=b.pieces(mover,p);
            bool repeated=multi(pieces);
            while(pieces) {
                int to=take(pieces);
                Bits from;
                if(p==P) from=bit(to+(mover?5:-5))&~la::ends;
                else if(p==N) from=knight[to];
                else if(p==I) from=diag[to](occ);
                else if(p==R) from=rook[to](occ);
                else from=rook[to](occ)|diag[to](occ);
                from&=~occ;
                while(from) {
                    int f=take(from);
                    if(!repeated) update((id^1)+(f-to)*l.stride[j],h);
                    else {
                        Board z=b.play(mover,Move(to,f,p,p));
                        update(l.index(z,mover,false),h);
                    }
                }
                ++j;
            }
        }
    }
    void solve(){
        Board b;
        for(Id id=0;id<l.size;id+=2) if(l.decode(id,b)){
            seed(id,b);seed(id+1,b);
        }
        for(int h=0;h<=peak;h++) {
            auto &v=batch[h%3];
            for(Id i:v) {
                if(val[i]!=min(h,252+(h&1))) throw runtime_error("bad height");
                propagate(i,h);
            }
            if(h&1) wins+=v.size();
            else losses+=v.size();
            vector<Id>().swap(v);
        }
        draws=legal-wins-losses;
    }
    void save() {
        if(l.n==4) {
            vector<Byte> p(l.bytes());
            for(Id i=0;i<l.size;i++) {
                int v=val[i];
                int code=v==255?3:v==254?1:(v&1)*2;
                p[i/4]|=code<<(2*(i%4));
            }
            val.swap(p);
        }
        string dst=l.path();
        ofstream out(dst+".tmp",ios::binary);
        out.write((char*)val.data(),val.size());
        out.close();
        if(!out) throw runtime_error("cannot write "+dst);
        filesystem::rename(dst+".tmp",dst);
        if(!l.load()) throw runtime_error("cannot map "+dst);
    }
};
void audit(Layout &l,int stride) {
    Board b;
    for(Id id=0;id<l.size;id+=2*stride) {
        bool valid=l.decode(id,b);
        for(int u=0;u<2;u++) {
            int score=l.get(id+u);
            if(!valid || b.check(1-u)) {
                if(score!=2) throw runtime_error("illegal slot");
                continue;
            }
            if(l.index(b,u,false)!=id+u || tb::probe(b,u)!=score) throw runtime_error("index");
            Move ms[capacity];
            int n=b.legal(u,ms),want=-1,minWin=255,maxLoss=0;
            if(!n) want=b.check(u)?-1:0;
            for(int i=0;i<n;i++) {
                Board z=b.play(u,ms[i]);
                int v=tb::probe(z,1-u);
                if(v==2) throw runtime_error("unknown forward child");
                want=max(want,-v);
                bool inside=(ms[i].piece==ms[i].as && !(bit(ms[i].to)&b.occ()));
                if(v && l.n<4) {
                    int h=inside?l.data[l.index(z,1-u,false)]:int(v>0);
                    if(v<0) minWin=min(minWin,h+1);
                    else maxLoss=max(maxLoss,h+1);
                }
            }
            if(score!=want || (score && l.n<4 && l.data[id+u]!=(score>0?minWin:maxLoss)))
                throw runtime_error("forward recurrence "+l.name+" "+b.fen()+" "+to_string(u));
        }
    }
}
int main(int argc,char **argv) {
    int workers=argc>1?stoi(argv[1]):4;
    int maxmen=argc>2?stoi(argv[2]):5;
    int verify=argc>3?stoi(argv[3]):0;
    vector<string> names;
    for(int a=4;a<argc;a++) names.emplace_back(argv[a]);
    double begin=seconds();
    tb::init();
    filesystem::create_directories(folder);
    cout<<"workers "<<workers<<" maxmen "<<maxmen<<" loaded "<<loaded<<" classes "<<classes<<" pairs "<<plain.count<<" pawnless "<<pawnless.count<<" pawns "<<withPawns.count<<endl;
    U total=0;
    for(int j=0;j<classes;j++) total+=layouts[j].bytes();
    cout<<"all_bytes "<<total<<endl;
    for(int n=0;n<=maxmen-2;n++) for(int p=0;p<=n;p++) {
        vector<Layout*> jobs;
        for(int j=0;j<classes;j++) {
            auto &l=layouts[j];
            if(l.n!=n || l.pawns!=p || (l.data && !verify)) continue;
            if(n<4 && l.data && maxmen==6) continue;
            if(n==4 && !names.empty() && find(names.begin(),names.end(),l.name)==names.end()) continue;
            jobs.push_back(&l);
        }
        sort(jobs.begin(),jobs.end(),[](auto a,auto b){return a->size>b->size;});
        atomic<unsigned> next{0};
        vector<thread> threads;
        auto worker=[&]() {
            for(;;) {
                unsigned j=next++;
                if(j>=jobs.size()) break;
                auto &l=*jobs[j];
                double t=seconds();
                if(!l.data) {
                    Build b(l);
                    b.solve(); b.save();
                    lock_guard<mutex> guard(logLock);
                    cout<<"built "<<l.name<<" slots "<<l.size<<" legal "<<b.legal<<" w "<<b.wins<<" d "<<b.draws<<" l "<<b.losses<<" mate "<<b.mates<<" high "<<b.peak<<" seconds "<<seconds()-t<<endl;
                }
                if(verify) {
                    audit(l,verify);
                    lock_guard<mutex> guard(logLock);
                    cout<<"checked "<<l.name<<" stride "<<verify<<" seconds "<<seconds()-t<<endl;
                }
            }
        };
        for(int i=0;i<workers && i<int(jobs.size());i++) threads.emplace_back(worker);
        for(auto &t:threads) t.join();
    }
    cout<<"PASS wall "<<seconds()-begin<<" cpu "<<double(clock())/CLOCKS_PER_SEC<<endl;
}
