#include "clean_chess.hpp"
#include <iostream>
#include <set>
using namespace clean_chess;
using namespace std;
using U=uint64_t;
int pop(U& x){int a=countr_zero(x);x&=x-1;return a;}
U nodes,arcs,uncastle,unep,unprom,rootArcs;
struct Arc{Position p;Move m;};
// An overgraph of reachable states. No attempt to infer which victims
// could historically have arrived, or how many promotions were required.
template<class Emit> void parents(const Position& t,bool projected,Emit emit){
 ++nodes; Color c=!t.turn;const int dir=c==WHITE?8:-8;
 const int home=c==WHITE?0:56;
 const int goalEP=t.effective_ep_square();
 assert(!t.in_check(c));
 auto expand=[&](Position p,Move m,bool isep=false,bool castle=false){
  p.turn=c;p.castling=15;p.ep_square=-1;
  int maxcr=p.clean_castling_rights();p.castling=maxcr;
  if(!p.is_valid())return;
  // Child EP can only come from the matching double.
  if(goalEP!=-1&&(p.piece_type_at(m.from)!=PAWN||m.from+dir!=goalEP||m.to!=goalEP+dir))return;
  // Enumerate each effective ep choice (including one declined by m).
  int eps[9],n=0;
  if(!isep)eps[n++]=-1;
  U victims=p.pieces(!c,PAWN)&(c==WHITE?0xff00000000ULL:0xff000000ULL);
  while(victims){
   int sq=pop(victims),ep=sq+dir;
   if((isep&&m.to!=ep)||p.has_piece(ep)||p.has_piece(ep+dir))continue;
   p.ep_square=ep;
   if(!p.has_legal_en_passant())continue;
   auto a=p;a.remove_piece(sq);a.put_piece(ep+dir,!c,PAWN);a.turn=!c;a.ep_square=-1;
   if(a.in_check(c))continue;
   // It really can be preceded locally by this double.
   if(projected)assert(a.push(Move(ep+dir,sq)).state_key()==p.state_key());
   eps[n++]=ep;
  }
  for(int i=0;i<n;i++){
   p.ep_square=eps[i];
   // All other moves have reciprocal geometry below and the mover is safe
   // in the supplied child. Use strict replay too at every mating root.
   for(int mask=maxcr;;mask=(mask-1)&maxcr){
    p.castling=mask;
    if((!castle||p.is_legal(m))){
     auto q=p.make_move_unchecked(m);
     if((projected||q.castling==t.castling)&&q.effective_ep_square()==goalEP){
      assert(q.bb==t.bb&&q.turn==t.turn);
      if(projected){assert(p.is_legal(m)&&q.is_checkmate());++rootArcs;}
      ++arcs;emit(p,m);
     }
    }
    if(!mask)break;
   }
  }
 };
 auto ordinary=[&](int a,int b,PieceType pt,PieceType promo=NONE){
  Position p=t;p.remove_piece(b);p.put_piece(a,c,pt);
  Move m(a,b,promo);
  bool pawn=pt==PAWN,diag=sq_file(a)!=sq_file(b);
  if(!pawn||!diag)expand(p,m);
  if(pawn&&!diag)return;
  for(int v=1;v<=5;v++){
   p.put_piece(b,!c,PieceType(v));expand(p,m);
  }
  if(pawn&&sq_rank(b)==(c==WHITE?5:2)&&!t.has_piece(b-dir)){
   p.remove_piece(b);p.put_piece(b-dir,!c,PAWN);expand(p,m,true);
  }
 };
 U own=t.occ[c];
 while(own){
  int b=pop(own);auto pt=t.piece_type_at(b);
  U a=0;
  switch(pt){
   case KNIGHT:a=knight_attacks(b);break;
   case BISHOP:a=bishop_attacks(b,t.occ_all);break;
   case ROOK:a=rook_attacks(b,t.occ_all);break;
   case QUEEN:a=queen_attacks(b,t.occ_all);break;
   case KING:a=king_attacks(b);break;
   default:break;
  }
  a&=~t.occ_all;
  while(a)ordinary(pop(a),b,pt);
  if(pt==PAWN||(pt!=KING&&sq_rank(b)==(c==WHITE?7:0))){
   a=pawn_attacks(!c,b)|bb_sq(b-dir);
   if(sq_rank(b)==(c==WHITE?3:4)&&!t.has_piece(b-dir))a|=bb_sq(b-2*dir);
   a&=~t.occ_all;
   while(a)ordinary(pop(a),b,PAWN,pt==PAWN?NONE:pt);
  }
 }
 for(int side:{-1,1}){
  int a=home+4,b=a+side*2,r=a+side,h=home+(side==1?7:0);
  if(t.king_square(c)!=b||!(t.pieces(c,ROOK)&bb_sq(r))||t.has_piece(a)||t.has_piece(h))continue;
  auto p=t;p.remove_piece(b);p.remove_piece(r);p.put_piece(a,c,KING);p.put_piece(h,c,ROOK);
  expand(p,Move(a,b),false,true);
 }
}
int main(){
 assert(__cplusplus>=202002L); int rows=0;
 set<string> done;
 ofstream log("frontier.tsv");
 for(string s;getline(cin,s);){
  istringstream f(s);string tag,fen,g;getline(f,tag,'\t');getline(f,fen,'\t');
  auto t=Position::from_fen(fen);assert(t.is_valid()&&t.castling==0);
  bool mate=t.is_checkmate();
  assert(mate||tag.starts_with("base_")||tag.starts_with("S2base_"));
  if(mate&&done.insert(fen).second){
   set<string> mv;int n=0;
   parents(t,true,[&](const Position&p,Move m){
    ++n;mv.insert(m.to_uci()+(p.is_en_passant(m)?"ep":""));
   });
   assert(n>0);log<<tag<<'\t'<<fen<<'\t'<<n<<'\t';
   for(auto u:mv)log<<u<<" ";
   log<<"\n";
  }
  for(Color start:{WHITE,BLACK}){
   assert(getline(f,g,'\t'));istringstream in(g);
   vector<Arc> path;auto p=Position::startpos();p.turn=start;
   for(string u;in>>u;){
    auto m=Move::from_uci(u);path.push_back({p,m});p=p.push(m);assert(p.is_valid());
   }
   assert(p.state_key()==t.state_key());
   // Exhaust all incoming arcs of each visited vertex. Descend on
   // the proof-ordered branch. Both array hits refute exclusion.
   auto q=t;
   while(!path.empty()){
    auto [prev,m]=path.back();path.pop_back();int hits=0;Position next;
    parents(q,false,[&](const Position&a,Move u){
     if(u==m&&a.state_key()==prev.state_key()){next=a;hits++;}
    });
    assert(hits==1&&next.push(m).state_key()==q.state_key());
    unep+=next.is_en_passant(m);uncastle+=next.is_castling(m);unprom+=m.promo!=NONE;
    q=next;
   }
   auto root=Position::startpos();root.turn=start;assert(q.state_key()==root.state_key());
  }
  if(++rows%5000==0)cerr<<rows<<' '<<nodes<<' '<<arcs<<"\n";
 }
 cerr<<"rows="<<rows<<" mates="<<done.size()<<" projectedArcs="<<rootArcs<<" nodes="<<nodes<<" arcs="<<arcs<<" unep="<<unep<<" uncastle="<<uncastle<<" unprom="<<unprom<<endl;
}
