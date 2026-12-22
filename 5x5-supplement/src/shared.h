// A shared closed-strategy store. Roles relative to a fixed holder.
// Build in RAM, immutable slots, save only holder rows on disk.
#pragma once
#include "common.h"
#include <atomic>
#include <mutex>
#include <thread>
#include <sys/mman.h>
#include <unistd.h>
using namespace std;
constexpr U low=(1ULL<<50)-1;
constexpr U occupiedFlag=1ULL<<63;
struct Shared{
    int bits;
    U mask;
    Key* slots;
    atomic<U> installed{0};
    static constexpr int FULL=-1;
    explicit Shared(int n):bits(n),mask((1ULL<<n)-1){
        size_t len=sizeof(Key)*(mask+1);
        slots=(Key*)mmap(nullptr,len,PROT_READ|PROT_WRITE,MAP_PRIVATE|MAP_ANON,-1,0);
        if(slots==MAP_FAILED)throw runtime_error("store mmap");
#ifdef __linux__
        madvise(slots,len,MADV_HUGEPAGE);
#endif
    }
    int get(Key k)const{
        U i=k.hash()&mask;
        for(;;i=(i+1)&mask){
            auto &z=slots[i];U x=__atomic_load_n(&z.x,__ATOMIC_ACQUIRE);
            if(!x)return FULL;
            if(x==k.x&&(z.y&low)==k.y)return z.y>>50;
        }
    }
    bool add(Key k,int code){
        for(U i=k.hash()&mask;;i=(i+1)&mask){
            auto &z=slots[i];U x=__atomic_load_n(&z.x,__ATOMIC_ACQUIRE);
            if(!x){
                if(__atomic_compare_exchange_n(&z.x,&x,occupiedFlag,false,__ATOMIC_ACQ_REL,__ATOMIC_ACQUIRE)){
                    z.y=k.y|(U(code)<<50);
                    __atomic_store_n(&z.x,k.x,__ATOMIC_RELEASE);
                    if(++installed>mask*8/10){cerr<<"dictionary full"<<endl;abort();}
                    return true;
                }
            }
            if(x==k.x&&(z.y&low)==k.y)return false;
        }
    }
    void feed(const string &file,int u){
        ifstream f(file,ios::binary);
        if(!f)throw runtime_error("cannot open "+file);
        Key k;
        while(f.read((char*)&k,16)){
            int code=k.y>>50;k.y&=low;
            if(add(k,code)){
                Board b=k.board();
                add(Key(b.play(u,decode(b,code)),false),0);
            }
        }
        if(!f.eof()||f.gcount())throw runtime_error("seed format");
    }
    void save(const string&file){
        ofstream f(file,ios::binary);
        for(U i=0;i<=mask;i++){
            auto &z=slots[i];U x=__atomic_load_n(&z.x,__ATOMIC_ACQUIRE);
            if(x&&(x>>55)==0&&(z.y>>50))f.write((char*)&z,16);
        }
        f.close();if(!f)throw runtime_error("saving");
    }
};
#ifdef USE_TB
#ifdef FULL6
#include "tb6.h"
#else
#include "tb.h"
#endif
#else
namespace tb { void init(){} int probe(const Board&,int){return 2;} int move(const Board&,int){return 0;} }
#endif
// Turn an implicit tablebase path into ordinary strategy rows.
// The final file uses neither a trusted hash nor TB exits.
struct Extract{
    int u;Shared &db;
    unordered_set<Key,Hash> seen;
    U tbrows=0;
    ostream& out;
    bool visit(const Board& start,int side){
        vector<Board> work;
        bool partial=env("SHORT",0);
        auto opponent=[&](const Board& b){
            if(pop(b.c[1-u])==1)return;
            Move ms[capacity];int n=b.legal(1-u,ms);
            for(int i=0;i<n;i++)work.push_back(b.play(1-u,ms[i]));
        };
        if(side==u)work.push_back(start);else opponent(start);
        while(!work.empty()){
            Board b=work.back();work.pop_back();
            if(pop(b.c[1-u])==1)continue;
            Key k(b);
            if(!seen.insert(k).second)continue;
            int action=db.get(k);
            if(action<=0&&pop(b.occ())<=6){
                if(partial&&abs(tb::probe(b,u))<=1&&tb::probe(b,u)>=0){tbrows++;continue;}
                action=tb::move(b,u);if(action>0)tbrows++;
            }
            if(action<=0){
                if(!b.any(u)&&!b.check(u))continue;
                cerr<<"GAP "<<b.fen()<<" "<<u<<endl;return false;
            }
            k.write(out,action);
            opponent(b.play(u,decode(b,action)));
        }
        return true;
    }
};
