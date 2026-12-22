// Encode each first visit by its zero-based index in sorted legal moves.
// Reconstruct an ordinary 16-byte certificate for the separate full replay.
#define main full_checker_main
#include "check.cpp"
#undef main
template<int W> void convert(char** argv) {
    Rules<W> r;
    int holder=number(argv[3]); demand(holder<2,"holder");
    Board root=r.parse(argv[2],0);
    bool pack=string(argv[4])=="pack";
    demand(pack||string(argv[4])=="unpack","operation");
    Dictionary d;
    ifstream bytes;
    if(pack) d.load(7,argv,false);
    else {
        bytes.open(argv[6],ios::binary);
        demand(bool(bytes),"reading strategy");
        d.total=filesystem::file_size(argv[6]);
        demand(d.total<=500000000,"input too large");
        d.table.resize(d.total+d.total/3+17);
    }
    ofstream out(argv[5],ios::binary);
    demand(bool(out),"opening output");
    vector<Board> todo;
    struct Choice {int code; Board next;};
    vector<Choice> legal;
    auto generate=[&](const Board &b,int side){
        legal.clear();
        r.legal(b,side,-1,[&](int m,const Board &z,bool){
            legal.push_back({m,z}); return false;
        });
        sort(legal.begin(),legal.end(),[](const Choice &a,const Choice &b){return a.code<b.code;});
    };
    Word replies=0,n=0;
    auto all=[&](Board b){
        if(b.count[1-holder]==1) return;
        generate(b,1-holder);
        replies+=legal.size();
        for(auto it=legal.rbegin();it!=legal.rend();++it)todo.push_back(it->next);
    };
    if(holder==0) todo.push_back(root);
    else all(root);
    while(!todo.empty()){
        Board b=todo.back(); todo.pop_back();
        if(b.count[1-holder]==1) continue;
        Slot *s=d.lookup(b.first(),b.b);
        if(s->a&DONE)continue;
        generate(b,holder);
        if(legal.empty()){
            if(r.check(b,holder))throw runtime_error("holder mated at "+r.fen(b));
            continue;
        }
        if(++n>d.total) throw runtime_error("proof incomplete");
        int index=0;
        if(pack){
            if(!s->a) throw runtime_error("missing "+r.fen(b));
            while(index<int(legal.size()) && legal[index].code!=s->move())++index;
            if(index>255||index==int(legal.size()))throw runtime_error("unencodable choice");
            out.put(char(index));
        }else{
            index=bytes.get();
            if(index<0||index>=int(legal.size()))throw runtime_error("invalid choice at "+r.fen(b));
            *s={b.first(),b.b|(Word(legal[index].code)<<50)};
            out.write(reinterpret_cast<const char*>(s),sizeof(*s));
        }
        s->a|=DONE;
        all(legal[index].next);
    }
    out.close();
    demand(bool(out)&&n==d.total,"output error or extraneous decisions");
    cout<<argv[4]<<" "<<argv[6]<<" decisions "<<n<<" opponent_replies "<<replies<<" cpu_s "<<double(clock())/CLOCKS_PER_SEC<<endl;
}
int main(int argc,char**argv){
    try{
        demand(argc==7,"pack WIDTH PLACEMENT HOLDER pack|unpack OUTPUT INPUT");
        int w=number(argv[1]);demand(w==4||w==5,"width");
        if(w==4)convert<4>(argv);else convert<5>(argv);
    }catch(const exception &e){cerr<<"FAIL "<<e.what()<<endl;return 1;}
}
