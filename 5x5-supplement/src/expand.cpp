// Convert an opening policy with table exits into a standalone policy.
// Only uses full WDL for choosing actions. The final checker uses no tables.
#include "shared.h"
using namespace std;
struct Expand{
    Shared &pol;
    int u;
    int mode=env("MODE",1);
    U cap=env("MAXROWS",50000000);
    U outcnt=0,inputs=0,tbUsed=0,bare=0,stale=0;
    double start=seconds();
    ostream&out;
    Shared &seen;
    U cnt[26]{};
    int choose(const Board& b){
        Move ms[capacity];int n=b.legal(u,ms);
        int best=INT_MAX,answer=0;
        for(int i=0;i<n;i++){
            auto m=ms[i];auto z=b.play(u,m);Key k(z,false);
            if(pop(z.c[1-u])==1||seen.get(k)>=0)return m.code();
            int w=tb::probe(z,1-u);if(w>0)continue;
            Move rs[capacity];int nr=z.legal(1-u,rs);
            if(!nr)return m.code();
            bool shrinks=pop(z.occ())<pop(b.occ());int fresh=0;
            for(int j=0;j<nr;j++){
                auto c=z.play(1-u,rs[j]);
                if(seen.get(Key(c))<0&&pol.get(Key(c))<0)fresh++;
            }
            if(!fresh)return m.code();
            int score=100*fresh+nr*2+int(!z.check(1-u))*15;
            if(mode==1){score+=w==0?150:0;score-=shrinks?125:0;}
            if(mode==2)score-=shrinks?150:0;
            if(mode==3)score+=w==0?120:0;
            if(score<best){best=score;answer=m.code();}
        }
        return answer;
    }
    void go(const Board&b,int t){
        vector<Board> work;
        auto expand=[&](const Board&z){
            if(pop(z.c[1-u])==1){bare++;return;}
            if(!seen.add(Key(z,false),0))return;
            Move ms[capacity];int n=z.legal(1-u,ms);
            for(int i=0;i<n;i++)work.push_back(z.play(1-u,ms[i]));
        };
        if(t==u)work.push_back(b);else expand(b);
        while(!work.empty()){
            Board z=work.back();work.pop_back();
            if(pop(z.c[1-u])==1){bare++;continue;}
            Key k(z);
            if(!seen.add(k,0))continue;
            int action=pol.get(k);int n=pop(z.occ());
            if(action<=0){
                if(!z.any(u)&&!z.check(u)){stale++;continue;}
                if(n>6||tb::probe(z,u)<0||tb::probe(z,u)==2)throw runtime_error("gap "+z.fen());
                action=mode?choose(z):tb::move(z,u);tbUsed++;
            }else inputs++;
            if(action<=0)throw runtime_error("bad TB "+z.fen());
            k.write(out,action);++cnt[n];
            expand(z.play(u,decode(z,action)));
            if(++outcnt>cap)throw runtime_error("too many rows");
            if(outcnt%1000000==0)cout<<outcnt<<" inputs "<<inputs<<" tb "<<tbUsed<<" work "<<work.size()<<" seconds "<<seconds()-start<<endl;
        }
        cout<<"rows "<<outcnt<<" inputs "<<inputs<<" tb "<<tbUsed<<" bare "<<bare<<" stale "<<stale<<" seconds "<<seconds()-start<<" cpu "<<double(clock())/CLOCKS_PER_SEC<<endl;
        for(int i=2;i<=25;i++)if(cnt[i])cout<<i<<" men "<<cnt[i]<<endl;
    }
};
#ifndef BATCH_TB
int main(int argc,char**argv){
    if(argc<6)return 2;
    init();cerr<<"tables "<<tb::init()<<endl;
    Board b=Board::parse(argv[1]);int t=atoi(argv[2]),u=atoi(argv[3]);
    Shared pol(env("POLBITS",25)),seen(env("SEENBITS",27));
    for(int i=5;i<argc;i++)pol.feed(argv[i],u);
    ofstream out(argv[4],ios::binary);
    Expand e{pol,u,env("MODE",1),U(env("MAXROWS",50000000)),0,0,0,0,0,seconds(),out,seen};
    e.go(b,t);out.close();return !out;
}
#endif
