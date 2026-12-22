// Run a queue of safety problems with a shared permanent store.
// tasks: output-prefix fen side node-budget mode damp monotone [moves...]
// optional commands on their own lines: LOAD file, SAVE file, EXPORT prefix fen side [moves], BARRIER
#include "worker.h"
#include <deque>
#include <condition_variable>
using namespace std;
struct Job{
    Board b;
    string name;
    int turn,mode,damp,mono;
    U cap;
    Job(istringstream &ss,string label,bool ex):name(label){
        string f;
        ss>>f>>turn;
        if(!ex)ss>>cap>>mode>>damp>>mono;
        if(!ss)throw runtime_error("bad job "+label);
        string seq;getline(ss,seq);
        b=Board::parse(f).after(turn,seq);
        if(b.check(1-turn))throw runtime_error("turn "+b.fen());
    }
};
int main(int argc,char**argv){
    if(argc<4)return 2;
    init();tb::init();
    int u=stoi(argv[1]),threads=stoi(argv[2]),dbits=stoi(argv[3]);
    Shared db(dbits);
    if(getenv("PREFILL")){
        vector<thread> initpool;
        for(int i=0;i<threads;i++)initpool.emplace_back([&,i]{
            for(U j=U(i)*256;j<=db.mask;j+=threads*256)db.slots[j].x=0;
        });
        for(auto&th:initpool)th.join();
    }
    atomic<int> pending{0};
    mutex mu,print;
    condition_variable cond;
    deque<Job> jobs;
    bool stop=false;
    vector<thread> pool;
    double start=seconds();
    auto output=[&](Job& j){
        ofstream os(j.name+".tmp",ios::binary);
        Extract e{u,db,{},0,os};
        bool ok=e.visit(j.b,j.turn);os.close();
        if(!os)throw runtime_error("write "+j.name);
        if(ok)filesystem::rename(j.name+".tmp",j.name+".p");
        else filesystem::remove(j.name+".tmp");
        lock_guard l(print);
        cout<<"extract "<<j.name<<" "<<ok<<" "<<e.seen.size()<<" tb "<<e.tbrows<<endl;
    };
    auto run=[&](int id){
        Solver s(u,db);
        for(;;){
            unique_lock lock(mu);
            cond.wait(lock,[&](){return !jobs.empty()||stop;});
            if(jobs.empty())return;
            Job j=jobs.front();jobs.pop_front();
            lock.unlock();
            s.mode=j.mode;s.damp=j.damp;s.limit=j.cap;s.monotone=j.mono;
            double t=seconds();
            bool ok=s.go(j.b,j.turn);auto tag=s.slot(Key(j.b,j.turn==u));
            if(ok&&getenv("EMIT"))output(j);
            {
                lock_guard guard(print);
                cout<<"done "<<j.name<<" "<<ok<<" nodes "<<s.nodes<<" added "<<s.added<<" loops "<<s.loops<<" high "<<s.high<<" TB "<<s.tbcount<<" secs "<<seconds()-t<<" count "<<db.installed.load()<<" t "<<seconds()-start<<" id "<<id<<" pn "<<tag.v.p<<" "<<tag.v.d<<endl;
            }
            lock.lock();pending--;lock.unlock();cond.notify_all();
        }
    };
    for(int i=0;i<threads;i++)pool.emplace_back(run,i);
    auto barrier=[&](){
        unique_lock l(mu);cond.wait(l,[&](){return pending==0;});
        cout<<"barrier "<<db.installed.load()<<" elapsed "<<seconds()-start<<" cpu "<<double(clock())/CLOCKS_PER_SEC<<endl;
    };
    string line;
    while(getline(cin,line)){
        istringstream ss(line);string name; if(!(ss>>name)||name.front()=='#')continue;
        if(name=="BARRIER"){barrier();continue;}
        if(name=="SAVE"){barrier();ss>>name;db.save(name);continue;}
        if(name=="LOAD"){ss>>name;db.feed(name,u);cout<<"loaded "<<name<<" "<<db.installed.load()<<endl;continue;}
        if(name=="EXPORT"){ss>>name;Job j(ss,name,true);output(j);continue;}
        if(name=="QUIT")break;
        Job j(ss,name,false);
        {lock_guard l(mu);pending++;jobs.push_back(j);}
        cond.notify_one();
    }
    barrier();{lock_guard l(mu);stop=true;}cond.notify_all();
    for(auto&th:pool)th.join();
}
