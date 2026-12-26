"""Generate a portable, instrumented S4 slice. Run from this directory."""
from pathlib import Path
s=Path('../../phase5/s04_cr0_exhaustive_closure')
for name in ('frames.hpp','cover.hpp','cert.hpp','solve.cpp'):
    x=(s/name).read_text()
    def edit(a,b):
        global x
        assert x.count(a)==1,a
        x=x.replace(a,b)
    if name=='frames.hpp':
        x=x.replace("static std::vector<Frame>","[[maybe_unused]] static std::vector<Frame>").replace("static Position build_frame_pos","[[maybe_unused]] static Position build_frame_pos")
        edit('#include <omp.h>','''#include <mutex>
#include <thread>
double omp_get_wtime(){return std::chrono::duration<double>(std::chrono::steady_clock::now().time_since_epoch()).count();}
std::mutex record_mutex,sample_mutex;''')
    if name=='cover.hpp':
        edit('n^=lock;', '''if((n&lock)!=lock) std::abort();
   n^=lock;
   if(popcount(n)!=nk || nk>2) std::abort();''')
        edit('if(nk){a+=rank[take(n)];if(nk==2){int i=rank[countr_zero(n)];a+=i*(i-1)/2;}}','''if(nk){
     if(!n) std::abort();
     a+=rank[take(n)];
     if(nk==2){
       if(!n) std::abort();
       int i=rank[countr_zero(n)];a+=i*(i-1)/2;
     }
   }''')
    if name=='solve.cpp':
        edit('#pragma omp critical(samples)','lock_guard sampleLock(sample_mutex);')
        x=x.replace('#pragma omp critical(records)','lock_guard recordLock(record_mutex);')
        edit('if(n%500<int(list.size())||n==16875)','if(true)')
        edit('int main(){','int main(int argc,char** argv){')
        x=x[:x.index(' cout<<"jobs "')] + r'''
 int lo=argc>1?stoi(argv[1]):0,hi=argc>2?stoi(argv[2]):9,threads=argc>3?stoi(argv[3]):3;
 assert(lo>=0&&hi<=int(jobs.size())&&hi>lo&&threads>0);
 atomic<int> task{lo};
 vector<thread> workers;
 for(int i=0;i<threads;i++)workers.emplace_back([&](){
   for(int j;(j=task++)<hi;){run(jobs[j]);}
 });
 for(auto& w:workers)w.join();
 seeds.close();examples.close();gaps.close();returns.close();assert(seeds&&examples&&gaps&&returns);
 ofstream out("out/slice.tsv");ifstream ref("reference.tsv");getline(ref,line);
 out<<"job\tid\tmirror\tst\tboards\treached\tedges\tdp\tmerge\tret\tsplit\tprepay\tflood\tseeds\topen\n";
 U refs[16875][12]{};
 for(int i=0;i<16875;i++){int id;assert(ref>>id && id>=0 && id<16875 && !refs[id][2]);refs[id][0]=id;for(int k=1;k<12;k++)assert(ref>>refs[id][k]);}
 U edges=0,opens=0;
 for(int h=lo;h<hi;h++)for(int i:jobs[h]){
   auto z=build_frame_pos(frames.at(i)).mirror();z.turn=WHITE;
   int j=ordinal.at(z.fen4());
   for(int st:{0,1}){
     auto& d=rows[i].t[st];auto& r=refs[st?j:i];
     assert(rows[i].boards==r[2]&&d.reached==r[3+st]&&d.edges==r[5+st]&&d.dp==r[7+st]);
     assert(d.edges==d.split+d.pre+d.hits+d.seeds+d.open);
     out<<h<<'\t'<<i<<'\t'<<j<<'\t'<<st;
     for(U a:{rows[i].boards,d.reached,d.edges,d.dp,d.merge,d.ret,d.split,d.pre,d.hits,d.seeds,d.open})out<<'\t'<<a;
     out<<'\n';edges+=d.edges;opens+=d.open;
   }
 }
 cout<<"done "<<done<<" edges "<<edges<<" open "<<opens<<" seconds "<<omp_get_wtime()-t0<<endl;
}
'''
    for f in ('cases.tsv','eden.txt','reference.tsv'):
        x=x.replace('"'+f+'"','"../../phase5/s04_cr0_exhaustive_closure/'+f+'"')
    (Path('capture.cpp') if name=='solve.cpp' else Path(name)).write_text(x)
# Fresh scan using only replayed S4 anchors, no constructive search.
x=Path('capture.cpp').read_text()
x=x[:x.index('bool certify(')]+'#include "preload.inc"\n'+x[x.index('void scan('):]
x=x.replace('certify(job,id,st,board(),Move(a,d),k,false);','''++t.open;
       lock_guard recordLock(record_mutex);
       Position y=board();Move m(a,d);
       gaps<<id<<'\\t'<<st<<'\\t'<<y.fen4()<<'\\t'<<m.to_uci()<<'\\t'<<y.push(m).fen4()<<'\\n';''')
x=x[:x.index(' for(int i:list)scan')] + ''' for(int i:list)preload(j,i);
 for(int i:list){
   scan(j,i);
   for(auto& a:rows[i].t){assert(a.hits>=a.seeds);a.hits-=a.seeds;}
 }
''' + x[x.index(' int n=(done'):]
x=x.replace(' seeds.open("out/seeds.tsv");',' loadSeeds();seeds.open("out/unused.tsv");').replace('out/examples.tsv','out/audit_examples.tsv').replace('out/open.tsv','out/audit_open.tsv').replace('out/returns.tsv','out/audit_returns.tsv')
Path('audit.cpp').write_text(x)
