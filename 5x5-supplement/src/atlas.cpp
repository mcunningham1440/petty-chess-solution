// Run a greatest-fixed-point calculation over Black's opening positions.
// All exits outside the finite arena must already have a witness in db.
#include "shared.h"
struct Arc { Move m; vector<int> edges; };
struct Node { Board b; vector<Arc> actions; int chosen=0; };
Shared *db;
unordered_map<Key,int,Hash> ids;
vector<Node> nodes;
int add(const Board& b) {
    int n=nodes.size();
    auto r=ids.emplace(Key(b),n);
    if(r.second)nodes.push_back({b});
    return r.first->second;
}
bool hold(const Board &b){
    if(db->get(Key(b))>=0 || pop(b.c[0])==1)return true;
#ifdef FULL6
    auto w=tb::probe(b,1);
    if(w!=2&&w>=0)return true;
#endif
    return false;
}
int close_arena(const string &file) {
    nodes.clear();ids.clear();int actions=0;
    ifstream input(file);string fen;
    while(input>>fen)add(Board::parse(fen));
    for(Node &node:nodes) {
        Board b=node.b;
        if(hold(b)){node.chosen=-1;continue;}
        Move ms[capacity];int n=b.legal(1,ms);
        if(!n&&!b.check(1)){node.chosen=-1;continue;}
        for(int j=0;j<n;j++){
            auto x=b.play(1,ms[j]);
            Move rs[capacity];int r=x.legal(0,rs);
            bool ok=true;
            Arc a{ms[j]};
            if(pop(x.c[0])>1 && db->get(Key(x,false))<0)for(int i=0;i<r;i++){
                auto y=x.play(0,rs[i]);Key k(y);
                if(hold(y)||(!y.any(1)&&!y.check(1)))continue;
                auto it=ids.find(k);
                if(it==ids.end()){ok=false;break;}
                a.edges.push_back(it->second);
            }
            if(ok) {node.actions.push_back(std::move(a));actions++;}
        }
        stable_sort(node.actions.begin(),node.actions.end(),[](const Arc &a,const Arc &b){return a.edges.size()<b.edges.size();});
    }
    bool change=true;
    auto dead=[](const Node& n){return n.chosen==int(n.actions.size());};
    while(change){
        change=false;
        for(auto &n:nodes){
            if(n.chosen<0)continue;
            while(!dead(n)){
                bool ok=true;
                for(int x:n.actions[n.chosen].edges)if(dead(nodes[x])){ok=false;break;}
                if(ok)break;
                n.chosen++;change=true;
            }
        }
    }
    int gained=0,lost=0;
    ofstream report(file+".new");
    for(auto &n:nodes)if(dead(n))lost++;else if(n.chosen>=0){
        auto m=n.actions[n.chosen].m;
        db->add(Key(n.b),m.code());
        db->add(Key(n.b.play(1,m),false),0);
        report<<n.b.fen()<<" "<<m.str()<<"\n";gained++;
    }
    cout<<"arena "<<nodes.size()<<" arcs "<<actions<<" gained "<<gained<<" remaining "<<lost<<endl;
    return gained;
}
#ifndef FRONT_LIB
int main(int argc,char**argv) {
    init();Shared dt(32);db=&dt;
    unordered_set<string> loaded;
    for(string op,file;cin>>op>>file;){
        if(op=="load"){
            vector<string> files;
            ifstream in(file);string f;
            while(in>>f)if(loaded.insert(f).second)files.push_back(f);
            atomic<int> next{0};vector<thread> pool;
            for(int i=0;i<18;i++)pool.emplace_back([&]{
                while(true){
                    int j=next++;if(j>=files.size())break;
                    ifstream stream(files[j],ios::binary);
                    Key k;
                    while(stream.read((char*)&k,16)){
                        int code=k.y>>50;k.y&=low;
                        if(dt.add(k,code)){
                            Board b=k.board();
                            dt.add(Key(b.play(1,decode(b,code)),false),0);
                        }
                    }
                    if(!stream.eof()||stream.gcount())abort();
                }
            });
            for(auto&t:pool)t.join();
            cout<<"files "<<files.size()<<endl;
        }else if(op=="close")close_arena(file);
        else if(op=="known"){
            ofstream out(file+".known");
            ifstream in(file);
            for(string s;in>>s;)if(dt.get(Key(Board::parse(s)))>=0)out<<s<<"\n";
        }else if(op=="export"){
            string fen;cin>>fen;
            ofstream out(file,ios::binary);
            Extract ex{1,dt,{},0,out};
            bool ok=ex.visit(Board::parse(fen),1);
            cout<<"export "<<file<<" ok "<<ok<<" decisions "<<out.tellp()/16<<endl;
        }else if(op=="quit")break;
        else abort();
        cout<<op<<" "<<file<<" cpu "<<double(clock())/CLOCKS_PER_SEC<<" db "<<dt.installed.load()<<endl;
    }
}
#endif
