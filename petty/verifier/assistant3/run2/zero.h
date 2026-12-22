// Adapted from the local Los Alamos project, src/zero.h
#pragma once
#include "tb.h"
#include <zstd.h>
#include <filesystem>
#include <vector>
namespace zero {
using namespace la;
using namespace tb;
// A pawn move, capture or mate ends a segment. Force an exit with a
// winning continuation in <=100 plies, starting with a fresh counter.
// v=0..100 for loss, 101..200 for win, DRAW otherwise.
constexpr int limit=100;
inline int outcome(int v){return v==DRAW?0:(v>limit?1:-1);}
inline int length(int v){return v>limit?v-limit:v;}
inline int code(int side,int dist){return side>0?limit+dist:dist;}
// Separate layout so legacy DTM files remain directly readable.
// Pawn locations occupy the high digits, and kings the low ones.
struct ZLayout:Layout{
    int quietSpan;
    ZLayout(uint32_t h):Layout(h){
        for(int j=0;j<n;j++)for(int i=1;i<n;i++)if(types[i-1]==P&&types[i]!=P){
            std::swap(sides[i],sides[i-1]);std::swap(types[i],types[i-1]);std::swap(base[i],base[i-1]);
        }
        quietSpan=idx->n*2;
        for(int i=0;i<n;i++){
            stride[i]=i?base[i-1]*stride[i-1]:idx->n;
            if(types[i]!=P)quietSpan*=base[i];
        }
    }
    bool decode(uint32_t id,Board& b)const{
        b={};
        id>>=1;
        int j=id%idx->n;id/=idx->n;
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
    uint32_t index(const Board &b,int u,bool swap=false,int extraFlip=0)const{
        int w=b.k[swap],t=b.k[!swap];
        if(swap){w=flip[2][w];t=flip[2][t];}
        int f=idx->transform[w][t]^(swap?2:0)^extraFlip;
        int offset=idx->which[w][t];
        for(int i=0;i<n;){
            int p=types[i],side=sides[i]^swap;
            U loc=b.pieces(side,p);
            int s=flip[f][take(loc)];
            int delta=p==P?5:0;
            if(!loc){offset+=stride[i]*(s-delta);i++;}
            else{
                U sorted=bit(s);
                do{sorted|=bit(flip[f][take(loc)]);}while(loc);
                while(sorted)offset+=stride[i++]*(take(sorted)-delta);
            }
        }
        return offset*2+(u^swap);
    }
    // For fixed pawns, all non-pawn, non-capture moves stay within a
    // level, even when the white king crossing the midline flips files.
    std::vector<std::vector<uint32_t>> groups()const{
        std::vector<std::vector<uint32_t>> levels(4*pawns+1);
        for(uint32_t i=0;i<size;i+=quietSpan){
            int d=0,last=-1;bool ok=true;U loc=0;
            uint32_t j=i/quietSpan;
            for(int t=n-pawns;t<n;t++){
                int x=j%20+5;j/=20;
                if((bit(x)&loc)||(t>n-pawns&&sides[t-1]==sides[t]&&x<=last))ok=false;
                last=x;loc|=bit(x);
                d+=sides[t]?rank(x):5-rank(x);
            }
            if(ok)levels[d].push_back(i);
        }
        return levels;
    }
};
inline std::string path_for(const std::string& dir,const ZLayout &l){
    return dir+"/"+l.name+(l.n<4?".zdt":".w2z");
}
inline void write_file(const std::string& path,const uint8_t* data,size_t n){
    std::vector<uint8_t> compressed(ZSTD_compressBound(n));
    size_t z=ZSTD_compress(compressed.data(),compressed.size(),data,n,3);
    if(ZSTD_isError(z))throw std::runtime_error("compression");
    if(std::filesystem::space(std::filesystem::path(path).parent_path()).available<15ULL<<30)throw std::runtime_error("low disk");
    std::ofstream out(path+".tmp",std::ios::binary);out.write((char*)compressed.data(),z);out.close();
    if(!out)throw std::runtime_error("write "+path);
    std::filesystem::rename(path+".tmp",path);
}
inline std::vector<uint8_t> read_file(const std::string&path,size_t size){
    std::vector<uint8_t> block(std::filesystem::file_size(path));
    std::ifstream f(path,std::ios::binary);
    if(!f.read((char*)block.data(),block.size()))throw std::runtime_error("read "+path);
    std::vector<uint8_t> unpacked(size);
    if(ZSTD_decompress(unpacked.data(),size,block.data(),block.size())!=size)throw std::runtime_error("corrupt "+path);
    return unpacked;
}
struct WDL {
    ZLayout l;
    std::vector<uint8_t> data;
    WDL(const std::string& dir,uint32_t h):l(h),data(read_file(path_for(dir,l),l.n<4?l.size:l.size/4)){}
    int get(const Board &b,int u,bool swap)const{
        uint32_t id=l.index(b,u,swap);
        if(l.n<4){
            if(data[id]==ILLEGAL)throw std::runtime_error("invalid child "+b.fen());
            return outcome(data[id]);
        }
        return int((data[id/4]>>(2*(id%4)))&3)-1;
    }
};
struct Family {
    std::map<uint32_t,std::shared_ptr<WDL>> db;
    void load(const std::string& dir,uint32_t h){
        if(!db.count(h))db.emplace(h,std::make_shared<WDL>(dir,h));
    }
    void earlier(const std::string& dir,const ZLayout& l){
        for(int i=0;i<l.n;i++){
            uint32_t part=l.h-(1u<<(16*l.sides[i]+3*l.types[i]));
            load(dir,canon(part));
            if(l.types[i]==P)for(int p=1;p<=Q;p++){
                auto promoted=part+(1u<<(16*l.sides[i]+3*p));
                load(dir,canon(promoted));
                for(int j=0;j<l.n;j++)if(l.sides[j]!=l.sides[i])
                    load(dir,canon(promoted-(1u<<(16*l.sides[j]+3*l.types[j]))));
            }
        }
    }
    int get(const Board &b,int u)const{
        auto h=material(b),key=canon(h);
        return db.at(key)->get(b,u,key!=h);
    }
};
}
