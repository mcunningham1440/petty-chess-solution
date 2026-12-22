// Independent verifier for board-only strategies on 4x5 and 5x5.
// There are no solver headers. Moves are regenerated with coordinate rays,
// including found checks by testing the entire position AFTER each move.
// See BABY.md and JACOBS.md for the file format and the invariant maintained in replay.
#include <algorithm>
#include <array>
#include <bit>
#include <chrono>
#include <cstdint>
#include <ctime>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <limits>
#include <stdexcept>
#include <string>
#include <vector>

using namespace std;
using Word = uint64_t;
using Byte = uint8_t;
constexpr int P=1, N=2, B=3, R=4, Q=5, K=6;
constexpr Word EP=Word{1}<<50, LOW=EP-1, POSITION=(EP<<5)-1;
constexpr Word ACTIVE=Word{1}<<62, DONE=Word{1}<<63;
constexpr char symbols[]=".PNBRQK..pnbrqk";

void demand(bool test, const string &msg) {
    if(!test) throw runtime_error(msg);
}
int number(const char *s) {
    size_t end;
    int n=stoi(s,&end);
    demand(!s[end] && n>=0,"invalid argument");
    return n;
}
struct Slot {
    Word a=0,b=0;
    int move() const { return int(b>>50); }
};
static_assert(sizeof(Slot)==16);

// The bit planes serve only as exact keys. Legality uses a separate mailbox.
struct Board {
    Word a=0,b=0;
    Byte cell[25]{}, king[2]{}, count[2]{}, ep=0;
    void put(int square, int piece) {
        // Remove any old occupant from the counts, then form the four
        // replacement bits by XORing the difference of the old and new codes.
        int old=cell[square];
        if(old) --count[old>>3];
        if(piece) {
            ++count[piece>>3];
            if((piece&7)==K) king[piece>>3]=square;
        }
        cell[square]=piece;
        int delta=old^piece;
        Word bit=Word{1}<<square;
        if(delta&1) a^=bit;
        if(delta&2) a^=bit<<25;
        if(delta&4) b^=bit;
        if((old>0 && old<8)!=(piece>0 && piece<8)) b^=bit<<25;
    }
    Word first() const { return a | (Word(ep)<<50); }
};

