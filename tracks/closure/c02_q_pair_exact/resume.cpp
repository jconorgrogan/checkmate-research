#define main audit_main
#include "audit.cpp"
#undef main
Pos parse(string text){
 istringstream in(text);string board,turn,mask,ep;in>>board>>turn>>mask>>ep;
 Pos x;x.turn=turn=="b";assert(mask=="Q"&&ep=="-");
 int i=56;for(char ch:board){
  if(ch=='/')i-=16;else if(isdigit(ch))i+=ch-'0';
  else x.p[islower(ch)!=0][glyph.find(tolower(ch))]|=bit(i++);
 }
 assert(x.fen()==text);return x;
}
vector<string> fields(string line){
 vector<string> v;istringstream in(line);string t;
 while(getline(in,t,'\t'))v.push_back(t);
 return v;
}
void readGaps(Stats& all,istream& in){
 string line;
 while(getline(in,line)){
  auto r=fields(line);
  int s=stoi(r[1]);Pos u=parse(r[4]),x=parse(r[6]);assert(reached(u,s));
  Move m{};moves(u,[&](Move a,Pos y){if(y==x)m=a;});assert(m.str()==r[5]);
  all.gaps.push_back({s,u,m,r[3],0,r[0]});
 }
}
// Recovery only for our own raw pre-retry checkpoint. All loaded
// source bits and moves must replay against the freshly rebuilt Core.
void reload(Stats& all){
 auto each=[](string name,auto visit){
  ifstream in("results/"+name+".tsv");assert(in);string text;
  while(getline(in,text))visit(fields(text));
  assert(in.eof());
 };
 each("pre_counts",[&](auto r){
  assert(r.size()==5&&!all.counts.contains(r[0]));
  auto& cell=all.counts[r[0]];
  for(int i=0;i<4;i++)cell.add(i/2,i/2^(i%2),stoull(r[1+i]));
 });
 for(auto item:{pair{"pre_roots",all.leaks},pair{"pre_plus",all.plus},pair{"pre_minus",all.minus}}){
  auto led=item.second;each(item.first,[&](auto r){
   assert(r.size()==6&&r[1]=="0");int s=stoi(r[0]);
   Pos x=parse(r[3]),u=parse(r[4]);assert(reached(u,s)&&!inside(x));
   Move m{};moves(u,[&](Move a,Pos y){if(y==x)m=a;});
   assert(m.str()==r[5]);assert(led[s].emplace(x,Record{u,m,r[2],0}).second);
  });
 }
 each("pre_controls",[&](auto r){assert(r.size()==2);all.examples.emplace(r[0],parse(r[1]));});
 ifstream in("results/pre_open.tsv");assert(in);readGaps(all,in);
 set<int> done;U total=0;
 each("profile",[&](auto r){
  if(r[0]=="i")return;
  assert(done.insert(stoi(r[0])).second);total+=stoull(r[2]);
 });
 assert(done.size()==1264&&*done.begin()==0&&*done.rbegin()==1263&&total==2409469355ULL);
}
int main(){
 epoch=omp_get_wtime();tables();build();coreCheck();Stats all;reload(all);
 int done=1264;auto& order=frames;
 cerr<<"recovered "<<all.leaks[0].size()<<" "<<all.leaks[1].size()<<" pending "<<all.gaps.size()<<endl;
 regroup(all);gaps(all,"remaining");
 retry(all,"boundary_review");
 writeLedger("boundary",all.leaks);dump(all,"boundary_counts");gaps(all,"open");
 if(all.gaps.empty())closure(all);
 writeLedger("exterior",all.leaks);writeLedger("plus",all.plus);writeLedger("minus",all.minus);
 dump(all,"counts");gaps(all,"open");
 ofstream seeds("results/controls.tsv");
 for(auto& [label,x]:all.examples)seeds<<label<<'\t'<<x.fen()<<'\n';
 seeds.close();
 if(!all.gaps.empty()){cerr<<"unresolved "<<all.gaps.size()<<endl;return 2;}
 int unmatched=witnesses(all);
 ofstream status("results/status.txt");
 status<<rawMode<<' '<<done<<' '<<order.size()<<' '<<unmatched<<' '<<omp_get_wtime()-epoch<<endl;
 assert(status);
 cerr<<"done "<<omp_get_wtime()-epoch<<endl;
 return unmatched||all.counts.contains("mate")||(rawMode&&all.counts.contains("raw_source_review"))?3:0;
}
