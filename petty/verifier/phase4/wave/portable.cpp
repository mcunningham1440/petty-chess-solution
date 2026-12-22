// Independent bitboard verifier. No mailbox, search engine, proof archive,
// heuristic table or large-machine dependency. Reads one tape from stdin.
#include "chess.h"
#include <array>
#include <fstream>
#include <cstdint>
#include <memory>
#include <ctime>
#include <cstring>
using namespace std;
using namespace la;
extern "C" void beginSix();
extern "C" int sixProbe(const char*,int);
extern "C" void finishSix(const char*);
static void require(bool ok,const string&what){if(!ok)throw runtime_error(what);}
struct Position{
 U a=0,b=0;
 bool operator==(const Position&)const=default;
 void assign(int s,int c){
   U &h=s<15?a:b;int t=(s%15)*4;
   h=(h&~(15ULL<<t))|(U(c+6)<<t);
 }
 void step(Move m,int u){
  assign(m.from,0);assign(m.to,(u==W?1:-1)*(m.as+1));
 }
 U hash() const {
  U z=a*0x1c69b3f74ac4ae35ULL+b;
  z=(z^(z>>30))*0xbf58476d1ce4e5b9ULL;
  z=(z^(z>>27))*0x94d049bb133111ebULL;
  return z^(z>>31);
 }
 unsigned group()const{return hash()>>57;}
};
static Position pack(const Board&b){
 Position x;
 for(int j=0;j<30;j++)x.assign(j,(b.occ()&bit(j))?((b.c[W]&bit(j))?1:-1)*(b.type(j)+1):0);
 return x;
}
static Board unpack(Position x){
 Board b{};b.k[0]=b.k[1]=-1;
 for(int s=0;s<30;s++){
  int z=int((s<15?x.a:x.b)>>(4*(s%15))&15)-6;
  if(z){
   int p=abs(z)-1,u=z<0;
   b.c[u]|=bit(s);
   if(p==K)b.k[u]=s;else b.a[p]|=bit(s);
  }
 }
 if(b.k[0]<0||b.k[1]<0)throw runtime_error("kings");
 return b;
}
// The key is exact. First encode the two distinct king squares. On the
// other 28 squares use the colex rank of the occupied set, followed by
// base-10 digits for the non-king men. The material-count intervals are
// disjoint. Larger positions have their entire two-word key saved.
U C[29][10]{},base[11]{},power10[10]{};
static void setup(){
 for(int i=0;i<29;i++){
  C[i][0]=1;
  for(int j=1;j<=min(9,i);j++)C[i][j]=C[i-1][j]+C[i-1][j-1];
 }
 base[0]=1;U f=1;
 for(int i=0;i<10;i++){
  power10[i]=f;base[i+1]=base[i]+870*C[28][i]*f;f*=10;
 }
 require(base[10]==6290045778175750471ULL,"rank count");
}
static U code(const Board&b){
 int w=b.k[0],k=b.k[1],n=0;
 Bits a=b.occ()&~(bit(w)|bit(k));
 if(pop(a)>9)return 0;
 U digits=0,index=0;
 while(a){
  int s=take(a);int j=s-int(s>w)-int(s>k);
  index+=C[j][++n];digits=digits*10+b.type(s)+5*((b.c[1]>>s)&1);
 }
 U pair=w*29+k-int(k>w);
 return base[n]+(pair*C[28][n]+index)*power10[n]+digits;
}
static constexpr U high=U(1)<<63;
struct Set{
 // Capacity is a replay resource bound, never a reason to accept.
 static constexpr size_t M=6700001;
 unique_ptr<U[]> slots;
 vector<Position> large;
 size_t used=0;
 bool add(Position x,const Board&b){
  if(!slots)slots.reset(new U[M]());
  U c=code(b);size_t j=x.hash()%M;
  for(;;){
   U v=slots[j];if(!v)break;
   if(c?(v==c):((v&high)&&large[v^high]==x))return false;
   if(++j==M)j=0;
  }
  if(++used==M)throw runtime_error("increase M");
  if(!c){c=high|U(large.size());large.push_back(x);}
  slots[j]=c;return true;
 }
} seen[128];
// Rank legal moves by square, then fixed direction and distance, or
// landing file and promotion. This is the serialization order of the tape.
int order[6][30][30][5];
static void moveOrder(){
 for(int p=0;p<6;p++)for(int from=0;from<30;from++)for(int to=0;to<30;to++){
  int x=to%5-from%5,y=to/5-from/5,r=-1;
  if(p==P)r=(to%5)*8;
  else if(p==N){
   int jumps[]={19,17,11,7,-7,-11,-17,-19};
   for(int j=0;j<8;j++)if(y*9+x==jumps[j])r=j;
  }else {
   int dx[]={1,0,-1,0,-1,1,1,-1},dy[]={0,1,0,-1,1,1,-1,-1};
   for(int j=0;j<8;j++)for(int n=1;n<6;n++)if(dx[j]*n==x&&dy[j]*n==y)r=j*8+n;
  }
  for(int j=0;j<5;j++)order[p][from][to][j]=r<0?-1:from*128+r+(p==P?4-j:0);
 }
}
static void sortLegal(Move *ms,int n){
 int key[capacity];
 for(int j=0;j<n;j++){
  auto m=ms[j];int h=order[m.piece][m.from][m.to][m.piece==P?m.as:0];
  if(h<0)throw runtime_error("move order");
  int k=j;
  while(k&&key[k-1]>h){key[k]=key[k-1];ms[k]=ms[k-1];k--;}
  key[k]=h;ms[k]=m;
 }
}
using Row=array<vector<Position>,128>;
static Row input[128],output[128];
U visits,selected,edges,terminal,tables,finished,duplicates;
static void tb(const Board&b,int side){
 ++tables;if(!sixProbe(b.fen().c_str(),side))throw runtime_error("table");
}
static void verify(const Position pos,Row&dest,istream&stream,U&left){
 Board b=unpack(pos);
 if(!seen[pos.group()].add(pos,b)){++duplicates;return;}
 ++visits;
 if(b.check(W))throw runtime_error("last player in check");
 if(pop(b.occ())<=6){tb(b,B);return;}
 if(pop(b.c[W])==1){++terminal;return;}
 Move list[capacity];
 int n=b.gen<B>(list);
 if(!left)throw runtime_error("missing instruction");
 --left;int which=stream.get();
 if(!n&&which==254&&!b.check(B)){++terminal;return;}
 if(which<0||which>=n)throw runtime_error("illegal action "+b.fen());
 ++selected;sortLegal(list,n);
 Move m=list[which];auto t=b.play(B,m);
 Position q=pos;q.step(m,B);
 if(pop(t.occ())<=6){tb(t,W);return;}
 int replies=t.gen<W>(list);edges+=replies;
 if(!replies)++finished;
 sortLegal(list,replies);
 for(int i=0;i<replies;i++){
  auto mv=list[i];
  if(pop(t.occ())==7&&(t.c[B]&bit(mv.to))){tb(t.play(W,mv),B);continue;}
  Position z=q;z.step(mv,W);
  dest[z.group()].push_back(z);
 }
}
int main(int argc,char**argv){
 if(argc!=3)return 2;
 ios::sync_with_stdio(false);cin.tie(nullptr);
 setup();moveOrder();beginSix();
 ifstream roots(argv[1]);int entries=0;
 for(string s;getline(roots,s);){
  istringstream row(s);string fen;int id;
  require(bool(row>>id>>fen),"entry");auto b=Board::parse(fen);
  auto x=pack(b);require(fen==b.fen()&&fen==unpack(x).fen(),"initial board");
  input[0][x.group()].push_back(x);++entries;
 }
 require(entries>0&&roots.eof(),"root file");
 int wave=0;U total=entries;
 while(total){
  ++wave;total=0;
  for(int dst=0;dst<128;dst++){
   uint32_t n;require(bool(cin.read((char*)&n,4)),"missing frame");U left=n;
   for(int src=0;src<128;src++){
    auto&row=input[src][dst];
    for(auto x:row)verify(x,output[dst],cin,left);
    if(row.capacity()>1024)vector<Position>().swap(row);else row.clear();
   }
   require(!left,"trailing instructions");
  }
  for(int s=0;s<128;s++)for(int d=0;d<128;d++){
   total+=output[s][d].size();input[s][d].swap(output[s][d]);
  }
  if(wave%5==0||!total)cout<<"wave "<<wave<<" new queue "<<total<<" distinct "<<visits<<" CPU "<<clock()/double(CLOCKS_PER_SEC)<<endl;
 }
 require(cin.get()==EOF&&cin.eof()&&!cin.bad(),"trailing data");
 U over=0;
 for(auto& s:seen){over+=s.large.size();s.slots.reset();vector<Position>().swap(s.large);}
 cout<<"out of line "<<over<<endl;
 finishSix(argv[2]);
 cout<<"PASS roots "<<entries<<" distinct "<<visits<<" choices "<<selected<<" replies "<<edges<<" table "<<tables<<" terminal "<<terminal<<" no_reply "<<finished<<" duplicate "<<duplicates<<" CPU "<<clock()/double(CLOCKS_PER_SEC)<<endl;
}
