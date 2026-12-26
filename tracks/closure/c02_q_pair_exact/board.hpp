#pragma once
#include <algorithm>
#include <array>
#include <bit>
#include <cassert>
#include <cstdint>
#include <deque>
#include <fstream>
#include <iostream>
#include <map>
#include <queue>
#include <set>
#include <sstream>
#include <string>
#include <unordered_map>
#include <unordered_set>
#include <utility>
#include <vector>
#include <omp.h>
#ifdef NDEBUG
#error Assertions required
#endif
using namespace std;
using U=uint64_t;
constexpr U bit(int i){return U(1)<<i;}
int lo(U x){assert(x);return countr_zero(x);}
int take(U& x){int i=lo(x);x&=x-1;return i;}
constexpr int home(int c,int s){return s^(56*c);}
constexpr int step(int c){return c?-8:8;}
constexpr U flip(U x){return __builtin_bswap64(x);}
constexpr U rel(int c,U x){return c?flip(x):x;}
constexpr U inner=0x5e00, back=0x81ULL|bit(4);
constexpr U corners=bit(0)|bit(4);
constexpr U light=0x55aa55aa55aa55aaULL;
constexpr U box=bit(6)|bit(7)|bit(15);
constexpr U mid=0x00ffffffffffff00ULL;
constexpr U leftBox=bit(0)|bit(1)|bit(8);
enum {P,N,B,R,Q,Z,K};
using Count=uint64_t;
const string glyph="pnbrq?k";
U king[64],nn[64],pc[2][64],ray[64][8];
void tables(){
 int dx[]={1,-1,0,0,1,1,-1,-1},dy[]={0,0,1,-1,1,-1,1,-1};
 for(int i=0;i<64;i++){
  for(int j=0;j<64;j++){
   int x=(j%8-i%8),y=(j/8-i/8);
   if(max(abs(x),abs(y))==1)king[i]|=bit(j);
   if(abs(x*y)==2)nn[i]|=bit(j);
   if(abs(x)==1&&abs(y)==1) pc[y<0][i]|=bit(j);
  }
  for(int d=0;d<8;d++)
   for(int x=i%8+dx[d],y=i/8+dy[d];x>=0&&x<8&&y>=0&&y<8;x+=dx[d],y+=dy[d])
    ray[i][d]|=bit(8*y+x);
 }
}
U slides(int i,int t,U occ){
 U a=0;
 for(int d=t==B?4:0;d<(t==R?4:8);d++){
  U l=ray[i][d],b=l&occ;
  if(b)l^=ray[(d==0||d==2||d==4||d==6)?lo(b):63-countl_zero(b)][d];
  a|=l;
 }
 return a;
}
string sq(int i){return i<0?"-":string(1,'a'+i%8)+char('1'+i/8);}
struct Move{
 int a,b,t,cap=Z,prom=Z; bool ep=false;
 bool dp()const{return t==P&&abs(a-b)==16;}
 string str()const{return sq(a)+sq(b)+(prom==Z?"":glyph.substr(prom,1));}
 Move mirror()const{return {a^56,b^56,t,cap,prom,ep};}
};
struct Pos{
 // Canonical Q. Both kings and all rooks explicit.
 U p[2][7]={}; int turn=0,ep=-1;
 bool operator==(const Pos&)const=default;
 U men(int c)const{auto x=p[c];return x[K]|x[P]|x[N]|x[B]|x[R]|x[Q];}
 U occ()const{return men(0)|men(1);}
 int type(int c,int i)const{for(int t=0;t<=K;t++)if(p[c][t]&bit(i))return t;return Z;}
 bool check(int c)const{
  auto y=p[1-c];int k=lo(p[c][K]);if(king[k]&y[K])return true;
  if((nn[k]&y[N])||(pc[c][k]&y[P]))return true;
  U o=occ();
  return (slides(k,B,o)&(y[B]|y[Q]))||(slides(k,R,o)&(y[R]|y[Q]));
 }
 Pos mirror()const{
  Pos v;v.turn=!turn;v.ep=ep<0?-1:ep^56;
  for(int c:{0,1})for(int t=0;t<=K;t++)v.p[!c][t]=flip(p[c][t]);
  return v;
 }
 string fen()const{
  string s;
  for(int r=7;r>=0;r--){
   int z=0;
   for(int f=0;f<8;f++){
    int i=r*8+f;if(!(occ()&bit(i))){z++;continue;}
    if(z)s+=char('0'+z);
    z=0;
    int c=!!(men(1)&bit(i));
    char h=glyph[type(c,i)];
    s+=char(h-(c?0:32));
   }
   if(z)s+=char('0'+z);
   if(r)s+='/';
  }
  return s+(turn?" b ":" w ")+((p[0][K]&bit(4))&&(p[0][R]&1)?"Q ":"- ")+sq(ep);
 }
 bool live(int e)const{
  int c=turn;U a=p[c][P]&pc[!c][e];
  while(a){Pos u=*this;u.p[c][P]^=bit(take(a))|bit(e);u.p[!c][P]^=bit(e-step(c));if(!u.check(c))return true;}
  return false;
 }
 Pos play(Move m)const{
  Pos v=*this;int c=turn;v.turn=!c;v.ep=-1;
  v.p[c][m.t]^=bit(m.a);
  v.p[c][m.prom==Z?m.t:m.prom]|=bit(m.b);
  if(m.cap!=Z)v.p[!c][m.cap]^=bit(m.b-(m.ep?step(c):0));
  if(m.dp()&&v.live((m.a+m.b)/2))v.ep=(m.a+m.b)/2;
  return v;
 }
};
struct Hash{
 size_t operator()(const Pos& x)const{
  U h=x.turn+3*(x.ep+1);
  for(auto& row:x.p)for(U y:row)h=rotl(h,21)*0x9e3779b97f4a7c15ULL+y;
  h^=h>>29;h*=0xbf58476d1ce4e5b9ULL;return h^(h>>32);
 }
};
Pos start(int c=0){
 Pos u;u.turn=c;
 for(int j:{0,1})for(int t=0;t<=K;t++)u.p[j][t]=rel(j,array<U,7>{65280,66,36,129,8,0,16}[t]);
 return u;
}
// All orthodox non-castle moves, optionally retaining Q.
template<class F> void moves(const Pos& u,F emit,bool retain=true){
 int c=u.turn;U o=u.occ(),opp=u.men(!c)&~u.p[!c][K]&~(retain?corners:0);
 for(int t=0;t<=K;t++){
  U from=u.p[c][t]&~(retain?corners:0);while(from){
   int i=take(from);U m=0;
   if(t==P){
    m=pc[c][i]&(opp|(u.ep<0?0:bit(u.ep)));
    int j=i+step(c);
    if(!(bit(j)&o)){m|=bit(j);if(home(c,i)/8==1&&!(o&bit(j+step(c))))m|=bit(j+step(c));}
   }else m=(t==N?nn[i]:t==K?king[i]:slides(i,t,o))&(~o|opp);
   while(m){
    int j=take(m);bool ep=t==P&&j==u.ep;
    Move a{i,j,t,ep?P:u.type(!c,j),Z,ep};
    auto test=[&](){Pos v=u.play(a);if(!v.check(c))emit(a,v);};
    if(t==P&&home(c,j)/8==7){for(a.prom=N;a.prom<=Q;a.prom++)test();}
    else test();
   }
  }
 }
}
using Line=vector<Move>;
Line reflected(Line a){for(auto& m:a)m=m.mirror();return a;}
Pos replay(int c,const Line& a){
 Pos u=start(c);
 for(auto m:a){
  bool ok=false;Pos w;
  moves(u,[&](Move b,const Pos& v){if(b.str()==m.str()){ok=true;w=v;}});
  assert(ok);u=w;
 }
 return u;
}
