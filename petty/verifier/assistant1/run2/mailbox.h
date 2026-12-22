// Independent Petty 5x6 interpreter. No includes from the project.
// Read finite White tail witnesses as hints, require legal White decisions,
// follow every Black move, and directly solve the last few pairs.
#include <algorithm>
#include <array>
#include <chrono>
#include <cstdint>
#include <fstream>
#include <iostream>
#include <stdexcept>
#include <string>
#include <unordered_map>
#include <vector>
using namespace std;
using U=uint64_t;
constexpr int pawn=1,knight=2,bishop=3,rook=4,queen=5,king=6,edge=127;
constexpr int jump[]={19,17,11,7,-7,-11,-17,-19};
constexpr int rays[]={1,9,-1,-9,8,10,-8,-10};
const string names=".pnbrqk";
static int indexOf(int x,int y){return 20+9*y+x;}
static int square(const string& m,int offset){
    int x=m[offset]-'a',y=m[offset+1]-'1';
    if(x<0||x>4||y<0||y>5)throw runtime_error("invalid square");
    return indexOf(x,y);
}
static int number(int s){return (s/9-2)*5+s%9-2;}
static int encode(int s,int t,int promote){
    return (number(s)*30+number(t))*8+promote;
}
static int code(const string& m){
    if(m.size()!=4&&m.size()!=5)throw runtime_error("move length");
    int p=m.size()==4?0:int(names.find(m[4]));
    if(m.size()==5&&!(p>=knight&&p<=queen))throw runtime_error("promotion");
    return encode(square(m,0),square(m,2),p);
}
static string describe(int m){
    string s;
    for(int i:{m/8/30,m/8%30}){
        s+=char('a'+i%5);s+=char('1'+i/5);
    }
    if(m%8)s+=names[m%8];
    return s;
}
struct Key{
    U a=0,b=0;
    bool operator==(const Key&)const=default;
};
struct Digest{
    size_t operator()(const Key& k)const{
        U h=k.a*0x8b9eacb29c229bc7ULL+k.b*0x85ebca6bd168aaadULL;
        return h^(h>>32);
    }
};
struct Board{
    signed char field[90];
    int k[2]{};
    explicit Board(const string& fen){
        fill(begin(field),end(field),edge);
        int x=0,y=5;
        for(auto c:fen){
            if(c=='/'){
                if(x!=5||!y)throw runtime_error("rank");
                x=0;y--;continue;
            }
            int n=1,p=0;
            if(c>='1'&&c<='5')n=c-'0';
            else{
                int sign=c>='a'?-1:1;
                int piece=int(names.find(sign>0?c+32:c));
                if(piece<1||piece>6)throw runtime_error("piece");
                p=piece*sign;
                if(piece==king){
                    if(k[p<0])throw runtime_error("king");
                    k[p<0]=indexOf(x,y);
                }
                if(piece==pawn&&(y==0||y==5))throw runtime_error("unpromoted pawn");
            }
            if(x+n>5)throw runtime_error("length");
            while(n--)field[indexOf(x++,y)]=p;
        }
        if(x!=5||y||!k[0]||!k[1])throw runtime_error("placement");
    }
    Key key()const{
        Key o;int i=0;
        for(int s=20;s<=65;s+=9)for(int x=s;x<s+5;x++,i++){
            (i<15?o.a:o.b)|=U(field[x]+6)<<(4*(i%15));
        }
        return o;
    }
    bool check(int side)const{
        int s=k[side<0];
        if(field[s+side*9+1]==-side*pawn||field[s+side*9-1]==-side*pawn)return true;
        for(int step:jump)if(field[s+step]==-side*knight)return true;
        for(int i=0;i<8;i++){
            int step=rays[i],t=s+step;
            if(field[t]==-side*king)return true;
            while(!field[t])t+=step;
            if(field[t]==-side*queen||field[t]==-side*(i<4?rook:bishop))return true;
        }
        return false;
    }
    template<class F> bool each(int side,F&& callback){
        // Return true on the first legal move whose callback accepts it.
        for(int row=20;row<=65;row+=9)for(int s=row;s<row+5;s++){
            int man=field[s],p=side*man;
            if(man==edge||p<=0)continue;
            auto tryMove=[&](int t,int promote=0){
                int captured=field[t];
                if(captured==edge||side*captured>0)return false;
                if(captured==-side*king)throw runtime_error("king capture");
                field[s]=0;field[t]=promote?side*promote:man;
                if(p==king)k[side<0]=t;
                bool halt=!check(side)&&callback(encode(s,t,promote));
                if(p==king)k[side<0]=s;
                field[t]=captured;field[s]=man;
                return halt;
            };
            if(p==pawn){
                for(int delta=-1;delta<=1;delta++){
                    int t=s+side*9+delta;
                    if(field[t]==edge||(delta?side*field[t]>=0:field[t]!=0))continue;
                    if(t<25||t>=65){
                        for(int a:{queen,rook,bishop,knight})if(tryMove(t,a))return true;
                    }else if(tryMove(t))return true;
                }
            }else if(p==knight){
                for(int d:jump)if(tryMove(s+d))return true;
            }else{
                for(int i=p==bishop?4:0;i<(p==rook?4:8);i++){
                    for(int t=s+rays[i];;t+=rays[i]){
                        if(tryMove(t))return true;
                        if(p==king||field[t])break;
                    }
                }
            }
        }
        return false;
    }
};
