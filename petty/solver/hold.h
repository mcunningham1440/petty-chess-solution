// Adapted from the local Los Alamos project, src/hold.h
#pragma once
// Construct a closed non-losing strategy graph, including possible cycles.
// Failure only means this particular search did not find a certificate.
#include "solve.h"
#include <unordered_map>
#include <filesystem>
struct Hash {size_t operator()(Key k)const{return k.hash();}};
struct Same {bool operator()(Key k,Key l)const{return k.x==l.x&&k.y==l.y;}};
struct Choice{Board b;Move m;};
struct Hold{
    std::unordered_map<Key,int,Hash,Same> used;
    std::vector<Choice> policy;
    U nodes=0,limit=0;
    // In a search started above six men, the first entry to a six-man
    // table necessarily follows a capture, so the reversible clock is zero.
    using Outcome=int (*)(const Board&,int);
    Outcome base=nullptr;
    int cutoff=6;
    bool strict=false;
    int maxdepth=0,cycleHits=0;
    bool hasCycle=false;
    std::array<int,50> active{};
    int activeN=0;
    void pop(size_t size){
        while(policy.size()>size){
            used.erase(Key(policy.back().b,false));
            policy.pop_back();
        }
    }
    template<int u>
    bool choose(const Board &b,int quiet,int depth,U cap){
        maxdepth=std::max(maxdepth,depth);
        if(++nodes>=cap||depth>=48)return false;
        if(base&&la::pop(b.occ())<=cutoff){int v=base(b,u);return v!=2&&v>=int(strict);}
        if(b.c[1-u]==bit(b.k[1-u])&&!strict)return true;
        Key k(b,false);
        if(auto it=used.find(k);it!=used.end()){
            if(std::find(active.begin(),active.begin()+activeN,it->second)!=active.begin()+activeN){
                if(strict)return false;
                hasCycle=true;
            }
            cycleHits++;return true;
        }
        Move m[capacity];
        int n=b.gen<u>(m);
        if(!n)return !strict&&!b.check(u);
        const size_t start=policy.size();
        int s[capacity];int num=0;
        for(int i=0;i<n;i++){
            Board z=b.play(u,m[i]);
            bool check=z.check(1-u);
            if(base&&la::pop(z.occ())<=cutoff){
                int v=base(z,1-u);
                if(v!=2&&v<=-int(strict)){
                    policy.push_back({b,m[i]});used.emplace(k,start);
                    return true;
                }
                continue;
            }
            if(!check&&!quiet&&n>1)continue;
            int gain=val[b.type(m[i].to)]+val[m[i].as]-val[m[i].piece];
            bool hanging=z.attacked(1-u,m[i].to,z.occ());
            Move replies[capacity];int nr=z.gen<1-u>(replies);
            if(!nr){
                if(strict&&!check)continue;
                policy.push_back({b,m[i]});used.emplace(k,start);
                return true;
            }
            int rating=2200*check+gain-110*nr;
            if(hanging)rating-=int(val[m[i].as]*0.65);
            if(m[i].as==Q&&!hanging)rating+=100;
            s[num]=rating;m[num++]=m[i];
        }
        for(int i=0;i<num;i++){
            if(nodes>=cap)return false;
            int j=std::max_element(s+i,s+num)-s;
            Move move=m[j];m[j]=m[i];s[j]=s[i];
            Board z=b.play(u,move);
            int next=quiet-int(n>1&&!z.check(1-u));
            policy.push_back({b,move});used.emplace(k,start);
            U end=cap;
            // Reserve some effort for alternative responses.
            if(num-i>1)end=std::min(cap,nodes+std::max<U>(200,(cap-nodes)*2/5));
            auto wasCycle=hasCycle;
            active[activeN++]=start;
            bool ok=answer<1-u>(z,next,depth+1,end);
            activeN--;
            if(ok)return true;
            hasCycle=wasCycle;
            pop(start);
        }
        return false;
    }
    template<int u>
    bool answer(const Board &b,int quiet,int depth,U cap){
        if(++nodes>=cap||depth>=48)return false;
        if(base&&la::pop(b.occ())<=cutoff){int v=base(b,u);return v!=2&&v<=-int(strict);}
        if(b.c[u]==bit(b.k[u])&&!strict)return true;
        Move m[capacity];
        int n=b.gen<u>(m);
        if(!n)return !strict||b.check(u);
        int s[capacity];
        if(n>1)for(int i=0;i<n;i++){
            Board z=b.play(u,m[i]);
            int gain=val[b.type(m[i].to)]+val[m[i].as]-val[m[i].piece];
            s[i]=1100*z.check(1-u)+gain+20*la::pop(king[z.k[u]]&~z.c[u]);
        }
        for(int i=0;i<n;i++){
            int j=n==1?0:std::max_element(s+i,s+n)-s;
            Move move=m[j];m[j]=m[i];if(n>1)s[j]=s[i];
            if(!choose<1-u>(b.play(u,move),quiet,depth+1,cap))return false;
        }
        return true;
    }
    bool go(Board b,int u,int side,int quiet,U budget){
        nodes=0;maxdepth=cycleHits=0;hasCycle=false;activeN=0;pop(0);
        if(u==side)return u?choose<B>(b,quiet,0,budget):choose<W>(b,quiet,0,budget);
        return u?answer<B>(b,quiet,0,budget):answer<W>(b,quiet,0,budget);
    }
};
