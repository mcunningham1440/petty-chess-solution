#pragma once
#include "../src/common.h"
#include <sys/mman.h>
#include <sys/stat.h>
#include <fcntl.h>
#include <unistd.h>
#include <array>
#include <algorithm>
#include <cstring>

namespace tb {
using namespace la;
static_assert(F==5 && H==5);
using Byte=uint8_t;
using Id=uint32_t;
constexpr int MaxExtra=4;
// Each canonical king pair carries its own set of incoming king edges.
// Build these by *forward* geometric moves. Symmetry-fixed kings can give
// several incoming representatives for one edge, or none at all.
inline int flip[25],maps[8][25],undo[8],compose[8][8];
struct KingEdge {int from,parent,unmap;};
struct Pairs {
    int kp[25][25]{},sym[25][25]{},kw[625]{},kb[625]{},count=0;
    std::vector<KingEdge> reverse[625][2];
    void setup(int order) {
        for(int w=0;w<25;w++) for(int t=0;t<25;t++) {
            kp[w][t]=-1;
            if(w==t || (king[w]&bit(t))) continue;
            int g=0;
            for(int j=1;j<order;j++)
                if(25*maps[j][w]+maps[j][t] < 25*maps[g][w]+maps[g][t]) g=j;
            if(!g) {
                kp[w][t]=count;
                kw[count]=w;kb[count]=t;
                ++count;
            } else {
                kp[w][t]=kp[maps[g][w]][maps[g][t]];
                if(kp[w][t]<0) throw std::runtime_error("king pair");
                sym[w][t]=g;
            }
        }
        for(int i=0;i<count;i++) for(int u=0;u<2;u++) {
            int source=u?kb[i]:kw[i];
            Bits targets=king[source];
            while(targets) {
                int to=take(targets);
                int a=u?kw[i]:to,b=u?to:kb[i];
                int dest=kp[a][b],g=sym[a][b];
                if(dest>=0) reverse[dest][u].push_back({maps[g][source],i,undo[g]});
            }
        }
    }
};
inline Pairs plain,withPawns,pawnless;
inline void geometry() {
    for(int g=0;g<8;g++) for(int s=0;s<25;s++) {
        int x=file(s),y=la::rank(s);
        if(g&4) std::swap(x,y);
        maps[g][s]=square((g&1)?4-x:x,(g&2)?4-y:y);
    }
    for(int i=0;i<8;i++) for(int j=0;j<8;j++) {
        int match=-1;
        for(int k=0;k<8;k++) {
            bool ok=true;
            for(int s=0;s<25;s++) if(maps[k][s]!=maps[i][maps[j][s]]) ok=false;
            if(ok) match=k;
        }
        if(match<0) throw std::runtime_error("D4 composition");
        compose[i][j]=match;
        if(!match) undo[i]=j;
    }
    for(int i=0;i<25;i++) flip[i]=maps[2][i];
    plain.setup(1); withPawns.setup(2); pawnless.setup(8);
}
inline std::string folder;
struct Layout {
    const Pairs *pairs=nullptr;
    int n=0,pawns=0;
    int men[4]{},base[4]{},offset[4]{};
    Id stride[4]{},size=0;
    std::string name;
    const Byte *data=nullptr;

