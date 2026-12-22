// Standalone driver for one Black-to-move safety search.
#ifdef WITH_TABLES
#include "zero.h"
static zero::Family tables;
#endif
#include "sieve.h"

bool canHold6(const Board& board, int side) {
#ifdef WITH_TABLES
    if (const char* path = getenv("PETTY_TABLES")) {
        tables.load(path, tb::canon(tb::material(board)));
        int outcome = tables.get(board, side);
        if (outcome < -1 || outcome > 1) throw runtime_error("invalid endgame entry");
        return side == B ? outcome >= 0 : outcome <= 0;
    }
#endif
    return false; // Leave this branch unresolved without table data.
}

// Export only decisions reachable under this policy. Regenerate all replies.
void export_policy(Solver& solver, Board root) {
    unordered_set<Key,Hash,Same> seen;
    vector<Board> pending{root};
    size_t decisions=0, replies=0, exits=0, probes=0;
    auto endgame = [&](const Board& b, int side) {
        if (pop(b.occ()) > 6) return false;
        if (!canHold6(b,side)) throw runtime_error("unsafe endgame");
        ++probes;
        return true;
    };
    while (!pending.empty()) {
        auto b=pending.back();
        pending.pop_back();
        Key key(b,B);
        // The readers count every visit to a six-piece capture before deduplication.
        if (endgame(b,B) || !seen.insert(key).second || pop(b.c[W])==1) continue;
        if (solver.bank.hit(key)) {++exits; continue;}
        Move ms[capacity], pick;
        int n=b.legal(B,ms);
        if (!n) {
            if (b.check(B)) throw runtime_error("defender mated");
            continue;
        }
        if (!b.mate1<B>(&pick)) {
            auto entry=solver.ok.find(key);
            if (!entry || entry->low()!=Solver::Closed) throw runtime_error("missing action");
            pick=entry->mv();
        }
        if (none_of(ms,ms+n,[&](Move m){return m.code()==pick.code();}))
            throw runtime_error("illegal selection");
        cout << b.fen() << ' ' << pick.str() << '\n';
        ++decisions;
        auto child=b.play(B,pick);
        if (endgame(child,W)) continue;
        int count=child.legal(W,ms);
        replies+=count;
        for(int i=0;i<count;++i) pending.push_back(child.play(W,ms[i]));
    }
    cerr<<"decisions "<<decisions<<" replies "<<replies<<" assumed exits "<<exits
        <<" table visits "<<probes<<'\n';
}

int main(int argc,char**argv) try {
    if (argc<4 || argc>6) {
        cerr<<"Usage: search PLACEMENT NODE_LIMIT MAX_RANK [EXITS|- [GUIDE]]\n";
        return 2;
    }
#ifdef WITH_TABLES
    tb::init_tb();
#else
    init();
    if (getenv("PETTY_TABLES")) throw runtime_error("compile with WITH_TABLES");
#endif
    auto root=Board::parse(argv[1]);
    if (root.check(W) || pop(root.occ())<=6) throw runtime_error("need a legal root above six pieces");
    auto limit=stoull(argv[2]);
    int rank=stoi(argv[3]);
    if (!limit || rank<0 || rank>31) throw runtime_error("bad node limit or rank");
    Solver s(20);
    if (argc>=5 && string(argv[4])!="-") {
        ifstream input(argv[4]);
        string fen;
        while (input>>fen) s.bank.exits.emplace(Board::parse(fen),B);
        if (!input.eof() || s.bank.hit(Key(root,B))) throw runtime_error("bad boundary");
    }
    if (argc==6) s.load(argv[5]);
    int result=s.go<B>(root,limit,rank);
    cerr<<"nodes "<<s.nodes<<" rank "<<result<<'\n';
    if (result<0) { cerr<<"Unresolved within this search budget\n"; return 1; }
    export_policy(s,root);
    return 0;
} catch (const exception &e) { cerr<<e.what()<<'\n'; return 2; }
