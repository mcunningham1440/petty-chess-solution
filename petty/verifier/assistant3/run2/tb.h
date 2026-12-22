// Adapted from the local Los Alamos project, src/tb.h
#pragma once
#include "chess.h"
#include <filesystem>
#include <fstream>
#include <map>
#include <memory>
#include <sys/mman.h>
#include <fcntl.h>
#include <unistd.h>

namespace tb {
using namespace la;
constexpr int DRAW=254, ILLEGAL=255; // in tables, else exact plies to mate (even = loss)
constexpr int MAXX=4;
constexpr int changes=4;
struct KingIndex{
    int n=0,wx[600],by[600];
    int which[30][30],transform[30][30];
    void make(bool pawn){
        for(int w=0;w<30;w++)for(int b=0;b<30;b++){
            which[w][b]=-1;
            if(file(w)>=3||(file(w)==2&&file(b)>2)||(!pawn&&rank(w)>=3)||w==b||(king[w]&bit(b)))continue;
            wx[n]=w;by[n]=b;
            which[w][b]=n++;
        }
    }
};
inline int flip[4][30];
inline KingIndex kp[2];
inline void init_tb(){
    la::init();
    for(int s=0;s<30;s++)for(int f=0;f<4;f++)flip[f][s]=square(f&1?4-file(s):file(s),f&2?5-rank(s):rank(s));
    for(int p=0;p<2;p++){
        auto &idx=kp[p];idx.make(p);
        for(int w=0;w<30;w++)for(int b=0;b<30;b++){
            int f=(file(w)>=3||(file(w)==2&&file(b)>2))+2*(!p&&rank(w)>=3);
            idx.transform[w][b]=f;
            idx.which[w][b]=idx.which[flip[f][w]][flip[f][b]];
        }
        if(!idx.n || (idx.n%2 && p))throw std::runtime_error("king index");
    }
}
inline uint32_t material(const Board &b){
    uint32_t h=0;
    for(int p=0;p<5;p++){
        if(!b.a[p])continue;
        h+=pop(b.pieces(0,p))<<(p*3);
        h+=uint32_t(pop(b.pieces(1,p)))<<(p*3+16);
    }
    return h;
}
inline uint32_t invert(uint32_t h){return (h>>16)|(h<<16);}
inline uint32_t canon(uint32_t h){return std::min(h,invert(h));}
struct Layout {
    uint32_t h=0;
    std::string name;
    int n=0,pawns=0,sides[MAXX]{},types[MAXX]{},stride[MAXX]{},base[MAXX]{};
    int span=1;
    uint32_t size;
    KingIndex* idx;
    explicit Layout(uint32_t signature):h(signature){
        for(int u=0;u<2;u++){
            name+=u?"vK":"K";
            for(int p=0;p<5;p++)for(int i=0;i<int((h>>(u*16+p*3))&7);i++){
                if(n==MAXX)throw std::runtime_error("too many pieces");
                sides[n]=u;types[n]=p;stride[n]=span;
                base[n]=p==P?20:30;
                span*=base[n];pawns+=p==P;n++;
                name+="PNBRQ"[p];
            }
        }
        idx=&kp[pawns>0];
        size=uint32_t(idx->n)*span*2;
    }
    bool decode(uint32_t id,Board& b)const{
        b={};
        id>>=1;
        int j=id/span;
        b.k[0]=idx->wx[j];b.k[1]=idx->by[j];
        b.c[0]=bit(b.k[0]);b.c[1]=bit(b.k[1]);
        int last=-1;
        for(int i=0;i<n;i++){
            int f=id%base[i]+(types[i]==P?5:0);id/=base[i];
            if(b.occ()&bit(f))return false;
            if(i&&types[i-1]==types[i]&&sides[i-1]==sides[i]&&last>=f)return false;
            last=f;
            b.a[types[i]]|=bit(f);b.c[sides[i]]|=bit(f);
        }
        return true;
    }
    uint32_t index(const Board &b,int u,bool swap=false)const{
        int w=b.k[swap],t=b.k[!swap];
        if(swap){w=flip[2][w];t=flip[2][t];}
        int f=idx->transform[w][t]^(swap?2:0);
        int offset=idx->which[w][t]*span;
        for(int i=0;i<n;){
            int p=types[i],side=sides[i]^swap;
            U loc=b.pieces(side,p);
            int s=flip[f][take(loc)];
            int delta=p==P?5:0;
            if(!loc){
                offset+=stride[i]*(s-delta);i++;
            }else{
                U sorted=bit(s);
                do{sorted|=bit(flip[f][take(loc)]);}while(loc);
                while(sorted){
                    offset+=stride[i]*(take(sorted)-delta);i++;
                }
            }
        }
        return offset*2+(u^swap);
    }
};
struct Read {
    Layout layout;
    const uint8_t* v=nullptr;
    Read(uint32_t h,const std::string& dir):layout(h){
        std::string path=dir+"/"+layout.name+".dtm";
        if(std::filesystem::file_size(path)!=layout.size)throw std::runtime_error("size "+path);
        int fd=open(path.c_str(),O_RDONLY);
        auto addr=mmap(nullptr,layout.size,PROT_READ,MAP_PRIVATE,fd,0);
        if(addr==MAP_FAILED)throw std::runtime_error("mmap");
        v=static_cast<uint8_t*>(addr);close(fd);
    }
    ~Read(){if(v)munmap((void*)v,layout.size);}
    Read(const Read&)=delete;
};
struct Tables{
    std::map<uint32_t,std::unique_ptr<Read>> all;
    int get(const Board &b,int u)const{
        auto h=material(b),h2=canon(h);
        auto it=all.find(h2);
        if(it==all.end())return -1;
        auto &db=*it->second;
        int val=db.v[db.layout.index(b,u,h!=h2)];
        if(val==ILLEGAL)throw std::runtime_error("invalid probe "+b.fen()+" "+std::to_string(u)+" "+db.layout.name);
        return val;
    }
};
inline std::vector<Layout> catalog(int extra){
    std::vector<Layout> out;
    auto visit=[&](auto&& self,uint32_t h,int from,int left)->void{
        if(h<=invert(h))out.emplace_back(h);
        if(left)for(int i=from;i<10;i++)self(self,h+(1u<<(3*(i%5)+16*(i/5))),i,left-1);
    };
    visit(visit,0,0,extra);
    std::sort(out.begin(),out.end(),[](const Layout&a,const Layout&b){return std::tie(a.n,a.pawns,a.h)<std::tie(b.n,b.pawns,b.h);});
    return out;
}
inline void load(Tables &tables,const std::string&dir,int n){
    for(auto &l:catalog(n))if(std::filesystem::exists(dir+"/"+l.name+".dtm"))tables.all[l.h]=std::make_unique<Read>(l.h,dir);
}
}
