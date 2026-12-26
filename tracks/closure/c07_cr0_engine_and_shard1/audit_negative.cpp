#include "cr0_constructive_pairer.hpp"
#include <filesystem>
#include <fstream>
#include <sstream>
#include <atomic>
#include <mutex>
using namespace std;
using namespace clean_chess;
using namespace p2_03;
filesystem::path outputDir="audit";
#include "cover.hpp"
#include "cert.hpp"
int main(){
 for(int i=0;i<64;++i)jump[i]=knight_attacks(i);
 ifstream in("audit/pins.tsv");string fen,u;int n=0;
 while(getline(in,fen,'\t')&&getline(in,u)){
   Position p=Position::from_fen(fen);
   Move m=Move::from_uci(u);
   assert(!p.is_legal(m));
   Proof q;
   for(int st:{0,1})assert(!captureRule(p,m,p.make_move_unchecked(m),st,q));
   ++n;
 }
 assert(n==8);
 auto phantom=root(0).push(Move(E2,E4)),absent=phantom;
 absent.ep_square=NO_SQ;
 assert(phantom.ep_square==E3&&absent.state_key()==phantom.state_key());
 auto active=Position::from_fen("7k/8/8/3pP3/8/8/8/K7 w - d6");
 absent=active;absent.ep_square=NO_SQ;
 assert(active.effective_ep_square()==D6&&active.state_key()!=absent.state_key());
 cout<<"C++ rejects all 8 pinned captures and distinguishes effective from phantom EP"<<endl;
}
