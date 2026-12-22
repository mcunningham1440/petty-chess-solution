"""Derive an optional high-memory parallel verifier from the serial verifier.
Disjoint lanes own all duplicate checks and output queues. Delay compressed
WDL lookups until all worker-local lists have been collected."""
from pathlib import Path
p=Path('wave');p.mkdir(exist_ok=True)
d=Path('phase4/wave')
s=(d/'portable.cpp').read_text()
s='#include <omp.h>\n'+s
s=s.replace('static constexpr size_t M=6700001;', 'inline static size_t M=0;')
s=s.replace('if(argc!=3)return 2;', '''if(argc!=4)return 2;
 Set::M=stoull(argv[3]);
 require(Set::M>=4&&Set::M<100000000,"capacity");''')
s=s.replace('U visits,selected,edges,terminal,tables,finished,duplicates;', 'U visits,selected,edges,terminal,tables,finished,duplicates;\n#pragma omp threadprivate(visits,selected,edges,terminal,tables,finished,duplicates)')
start=s.index('  ++wave;total=0;')
end=s.index('   for(int src=0;',start)
s=s[:start]+'''  ++wave;
  string frames[128];
  for(auto& f:frames){
   uint32_t n;require(bool(cin.read((char*)&n,4))&&n<=total,"missing frame");
   f.resize(n);if(n)require(bool(cin.read(f.data(),n)),"short frame");
  }
  total=0;
  #pragma omp parallel for schedule(dynamic,1)
  for(int dst=0;dst<128;dst++){
   U left=frames[dst].size();
   istringstream in(std::move(frames[dst]));
'''+s[end:]
s=s.replace('output[dst],cin,left','output[dst],in,left')
s=s.replace('<<" distinct "<<visits<<" CPU "','<<" CPU "')
c='visits selected edges terminal tables finished duplicates'.split()
# Collect totals per lane iteration to avoid relying on thread reuse.
s=s.replace(' int wave=0;', ' U '+','.join(k+'Count=0'for k in c)+';\n int wave=0;')
s=s.replace('   U left=frames', '   '+'='.join(c)+'=0;\n   U left=frames')
s=s.replace('   require(!left,"trailing instructions");','''   require(!left,"trailing instructions");
   #pragma omp critical(counts)
   {
    '''+' '.join(k+'Count+='+k+';'for k in c)+'''
   }''')
i=s.index(' cout<<"PASS roots')
head,tail=s[:i],s[i:]
for k in c:tail=tail.replace('<<'+k+'<<','<<'+k+'Count<<')
s=head+tail
(p/'parallel.cpp').write_text(s)
t='#include <omp.h>\n'+Path('assistant3/run2/dense6.cpp').read_text()
t=t.replace('> cache;', '> parts[193];')
t=t.replace('auto& g=cache.try_', 'int lane=omp_get_thread_num(); if(lane>=193)throw std::runtime_error("thread");\n    auto& g=parts[lane].try_')
t=t.replace('    for(auto& [m,g]:cache){','''    std::map<uint32_t,bool> all;
    for(auto &part:parts)for(auto& [m,g]:part)all[m]=true;
    for(auto [m,v]:all){''')
t=t.replace('        for(uint32_t i:g.requests){','''        for(auto &part:parts)if(auto hit=part.find(m); hit!=part.end()){
        auto& g=hit->second;
        for(uint32_t i:g.requests){''').replace('swap(g.requests);','swap(g.requests);\n        }')
t=t.replace('<<cache.size()', '<<all.size()')
assert 'cache' not in t
(p/'parallel6.cpp').write_text(t)
