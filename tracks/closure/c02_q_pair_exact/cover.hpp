#pragma once
// A row is indexed by the mover's exact rook/knight configuration.
// Each column bit names one opponent configuration, including its rook.
// A move changes one row, never the column. Transpose for the next turn.
template<int D> inline void swapBits(U *x){
 constexpr U mask=~U(0)/((U(1)<<D)+1);
 for(int j=0;j<64;j+=2*D)for(int i=j;i<j+D;i++){
  U t=((x[i]>>D)^x[i+D])&mask;
  x[i]^=t<<D;x[i+D]^=t;
 }
 if constexpr(D<32)swapBits<2*D>(x);
}
void transposeTest(){
 U a[64]={};
 for(int i=0;i<64;i++)a[i]=bit((i*7+1)%64);
 swapBits<1>(a);
 for(int i=0;i<64;i++)assert(a[(i*7+1)%64]==bit(i));
}
struct Cover:Space{
 int attempts=0;
 int n[2],stride[2];
 vector<U> flag[2],ok[2];
 explicit Cover(Pos k):Space(k){
  for(int c:{0,1}){
   n[c]=int(s[c].v.size());
   stride[c]=(int(s[!c].v.size())+63)/64;
   flag[c].resize(n[c]*stride[c]);
  }
 }
 bool has(const Pos& x)const{
  int c=x.turn;
  int i=s[c].index(x.p[c]),j=s[!c].index(x.p[!c]);
  return flag[c][i*stride[c]+j/64]&bit(j%64);
 }
 void masks(){
  if(!ok[0].empty())return;
  for(int c:{0,1}){
   int pitch=stride[c];ok[c].resize(n[c]*pitch);
   vector<U> no(64*pitch),good(2*pitch);
   for(int j=0;j<n[!c];j++){
    auto& man=s[!c].v[j];
    for(int h:{0,1})if(!((man.threats|danger[c])&(1<<h)))good[h*pitch+j/64]|=bit(j%64);
    for(U a=man.used;a;)no[take(a)*pitch+j/64]|=bit(j%64);
   }
   for(int i=0;i<n[c];i++){
    U *dst=ok[c].data()+i*pitch;
    copy_n(good.data()+((s[c].v[i].k&bit(59))?pitch:0),pitch,dst);
    for(U a=s[c].v[i].used;a;){
     auto src=no.data()+take(a)*pitch;
     for(int j=0;j<pitch;j++)dst[j]&=~src[j];
    }
   }
  }
 }
 Count dense(const vector<int>& q,size_t start,int c){
  masks();
  vector<U> now[2],tmp;
  for(int t:{0,1})now[t].resize(flag[t].size());
  tmp.reserve(max(flag[0].size(),flag[1].size()));
  for(size_t k=start;k<q.size();k++){
   int z=q[k];int i=c?z%w:z/w,j=c?z/w:z%w;
   now[c][i*stride[c]+j/64]|=bit(j%64);
  }
  Count total=0;
  for(;;c=!c){
   int p=stride[c],b=stride[!c];
   tmp.assign(n[c]*p,0);
   for(int i=0;i<n[c];i++){
    auto src=now[c].data()+i*p;
    U any=0;
    for(int j=0;j<p;j++)any|=src[j];
    if(!any)continue;
    for(auto e:s[c].v[i].adj){
     auto dst=tmp.data()+e.id*p;
     for(int j=0;j<p;j++)dst[j]|=src[j];
    }
   }
   auto& nxt=now[!c];
   fill_n(nxt.begin(),nxt.size(),U(0));
   Count newBits=0;
   for(int l=0;l<b;l++)for(int j=0;j<p;j++){
    alignas(64) U tile[64]={};
    U a=0;
    int lim=min(64,n[c]-64*l);
    for(int i=0;i<lim;i++){
     int k=(64*l+i)*p+j;
     tile[i]=tmp[k]&ok[c][k];a|=tile[i];
    }
    if(!a)continue;
    swapBits<1>(tile);
    while(a){
     int h=take(a),k=(64*j+h)*b+l;
     U more=tile[h]&~flag[!c][k];
     nxt[k]=more;flag[!c][k]|=more;
     newBits+=popcount(more);
    }
   }
   if(!newBits)return total;
   total+=newBits;
  }
 }
 Count fill(const Pos& root){
  int z=idx(root),c=root.turn;
  assert(make(z,c)==root&&!root.check(!c)&&!has(root));
  vector<int> q;
  auto put=[&](int k,int t){
   int a=k/w,b=k%w;
   U& word=flag[t][(t?b:a)*stride[t]+(t?a:b)/64];
   U mask=bit((t?a:b)%64);
   if(!(word&mask)){word|=mask;q.push_back(k);}
  };
  put(z,c);
  size_t first=0;
  while(first<q.size()){
   size_t end=q.size();
   if(size>=60000&&end-first>max<size_t>(256,size/300)){
    auto count=q.size()+dense(q,first,c);
    for(auto& v:ok)vector<U>().swap(v);
    return count;
   }
   for(size_t j=first;j<end;j++)quiet(q[j],c,[&](int k,int){put(k,!c);});
   first=end;c=!c;
  }
  return q.size();
 }
};
// Scalar comparison on a large real product for each side to move.
// Compare membership, not just the count or a hash.
void crossCover(){
 Pos root=start();
 root.p[0][P]^=bit(9)|bit(17);
 for(int c:{0,1}){
  root.turn=c;
  Cover h(shape(root));Count dense=h.fill(root);
  vector<unsigned char> marks(h.size);
  vector<int> q{2*h.idx(root)+c};
  marks[q[0]/2]=1<<c;
  for(size_t i=0;i<q.size();i++){
   int t=q[i]%2;
   h.quiet(q[i]/2,t,[&](int j,int){
    if(!(marks[j]&(1<<(!t)))){
     marks[j]|=1<<(!t);q.push_back(2*j+(!t));
    }
   });
  }
  assert(dense==q.size());
  for(int k:q)assert(h.has(h.make(k/2,k%2)));
 }
}
