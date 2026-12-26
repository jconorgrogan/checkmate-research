#include "clean_chess.hpp"
#include <queue>
#include <iostream>
using namespace std;
using namespace clean_chess;
using U=uint64_t;
int pop(U&b){int s=countr_zero(b);b&=b-1;return s;}
int distN[64][64];
void setup(){
 for(int i=0;i<64;i++)for(int j=0;j<64;j++)distN[i][j]=i==j?0:(knight_attacks(i)&bb_sq(j)?1:99);
 for(int k=0;k<64;k++)for(int i=0;i<64;i++)for(int j=0;j<64;j++)distN[i][j]=min(distN[i][j],distN[i][k]+distN[k][j]);
}
// Positive search only. No impossibility claims from this generator.
int score(const Position&p){
 int v=(p.king_square(BLACK)!=E8?5:0)+(p.king_square(WHITE)!=G1?5:0);
 for(auto c:{WHITE,BLACK}){
 U n=p.pieces(c,KNIGHT);
 int a=c?B8:B1,b=c?G8:F3;
 if(popcount(n)==2){
 int i=pop(n),j=pop(n);
 v+=min(distN[a][i]+distN[b][j],distN[a][j]+distN[b][i]);
 }else v+=10-4*popcount(n);
 U pawns=p.pieces(c,PAWN);
 while(pawns){int i=pop(pawns);v+=5*abs(sq_rank(i)-(c?6:1));}
 U r=p.pieces(c,ROOK)&~(c?(bb_sq(A8)|bb_sq(H8)):(bb_sq(A1)|bb_sq(F1)));
 v+=3*popcount(r);
 }
 return v;
}
struct Item {Position p;int parent,depth;Move move;};
int main(int argc,char**argv){
 setup();int limit=stoi(argv[1]);int id=0,nfail=0,tot=0,peak=0;
 for(string row;getline(cin,row);){
 ++id;auto x=Position::from_fen(row.substr(row.rfind('\t')+1)).push_uci("e1g1");
 auto anchor=Position::startpos();
 anchor.castling=0;anchor.remove_piece(F1);anchor.remove_piece(E1);anchor.remove_piece(G1);anchor.remove_piece(H1);
 anchor.put_piece(F1,WHITE,ROOK);anchor.put_piece(G1,WHITE,KING);anchor.put_piece(F3,WHITE,KNIGHT);
 for(int i:{D1,D8})if(x.piece_type_at(i)!=QUEEN)anchor.remove_piece(i);
 vector<Item> pool{{x,-1,0,{}}};
 unordered_map<StateKey,int,StateKeyHash> seen;
 priority_queue<pair<int,int>> pq;pq.emplace(0,0);
 int hit=-1,work=0;
 while(!pq.empty()&&work++<limit){
 int k=pq.top().second;pq.pop();auto [p,pa,d,m]=pool[k];
 if(work<35)cerr<<score(p)<<" "<<p.fen4()<<endl;
 if(p.bb==anchor.bb){hit=k;break;}
 Color c=!p.turn;
 auto undo=[&](int a,int b,bool take=false){
 if(p.has_piece(a))return;
 Position q=p;q.turn=c;q.remove_piece(b);q.put_piece(a,c,p.piece_type_at(b));
 if(take)q.put_piece(b,!c,KNIGHT);
 if(q.in_check(!c))return;
 if(!seen.emplace(q.state_key(),1).second)return;
 pq.emplace(-5*score(q)-2*d,pool.size());pool.push_back({q,k,d+1,Move(a,b)});
 };
 U n=p.pieces(c,KNIGHT);
 while(n){int b=pop(n);U dest=knight_attacks(b)&~p.occ_all;while(dest)undo(pop(dest),b);}
 if(c==WHITE){
 if(!p.pieces(WHITE,KNIGHT)&&p.king_square(c)==G1)undo(H1,G1);
 if(p.king_square(c)==H1)undo(G1,H1);
 }
 if(c&&p.king_square(c)==D8)undo(E8,D8);
 for(auto [a,b]:{pair{A1,B1},pair{A1,A2},pair{A8,B8},pair{A8,A7},pair{H8,G8},pair{H8,H7}})if(p.pieces(c,ROOK)&bb_sq(b))undo(a,b);
 U pawns=p.pieces(c,PAWN)&~(c?BB_RANK_7:BB_RANK_2);
 while(pawns){
 int b=pop(pawns),a=b+(c?8:-8);
 if(sq_rank(a)==(c?6:1))undo(a,b);
 if(sq_rank(a)!=(c?6:1)&&b==H4){if(!p.has_piece(G3))undo(G3,b,true);continue;}
 
 if(popcount(p.pieces(!c,KNIGHT))<2){
 for(int f:{-1,1})if(sq_file(a)+f>=0&&sq_file(a)+f<8)undo(a+f,b,true);
 }}
 }
 tot+=work;peak=max(peak,work);
 if(hit<0){++nfail;cerr<<id<<" "<<x.fen4()<<'\n';continue;}
 auto p=pool[hit].p;cout<<id<<'\t'<<p.fen4()<<'\t';
 for(int k=hit;k>0;k=pool[k].parent){
 auto m=pool[k].move;cout<<m.to_uci()<<' ';p=p.push(m);}
 assert(p.state_key()==x.state_key());cout<<'\t'<<p.fen4()<<'\n';
 }
 cerr<<"fail="<<nfail<<" work="<<tot<<" peak="<<peak<<endl;
}
