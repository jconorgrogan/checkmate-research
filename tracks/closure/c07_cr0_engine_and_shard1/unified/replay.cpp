// Full-file replay without calling direct(), commute() or any search.
// Check source and opposite base membership separately from the chess replays.
#include "frames.hpp"
#include <atomic>
#include <filesystem>
#include <mutex>
#include <sstream>
using namespace std;
filesystem::path outputDir="unified";
#include "cover.hpp"
#include "cert.hpp"
int main(){
 string s;ifstream ed("eden.txt");
 while(getline(ed,s)){
   auto p=Position::from_fen(s);
   assert(gen_C0_predecessors(p).empty());
   missing.insert(p.state_key());missing.insert(p.mirror().state_key());
 }
 assert(missing.size()==1860);
 auto frames=build_all_16875_frames();map<string,int> ids;
 for(int i=0;i<int(frames.size());i++)ids.emplace(build_frame_pos(frames[i]).fen4(),i);
 assert(ids.size()==16875);
 auto frame=[&](const Position& h){
   C0Info info;assert(in_C0_W1_body(h,&info));
   auto skeleton=h;
   for(U n=h.pieces(KNIGHT);n;){
     int sq=take(n);bool lock=false;
     for(int w=0;w<4;w++)if(info.p[w]>=2&&WINGS[w].corner==sq)lock=true;
     if(!lock)skeleton.remove_piece(sq);
   }
   skeleton.turn=WHITE;
   return ids.at(skeleton.fen4());
 };
 vector<array<int,3>> freq(frames.size());
 for(int mode=0;mode<3;mode++){
   string name=mode==0?"seeds":mode==1?"returns":"open";
   ifstream in("out/"+name+"_full.tsv");assert(in);
   long long count=0,plies=0,initial=0;
   while(getline(in,s)){
     istringstream row(s);string id,t,src,u,dst,base,path;
     if(mode!=1)getline(row,id,'\t');
     getline(row,t,'\t');getline(row,src,'\t');getline(row,u,'\t');getline(row,dst,'\t');
     auto h=Position::from_fen(src);int st=stoi(t);
     assert((st==0||st==1)&&h.turn==WHITE&&!h.castling&&reached(h,st));
     assert(reached(h.mirror(),!st));
     if(mode!=1)assert(frame(h)==stoi(id));
     int physical=frame(st?h.mirror():h);
     auto m=Move::from_uci(u);auto z=h.push(m);
     assert(z.fen4()==dst&&!z.castling&&z.effective_ep_square()==NO_SQ&&!in_C0_W1_body(z));
     if(mode==0){
       getline(row,base,'\t');getline(row,path);
       Proof q{Position::from_fen(base),parseLine(path)};
       assert(!q.base.castling&&q.test(!st,z));
       assert(reached(q.base.mirror(),st));
       initial+=q.base.state_key()==root(!st).state_key();
       plies+=q.path.size();
     }else if(mode==1){
       assert((u=="b3a4"||u=="g3h4")&&h.piece_type_at(m.from)==PAWN&&h.piece_type_at(m.to)==KNIGHT);
       assert(z.ep_square==NO_SQ&&!z.has_piece(m.to-8)&&!z.has_piece(m.to-16));
     }
     freq[physical][mode]++;count++;
   }
   cout<<name<<" count "<<count<<" suffix_plies "<<plies<<" initial_bases "<<initial<<endl;
 }
 ifstream file("out/frames_full.tsv");getline(file,s);
 int i=0;
 while(getline(file,s)){
   istringstream row(s);array<long long,16> v{};
   for(auto& x:v)row>>x;
   assert(row&&v[0]==i&&v[14]==freq.at(i)[0]&&v[10]==freq.at(i)[1]&&v[15]==freq.at(i)[2]);
   ++i;
 }
 assert(i==16875);
 cout<<"PASS legal replay, opposite bases, starter and mirror parity, per-physical-frame seeds, returns and open"<<endl;
}