template<int W> struct Rules {
    static constexpr int S=W*5;
    struct Ray { int n=0; Byte dest[4]{}; };
    struct Geometry { Ray ray[8]; int n=0; Byte jumps[8]{}; } geo[S];
    static constexpr int dx[8]={1,-1,0,0,1,1,-1,-1};
    static constexpr int dy[8]={0,0,1,-1,1,-1,1,-1};
    static int xy(int x,int y) {
        return x>=0 && x<W && y>=0 && y<5 ? y*W+x : -1;
    }
    static string square(int s) {
        return string(1,'a'+s%W)+char('1'+s/W);
    }
    static string uci(const Board &b,int move) {
        int from=move>>9, to=(move>>3)&31;
        string s=square(from)+square(to);
        int p=(move&7)+1;
        if((b.cell[from]&7)!=p) s+=symbols[8+p];
        return s;
    }
    Rules() {
        for(int s=0;s<S;s++) {
            auto &g=geo[s];
            for(int d=0;d<8;d++) {
                auto &r=g.ray[d];
                for(int i=1;;i++) {
                    int t=xy(s%W+dx[d]*i,s/W+dy[d]*i);
                    if(t<0) break;
                    r.dest[r.n++]=t;
                }
            }
            for(int t=0;t<S;t++)
                if(abs((t%W-s%W)*(t/W-s/W))==2)
                    g.jumps[g.n++]=t;
        }
    }
    bool check(const Board &b,int side) const {
        const auto &g=geo[b.king[side]];
        int enemy=8*(1-side);
        for(int j=0;j<g.n;j++)
            if(b.cell[g.jumps[j]]==enemy+N) return true;
        for(int d=0;d<8;d++) {
            const auto &r=g.ray[d];
            for(int j=0;j<r.n;j++) {
                int v=b.cell[r.dest[j]];
                if(!v) continue;
                if(v==enemy+Q || v==enemy+(d<4?R:B)) return true;
                if(j==0 && (v==enemy+K ||
                    (v==enemy+P && d>=4 && dy[d]==(side?-1:1)))) return true;
                break;
            }
        }
        return false;
    }
    static bool adjacentPawn(const Board &b,int at,int side) {
        int p=8*side+P;
        return (at%W>0 && b.cell[at-1]==p) ||
               (at%W<W-1 && b.cell[at+1]==p);
    }
    Board parse(const string &s,int side) const {
        int x=0,y=4, kings[2]{};
        Board b;
        auto sep=s.find('+');
        for(char c:s.substr(0,sep)) {
            if(c=='/') {
                demand(x==W && y>0,"malformed rank");
                x=0; --y;
            } else if(c>='1' && c<='5') {
                x+=c-'0';
                demand(x<=W,"rank too wide");
            } else {
                auto v=string(symbols).find(c);
                demand(v!=string::npos && v!=0 && x<W,"malformed square");
                if((v&7)==P) demand(y!=0 && y!=4,"pawn on end rank");
                if((v&7)==K) ++kings[v>>3];
                b.put(y*W+x++,int(v));
            }
        }
        demand(y==0 && x==W && kings[0]==1 && kings[1]==1,"malformed placement");
        demand(!check(b,1-side),"side just moved is in check");
        if(sep!=string::npos) {
            demand(W==4 && sep+3==s.size() && s[sep+2]=='3',"malformed EP");
            int t=xy(s[sep+1]-'a',2);
            int step=side?-W:W;
            demand(t>=0 && !b.cell[t] && !b.cell[t+step] &&
                b.cell[t-step]==P+8*(1-side) && adjacentPawn(b,t-step,side),
                "inconsistent EP target");
            b.ep=t;
        }
        return b;
    }
    static string fen(const Board &b) {
        string s;
        for(int y=4;y>=0;y--) {
            int gaps=0;
            for(int x=0;x<W;x++) {
                int p=b.cell[y*W+x];
                if(!p) { ++gaps; continue; }
                if(gaps) s+=char('0'+gaps);
                gaps=0;
                s+=symbols[p];
            }
            if(gaps) s+=char('0'+gaps);
            if(y) s+='/';
        }
        if(b.ep) s+="+"+square(b.ep);
        return s;
    }

    // With a filter, test one specific decision. Returning true from emit()
    // aborts enumeration, e.g. to find whether any move is legal.
    template<class F>
    bool legal(const Board &b,int side,int filter,F emit) const {
        int start=filter<0?0:filter>>9, end=filter<0?S:min(S,start+1);
        for(int s=start;s<end;s++) {
            int man=b.cell[s];
            if(!man || (man>>3)!=side) continue;
            int type=man&7;
            auto send=[&](int t,int result,int remove=-1,int jumped=0) {
                int code=(s<<9)|(t<<3)|(result-1);
                if(filter>=0 && filter!=code) return false;
                Board z=b;
                z.put(s,0);
                if(remove>=0) z.put(remove,0);
                z.put(t,result+8*side);
                z.ep=jumped && adjacentPawn(z,t,1-side) ? jumped : 0;
                return !check(z,side) && emit(code,z,type!=P && !b.cell[t]);
            };
            if(type==P) {
                int step=side?-W:W, t=s+step;
                auto pawn=[&](int dest) {
                    if(dest/W!=0 && dest/W!=4) return send(dest,P);
                    for(int r=N;r<=Q;r++) if(send(dest,r)) return true;
                    return false;
                };
                if(!b.cell[t]) {
                    if(pawn(t)) return true;
                    if(W==4 && s/W==(side?3:1) && !b.cell[t+step]
                       && send(t+step,P,-1,t)) return true;
                }
                for(int diff:{-1,1}) {
                    if(s%W+diff<0 || s%W+diff>=W) continue;
                    int target=t+diff, other=b.cell[target];
                    if(other && (other>>3)!=side && (other&7)!=K) {
                        if(pawn(target)) return true;
                    } else if(W==4 && b.ep && target==b.ep &&
                              send(target,P,target-step)) return true;
                }
                continue;
            }
            const auto &g=geo[s];
            if(type==N) {
                for(int j=0;j<g.n;j++) {
                    int t=g.jumps[j],other=b.cell[t];
                    if(other && ((other>>3)==side || (other&7)==K)) continue;
                    if(send(t,N)) return true;
                }
                continue;
            }
            for(int d=(type==B?4:0);d<(type==R?4:8);d++) {
                const auto &r=g.ray[d];
                for(int j=0;j<r.n;j++) {
                    int t=r.dest[j], other=b.cell[t];
                    if(other && ((other>>3)==side || (other&7)==K)) break;
                    if(send(t,type)) return true;
                    if(other || type==K) break;
                }
            }
        }
        return false;
    }
    Word count(const Board &b,int side,int depth) const {
        if(!depth) return 1;
        Word n=0;
        legal(b,side,-1,[&](int,const Board &child,bool){
            Word c=depth==1?1:count(child,1-side,depth-1);
            if(c>numeric_limits<Word>::max()-n) throw runtime_error("perft overflow");
            n+=c;
            return false;
        });
        return n;
    }
    void perft(Board b,int side,int depth,int argc,char **argv) const {
        demand(depth<=20,"perft depth too large");
        for(int i=6;i<argc;i++) {
            Board next;
            bool ok=legal(b,side,-1,[&](int move,const Board &child,bool){
                if(uci(b,move)!=argv[i]) return false;
                next=child;
                return true;
            });
            demand(ok,"illegal perft prefix move "+string(argv[i]));
            b=next;
            side=1-side;
        }
        cout<<fen(b)<<" "<<side<<"\n";
        if(!depth) {cout<<"0 1\n"; return;}
        for(int d=1;d<=depth;d++) cout<<d<<" "<<count(b,side,d)<<"\n";
        legal(b,side,-1,[&](int move,const Board &child,bool){
            cout<<uci(b,move)<<" "<<fen(child)<<" "<<count(child,1-side,depth-1)<<"\n";
            return false;
        });
    }
};

