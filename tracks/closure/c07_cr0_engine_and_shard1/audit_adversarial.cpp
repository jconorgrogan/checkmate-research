// Local adversarial check. Reuses production capture and Cover code unchanged.
#include "frames.hpp"
#include <atomic>
#include <filesystem>
#include <mutex>
#include <sstream>
using namespace std;
filesystem::path outputDir="audit";
#include "cover.hpp"
#include "cert.hpp"

size_t check_component(const Position& x,U pins){
 Cover normal(x,pins),dense(x,pins);
 auto pos=[&](const Position& p,Color c){
    int k=normal.s[c].idx(p.pieces(c,KNIGHT),p.pieces(c,ROOK));
    auto& army=normal.s[c].v.at(k);
    assert(army.n==p.pieces(c,KNIGHT)&&army.r==p.pieces(c,ROOK));
    return k;
 };
 int i=pos(x,WHITE),j=pos(x,BLACK);
 normal.fillFrom(x,i,j);
 dense.hit[1][j*dense.pitch[1]+i/64]|=bit(i%64);
 dense.dense({i*dense.n[1]+j},0,1);
 assert(dense.hit[0]==normal.hit[0]&&dense.hit[1]==normal.hit[1]);
 // Full legal-move BFS restricted to the Cover move types, with exact key
 // equality and no bit-table lookup in successor or visited-set decisions.
 unordered_set<StateKey,StateKeyHash> seen{x.state_key()};
 deque<Position> todo{x};
 while(!todo.empty()){
   auto p=todo.front();todo.pop_front();
   int a=pos(p,p.turn),b=pos(p,!p.turn);
   assert(normal.hit[p.turn][a*normal.pitch[p.turn]+b/64]&bit(b%64));
   for(auto m:p.legal_moves()){
     if(p.is_capture(m))continue;
     if(p.piece_type_at(m.from)==KNIGHT){
       if(pins&bit(m.from))continue;
     }else if(p.piece_type_at(m.from)==ROOK){
       if(!(king_attacks(m.from)&bit(m.to)))continue;
       bool allowed=false;
       for(int w=2*p.turn;w<2*p.turn+2;++w)
         if((wings[w]&bit(m.from))&&(wings[w]&bit(m.to)))allowed=true;
       if(!allowed)continue;
     }else continue;
     auto y=p.make_move_unchecked(m);
     if(p.turn==BLACK&&y.in_check())continue;
     if(seen.insert(y.state_key()).second)todo.push_back(y);
   }
 }
 size_t bits=0;
 for(int c:{0,1})for(U w:normal.hit[c])bits+=popcount(w);
 assert(bits==seen.size());
 return bits;
}