    bool decode(Id i,Board &b) const {
        i>>=1;
        int k=i%pairs->count;
        b={};
        b.k[0]=pairs->kw[k]; b.k[1]=pairs->kb[k];
        b.c[0]=bit(b.k[0]); b.c[1]=bit(b.k[1]);
        i/=pairs->count;
        int last=-1;
        for(int j=0;j<n;j++) {
            int sq=i%base[j]+offset[j];
            i/=base[j];
            if((bit(sq)&b.occ()) || (j && men[j]==men[j-1] && sq<=last)) return false;
            b.c[men[j]/5]|=bit(sq);
            b.a[men[j]%5]|=bit(sq);
            last=sq;
        }
        return true;
    }
    Id extras(const Board &b,int transform,bool reverse) const {
        Id i=0;
        for(int j=0;j<n;) {
            Bits a=b.pieces((men[j]/5)^reverse,men[j]%5);
            if(transform) {
                Bits z=0;
                while(a) z|=bit(maps[transform][take(a)]);
                a=z;
            }
            do {
                i+=stride[j]*(take(a)-offset[j]);
                ++j;
            } while(a);
        }
        return i;
    }
    Id index(const Board &b,int side,bool reverse) const {
        int w=reverse?flip[b.k[1]]:b.k[0],t=reverse?flip[b.k[0]]:b.k[1];
        int g=pairs->sym[w][t];
        if(reverse) g=compose[g][2];
        return 2*pairs->kp[w][t]+(side^reverse)+extras(b,g,reverse);
    }
    std::string path() const { return folder+"/"+name+(n<4?".v1":".v2"); }
    size_t bytes() const {return n<4?size:(size+3)/4;}
    bool load() {
        if(data) return true;
        int fd=open(path().c_str(),O_RDONLY);
        if(fd<0) return false;
        struct stat st;
        if(fstat(fd,&st) || size_t(st.st_size)!=bytes()) {close(fd);throw std::runtime_error("TB length: "+name);}
        auto v=mmap(nullptr,bytes(),PROT_READ,MAP_SHARED,fd,0);
        close(fd);
        if(v==MAP_FAILED) throw std::runtime_error("TB mapping: "+name);
        data=static_cast<const Byte*>(v);
        return true;
    }
    int get(Id i) const {
        if(n==4) return ((data[i/4]>>(2*(i%4)))&3)-1;
        int v=data[i];
        return v==255?2:v==254?0:(v&1)?1:-1;
    }
};
struct Ref {Layout *layout=nullptr;bool reverse=false;};
inline Ref byKey[65536];
inline Layout layouts[600];
inline int classes=0,loaded=0;
inline int sig(const Board &b) {
    Bits extras=b.occ()&~(bit(b.k[0])|bit(b.k[1]));
    int key=0;
    while(extras) {
        int s=take(extras);
        key=(key<<4)|(1+b.type(s)+5*int((b.c[1]>>s)&1));
    }
    return key;
}
inline void prepare() {
    if(classes) return;
    la::init();
    geometry();
    auto add=[&](auto&& self,std::vector<int> v)->void {
        std::vector<int> rev=v;
        for(auto &p:rev) p=(p+5)%10;
        std::sort(rev.begin(),rev.end());
        if(v<=rev) {
            auto &l=layouts[classes++];
            bool hasPawn=std::find_if(v.begin(),v.end(),[](int p){return p%5==P;})!=v.end();
            l.pairs=v.size()<4?&plain:hasPawn?&withPawns:&pawnless;
            l.size=2*l.pairs->count;
            l.n=int(v.size());
            l.name="K";
            for(int p:v) if(p<5) l.name+="PNBRQ"[p];
            l.name+="vK";
            for(int p:v) if(p>=5) l.name+="PNBRQ"[p-5];
            for(int j=0;j<l.n;j++) {
                l.men[j]=v[j];
                bool pawn=v[j]%5==P;
                l.pawns+=pawn;
                l.offset[j]=pawn?5:0;
                l.base[j]=pawn?15:25;
                l.stride[j]=l.size;
                l.size*=l.base[j];
            }
            auto insert=[&](std::vector<int> a,bool reverse) {
                do {
                    int key=0;
                    for(int p:a) key=(key<<4)|(p+1);
                    byKey[key]={&l,reverse};
                } while(std::next_permutation(a.begin(),a.end()));
            };
            insert(v,false);
            if(v!=rev) insert(rev,true);
        }
        if(v.size()<MaxExtra)
            for(int p=v.empty()?0:v.back();p<10;p++) {
                v.push_back(p); self(self,v); v.pop_back();
            }
    };
    add(add,{});
}
inline int init(const std::string &dir="") {
    prepare();
    if(doubles || passant || box) throw std::runtime_error("TB requires 5x5 single-step open promotion");
    auto envdir=getenv("TB_DIR");
    folder=dir.empty()?(envdir?envdir:"tb/data"):dir;
    loaded=0;
    for(int j=0;j<classes;j++) loaded+=layouts[j].load();
    return loaded;
}
inline int probe(const Board &b,int side) {
    if(pop(b.occ())>6 || b.ep) return 2;
    Ref r=byKey[sig(b)];
    auto l=r.layout;
    if(!l || !l->data) return 2;
    return l->get(l->index(b,side,r.reverse));
}
inline int move(const Board &b,int side) {
    if(pop(b.occ())>6) return 0;
    Move m[capacity];
    int n=b.legal(side,m),best=INT_MAX,code=0;
    for(int i=0;i<n;i++) {
        Board z=b.play(side,m[i]);
        auto r=byKey[sig(z)];
        auto l=r.layout;
        if(!l || !l->data) continue;
        Id id=l->index(z,1-side,r.reverse);
        int score=l->get(id);
        if(score>0) continue;
        int cost;
        if(score<0) {
            // Minimize moves until mate or a forced material change.
            if(l->n<4) cost=int(l->data[id]);
            else {
                Move replies[capacity];
                cost=z.legal(1-side,replies);
            }
            if(pop(z.occ())==pop(b.occ()) && m[i].as==m[i].piece) cost+=300;
        } else {
            Move replies[capacity];
            int count=z.legal(1-side,replies);
            cost=1000+count*10+pop(z.occ());
        }
        if(cost<best) {best=cost;code=m[i].code();}
    }
    return code;
}
}
