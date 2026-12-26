#include "frames.hpp"
#include <sstream>
using namespace std;
#include "cover.hpp"
#include "cert.hpp"
int main(){
 for(int j=0;j<64;j++)jump[j]=knight_attacks(j);
 ifstream ed("eden.txt");string line;
 while(getline(ed,line)){auto x=Position::from_fen(line);missing.insert(x.state_key());missing.insert(x.mirror().state_key());}
 string id,s,h,m,x;
 while(getline(cin,id,'\t')&&getline(cin,s,'\t')&&getline(cin,h,'\t')&&getline(cin,m,'\t')&&getline(cin,x)){
   Proof q;auto p=Position::from_fen(h);auto mv=Move::from_uci(m);
   bool success=direct(p,mv,p.push(mv),!stoi(s),q);
   if(!success)cout<<id<<' '<<h<<' '<<m<<endl;
 }
}
