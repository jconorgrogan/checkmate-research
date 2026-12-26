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
 for(int j=0;j<64;j++)jump[j]=knight_attacks(j);
 ifstream ed("eden.txt");string line;
 while(getline(ed,line)){
   auto x=Position::from_fen(line);
   missing.insert(x.state_key());missing.insert(x.mirror().state_key());
 }
 assert(missing.size()==1860);
 ofstream o("out/rules.tsv");
 int records=0;Memo memo;
 while(getline(cin,line)){
   istringstream row(line);
   string fen,move;
   getline(row,fen,'\t');getline(row,move,'\t');
   Position h=Position::from_fen(fen);Move m=Move::from_uci(move);
   auto z=h.push(m);C0Info info;
   assert(in_C0_W1_body(h,&info)&&!in_C0_W1_body(z));
   int st=info.phi;
   Proof proof;
   assert(wing_pair(h,m,z,!st,proof)&&proof.test(!st,z));
   Line w,b;
   bool first=assemble_C0_state(st,h,w),second=assemble_C0_state(!st,proof.base,b);
   cout<<move<<" "<<first<<" "<<second<<endl;
   assert(first&&second);
   for(int budget:{1,20}){
     Proof a,b1;
     int f=budget,g=budget;
     bool success=commute(memo,h,m,z,!st,a,3,f);
     U before=memo.hits,neg=memo.negative;
     assert(commute(memo,h,m,z,!st,b1,3,g)==success);
     assert(memo.hits==before+1&&f==g&&memo.negative==neg+!success);
     if(success)assert(a.test(!st,z)&&b1.test(!st,z)&&a.path==b1.path);
   }
   w.push_back(m);b.insert(b.end(),proof.path.begin(),proof.path.end());
   for(int mirror:{0,1}){
     if(mirror){
       for(auto& v:w)v=v.mirror();
       for(auto& v:b)v=v.mirror();
       st=!st;m=m.mirror();z=z.mirror();h=h.mirror();
     }
     auto p=root(st),q=root(!st);
     assert(play(p,w)&&p.state_key()==z.state_key());
     assert(play(q,b)&&q.state_key()==z.state_key());
     o<<st<<'\t'<<m.to_uci()<<'\t'<<h.fen4()<<'\t'<<z.fen4()<<'\t'<<fmt(w)<<'\t'<<fmt(b)<<'\n';
     ++records;
   }
 }
 cout<<"memo hits "<<memo.hits<<" negative "<<memo.negative<<endl;
 assert(memo.hits>memo.negative&&memo.negative&&records==74);
 cout<<"dual records "<<records<<endl;
}
