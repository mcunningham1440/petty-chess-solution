// Each query is an exact table index and a bit for the actual mover.
// The index already includes all reflections and any color swap. The
// table result is from the mover's perspective regardless of reflection.
#include "zero.h"
#include <map>
#include <vector>
#include <iostream>
namespace {
struct Group{
    zero::ZLayout layout;
    std::vector<uint32_t> requests;
    Group(uint32_t h):layout(h){}
};
std::map<uint32_t,Group> cache;
constexpr uint32_t mark=1u<<31;
}
extern "C" void beginSix(){tb::init_tb();}
extern "C" int sixProbe(const char* f,int u){
    la::Board b=la::Board::parse(f);
    if(la::pop(b.occ())>6||(u!=0&&u!=1))throw std::runtime_error("table");
    uint32_t raw=tb::material(b),h=tb::canon(raw);
    auto& g=cache.try_emplace(h,h).first->second;
    uint32_t id=g.layout.index(b,u,h!=raw);
    if(id>=g.layout.size||id>=mark)throw std::runtime_error("index");
    g.requests.push_back(id|(u?mark:0));
    return 1;
}
extern "C" void finishSix(const char* path){
    uint64_t black=0,draw=0;
    for(auto& [m,g]:cache){
        zero::WDL w(path,m);
        for(uint32_t i:g.requests){
            uint32_t id=i&~mark;
            int raw;
            if(w.l.n<4){
                int code=w.data.at(id);
                if(code==tb::ILLEGAL)throw std::runtime_error("illegal entry");
                raw=zero::outcome(code);
            }else{
                raw=int((w.data.at(id/4)>>(2*(id%4)))&3)-1;
                if(raw==2)throw std::runtime_error("illegal entry");
            }
            int score=raw*((i&mark)?1:-1);
            if(score==1)black++;
            else if(!score)draw++;
            else throw std::runtime_error("white win in "+w.l.name+" index "+std::to_string(id));
        }
        std::vector<uint32_t>().swap(g.requests);
    }
    std::cout<<"TABLES classes "<<cache.size()<<" favorable "<<black<<" drawn "<<draw<<std::endl;
}
