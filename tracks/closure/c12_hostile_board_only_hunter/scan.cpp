#include "clean_chess.hpp"
#include <iostream>
#include <set>
using namespace std;
using namespace clean_chess;
long long nodes[8],mates[8],checks[8],ep[8],promo[8],doublec[8];
int depth;
set<string> uniq;
void visit(const Position&p,int d,const string&id,string& path){
 nodes[d]++;
 if(p.in_check()){
 checks[d]++;
 if(p.is_checkmate()){
 mates[d]++; uniq.insert(p.fen4());
 cout<<id<<"\t"<<d<<"\t"<<path<<"\t"<<p.fen4()<<'\n';return;
 }}
 if(d==depth)return;
 for(auto m:p.legal_moves()){
 auto len=path.size();
 path+=" "+m.to_uci();
 visit(p.make_move_unchecked(m),d+1,id,path);path.resize(len);
 }
}
int main(int argc,char**argv){
 depth=stoi(argv[1]);int n=0;
 for(string s;getline(cin,s);){
 n++;auto k=s.find_last_of('\t');
 Position p=Position::from_fen(s.substr(k+1));
 if(argc>2){p=p.push_uci("e1g1");assert(p.castling==0);}
 string path;
 visit(p,0,argc>2?to_string(n):s.substr(0,k),path);
 }
 cerr<<n<<" roots, "<<uniq.size()<<" distinct\n";
 for(int d=0;d<=depth;d++)cerr<<d<<" "<<nodes[d]<<" "<<checks[d]<<" "<<mates[d]<<"\n";
}
