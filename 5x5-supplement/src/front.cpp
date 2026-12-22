// Incremental arena with a shared, monotonically growing bank of strategies.
#include "worker.h"
#include <fcntl.h>
#define FRONT_LIB
#include "atlas.cpp"

template<class Fn> void batch(int n,Fn fn){
    vector<thread> pool;
    for(int i=0;i<n;i++)pool.emplace_back(fn,i);
    for(auto&t:pool)t.join();
}
void seed(const string&file){
    int fd=open(file.c_str(),O_RDONLY);if(fd<0)abort();
    size_t len=filesystem::file_size(file);
    auto src=(const Key*)mmap(nullptr,len,PROT_READ,MAP_PRIVATE,fd,0);
    if(src==MAP_FAILED||len%16)abort();
    atomic<U> at{0};
    batch(12,[&](int){
        while(true){
            U j=at.fetch_add(32768); if(j>=len/16)break;
            for(U i=j;i<min<U>(j+32768,len/16);i++){
                Key k=src[i];int code=k.y>>50;k.y&=low;
                if(db->add(k,code)){
                    Board b=k.board();
                    db->add(Key(b.play(1,decode(b,code)),false),0);
                }
            }
        }
    });
    munmap((void*)src,len);close(fd);
}
vector<unique_ptr<Solver>> pool;
void solve(string file,int threads){
    ifstream in(file); string fen;
    struct Job{Board b;int limit,mode,damp,mono;};
    Job job;vector<Job> jobs;
    while(in>>fen>>job.limit>>job.mode>>job.damp>>job.mono){
        job.b=Board::parse(fen);
        jobs.push_back(job);
    }
    ofstream out(file+".log");
    atomic<int> next{0},ok{0};atomic<U> calls{0};mutex mu;
    batch(min<int>(threads,jobs.size()),[&](int id){
        if(!pool[id])pool[id].reset(new Solver(1,*db));
        Solver &s=*pool[id];int j;
        while((j=next++)<jobs.size()){
            auto &x=jobs[j];s.limit=x.limit;s.mode=x.mode;s.damp=x.damp;s.monotone=x.mono;
            bool good=s.go(x.b,1);ok+=good;calls+=s.nodes;
            lock_guard lock(mu);out<<x.b.fen()<<" "<<good<<" "<<s.nodes<<" "<<s.added<<" "<<s.loops<<"\n";
        }
    });
    cout<<"jobs "<<jobs.size()<<" success "<<ok.load()<<" calls "<<calls.load()<<endl;
}
void options(const string& file){
    ifstream input(file);ofstream out(file+".options");string fen;
    while(input>>fen){
        Board b=Board::parse(fen);
        if(hold(b))continue;
        Move ms[capacity];int n=b.legal(1,ms);
        if(!n&&!b.check(1))continue;
        out<<fen;
        for(int i=0;i<n;i++){
            auto m=ms[i];auto x=b.play(1,m);Move rs[capacity];int r=x.legal(0,rs);
            out<<" "<<m.str();
            if(pop(x.c[0])==1||db->get(Key(x,false))>=0)continue;
            for(int j=0;j<r;j++){
                auto z=x.play(0,rs[j]);if(hold(z))continue;
                if(!z.any(1)&&!z.check(1))continue;
                out<<","<<z.fen();
            }
        }
        out<<"\n";
    }
}
int main(int argc,char**argv) {
    init();tb::init();Shared dt(env("DB",32));db=&dt;
    int threads=env("NCPU",155);pool.resize(threads);
    double t=seconds();
    for(string op,file;cin>>op>>file;){
        if(op=="seed")seed(file);
        else if(op=="save")dt.save(file);
        else if(op=="solve")solve(file,threads);
        else if(op=="scan"){close_arena(file);options(file);}
        else if(op=="export"){
            string fen;cin>>fen;
            ofstream out(file,ios::binary);
            Extract ex{1,dt,{},0,out};
            bool ok=ex.visit(Board::parse(fen),1);
            cout<<"export "<<file<<" ok "<<ok<<" decisions "<<out.tellp()/16<<endl;
        }else if(op=="quit")break;
        else abort();
        cout<<op<<" "<<file<<" cpu "<<double(clock())/CLOCKS_PER_SEC<<" db "<<dt.installed.load()<<" t "<<seconds()-t<<endl;
    }
}
