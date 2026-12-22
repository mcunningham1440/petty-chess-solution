#define BATCH_TB
#include "expand.cpp"
int main(int argc,char**argv){
    init();tb::init();int u=1;
    Shared pol(env("POLBITS",25)),seen(env("SEENBITS",27));
    for(int i=2;i<argc;i++)pol.feed(argv[i],u);
    ofstream out(argv[1],ios::binary);
    Expand e{pol,u,env("MODE",2),U(env("MAXROWS",45000000)),0,0,0,0,0,seconds(),out,seen};
    for(string f;cin>>f;){
        auto b=Board::parse(f);
        if(pop(b.occ())>6||seen.get(Key(b))>=0)continue;
        int v=tb::probe(b,1);
        if(v==2||v<0)continue;
        cout<<"root "<<f<<endl;
        e.go(b,1);
    }
    out.close();return !out;
}
