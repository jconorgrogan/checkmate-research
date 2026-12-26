from pathlib import Path
d=Path(__file__).resolve().parent
s=d.parent/'pod_b_shards/c07/src'
x=(s/'solve.cpp').read_text()
def edit(a,b):
    global x
    assert x.count(a)==1,a
    x=x.replace(a,b)
edit('struct Count{','struct Count{\n U checks=0,mates=0;')
edit('++t.reached;t.checked+=!!chk;', '''++t.reached;t.checked+=!!chk;
     if(chk){auto h=board();assert(h.in_check()&&!h.is_checkmate());}''')
edit('t.edges+=n;', '''t.edges+=n;
     for(int k=0;k<2;++k)for(U q=jumps[k]&b.kingcheck;q;){
        auto h=board();Move m(k?wb:wa,take(q));auto z=h.push(m);
        assert(z.in_check());++t.checks;
        if(z.is_checkmate()){
          ++t.mates;
          if(t.mates==1){
            lock_guard guard(records);
            mateExamples<<id<<'\\t'<<st<<'\\t'<<h.fen4()<<'\\t'<<m.to_uci()<<'\\t'<<z.fen4()<<'\\n';
          }
        }
     }''')
edit('ofstream seeds,examples,gaps,returns;','ofstream seeds,examples,gaps,returns,mateExamples;')
edit(' seeds.open(file("seeds"));',' mateExamples.open(file("mateExamples"));\n seeds.open(file("seeds"));')
edit(' ofstream out(file("frames"));',''' mateExamples.close();assert(mateExamples);
 ofstream mat(file("physical"));mat<<"id\\tst\\treached\\tchecked\\texits\\tchecking_exits\\tpaired_mate_edges\\tdp\\tmerge\\tret\\tsplit\\tprepay\\tflood\\tseeds\\topen\\n";
 for(int id=0;id<(int)frames.size();id++)for(int st:{0,1}){
   auto& d=rows[id].t[st];mat<<id<<'\\t'<<st;
   for(U a:{d.reached,d.checked,d.edges,d.checks,d.mates,d.dp,d.merge,d.ret,d.split,d.pre,d.hits,d.seeds,d.open})mat<<'\\t'<<a;
   mat<<'\\n';
 }
 mat.close();assert(mat);
 ofstream out(file("frames"));''')
# Require every queried army to be the exact inverse of its rank,
# even on the cache-hit path. Construction has its own rank check.
y=(s/'cover.hpp').read_text().replace(' int idx(U n,U r)const{',''' int idx(U n,U r)const{
   int k=rankOf(n,r);
   assert(unsigned(k)<v.size()&&v[k].n==n&&v[k].r==r);
   return k;
 }
 int rankOf(U n,U r)const{''').replace('assert(idx(n,r)==(int)v.size())','assert(rankOf(n,r)==(int)v.size())')
(d/'cover.hpp').write_text(y)
(d/'rescan.cpp').write_text(x)
