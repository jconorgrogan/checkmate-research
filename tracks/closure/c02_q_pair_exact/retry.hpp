#pragma once
// Keep independent, full-key covers during boundary retries. One legal
// paired witness may discharge many rows in the same material product.
// Never combine records with different raw-double semantics.
void regroup(Stats& all){
 if(all.gaps.empty())return;
 vector<Pending> todo=std::move(all.gaps);all.gaps.clear();
 unordered_map<Pos,vector<size_t>,Hash> index;
 for(size_t i=0;i<todo.size();i++){
  auto& g=todo[i];auto y=g.from.play(g.m);
  index[supported(y)?shape(y):y].push_back(i);
 }
 vector<vector<size_t>> groups;
 for(auto& p:index)groups.push_back(std::move(p.second));
 sort(groups.begin(),groups.end(),[](auto& a,auto& b){return a.size()>b.size();});
 cerr<<"boundary review "<<todo.size()<<" in "<<groups.size()<<" products"<<endl;
 #pragma omp parallel for schedule(dynamic,1)
 for(int i=0;i<int(groups.size());i++){
  Cache cache;Stats local;
  for(size_t budget:{8192,64000}){
   capNodes=budget;
   size_t at=0;
   if(budget==8192){
    for(size_t j:groups[i]){
     auto& g=todo[j];Pos y=g.from.play(g.m);
     if(local.leaks[g.starter].contains(y)||local.plus[g.starter].contains(y))continue;
     audit(local,cache,cache.get(y,true),g.starter,g.from,g.m,y,g.tag,g.depth);
    }
   }else revisit(local,cache,at);
  }
  capNodes=180000;
  #pragma omp critical
  all.merge(local);
 }
 cerr<<"after product review "<<all.gaps.size()<<" at "<<omp_get_wtime()-epoch<<endl;
}
void checkpoint(Stats& all){
 writeLedger("pre_roots",all.leaks);writeLedger("pre_plus",all.plus);writeLedger("pre_minus",all.minus);
 dump(all,"pre_counts");gaps(all,"pre_open");
 ofstream f("results/pre_controls.tsv");
 for(auto& [label,x]:all.examples)f<<label<<'\t'<<x.fen()<<'\n';
 f.flush();assert(f);
}
