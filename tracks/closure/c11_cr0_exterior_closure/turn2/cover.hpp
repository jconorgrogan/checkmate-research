#pragma once
// Exact Cartesian propagation, after A02's cover.hpp. Each bit denotes
// two specific armies. Only knights and unit steps of wing rooks move.
using U=uint64_t;
constexpr U bit(int i){return U(1)<<i;}
int take(U& x){int i=countr_zero(x);x&=x-1;return i;}
U jump[64];
constexpr U wings[4]={259,0x80c0,0x0301000000000000ULL,0xc080000000000000ULL};
struct Army{
 U n,r,used;
 int first=0,last=0;bool check=false;
};
struct Axis{
 vector<Army> v;
 vector<int> adj;
 int rank[64]{},ways=0,nk=0,offset[256]{};
 U lock=0;
 int idx(U n,U r)const{
   int k=rankOf(n,r);
   assert(unsigned(k)<v.size()&&v[k].n==n&&v[k].r==r);
   return k;
 }
 int rankOf(U n,U r)const{
   int a=offset[code(r)];
   n^=lock;
   if(nk){assert(n);a+=rank[take(n)];if(nk==2){assert(n);int i=rank[countr_zero(n)];a+=i*(i-1)/2;}}
   return a;
 }
 static unsigned code(U r){
   U b=r|(r>>48);
   return (b&3)|((b>>4)&12)|((b>>4)&16)|((b>>10)&32);
 }
 void build(const Position& p,Color c,U fixed,U pins){
   lock=p.pieces(c,KNIGHT)&pins;
   nk=popcount(p.pieces(c,KNIGHT)^lock);
   U attack=knight_attacks(p.king_square(!c)); U ban=fixed|(c==BLACK?attack:0);
   U squares=~ban;
   int l=0;for(U q=squares;q;)rank[take(q)]=l++;
   ways=nk==0?1:nk==1?l:l*(l-1)/2;
   U r0=p.pieces(c,ROOK);
   U a=(r0&wings[2*c])?wings[2*c]&~fixed:0;
   U b=(r0&wings[2*c+1])?wings[2*c+1]&~fixed:0;
   do{
     U ra=a?bit(take(a)):0,y=b;
     do{
       U r=ra|(y?bit(take(y)):0);
       offset[code(r)]=int(v.size());
       auto add=[&](U n){n|=lock;assert(rankOf(n,r)==(int)v.size());v.push_back({n,r,(n^lock)|r,0,0,bool(n&attack)});};
       if(!nk)add(0);
       else for(U x=squares;x;){
         U hi=bit(take(x));
         if(nk==1)add(hi);
         else for(U z=squares&(hi-1);z;)add(hi|bit(take(z)));
       }
     }while(y);
   }while(a);
   for(auto& z:v){
     z.first=adj.size();
     auto link=[&](U n,U r){
       int k=idx(n,r);
       assert(k>=0&&k<(int)v.size()&&v[k].n==n&&v[k].r==r);
       adj.push_back(k);
     };
     if(!(z.r&z.n)){
       for(U q=z.n^lock;q;){
         int i=take(q);
         for(U k=jump[i]&squares&~z.used;k;)link(z.n^bit(i)^bit(take(k)),z.r);
       }
       for(int w=2*c;w<2*c+2;w++)if(z.r&wings[w]){
         int i=countr_zero(z.r&wings[w]);
         for(U q=rook_attacks(i,z.used|fixed)&king_attacks(i)&wings[w]&~(fixed|z.used);q;)
           link(z.n,z.r^bit(i)^bit(take(q)));
       }
     }
     z.last=adj.size();
   }
 }
};
template<int D> inline void transpose(U* x){
 constexpr U mask=~U(0)/((U(1)<<D)+1);
 for(int j=0;j<64;j+=2*D)for(int i=j;i<j+D;i++){
   U t=((x[i]>>D)^x[i+D])&mask;x[i]^=t<<D;x[i+D]^=t;
 }
 if constexpr(D<32)transpose<2*D>(x);
}
struct Cover{
 Axis s[2];
 int n[2],pitch[2];
 vector<U> hit[2],valid[2];
 U fixed;
 explicit Cover(const Position& x,U pins){
   fixed=(x.occ_all&~(x.pieces(KNIGHT)|x.pieces(ROOK)))|pins;
   for(Color c:{WHITE,BLACK}){
     assert(c==BLACK||!x.in_check(c));
     assert(!(x.pieces(c,ROOK)&~(wings[c*2]|wings[c*2+1])));
     // Bishops and queens on home squares and all possible wing
     // rooks miss the far king even without optional blockers.
     int k=x.king_square(!c);
     assert(!(queen_attacks(k,fixed)&x.pieces(c,QUEEN)));
     assert(!(bishop_attacks(k,fixed)&x.pieces(c,BISHOP)));
     assert(!(rook_attacks(k,fixed)&(wings[2*c]|wings[2*c+1])));
     s[c].build(x,c,fixed,pins);n[c]=s[c].v.size();
   }
   for(int c:{0,1}){
     int p=pitch[c]=(n[!c]+63)/64;
     hit[c].resize(n[c]*p);
   }
 }
 bool has(int i,int j)const{return hit[1][j*pitch[1]+i/64]&bit(i%64);}
 void masks(){
   if(!valid[0].empty())return;
   for(int c:{0,1}){
     int p=pitch[c];valid[c].resize(n[c]*p);
     vector<U> no(64*p),good(p);
     for(int j=0;j<n[!c];j++){
       auto& y=s[!c].v[j];if((y.n&y.r)||(c==BLACK&&y.check))continue;
       good[j/64]|=bit(j%64);
       for(U a=y.used;a;)no[take(a)*p+j/64]|=bit(j%64);
     }
     for(int i=0;i<n[c];i++){
       auto& y=s[c].v[i];if(y.n&y.r)continue;
       U* d=valid[c].data()+i*p;copy(good.begin(),good.end(),d);
       for(U a=y.used;a;){
         U* b=no.data()+take(a)*p;
         for(int j=0;j<p;j++)d[j]&=~b[j];
       }
     }
   }
 }
 void dense(const vector<int>& q,size_t h,int c){
   masks();vector<U> now[2],tmp;
   for(int t:{0,1})now[t].resize(hit[t].size());
   for(;h<q.size();h++){
     int i=q[h]/n[1],j=q[h]%n[1];if(c)swap(i,j);
     now[c][i*pitch[c]+j/64]|=bit(j%64);
   }
   for(;;c=!c){
     int p=pitch[c],b=pitch[!c];tmp.assign(n[c]*p,0);
     for(int i=0;i<n[c];i++){
       U* a=now[c].data()+i*p;
       U any=0;for(int k=0;k<p;k++)any|=a[k];
       if(!any)continue;
       auto& u=s[c].v[i];
       for(int e=u.first;e<u.last;e++){
         U* d=tmp.data()+s[c].adj[e]*p;
         for(int k=0;k<p;k++)d[k]|=a[k];
       }
     }
     auto& nxt=now[!c];fill(nxt.begin(),nxt.end(),0);U added=0;
     for(int l=0;l<b;l++)for(int j=0;j<p;j++){
       alignas(64) U tile[64]={};U a=0;
       for(int i=0;i<min(64,n[c]-64*l);i++){
         int k=(64*l+i)*p+j;tile[i]=tmp[k]&valid[c][k];a|=tile[i];
       }
       if(!a)continue;
       transpose<1>(tile);
       while(a){
         int h1=take(a),k=(64*j+h1)*b+l;
         U more=tile[h1]&~hit[!c][k];
         nxt[k]=more;hit[!c][k]|=more;added|=more;
       }
     }
     if(!added)return;
   }
 }
 void fillFrom(const Position& x,int i,int j){
   for(Color c:{WHITE,BLACK}){
     auto& z=s[c].v[c?j:i];
     assert(z.r==x.pieces(c,ROOK)&&z.n==x.pieces(c,KNIGHT));
   }
   assert(!has(i,j));
   vector<int> q;
   auto put=[&](int a,int b,int t){
     int r=t?b:a,k=t?a:b;
     U& word=hit[t][r*pitch[t]+k/64];U f=bit(k%64);
     if(!(word&f)){word|=f;q.push_back(a*n[1]+b);}
   };
   put(i,j,1);size_t h=0;
   for(int c=1;h<q.size();c=!c){
     size_t end=q.size();
     if(n[0]*n[1]>=50000&&end-h>max<size_t>(512,n[0]*n[1]/350)){dense(q,h,c);break;}
     for(;h<end;h++){
       int a=q[h]/n[1],b=q[h]%n[1];
       auto& u=s[c].v[c?b:a];auto& y=s[!c].v[c?a:b];
       if(c==BLACK&&y.check)continue;
       for(int e=u.first;e<u.last;e++){
         int k=s[c].adj[e];
         if(!(s[c].v[k].used&y.used))put(c?a:k,c?k:b,!c);
       }
     }
   }
 }
};
// The proof tables are immutable for the lifetime of a run. Include
// both exact canonical states and restore the consumed search budget.
struct CommuteKey{
 StateKey h,x;Move m;int want,depth,fuel;
 bool operator==(const CommuteKey&)const=default;
};
struct CommuteHash{
 size_t operator()(const CommuteKey& k)const{
   return StateKeyHash{}(k.h)^(StateKeyHash{}(k.x)>>1)^
     size_t((((k.depth*31+k.fuel)*2+k.want)*64+k.m.from)*64+k.m.to);
 }
};
template<class P> struct CommuteCache{
 struct Entry{int left;optional<P> proof;};
 struct Bucket{mutex mu;unordered_map<CommuteKey,Entry,CommuteHash> data;};
 array<Bucket,64> buckets;
 atomic<U> success{0},failure{0},miss{0};
 template<class Search>
 bool lookup(const CommuteKey& key,P& out,int& fuel,Search search){
   auto& b=buckets[CommuteHash{}(key)%buckets.size()];
   {
     lock_guard guard(b.mu);
     auto it=b.data.find(key);
     if(it!=b.data.end()){
       fuel=it->second.left;
       if(!it->second.proof){++failure;return false;}
       ++success;out=*it->second.proof;return true;
     }
   }
   ++miss;
   bool ok=search();
   lock_guard guard(b.mu);
   if(b.data.size()>=1024)b.data.clear();
   b.data.emplace(key,Entry{fuel,ok?optional<P>(out):nullopt});
   return ok;
 }
};
