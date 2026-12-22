#include <utility>
// Check safety for both colors using the mailbox generator and the stored outcomes.
// A strictly winning entry need only establish the winner's non-loss.
#include "zero.h"
#include "mailbox.h"
#include <omp.h>
#include <memory>
#include <sstream>
#include <iomanip>
using Table=zero::WDL;
using BitsBoard=la::Board;
static vector<unique_ptr<Table>> group;
static unordered_map<unsigned,const Table*> lookup;
static Board mailbox(const BitsBoard& b){
 static const Board blank("4k/5/5/5/5/K4");
 Board m=blank;
 m.field[20]=m.field[69]=0;
 for(int s=0;s<2;s++){
  auto a=b.c[s];
  while(a){
   int i=la::take(a),j=indexOf(i%5,i/5),p=b.type(i)+1;
   if(p==king)m.k[s]=j;
   m.field[j]=s?-p:p;
  }
 }
 return m;
}
static inline int readvalue(const Table& t,unsigned i){
 if(i>=t.l.size)throw runtime_error("index");
 if(t.l.n<4){
  const int v=t.data[i];
  if(v==tb::ILLEGAL)return 2;
  if(v>200&&v!=tb::DRAW)throw runtime_error("format");
  return zero::outcome(v);
 }
 return int((t.data[i>>2]>>(2*(i%4)))&3)-1;
}
// Repack a mailbox successor for the table index. Use no bitboard move generation.
struct Next{int value;bool reset;unsigned slot;};
static inline Next nextpos(const Table& t,const BitsBoard& b,int side,int move){
 int a=move/240,c=move/8%30,p=b.type(a),z=move%8?move%8-1:p;
 bool reset=p==0||bool(b.occ()&la::bit(c));
 BitsBoard y=b;
 auto f=la::bit(a),g=la::bit(c);
 y.c[side]=(b.c[side]&~f)|g;
 y.c[1-side]&=~g;
 for(auto &u:y.a)u&=~(f|g);
 if(p==5)y.k[side]=c;
 else y.a[z]|=g;
 auto child=&t;bool sw=false;
 if(reset){
  unsigned mat=tb::material(y),key=tb::canon(mat);
  sw=mat!=key;
  child=as_const(lookup).at(key);
 }
 unsigned j=child->l.index(y,1-side,sw);
 int v=readvalue(*child,j);
 if(v==2)throw runtime_error("illegal successor: "+b.fen()+" "+describe(move));
 return {v,reset,j};
}
static void check(const Table& t,string directory){
 unsigned long long positions=0,edges=0,w=0,l=0,needs=0,others=0;
 vector<unsigned> issues;
 const auto &layout=t.l;
 #pragma omp parallel
 {
 vector<unsigned> local;
 #pragma omp for schedule(dynamic,24576) reduction(+:positions,edges,w,l,needs,others)
 for(long long i=0;i<layout.size;i+=2){
  BitsBoard b;
  if(!layout.decode(i,b)){
   if(layout.n<4&&(readvalue(t,i)!=2||readvalue(t,i+1)!=2))throw runtime_error("overlap");
   continue;
  }
  Board m=mailbox(b);
  for(int u=0;u<2;u++){
   int side=u?-1:1,x=readvalue(t,i+u);
   // The six-man format pads unreachable addresses with a preceding value.
   bool illegal=m.check(-side);
   if(layout.index(b,u)!=i+u||(layout.n<4&&illegal!=(x==2)))throw runtime_error("legality "+b.fen());
   if(illegal)continue;
   if(x==2)throw runtime_error("missing value");
   positions++;w+=(x>0);l+=(x<0);
   bool some=false,canhold=false,danger=false,escape=false;
   m.each(side,[&](int a){
    auto [v,reset,id]=nextpos(t,b,u,a);
    some=true;edges++;
    if(x<=0&&v<0){
     if(reset)throw runtime_error("unsafe reset "+b.fen()+" "+describe(a));
     danger=true;
    }
    canhold|=v<=0;
    escape|=!reset;
    return false;
   });
   if(!some){
    if(m.check(side)?x!=-1:x!=0)throw runtime_error("terminal "+b.fen());
    continue;
   }
   bool forced=x>=0&&!canhold;
   if(forced&&!escape)throw runtime_error("only unsafe resets "+b.fen());
   if(forced||danger){local.push_back(i+u);needs+=forced;others+=danger;}
  }
 }
 #pragma omp critical
 issues.insert(issues.end(),local.begin(),local.end());
 }
 sort(issues.begin(),issues.end());
 ofstream out(directory+"/"+layout.name+".clock");
 for(unsigned i:issues)out<<i<<'\n';
 out.close();if(!out)throw runtime_error("clock output");
 cout<<layout.name<<" "<<positions<<" "<<edges<<" "<<w<<" "<<l<<" "<<needs<<" "<<others<<" "<<fixed<<setprecision(1)<<omp_get_wtime()<<"\n"<<flush;
}
static void loadall(int n,const char* dir){
 tb::init_tb();
 auto v=tb::catalog(n); group.resize(v.size());
 #pragma omp parallel for schedule(dynamic,1)
 for(int i=0;i<int(v.size());i++)group[i]=make_unique<Table>(dir,v[i].h);
 for(auto& p:group)lookup.emplace(p->l.h,p.get());
}
#ifndef SUBCHECK
int main(int argc,char**argv){
 if(argc!=5)return 2;
 int n=stoi(argv[1]);
 double start=omp_get_wtime();loadall(n,argv[2]);
 cerr<<"loaded "<<group.size()<<" in "<<omp_get_wtime()-start<<" seconds"<<endl;
 int skip=stoi(argv[4]);
 for(auto& t:group)if(t->l.n>=skip)check(*t,argv[3]);
 cerr<<"finished "<<omp_get_wtime()-start<<" seconds"<<endl;
}
#endif
