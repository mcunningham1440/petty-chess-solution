// Optional independent cross-check. Drop this main into Fairy-Stockfish.
#include <iostream>
#include <fstream>
#include <array>
#include <unordered_map>
#include <ctime>
#include <cstdlib>
#include "bitboard.h"
#include "endgame.h"
#include "position.h"
#include "psqt.h"
#include "search.h"
#include "syzygy/tbprobe.h"
#include "thread.h"
#include "tt.h"
#include "uci.h"
#include "piece.h"
#include "variant.h"
#include "xboard.h"
#include "movegen.h"
using namespace Stockfish;
using namespace std;
namespace {
using BoardID=array<char,26>; // a1 first, then ranks. Last byte is the EP file or 0.
struct Hash {
    size_t operator()(const BoardID &k) const {
        uint64_t h=5381;
        for(auto c:k)h=(h*33)^c;
        return h^(h>>31);
    }
};
unordered_map<BoardID,string,Hash> claims;
int w;
Color holder;
const Variant *v;
long long edges=0;
void fail(string s) {cerr<<"FAIL "<<s<<endl;exit(2);}
string coord(int i){return string{char('a'+i%w),char('1'+i/w)};}
string fen(const BoardID &k){
    string s;
    for(int y=4;y>=0;--y){
        int n=0;
        for(int x=0;x<w;x++){
            auto p=k[x+y*w];
            if(!p){++n;continue;}
            if(n)s+=to_string(n);
            n=0;s+=p;
        }
        if(n)s+=to_string(n);
        if(y)s+='/';
    }
    return s+(holder==WHITE?" w - ":" b - ")+(k[25]?string{k[25],'3'}:"-")+" 0 1";
}
void read_policy(string path){
    ifstream f(path,ios::binary|ios::ate);
    if(!f||f.tellg()%16!=0)fail("input");
    claims.reserve(f.tellg()/16);f.seekg(0);
    uint64_t lo,hi;
    string types=".PNBRQK";
    while(f.read((char*)&lo,8)&&f.read((char*)&hi,8)){
        BoardID b{};
        for(int i=0;i<w*5;i++){
            int t=((lo>>i)&1)+2*((lo>>(i+25))&1)+4*((hi>>i)&1);
            if(t==7)fail("piece");
            if(t)b[i]=(hi>>(i+25))&1?types[t]:tolower(types[t]);
        }
        if(lo>>50)b[25]=coord(lo>>50)[0];
        int m=hi>>50,from=m/512,to=m/8%64;
        if(from>=5*w||to>=5*w||m%8>5)fail("coordinates");
        auto uci=coord(from)+coord(to);
        if(toupper(b[from])!=types[1+m%8])uci+=tolower(types[1+m%8]);
        if(!claims.emplace(b,uci).second)fail("duplicate");
    }
}
BoardID id(const Position &p){
    BoardID k{};
    auto o=p.pieces();
    while(o){
        Square s=pop_lsb(o);
        k[file_of(s)+w*rank_of(s)]=p.piece_to_char()[p.piece_on(s)];
    }
    if(p.ep_squares())k[25]=char('a'+file_of(lsb(p.ep_squares())));
    return k;
}
void all_replies(Position &p) {
    if(popcount(p.pieces(~holder))==1)return;
    for(auto m:MoveList<LEGAL>(p)){
        StateInfo next{};
        ++edges;
        p.do_move(m,next);
        if(claims.count(id(p))==0){
            if(p.checkers()||MoveList<LEGAL>(p).size()!=0)
                fail("uncovered reply at "+p.fen());
        }
        p.undo_move(m);
    }
}
}
int main(int argc,char**argv){
    if(argc!=4)return 1;
    pieceMap.init();variants.init();CommandLine::init(argc,argv);UCI::init(Options);
    Tune::init();variants.parse<false>("games.ini");
    v=variants.at(argv[1]);
    PSQT::init(v);Bitboards::init();Position::init();Bitbases::init();
    Endgames::init();Threads.set(1);Search::clear();
    holder=atoi(argv[2])?BLACK:WHITE;
    w=5;
    read_policy(argv[3]);
    StateInfo st{};
    Position p;
    p.set(v,v->startFen,false,&st,Threads.main());
    cout<<engine_info()<<" "<<p.fen()<<" rows "<<claims.size()<<endl;
    if(holder==WHITE){
        if(!claims.count(id(p)))fail("root");
    }else all_replies(p);
    for(auto &pair:claims) {
        const auto &b=pair.first;
        p.set(v,fen(b),false,&st,Threads.main());
        if(id(p)!=b)fail("round trip "+fen(b)+" became "+p.fen());
        bool found=false;
        for(auto m:MoveList<LEGAL>(p))if(UCI::move(p,m)==pair.second){
            StateInfo child{};p.do_move(m,child);
            all_replies(p);
            p.undo_move(m);found=true;break;
        }
        if(!found)fail("illegal "+pair.second+" at "+p.fen());
    }
    cout<<"PASS "<<argv[1]<<" holder "<<holder<<" rows "<<claims.size()<<" replies "<<edges<<" cpu "<<double(clock())/CLOCKS_PER_SEC<<endl;
    Threads.set(0);variants.clear_all();pieceMap.clear_all();
}
