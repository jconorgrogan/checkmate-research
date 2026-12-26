#include "frames.hpp"
#include <atomic>
#include <filesystem>
#include <mutex>
#include <sstream>
using namespace std;
filesystem::path outputDir="unified";
#include "cover.hpp"
#include "cert.hpp"

// Keep the production search unchanged. Independently displace the king
// rather than the waiting rook. Reverse the two king locations only after
// the hostile corner knight has returned.
Line repair(Move exit,int blackWing){
 bool f=exit.from==F2;
 auto W=f?Move(A1,B1):Move(H1,G1);
 auto B=blackWing==0?Move(A8,B8):Move(H8,G8);
 auto reverse=[](Move m){return Move(m.to,m.from);};
 auto N=f?parseLine("h1f2 f2e4 e4f6"):parseLine("a1c2 c2d4 d4c6");
 auto K=f?parseLine("e1f2 f2e3 e3f3 f3f2 f2e1"):parseLine("d1c2 c2d3 d3c3 c3c2 c2d1");
 Line path{exit,N[0],W,N[1],reverse(W),N[2]};
 for(int k=0;k<5;k++){
   if(k)path.push_back((k&1)?B:reverse(B));
   path.push_back(K[k]);
 }
 path.insert(path.end(),{reverse(N[2]),W,reverse(N[1]),reverse(W),reverse(N[0]),f?Move(E1,D1):Move(D1,E1)});
 return path;
}
Line assemble(int st,const Position& target){
 Line l;assert(assemble_C0_state(st,target,l));
 auto z=root(st);
 assert(play(z,l)&&z.state_key()==target.state_key());
 // The assembler starts with a rights-stripping loop. Remove any exact
 // return to the actual zero-rights root, since it changes no legal key.
 size_t skip=0;auto start=root(st);z=start;
 for(size_t k=0;k<l.size();k++){
   z=z.push(l[k]);
   if(z.state_key()==start.state_key())skip=k+1;
 }
 l.erase(l.begin(),l.begin()+skip);
 z=start;assert(play(z,l)&&z.state_key()==target.state_key());
 return l;
}
int main(){
 for(int i=0;i<64;++i)jump[i]=knight_attacks(i);
 ifstream ed("eden.txt");string line;
 while(getline(ed,line)){
   auto x=Position::from_fen(line);
   missing.insert(x.state_key());missing.insert(x.mirror().state_key());
 }
 assert(missing.size()==1860);
 regress();prefixes();
 auto frames=build_all_16875_frames();
 map<string,int> ids;
 for(int i=0;i<int(frames.size());i++)ids.emplace(build_frame_pos(frames[i]).fen4(),i);
 ifstream in("out/open_full.tsv");
 ofstream out("unified/candidates.tsv");
 out<<"scan_id\tstarter\tsource\tmove\tlanding\tphysical_id\topposite_base\trepair_suffix\twhite_start_uci\tblack_start_uci\n";
 int n=0;
 while(getline(in,line)){
   istringstream row(line);string f[5];for(auto& col:f)getline(row,col,'\t');
   int st=stoi(f[1]),i=stoi(f[0]);auto h=Position::from_fen(f[2]),x=Position::from_fen(f[4]);
   auto m=Move::from_uci(f[3]);
   auto skeleton=build_frame_pos(frames[i]);
   auto reflected=skeleton.mirror();reflected.turn=WHITE;
   int physical=st?ids.at(reflected.fen4()):i;
   assert(reached(h,st)&&h.is_legal(m)&&h.push(m).state_key()==x.state_key()&&!in_C0_W1_body(x));
   int waits=0;for(auto w:h.legal_moves())if(h.piece_type_at(w.from)==KNIGHT&&!h.is_capture(w))waits++;
   int after=0;auto tmp=x;tmp.turn=WHITE;
   for(auto w:tmp.legal_moves())if(tmp.piece_type_at(w.from)==KNIGHT&&!tmp.is_capture(w))after++;
   Proof q;int fuel=20;
   bool d=direct(h,m,x,!st,q),c=commute(h,m,x,!st,q,3,fuel);
   cout<<"scan "<<i<<" physical "<<physical<<" direct "<<d<<" commute "<<c<<" remaining fuel "<<fuel<<" quiet white knight before/after "<<waits<<"/"<<after<<endl;
   assert(!d&&!c&&after==0);
   Position base=h;int king=h.king_square(WHITE);base.remove_piece(king);
   base.put_piece(king==D1?E1:D1,WHITE,KING);
   auto suffix=repair(m,h.piece_type_at(A8)==ROOK?0:1);
   Proof p{base,suffix};assert(p.test(!st,x));
   Line games[2];
   games[st]=assemble(st,h);games[st].push_back(m);
   games[!st]=assemble(!st,base);games[!st].insert(games[!st].end(),suffix.begin(),suffix.end());
   for(int t=0;t<2;t++){auto z=root(t);assert(play(z,games[t])&&z.state_key()==x.state_key());}
   out<<line<<'\t'<<physical<<'\t'<<base.fen4()<<'\t'<<fmt(suffix)<<'\t'<<fmt(games[0])<<'\t'<<fmt(games[1])<<'\n';
   cout<<"  plies "<<games[0].size()<<" "<<games[1].size()<<" suffix "<<fmt(suffix)<<endl;
   ++n;
 }
 out.close();assert(out&&n==8);
}
