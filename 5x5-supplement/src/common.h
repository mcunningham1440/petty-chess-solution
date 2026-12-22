#pragma once
#include "chess.h"
#include <fstream>
#include <iomanip>
#include <unordered_map>
#include <unordered_set>
#include <filesystem>
#include <climits>
#include <ctime>
using namespace la;
struct Key{
    U x,y;
    Key()=default;
    Key(const Board &b,bool ours=true){
        U kings=bit(b.k[0])|bit(b.k[1]);
        U one=b.a[P]|b.a[I]|b.a[Q],two=b.a[N]|b.a[I]|kings,four=b.a[R]|b.a[Q]|kings;
        x=one|(two<<25)|(U(b.ep)<<50)|(U(!ours)<<55);
        y=four|(U(b.c[0])<<25);
    }
    bool operator==(Key b)const{return x==b.x&&y==b.y;}
    U hash()const{
        U v=(x*0x9e3779b97f4a7c15ULL) ^ (y*0xc6a4a7935bd1e995ULL);
        v^=v>>31;v*=0xd6e8feb86659fd93ULL;return v^(v>>32);
    }
    void write(std::ostream&out,int code)const{
        U a[2]={x,y|(U(code)<<50)};out.write((char*)a,16);
    }
    Board board()const{
        Board b{};
        Bits lo=x&all,mi=(x>>25)&all,hi=y&all;
        b.c[0]=(y>>25)&all; b.c[1]=(lo|mi|hi)^b.c[0];
        b.a[P]=lo&~(mi|hi);b.a[N]=mi&~(lo|hi);b.a[I]=mi&lo;b.a[R]=hi&~(lo|mi);b.a[Q]=lo&hi;
        for(int u:{0,1}) b.k[u]=lsb(hi&mi&b.c[u]);
        b.ep=(x>>50)&31; return b;
    }
};
struct Hash {size_t operator()(Key k)const{return k.hash();}};
struct Same {bool operator()(Key k,Key l)const{return k==l;}};
constexpr int val[7]={110,320,310,480,840,1500,0};
inline Move decode(const Board& b,int code){int f=code>>9;return Move(f,(code>>3)&31,b.type(f),code&7);}
inline int env(const char*k,int x){return getenv(k)?atoi(getenv(k)):x;}
