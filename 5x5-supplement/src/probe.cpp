#include "common.h"
#include "tb6.h"
using namespace std;
int main(int argc,char**argv){
    init();tb::init();string f,m;int t;
    while(cin>>f>>t){Board b=Board::parse(f);cout<<f<<" "<<t<<" "<<tb::probe(b,t);
        Move ms[capacity];int n=b.legal(t,ms);
        for(int i=0;i<n;i++){auto z=b.play(t,ms[i]);int v=tb::probe(z,1-t);cout<<" "<<ms[i].str()<<"="<<(v==2?2:-v);}
        cout<<endl;
    }
}