// Full-key linear probing. Hash collisions can only increase lookup time.
// Reserve low-word bits 55..61 for quiet-prefix length, 62..63 for DFS color.
struct Dictionary {
    vector<Slot> table;
    vector<uint32_t> heights;
    Word total=0,unique=0,conflicts=0;
    Slot *lookup(Word a,Word b) {
        Word h=(a*0xd6e8feb86659fd93ULL) ^ (b*0x9e3779b97f4a7c15ULL);
        h^=h>>32; h*=0xbf58476d1ce4e5b9ULL; h^=h>>31;
        size_t i=size_t((__uint128_t(h)*table.size())>>64);
        for(;;) {
            Slot &t=table[i];
            if(!t.a || ((t.a&POSITION)==a && (t.b&LOW)==b)) return &t;
            if(++i==table.size()) i=0;
        }
    }
    void load(int argc,char **argv,bool win) {
        static_assert(endian::native==endian::little);
        for(int file=6;file<argc;file++) {
            auto bytes=filesystem::file_size(argv[file]);
            demand(bytes%16==0,"partial record in "+string(argv[file]));
            total+=bytes/16;
        }
        table.resize(total+total/3+17);
        if(win) heights.resize(table.size());
        vector<Slot> buf(65536);
        Word n=0;
        for(int file=6;file<argc;file++) {
            ifstream in(argv[file],ios::binary);
            demand(in.good(),"cannot open "+string(argv[file]));
            while(in) {
                in.read(reinterpret_cast<char*>(buf.data()),sizeof(Slot)*buf.size());
                if(in.bad() || in.gcount()%16) throw runtime_error("read error");
                for(int j=0;j<in.gcount()/16;j++) {
                    auto t=buf[j];
                    if(++n>total || !t.a || (t.a&~POSITION)) throw runtime_error("malformed record");
                    auto *r=lookup(t.a,t.b&LOW);
                    if(!r->a) { *r=t; ++unique; }
                    else if(t.b!=r->b) ++conflicts;
                }
            }
        }
        demand(total==n,"input lengths changed");
        cout<<"records "<<total<<" unique "<<unique<<" conflicting_duplicates "<<conflicts
            <<" dictionary_bytes "<<table.size()*sizeof(Slot)+heights.size()*sizeof(uint32_t)<<endl;
    }
};

