// Independently regenerate all opening moves through White move two.
#include "../../src/chess.h"
using namespace la;
using namespace std;
void walk(Board b,int d,string path){
 if(d==3)return;
 Move ms[capacity];int n=b.legal(d%2,ms);
 for(int i=0;i<n;i++){
  auto child=b.play(d%2,ms[i]);auto p=path+ms[i].str()+" ";
  cout<<p<<child.fen()<<"\n";
  walk(child,d+1,p);
 }
}
int main(int argc,char**argv){
 init();if(argc!=2)return 1;
 walk(Board::parse(argv[1]),0,"");
}
