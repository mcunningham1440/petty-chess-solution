#include "shared.h"
// Combine independently certified strategies, then walk the result to trim it.
// Ignores duplicate moves after the first. No table exits in this executable.
int main(int argc,char**argv){
    if(argc<6)return 2;
    init();int holder=stoi(argv[3]),turn=stoi(argv[2]);
    Board b=Board::parse(argv[1]);
    U count=0;
    for(int j=5;j<argc;j++)count+=filesystem::file_size(argv[j])/16;
    int bits=10;while((1ULL<<bits)<3*count)bits++;
    Shared db(bits);
    for(int j=5;j<argc;j++)db.feed(argv[j],holder);
    ofstream os(argv[4],ios::binary);
    Extract ex{holder,db,{},0,os};
    if(!ex.visit(b,turn))return 1;
    cout<<"input "<<count<<" dictionary "<<db.installed<<" output "<<os.tellp()/16<<" CPU "<<double(clock())/CLOCKS_PER_SEC<<endl;
    os.close();if(!os)return 3;
}
