// Every first arrival to a defender board gets one explicit ordinal.
// Bucket scheduling only defines the order. Full keys decide membership.
// The reader contains no historical proof or solver dependency.
#include "mailbox.h"
#include <sstream>
#include <ctime>
#include <chrono>
#include <cassert>
#include <cstdint>
#include <array>
#include <algorithm>
#include <fstream>
#include <vector>
#include <cstring>
using namespace std;
// Use the original mailbox traversal with a plain-text policy for input.
// The table reader queues probes until the entire tape has been traversed.
extern "C" void beginSix();
extern "C" int sixProbe(const char*,int);
extern "C" void finishSix(const char*);
struct Roll {
    static string fen(const Board& b){
        string s;
        for(int r=5;r>=0;r--){
            if(r!=5)s+='/';int n=0;
            for(int x=0;x<5;x++){
                int man=b.field[indexOf(x,r)];
                if(!man){n++;continue;}
                if(n){s+=char(n+'0');n=0;}
                s+=char(names[abs(man)]-(man>0?32:0));
            }
            if(n)s+=char(n+'0');
        }
        return s;
    }
};
#ifdef PRODUCE
static unordered_map<string,int> policy;
static void prepareSources(){
 string line,f,m;
 while(getline(cin,line)){
  istringstream row(line);
  if(!(row>>f>>m)||!policy.emplace(f,code(m)).second)throw runtime_error("bad policy row");
 }
}
static int sourceMove(const Board& b,Key){
 auto it=policy.find(Roll::fen(b));
 return it==policy.end()?-1:it->second;
}
#endif
static constexpr int bins=128;
static U avalanche(U x){
 x=(x^(x>>30))*0xbf58476d1ce4e5b9ULL;
 x=(x^(x>>27))*0x94d049bb133111ebULL;
 return x^(x>>31);
}
static U mixKey(Key k){return avalanche(k.a*0x1c69b3f74ac4ae35ULL+k.b);}
static int part(Key k){return mixKey(k)>>(64-7);}
struct Seen{
 vector<Key> keys;
 size_t used=0;
 bool mark(Key k){
  if(used*10>=keys.size()*8){
   vector<Key> old;old.swap(keys);
   keys.resize(max<size_t>(2048,old.size()*2));used=0;
   for(auto e:old)if(e.a||e.b)mark(e);
  }
  size_t mask=keys.size()-1,j=mixKey(k)&mask;
  while(keys[j].a||keys[j].b){
   if(keys[j]==k)return false;
   j=(j+1)&mask;
  }
  keys[j]=k;++used;return true;
 }
};
struct Totals {
 U distinct=0,moves=0,replies=0,tables=0,terminal=0,leaves=0,duplicates=0;
 void add(const Totals&t){
  distinct+=t.distinct;moves+=t.moves;replies+=t.replies;tables+=t.tables;
  terminal+=t.terminal;leaves+=t.leaves;duplicates+=t.duplicates;
 }
};
struct alignas(128) Lane{
 Seen seen;
 vector<Key> child[bins];
 vector<unsigned char> ord;
 size_t pos=0;
 Totals counts;
 int token(int proposed){
#ifdef PRODUCE
  if(proposed<0||proposed>254)throw runtime_error("bad ordinal");
  ord.push_back(proposed);return proposed;
#else
  if(pos>=ord.size())throw runtime_error("missing action");
  return ord[pos++];
#endif
 }
 static int men(const Board&b){
  int n=0;
  for(int s=20;s<=65;s+=9)for(int j=0;j<5;j++)n+=b.field[s+j]!=0;
  return n;
 }
 void table(const Board&b,int turn){
  counts.tables++;
  if(!sixProbe(Roll::fen(b).c_str(),turn))throw runtime_error("bad WDL "+Roll::fen(b));
 }
 void process(Key k){
  if(!seen.mark(k)){counts.duplicates++;return;}
  counts.distinct++;
  static const Board init("4k/5/5/5/5/K4");
  Board b=init;b.k[0]=b.k[1]=0;
  int n=0,white=0;
  for(int j=0;j<30;j++){
   int t=indexOf(j%5,j/5);
   int c=int(((j<15?k.a:k.b)>>(4*(j%15)))&15)-6;
   b.field[t]=c;
   if(c){++n;white+=c>0;if(abs(c)==king)b.k[c<0]=t;}
  }
  if(!b.k[0]||!b.k[1]||b.check(1)||!(k==b.key()))throw runtime_error("illegal entry");
  if(n<=6){table(b,1);return;}
  // Bare opposing king cannot give checkmate by legal play.
  if(white==1){if(b.check(-1))throw runtime_error("king");counts.terminal++;return;}
#ifdef PRODUCE
  int target=sourceMove(b,k);
  if(target<0){
   if(!b.each(-1,[&](int m){
    if(b.each(1,[](int){return true;}))return false;
    target=m;return true;
   })){
    if(b.check(-1)||b.each(-1,[](int){return true;}))throw runtime_error("missing "+Roll::fen(b));
    token(254);counts.terminal++;return;
   }
  }
#else
  int read=token(-1);
  if(read==254){
   if(b.check(-1)||b.each(-1,[](int){return true;}))throw runtime_error("bad stalemate");
   counts.terminal++;return;
  }
  if(read>=254)throw runtime_error("invalid witness");
#endif
  int index=-1;
  if(!b.each(-1,[&](int m){
   ++index;
#ifdef PRODUCE
   if(m!=target)return false;
   if(index>=254)throw runtime_error("range");
   token(index);
#else
   if(index!=read)return false;
#endif
   ++counts.moves;
   int post=n<=8?men(b):n;
   if(post<=6){table(b,0);return true;}
   U before=counts.replies;
   b.each(1,[&](int){
    ++counts.replies;
    if(post==7&&men(b)<=6){table(b,1);return false;}
    Key z=b.key();
    child[part(z)].push_back(z);return false;
   });
   counts.leaves+=counts.replies==before;
   return true;
  }))throw runtime_error("invalid action "+Roll::fen(b));
 }
};
Lane work[bins];
struct Incoming{vector<Key> v[bins];};
Incoming queueIn[bins];
static double elapsed(){
 using namespace chrono;
 static auto t=steady_clock::now();return duration<double>(steady_clock::now()-t).count();
}
int main(int argc,char**argv){
 if(argc!=3)return 2;
 elapsed();beginSix();
#ifdef PRODUCE
 prepareSources();
 ofstream tape(argv[2],ios::binary);
 tape.exceptions(ios::badbit|ios::failbit);
#else
 ifstream tape(argv[2],ios::binary);
 if(!tape)throw runtime_error("tape");
#endif
 ifstream roots(argv[1]);string line;int entries=0;
 while(getline(roots,line)){
  istringstream row(line);string f;int id;
  if(!(row>>id>>f))throw runtime_error("entry format");
  Board b(f);if(Roll::fen(b)!=f||b.check(1))throw runtime_error("bad root");
  Key k=b.key();queueIn[0].v[part(k)].push_back(k);entries++;
 }
 if(!roots.eof()||!entries)throw runtime_error("missing entries");
 Totals total;U todo=entries;int round=0;
 while(todo){
  ++round;
  for(auto& w:work){w.ord.clear();w.pos=0;}
#ifndef PRODUCE
  for(auto& w:work){
   uint32_t n=0;if(!tape.read((char*)&n,4)||n>todo)throw runtime_error("frame size");
   w.ord.resize(n);
   if(n&&!tape.read((char*)w.ord.data(),n))throw runtime_error("truncated");
  }
#endif
  for(int i=0;i<bins;i++){
   auto &w=work[i];
   for(int j=0;j<bins;j++){
    auto &q=queueIn[j].v[i];for(auto k:q)w.process(k);q.clear();
   }
  }
  todo=0;total={};
  for(int j=0;j<bins;j++){
   auto &w=work[j];
#ifdef PRODUCE
   uint32_t n=w.ord.size();if(n!=w.ord.size())throw runtime_error("oversize");
   tape.write((const char*)&n,4);
   if(n)tape.write((const char*)w.ord.data(),n);
#else
   if(w.pos!=w.ord.size())throw runtime_error("unused action");
#endif
   total.add(w.counts);
   for(int i=0;i<bins;i++){
    auto& dest=queueIn[j].v[i];dest.swap(w.child[i]);todo+=dest.size();
    if(round%16==0&&w.child[i].capacity()>max<size_t>(1024,dest.size()*4))vector<Key>().swap(w.child[i]);
   }
  }
  if(round%10==0||!todo)cout<<"wave "<<round<<" next "<<todo<<" visited "<<total.distinct<<" choices "<<total.moves<<" sec "<<elapsed()<<endl;
 }
#ifdef PRODUCE
 tape.close();
#else
 if(tape.get()!=EOF||!tape.eof()||tape.bad())throw runtime_error("trailing data");
#endif
 finishSix(getenv("PETTY_TABLES")?getenv("PETTY_TABLES"):"data/zero");
 cout<<"PASS roots "<<entries<<" distinct "<<total.distinct<<" choices "<<total.moves<<" replies "<<total.replies
     <<" table "<<total.tables<<" terminal "<<total.terminal<<" no_reply "<<total.leaves
     <<" duplicate "<<total.duplicates<<" CPU "<<clock()/double(CLOCKS_PER_SEC)<<" wall "<<elapsed()<<endl;
}
