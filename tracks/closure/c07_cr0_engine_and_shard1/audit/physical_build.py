"""Derive a physical-ID cross-check runner without editing the Pod B source."""
from pathlib import Path
s=Path('solve.cpp').read_text()
s=s.replace('vector<Row> rows;', '''vector<Row> rows;
vector<int> reflected;
int firstId,lastId;
int physical(int i,int st){return st?reflected[i]:i;}
bool selected(int i){return firstId<=i&&i<=lastId;}''')
s=s.replace(" o<<id<<'\\t'<<st", " o<<physical(id,st)<<'\\t'<<st").replace("gaps<<id<<","gaps<<physical(id,st)<<")
s=s.replace('     auto& t=r.t[st];','     if(!selected(physical(id,st)))continue;\n     auto& t=r.t[st];')
s=s.replace('   if(i<lo||i>hi)continue;', ''' }
 firstId=lo;lastId=hi;reflected.resize(frames.size());
 for(int i=0;i<int(frames.size());++i){
   auto& f=frames[i];auto z=build_frame_pos(f).mirror();z.turn=WHITE;
   reflected[i]=ordinal.at(z.fen4());
   if(!selected(i)&&!selected(reflected[i]))continue;''')
s=s.replace('bool full=lo==0&&hi==16874;', 'bool full=true; // emit physical reference layout at any range').replace('if(j>=lo&&j<=hi)assert','assert').replace(' if(full){',' if(lo==0&&hi==16874){')
s=s.replace(' <<",\\"workers\\":"',' <<",\\"normalized_scans\\":"<<done<<",\\"workers\\":"')
Path('audit/physical.cpp').write_text(s)
