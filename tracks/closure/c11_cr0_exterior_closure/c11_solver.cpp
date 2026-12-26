#include "frames.hpp"
#include <sstream>
using namespace std;
#include "cover.hpp"
#include "cert.hpp"
#include "repair.hpp"
struct Request {
 StateKey h;Move m;int want,depth;uint64_t fuel,version;
 bool operator==(const Request&)const=default;
};
struct Hash {
 size_t operator()(const Request& r)const{
   return StateKeyHash{}(r.h)^(r.m.from+64*r.m.to+4096*r.want+8192ULL*r.depth)^(r.fuel*709)^r.version;
 }
};
struct Result {Proof proof;string rule;};
struct Entry {optional<Result> ans; uint64_t left;};
struct Search {
 Repairs repairs;
 unordered_map<Request,Entry,Hash> memo;
 unordered_map<StateKey,Result,StateKeyHash> paired;
 // Negative cache entries expire on any addition to the witness table.
 uint64_t version=1;
 optional<Result> run(Position h,Move m,int want,int depth,uint64_t& fuel){
   Request req{h.state_key(),m,want,depth,fuel,version};
   if(auto it=memo.find(req);it!=memo.end()){
     fuel=it->second.left;return it->second.ans;
   }
   auto x=h.push(m);auto k=x.state_key();
   auto save=[&](optional<Result> r){
     if(r){
       assert(r->proof.test(want,x));
       paired.insert_or_assign(k,*r);
       req.version=++version;
     }
     memo.emplace(req,Entry{r,fuel});return r;
   };
   Result r;
   if(auto it=paired.find(k);it!=paired.end()&&it->second.proof.test(want,x))return save(it->second);
   if(repairs.repair(h,m,x,want,r.proof,r.rule))return save(r);
   r.rule="S4";
   if(direct(h,m,x,want,r.proof))return save(r);
   if(depth>0&&fuel){
     for(auto& a:gen_C0_predecessors(h))for(auto& b:gen_C0_predecessors(a.prev)){
       if(!fuel)return save(nullopt);
       if(!b.prev.is_legal(m)||!reached(b.prev,!want))continue;
       auto z=b.prev.push(m);if(in_C0_W1_body(z))continue;
       Line tail{a.move,b.move};
       if(!play(z,tail)||z.state_key()!=k)continue;
       --fuel;
       auto ans=run(b.prev,m,want,depth-1,fuel);
       if(ans){
         auto& l=ans->proof.path;l.insert(l.end(),tail.begin(),tail.end());
         ans->rule="commute";return save(ans);
       }
     }
   }
   return save(nullopt);
 }
};
vector<string> split(string line){
 if(!line.empty()&&line.back()=='\r')line.pop_back();
 istringstream in(line);vector<string> v;
 for(string a;getline(in,a,'\t');)v.push_back(a);
 return v;
}
int starter(string s){
 for(char& c:s)c=tolower(c);
 if(s=="0"||s=="w"||s=="white")return 0;
 if(s=="1"||s=="b"||s=="black")return 1;
 return -1;
}
struct Schema{
 int id=-1,st=-1,fen=-1,mv=-1,end=-1;
 bool parse(vector<string> a){
   for(int i=0;i<int(a.size());i++){
     auto s=a[i];for(char& c:s)c=tolower(c);
     if(s=="id"||s=="frame"||s=="frame_id")id=i;
     if(s=="starter"||s=="st"||s=="start"||s=="side")st=i;
     if(s=="fen"||s=="src"||s=="source"||s=="parent"||s=="src_fen"||s=="parent_fen"||s=="source_fen")fen=i;
     if(s=="move"||s=="uci"||s=="move_uci")mv=i;
     if(s=="landing"||s=="target"||s=="child"||s=="target_fen"||s=="landing_fen"||s=="child_fen")end=i;
   }
   if(fen>=0&&mv>=0&&st>=0)return true;
   if(a.size()==5){*this={0,1,2,3,4};return false;}
   if(a.size()!=3)throw runtime_error("expected S4 or FEN/move/starter columns");
   for(int i=0;i<3;i++){
     if(a[i].find('/')!=string::npos)fen=i;
     else if(starter(a[i])>=0)st=i;else mv=i;
   }
   return false;
 }
};
int main(int argc,char** argv){
 if(argc<3){cerr<<"usage: c11_solver FILE OUT [max-commute-depth=3]\n";return 1;}
 for(int j=0;j<64;j++)jump[j]=knight_attacks(j);
 ifstream ed("../../phase5/s04_cr0_exhaustive_closure/eden.txt");string line;
 while(getline(ed,line)){
   auto x=Position::from_fen(line);assert(gen_C0_predecessors(x).empty());
   missing.insert(x.state_key());missing.insert(x.mirror().state_key());
 }
 assert(missing.size()==1860);regress();prefixes();
 int limit=argc>3?stoi(argv[3]):3;assert(limit>=0);
 Search search;ifstream in(argv[1]);ofstream out(argv[2]);assert(in&&out);
 Schema s;bool first=true;size_t total=0,miss=0,mates=0;
 double t=omp_get_wtime();map<string,size_t> counts;
 while(getline(in,line)){
   if(line.empty())continue;
   auto a=split(line);
   if(first){first=false;if(s.parse(a))continue;}
   auto h=Position::from_fen(a.at(s.fen));auto m=Move::from_uci(a.at(s.mv));int st=starter(a.at(s.st));
   assert(st>=0&&h.is_valid()&&!h.castling&&reached(h,st)&&h.is_legal(m));
   auto x=h.push(m);assert(!in_C0_W1_body(x)&&x.effective_ep_square()==NO_SQ);
   if(s.end>=0)assert(x.state_key()==Position::from_fen(a.at(s.end)).state_key());
   bool flip=h.turn==BLACK;
   auto u=flip?h.mirror():h;auto e=flip?m.mirror():m;
   assert(reached(u,st^flip));
   if(search.memo.size()>100000){search.memo.clear();search.paired.clear();++search.version;}
   optional<Result> r;
   for(int d=0;d<=limit&&!r;d++){
     uint64_t fuel=d==0?0:16ULL<<min(d,58);
     r=search.run(u,e,!(st^flip),d,fuel);
   }
   out<<(s.id<0?"-":a.at(s.id))<<'\t'<<st<<'\t'<<h.fen4()<<'\t'<<m.to_uci()<<'\t'<<x.fen4()<<'\t';
   if(!r){out<<"-\t-\tOPEN\n";++miss;}
   else{
     auto& p=r->proof;
     if(flip){p.base=p.base.mirror();for(auto& v:p.path)v=v.mirror();}
     assert(p.test(!st,x));counts[r->rule]++;
     out<<p.base.fen4()<<'\t'<<fmt(p.path)<<'\t'<<r->rule<<'\n';
   }
   mates+=x.is_checkmate();++total;
 }
 out.close();assert(out&&in.eof());
 for(auto& [k,v]:counts)cout<<k<<' '<<v<<'\n';
 cout<<"records "<<total<<" open "<<miss<<" landing_mates "<<mates<<" seconds "<<omp_get_wtime()-t<<endl;
 return miss?2:0;
}