int main(){
 for(int i=0;i<64;++i)jump[i]=knight_attacks(i);
 ifstream ed("eden.txt");string line;
 while(getline(ed,line)){
   auto x=Position::from_fen(line);
   missing.insert(x.state_key());missing.insert(x.mirror().state_key());
 }
 assert(missing.size()==1860);
 auto all=build_all_16875_frames();
 ifstream in("out/seeds_shard1.tsv");
 map<string,int> rows,accepted,checked;
 size_t components=0,states=0;
 bool didLarge=false,didCheck=false,didSmall=false;
 int traps=0,cross=0;
 while(getline(in,line)){
   istringstream row(line);string f[7];
   for(auto& col:f)getline(row,col,'\t');
   if(f[3]!="c2b3"&&f[3]!="f2g3"&&f[3]!="c6b8"&&f[3]!="f6g8")continue;
   ++rows[f[3]];
   auto h=Position::from_fen(f[2]),x=Position::from_fen(f[4]);
   auto m=Move::from_uci(f[3]);int want=!stoi(f[1]);
   Proof a,b;
   bool ok=captureRule(h,m,x,want,a);
   assert(ok==captureRule(h.mirror(),m.mirror(),x.mirror(),!want,b));
   if(ok){
     assert(a.test(want,x)&&b.test(!want,x.mirror()));
     assert(fmt(a.path)==f[6]&&a.base.fen4()==f[5]);
     ++accepted[f[3]];
     if(h.piece_type_at(m.from)==PAWN&&h.pieces(BLACK,KNIGHT)&bit(m.to==B3?A1:H1)){
       ++traps;if(h.piece_type_at(a.path.at(2).from)==KING)++cross;
     }
   }
   assert(!captureRule(h,m,x,!want,b));
   auto bad=x;bad.turn=WHITE;assert(!captureRule(h,m,bad,want,b));
   bad=x;bad.castling=CR_ALL;assert(!captureRule(h,m,bad,want,b));
   auto src=h;src.remove_piece(m.to);assert(!captureRule(src,m,x,want,b));
   if(!checked[f[3]]){
     for(U n=h.pieces(BLACK,KNIGHT)&~bit(m.to);n;){
       int from=take(n);
       for(U q=jump[h.king_square(WHITE)]&~h.occ_all;q;){
         auto z=h;z.remove_piece(from);z.put_piece(take(q),BLACK,KNIGHT);
         C0Info info;
         if(!in_C0_W1_body(z,&info)||!reached(z,info.phi))continue;
         assert(z.in_check()&&!z.is_legal(m));
         assert(!captureRule(z,m,z.make_move_unchecked(m),!info.phi,b));
         checked[f[3]]++;
       }
     }
   }
   if(!didLarge||!didSmall){
     auto fixed=build_frame_pos(all.at(stoi(f[0])));
     U lock=fixed.pieces(KNIGHT)&x.pieces(KNIGHT);
     if(h.piece_type_at(m.from)==KNIGHT)lock|=bit(m.to);
     int freeCount=popcount(x.pieces(KNIGHT)&~lock);
     if((freeCount==1&&!didSmall)||(freeCount==3&&!didLarge)){
       Cover probe(x,lock);
       int product=probe.n[0]*probe.n[1];
       if(product>350000||(freeCount==3&&product<50000))continue;
       size_t count=check_component(x,lock);
       states+=count;++components;
       cout<<"literal component "<<f[0]<<" "<<f[3]<<" axis product "<<product<<" states "<<count<<endl;
       (freeCount==1?didSmall:didLarge)=true;
     }
   }
 }
 for(auto [name,n]:rows){
   assert(checked[name]&&accepted[name]);
   cout<<name<<" rows "<<n<<" direct matches "<<accepted[name]<<" ignored-check negatives "<<checked[name]<<endl;
 }
 assert(rows.size()==4&&traps&&cross);
 cout<<"corner knight direct matches "<<traps<<" early king crossings "<<cross<<endl;
 // A legal landing with a white checking knight. Black cannot answer
 // this check with any of the allowed noncapturing N/R moves.
 ifstream seeds("out/examples_shard1.tsv");
 while(getline(seeds,line)){
   istringstream row(line);string f[7];
   for(auto& col:f)getline(row,col,'\t');
   if(f[0]!="5")continue;
   auto x=Position::from_fen(f[6]);
   if(!x.in_check())continue;
   auto h=Position::from_fen(f[4]);auto m=Move::from_uci(f[5]);
   U lock=build_frame_pos(all.at(stoi(f[2]))).pieces(KNIGHT)&x.pieces(KNIGHT);
   if(h.piece_type_at(m.from)==KNIGHT&&h.piece_type_at(m.to)!=KNIGHT)lock|=bit(m.to);
   assert(x.in_check());
   assert(check_component(x,lock)==1);
   ++components;++states;didCheck=true;break;
 }
 cout<<"components "<<components<<" exact keys "<<states<<" small "<<didSmall<<" large "<<didLarge<<" checking "<<didCheck<<endl;
 assert(didLarge&&didSmall&&didCheck);
}
