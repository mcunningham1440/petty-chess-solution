// For each one-ply exception, test whether the defender can safely exhaust
// the remaining 99 reversible plies. No builder distance or engine is used.
#define SUBCHECK
#include "closure.cpp"
struct Row{unsigned id,offset,count;};
struct Block{vector<Row> positive,negative;vector<unsigned> children;};
void verify(const Table& t,const vector<unsigned>& issues){
 const auto& l=t.l;
 constexpr unsigned chunk=65536;
 vector<Block> graph((l.size+chunk-1)/chunk);
 vector<unsigned char> d(l.size,100); // 100 also represents all larger distances
 unsigned long long resolved=0,considered=0,arcs=0;
 #pragma omp parallel for schedule(dynamic) reduction(+:considered,arcs)
 for(int k=0;k<int(graph.size());k++){
  auto &g=graph[k];
  for(unsigned i=k*chunk;i<min(l.size,(k+1)*chunk);i+=2){
   BitsBoard b;
   if(!l.decode(i,b))continue;
   Board m=mailbox(b);
   for(int u=0;u<2;u++){
    int side=u?-1:1,v=readvalue(t,i+u);
    if(!v||m.check(-side))continue;
    if(abs(v)!=1)throw runtime_error("label");
    considered++;
    unsigned base=g.children.size();bool any=false,done=false;
    m.each(side,[&](int a){
     any=true;
     auto y=nextpos(t,b,u,a);
     bool adverse=v>0?y.value<0:y.value>0;
     if(adverse&&!y.reset)g.children.push_back(y.slot);
     // The attacker can choose a losing reset for the defender.
     // The defender can choose an exit back into the certified set.
     done=v>0?(adverse&&y.reset):!adverse;
     return done;
    });
    if(!any){
     if(v!=-1||!m.check(side))throw runtime_error("mate");
     d[i+u]=0;
    }else if(done||g.children.size()==base){
     if((v>0)==done)d[i+u]=1;
     g.children.resize(base);
    }else{
     unsigned n=g.children.size()-base; arcs+=n;
     (v>0?g.positive:g.negative).push_back({i+unsigned(u),base,n});
    }
   }
  }
 }
 // All arcs alternate signs. The barrier at each sign change makes the
 // child's byte stable. A value equal to r cannot propagate until r+1.
 for(int r=1;r<=99;r++){
  for(int pos=1;pos>=0;pos--){
   #pragma omp parallel for schedule(dynamic,4) reduction(+:resolved)
   for(int k=0;k<int(graph.size());k++){
    Block& g=graph[k];
    auto& list=pos?g.positive:g.negative;
    size_t write=0;
    for(auto row:list){
     bool lose=!pos;
     for(unsigned j=row.offset;j<row.offset+row.count;j++){
      if((d[g.children[j]]<r)==bool(pos)){lose=pos;break;}
     }
     if(lose){d[row.id]=r;resolved++;}
     else list[write++]=row;
    }
    list.resize(write);
   }
  }
 }
 unsigned long long quiet=0,defenses=0;
 for(unsigned i:issues){
  BitsBoard b;
  if(!l.decode(i,b))throw runtime_error("bad clock id");
  Board m=mailbox(b);int x=readvalue(t,i),u=i%2;
  bool good=false,ordinary=false,threat=false;
  m.each(u?-1:1,[&](int a){
   auto y=nextpos(t,b,u,a);
   if(x<=0&&y.value<0){
    if(y.reset||d[y.slot]<100)throw runtime_error("uncovered attack "+b.fen()+" "+describe(a));
    threat=true;quiet++;
   }
   ordinary|=y.value<=0;
   good|=y.value<=0||(!y.reset&&d[y.slot]>=100);
   return false;
  });
  if(x>=0&&!good)throw runtime_error("no defense "+b.fen());
  if(x>=0&&!ordinary)defenses++;
  else if(!threat)throw runtime_error("unneeded exception");
 }
 cout<<"PASS "<<l.name<<" "<<issues.size()<<" "<<quiet<<" "<<defenses<<" "<<considered<<" "<<arcs<<" "<<resolved<<" "<<fixed<<setprecision(1)<<omp_get_wtime()<<endl;
}
int main(int argc,char**argv){
 if(argc!=3)return 2;
 loadall(4,argv[1]);
 string dir=argv[2];
 ifstream census(dir+"/counts");
 unsigned long long total=0,legal=0,edges=0;
 for(auto& p:group){
  string name;double stamp;
  unsigned long long n,e,w,l,f,g;
  if(!(census>>name>>n>>e>>w>>l>>f>>g>>stamp)||name!=p->l.name)throw runtime_error("incomplete census "+p->l.name);
  legal+=n;edges+=e;
  if(!f&&!g)continue;
  ifstream file(dir+"/"+name+".clock");
  vector<unsigned> issues;
  unsigned i;
  while(file>>i){
   if(i>=p->l.size||(!issues.empty()&&i<=issues.back()))throw runtime_error("order");
   issues.push_back(i);
  }
  if(issues.size()!=f+g)throw runtime_error("count");
  verify(*p,issues);
  total+=issues.size();
 }
 if(group.size()!=511||legal!=26697915890ULL)throw runtime_error("census");
 cout<<"PASS safety "<<group.size()<<" classes "<<legal<<" legal "<<edges<<" replies "<<total<<" clock cases"<<endl;
}
