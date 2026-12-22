// Regenerate a move and all replies with the separate bitboard engine.
#include "../../src/chess.h"
#include <iostream>
using namespace la;
using namespace std;
int main(){
 init();string f,u;
 while(cin>>f>>u){
  Board b=Board::parse(f);if(b.fen()!=f||b.check(W))return 1;
  Move ms[capacity];int n=b.legal(B,ms);int found=0;
  for(int i=0;i<n;i++)if(ms[i].str()==u){
   auto z=b.play(B,ms[i]);found++;
   Move ws[capacity];int k=z.legal(W,ws);
   cout<<f<<" "<<u<<" "<<z.fen()<<" "<<k<<"\n";
   for(int j=0;j<k;j++)cout<<f<<" "<<ws[j].str()<<" "<<z.play(W,ws[j]).fen()<<"\n";
  }
  if(found!=1)return 2;
 }
 if(!cin.eof())return 3;
}