// Height includes the mating ply. Quiet prefix excludes the mating ply:
// exactly 100 reversible plies ending in mate are allowed by mate precedence.
struct Score {
    uint32_t height=0;
    unsigned prefix=0;
};
struct Child {
    Board b;
    int reply;
    bool quiet;
};
struct Frame {
    Slot *at;
    size_t base;
    int from_parent;
    bool incoming_quiet, chosen_quiet;
    Score best{};
};
template<int W> struct Proof {
    Rules<W> rules;
    Dictionary dict;
    vector<Child> pending;
    vector<Frame> stack;
    Score result;
    int holder;
    bool win;
    Word visited=0, replies=0, mates=0, draws=0, bare=0, repeats=0, back=0;
    Word peak=0,quiet_max=0;
    struct PawnStats {
        Word doubles=0, ep=0, promotions=0;
        void note(const Board &b,int code) {
            int from=code>>9, to=(code>>3)&31;
            if((b.cell[from]&7)!=P) return;
            if(abs(to-from)==2*W) ++doubles;
            if(b.ep && to==b.ep) ++ep;
            if((code&7)!=P-1) ++promotions;
        }
    } chosen_pawns, reply_pawns;

    Score prepend(Score child,bool quiet) {
        if(!win) return {};
        if(child.height==numeric_limits<uint32_t>::max()) throw runtime_error("height overflow");
        unsigned q=quiet && child.height?child.prefix+1:0;
        if(q>=100) throw runtime_error("100 reversible nonmating plies");
        quiet_max=max(quiet_max,Word(q));
        return {child.height+1,q};
    }
    // Accept a child of the current opponent turn, or finish the root.
    void accept(Score score,bool incoming_quiet) {
        if(stack.empty()) { result=score; return; }
        Score branch=prepend(score,incoming_quiet);
        auto &best=stack.back().best;
        best.height=max(best.height,branch.height);
        best.prefix=max(best.prefix,branch.prefix);
    }
    void expand(const Board &enemy_turn,Slot *entry,int from_parent,
                bool incoming_quiet,bool chosen_quiet) {
        stack.push_back({entry,pending.size(),from_parent,incoming_quiet,chosen_quiet});
        peak=max(peak,Word(stack.size()));
        if(!win && enemy_turn.count[1-holder]==1) { ++bare; return; }
        rules.legal(enemy_turn,1-holder,-1,[&](int m,const Board &b,bool quiet){
            reply_pawns.note(enemy_turn,m);
            pending.push_back({b,m,quiet});
            ++replies;
            return false;
        });
        if(pending.size()==stack.back().base) {
            if(rules.check(enemy_turn,1-holder)) ++mates;
            else if(win) throw runtime_error("opponent stalemated "+rules.fen(enemy_turn));
            else ++draws;
        }
    }
    void enter(const Board &b,int reply,bool quiet) {
        if(!win && b.count[1-holder]==1) { ++bare; accept({},quiet); return; }
        Slot *at=dict.lookup(b.first(),b.b);
        if(!at->a) {
            if(!win && !rules.check(b,holder) &&
               !rules.legal(b,holder,-1,[](int,const Board&,bool){ return true; })) {
                ++draws; accept({},quiet); return;
            }
            throw runtime_error("missing decision or terminal loss "+rules.fen(b));
        }
        if(at->a&ACTIVE) {
            if(win) throw runtime_error("cycle "+rules.fen(b));
            ++back; accept({},quiet); return;
        }
        if(at->a&DONE) {
            Score memo{};
            if(win) memo={dict.heights[at-dict.table.data()],unsigned((at->a>>55)&127)};
            ++repeats; accept(memo,quiet); return;
        }
        ++visited;
        at->a|=ACTIVE;
        int chosen=at->move();
        bool ok=rules.legal(b,holder,chosen,[&](int,const Board &z,bool our_quiet){
            chosen_pawns.note(b,chosen);
            expand(z,at,reply,quiet,our_quiet);
            return true;
        });
        if(!ok) throw runtime_error("illegal decision "+to_string(chosen)+" at "+rules.fen(b));
    }
    void finish() {
        auto f=stack.back();
        stack.pop_back();
        Score s=f.best;
        if(f.at) {
            s=prepend(s,f.chosen_quiet);
            f.at->a=(f.at->a&POSITION)|DONE|(Word(s.prefix)<<55);
            if(win) dict.heights[f.at-dict.table.data()]=s.height;
        }
        accept(s,f.incoming_quiet);
    }
    // Reconstruct a short diagnostic without retaining full path strings
    // or a second copy of each board during successful verification.
    string path(Board b,int side,int final_reply) const {
        string text;
        int length=0;
        auto step=[&](int m) {
            if(m<0) return;
            if(++length>64) { if(length==65) text+=" ..."; return; }
            Board z;
            if(!rules.legal(b,side,m,[&](int,const Board &child,bool){
                z=child; return true;
            })) return;
            text+=" "+rules.uci(b,m);
            b=z;
            side=1-side;
        };
        for(const Frame &f:stack) {
            step(f.from_parent);
            if(f.at) step(f.at->move());
        }
        step(final_reply);
        return text.empty()?"":" via"+text;
    }
    void run(int argc,char **argv) {
        int side=number(argv[3]);
        demand(side<2,"invalid side");
        Board root=rules.parse(argv[2],side);
        if(string(argv[4])=="perft") {
            rules.perft(root,side,number(argv[5]),argc,argv);
            return;
        }
        holder=number(argv[4]);
        win=string(argv[5])=="win";
        demand(holder<2 && (win || string(argv[5])=="safe") && argc>=7,"invalid proof arguments");
        auto begin=chrono::steady_clock::now();
        dict.load(argc,argv,win);
        int last=-1;
        size_t old_depth=0;
        try {
            if(side==holder) enter(root,-1,false);
            else expand(root,nullptr,-1,false,false);
            while(!stack.empty()) {
                if(pending.size()==stack.back().base) finish();
                else {
                    auto next=pending.back(); pending.pop_back();
                    old_depth=stack.size();
                    last=next.reply;
                    enter(next.b,next.reply,next.quiet);
                    last=-1;
                }
            }
        } catch(const runtime_error &error) {
            // If enter already pushed its frame, the incoming move is
            // present there. Otherwise append it to the parent path.
            if(stack.size()>old_depth) last=-1;
            throw runtime_error(string(error.what())+path(root,side,last));
        }
        cout<<"PASS "<<(win?"win":"safe")<<" holder "<<holder<<" decisions "<<visited
            <<" opponent_replies "<<replies<<" mates "<<mates<<" stalemates "<<draws
            <<" bare "<<bare<<" back_edges "<<back<<" reused "<<repeats<<" peak_frames "<<peak;
        cout<<" chosen_double "<<chosen_pawns.doubles<<" chosen_ep "<<chosen_pawns.ep
            <<" chosen_promo "<<chosen_pawns.promotions<<" reply_double "<<reply_pawns.doubles
            <<" reply_ep "<<reply_pawns.ep<<" reply_promo "<<reply_pawns.promotions;
        if(win) cout<<" max_plies "<<result.height<<" max_nonmating_quiet_run "<<quiet_max;
        cout<<" wall_s "<<chrono::duration<double>(chrono::steady_clock::now()-begin).count()
            <<" cpu_s "<<double(clock())/CLOCKS_PER_SEC<<endl;
    }
};
int main(int argc,char **argv) {
    try {
        demand(argc>=6,"usage: check WIDTH PLACEMENT TURN {perft DEPTH [MOVES...] | HOLDER {safe|win} FILE...}");
        int width=number(argv[1]);
        if(width==4) Proof<4>{}.run(argc,argv);
        else if(width==5) Proof<5>{}.run(argc,argv);
        else throw runtime_error("invalid width");
        return 0;
    } catch(const exception &e) {
        cerr<<"FAIL "<<e.what()<<endl;
        return 1;
    }
}
