// Construct literal dual-start games, independent of the Eden reachability test.
#include "frames.hpp"
#include <sstream>
using namespace std;
#include "cover.hpp"
#include "cert.hpp"
int main(int argc,char**argv){
 assert(argc==3);
 ifstream in(argv[1]);ofstream out(argv[2]);assert(in&&out);
 set<pair<string,string>> done;
 string line;
 while(getline(in,line)){
   string i,t,h,m,x,b,q,r;istringstream row(line);
   getline(row,i,'\t');getline(row,t,'\t');getline(row,h,'\t');getline(row,m,'\t');
   getline(row,x,'\t');getline(row,b,'\t');getline(row,q,'\t');getline(row,r);
   if(done.count({m,t})||r=="OPEN")continue;
   auto u=Position::from_fen(h),v=Position::from_fen(b),z=Position::from_fen(x);
   int st=stoi(t);Line first,second;
   if(!assemble_C0_state(st,u,first)||!assemble_C0_state(!st,v,second))continue;
   auto p=root(st),a=root(!st);
   if(!play(p,first)||!play(a,second)||p.state_key()!=u.state_key()||a.state_key()!=v.state_key())continue;
   assert(p.push(Move::from_uci(m)).state_key()==z.state_key()&&play(a,parseLine(q))&&a.state_key()==z.state_key());
   done.emplace(m,t);out<<line<<'\t'<<fmt(first)<<'\t'<<fmt(second)<<'\n';
 }
 cout<<done.size()<<" literal dual games"<<endl;
}
