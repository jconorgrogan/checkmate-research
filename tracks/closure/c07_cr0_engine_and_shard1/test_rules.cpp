#include "frames.hpp"
#include <atomic>
#include <filesystem>
#include <mutex>
#include <sstream>
using namespace std;
filesystem::path outputDir="test-out";
#include "cover.hpp"
#include "cert.hpp"

int main(){
 filesystem::create_directories(outputDir);
 for(int i=0;i<64;++i)jump[i]=knight_attacks(i);
 ifstream ed("eden.txt");string line;
 while(getline(ed,line)){
   auto x=Position::from_fen(line);
   missing.insert(x.state_key());missing.insert(x.mirror().state_key());
 }
 assert(missing.size()==1860);
 regress();prefixes();
 ifstream in("out/seeds_bench.tsv");
 map<string,int> counts;
 struct Case{Position h,x;Move m;int want,left;};
 optional<Case> fixtures[2];
 auto frames=build_all_16875_frames();
 for(auto it=frames.rbegin();it!=frames.rend()&&!fixtures[0];++it){
   if(it->fW||it->fB)continue;
   auto h=build_frame_pos(*it);C0Info info;
   if(!in_C0_W1_body(h,&info)||!reached(h,info.phi))continue;
   for(auto m:h.legal_moves()){
     auto x=h.push(m);if(in_C0_W1_body(x))continue;
     int fuel=1;Proof proof;
     if(!commute(h,m,x,!info.phi,proof,1,fuel)){
       fixtures[0]=Case{h,x,m,!info.phi,fuel};break;
     }
   }
 }
 ofstream extra("test-out/corners.tsv");
 set<pair<int,Color>> tested;
 while(getline(in,line)){
   istringstream row(line);string f[7];
   for(auto& col:f)getline(row,col,'\t');
   auto h=Position::from_fen(f[2]),x=Position::from_fen(f[4]);
   auto m=Move::from_uci(f[3]);int want=!stoi(f[1]);
   Proof a,b;
   if(captureRule(h,m,x,want,a)){
     assert(a.test(want,x)&&a.base.fen4()==f[5]&&fmt(a.path)==f[6]);
     assert(captureRule(h.mirror(),m.mirror(),x.mirror(),!want,b));
     assert(b.test(!want,x.mirror()));
     assert(!captureRule(h,m,h,want,b)&&!captureRule(h,m,x,!want,b));
     ++counts[f[3]];++counts[m.mirror().to_uci()];
   }
   if(m==Move(C6,B8)||m==Move(F6,G8)){
     int corner=m.to==B8?A8:H8;
     for(Color c:{WHITE,BLACK}){
       if(tested.count({corner,c})||h.has_piece(corner))continue;
       for(U n=h.pieces(c,KNIGHT)&~bit(m.from);n;){
         auto p=h;p.remove_piece(take(n));p.put_piece(corner,c,KNIGHT);
         C0Info info;
         if(!in_C0_W1_body(p,&info)||!p.is_legal(m))continue;
         auto z=p.push(m);
         if(!captureRule(p,m,z,!info.phi,a))continue;
         assert(captureRule(p.mirror(),m.mirror(),z.mirror(),info.phi,b));
         extra<<p.fen4()<<'\t'<<m.to_uci()<<'\t'<<z.fen4()<<'\t'<<a.base.fen4()<<'\t'<<fmt(a.path)<<'\n';
         extra<<p.mirror().fen4()<<'\t'<<m.mirror().to_uci()<<'\t'<<z.mirror().fen4()<<'\t'<<b.base.fen4()<<'\t'<<fmt(b.path)<<'\n';
         tested.insert({corner,c});break;
       }
     }
   }
   if(!fixtures[0]||!fixtures[1]){
     int fuel=1;
     bool ok=commute(h,m,x,want,a,1,fuel);
     if(ok)assert(a.test(want,x));
     fixtures[ok]=Case{h,x,m,want,fuel};
   }
 }
 for(auto& [k,v]:counts)cout<<k<<" "<<v<<endl;
 extra.close();cout<<"corner fixtures "<<tested.size()<<" cache cases "<<bool(fixtures[0])<<" "<<bool(fixtures[1])<<endl;
 assert(counts.size()==8&&fixtures[0]&&fixtures[1]);
 auto misses=memo.miss.load(),yes=memo.success.load(),no=memo.failure.load();
 vector<thread> workers;
 for(int i=0;i<8;++i)workers.emplace_back([&]{
   for(int j=0;j<100;++j)for(int k:{0,1}){
     auto& c=*fixtures[k];int fuel=1;Proof a;
     bool ok=commute(c.h,c.m,c.x,c.want,a,1,fuel);
     assert(ok==k&&fuel==c.left);
     if(ok)assert(a.test(c.want,c.x));
   }
 });
 for(auto& t:workers)t.join();
 assert(memo.miss==misses&&memo.success-yes==800&&memo.failure-no==800);
 cout<<"memo stress 800 successful and 800 failed hits; no unexpected misses"<<endl;
 auto& c=*fixtures[0];Proof a;int fuel=2;
 commute(c.h,c.m,c.x,c.want,a,1,fuel);
 assert(memo.miss>misses);
 misses=memo.miss.load();fuel=1;
 commute(c.h,c.m,c.x,c.want,a,2,fuel);
 assert(memo.miss>misses);
 cout<<"distinct depth and fuel keys verified"<<endl;
}
