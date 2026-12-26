// Run after a slice with rules.tsv and seeds.tsv (e.g. 4219..4250).
#include "cr0_constructive_pairer.hpp"
#include <fstream>
using namespace clean_chess;
using namespace p2_03;
#include <memory>
#include <sstream>
using namespace std;
#include "cover.hpp"
#include "cert.hpp"

int main(){
 for(int j=0;j<64;++j)jump[j]=knight_attacks(j);
 ifstream ed("eden.txt");string line;
 while(getline(ed,line)){
   auto x=Position::from_fen(line);
   missing.insert(x.state_key());missing.insert(x.mirror().state_key());
 }
 assert(missing.size()==1860);
 regress();prefixes();
 ifstream rules("out/rules.tsv");
 int mirrors=0;
 while(getline(rules,line)){
   istringstream row(line);
   string tag,id,st,src,mv,dst;
   for(auto field:{&tag,&id,&st,&src,&mv,&dst})getline(row,*field,'\t');
   auto h=Position::from_fen(src).mirror(),x=Position::from_fen(dst).mirror();
   auto m=Move::from_uci(mv).mirror();
   int want=stoi(st);
   assert(reached(h,!want)&&h.push(m).state_key()==x.state_key());
   Proof q;
   assert(direct(h,m,x,want,q)&&q.test(want,x));
   assert(q.rule==(tag=="PxN"?Rule::PawnKnight:Rule::KnightRook));
   ++mirrors;
 }
 assert(mirrors);
 // With a checking knight on f3, every predecessor must
 // displace it. The capture e2xf3 cannot commute past that move.
 for(bool check:{false,true}){
   Position h=root(0);
   if(check){h.remove_piece(G8);h.put_piece(F3,BLACK,KNIGHT);}
   assert(reached(h,0));
   Move m(E2,check?F3:E4);
   auto x=h.push(m);
   int want=1;
   CommuteMemo memo;Proof a,b;
   int fuel=1;
   bool ok=commute(memo,h,m,x,want,a,1,fuel);
   assert(ok==!check);
   int rest=1;
   assert(commute(memo,h,m,x,want,b,1,rest)==ok&&rest==fuel);
   assert(memo.hits==U(ok)&&memo.missHits==U(!ok));
   if(ok)assert(b.test(want,x)&&a.path==b.path);
   int more=2;
   commute(memo,h,m,x,want,b,1,more);
   assert(memo.entries.size()==2);
   memo.sync(1);
   assert(memo.entries.empty());
   rest=1;
   assert(commute(memo,h,m,x,want,b,1,rest)==ok&&rest==fuel);
   assert(memo.hits+memo.missHits==1&&memo.entries.size()==1);

 }

 cout<<"mirrors="<<mirrors<<" success and bounded-miss cache tests passed\n";
}
