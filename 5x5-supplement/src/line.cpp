#include "common.h"
using namespace std;
int main(int argc,char**argv){
    if(argc<5)return 2;init();int t=atoi(argv[2]);auto b=Board::parse(argv[1]);ofstream o(argv[3],ios::binary);
    for(int i=4;i<argc;i++){
        auto m=b.move(t,argv[i]);
        if((argc-i)%2==1) Key(b).write(o,m.code());
        b=b.play(t,m);t^=1;
    }
    cout<<b.fen()<<" "<<t<<endl;
    return !o;
}
