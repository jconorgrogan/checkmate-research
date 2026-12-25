#ifdef NDEBUG
#error assertions required
#endif
#include <bits/stdc++.h>
using namespace std;
using B=uint64_t;
B b(int i){return B(1)<<i;}
int pop(B&z){int i=__builtin_ctzll(z);z&=z-1;return i;}
int H[]={56,63,0,7},M[]={1,5,25,125};
int dig(int r,int j){return r/M[j]%5;}
B kn[64];
int rook(int j,int v){return H[j]^(v==4?8:v==1||v==3?1:0);}
int key(int r,int t,int x,int y){return (((r<<1)|t)<<12)|(x<<6)|y;}
struct Cell{
 B room=0,can[2],wait[2];
 vector<pair<int,int>> moves[2];
 int king;
};
void run(int J,int D,int z){
 int A=J/2,C=H[J],X=C^8,Y=C^17,T=(D<32),S=(T?8:48)+D%8;
 if(S==X||S==(X^1))return;
 int first=A,second=1-z;
 Cell q[1250];
 vector<unsigned char> seen(1250*8192, 255); int maxd=0;
 vector<int> v;
 auto add=[&](int r,int t,int x,int y,int d){
    int k=key(r,t,x,y);if(seen[k]==255){seen[k]=d;v.push_back(k);}
 };
 B avoid=b(S);
 if(abs(S-D)==16){
    avoid|=b((S+D)/2);
    if(D%8==0||D%8==7)avoid^=b(S);
 }
 for(int r=0;r<1250;r++){
    if(dig(r,J)!=3)continue;
    Cell&o=q[r];o.king=4-r/625;
    B fixed= b(o.king)|b(60)|b(2)|b(5)|b(58)|b(59)|b(61)|b(C)|b(Y);
    B pawns=0x00ff00000000ff00ULL ^ b(S) ^ b(X);
    pawns|=b(D);
    bool ok=true;
    for(int j=0;j<4;j++)if(j!=J){
       int p=H[j]^8,i=dig(r,j);
       if(p==S){if(i<2)ok=false;}
       else if(i>=2){pawns^=b(p);pawns|=b(H[j]^16);}
    }
    if(!ok)continue;
    for(int j=0;j<4;j++){
       int t=j/2,k=dig(r,j),h=H[j],a=rook(j,k);
       assert(!((fixed|pawns)&b(a)));fixed|=b(a);
       if(j==J)continue;
       auto link=[&](int n){o.moves[t].push_back({r+M[j]*(n-k),rook(j,n)});};
       link(k==0?1:k==1?0:k==2?3:2);
       if(k==2)link(4);
       if(k<=1)o.moves[t].push_back({r+M[j]*2,h^16});
    }
    o.room=~(fixed|pawns);assert(__builtin_popcountll(o.room)==36);
    o.can[0]=o.room&~kn[o.king];o.can[1]=o.room&~kn[60];
    assert(!(kn[z?60:o.king]&b(C))&&!(kn[(1-A)?60:o.king]&b(Y)));
    B xset=o.can[first]&~(avoid|b(X));
    while(xset){
       int x=pop(xset);B yset=o.can[second]&~(avoid|b(X)|b(x));
       while(yset){
          int y=pop(yset);
          // Opponent of A restores one rook from its alternate.
          bool free=false;
          for(int j=2*(1-A);j<2*(1-A)+2;j++){
             int k=dig(r,j),a=rook(j,k==0?1:k==1?0:k==2?3:2);
             if(a!=x&&a!=y)free=true;
          }
          if(free)add(r,1-T,x,y,0);
       }
    }
 }
 long long seeds=v.size();
 for(int i=0;i<(int)v.size();i++){
   int k=v[i],dep=seen[k],y=k&63,x=(k>>6)&63,t=(k>>12)&1,r=k>>13;
   maxd=max(maxd,dep); auto&o=q[r];B occ=b(x)|b(y);
   if(t==first){B a=kn[x]&o.can[t]&~occ;while(a)add(r,1-t,pop(a),y,dep+1);}
   if(t==second){B a=kn[y]&o.can[t]&~occ;while(a)add(r,1-t,x,pop(a),dep+1);}
   if(t && !(occ&b(o.king^7))){
      int rr=r>=625?r-625:r+625;
      if((q[rr].can[first]&b(x))&&(q[rr].can[second]&b(y)))add(rr,0,x,y,dep+1);
   }
   for(auto [rr,to]:o.moves[t])if(!(occ&b(to)))add(rr,1-t,x,y,dep+1);
 }
 long long all=0,miss=0;
 for(int r=0;r<1250;r++){
    auto&o=q[r];if(!o.room)continue;
    B xset=o.can[first]&~avoid;
    while(xset){
       int x=pop(xset);B yset=o.can[second]&~(avoid|b(x));
       while(yset){
          int y=pop(yset);all++;
          if(seen[key(r,1-T,x,y)]==255){
             miss++;if(miss<=5000)cerr<<J<<" "<<D<<" "<<z<<" "<<r<<" "<<x<<" "<<y<<endl;
          }
       }
    }
 }
 cout<<J<<" "<<D<<" "<<z<<" "<<seeds<<" "<<v.size()<<" "<<all<<" "<<miss<<" "<<maxd<<endl;
}
int main(){
 for(int x=0;x<64;x++)for(int y=0;y<64;y++)
 if(abs(x%8-y%8)*abs(x/8-y/8)==2)kn[x]|=b(y);
 for(int j=0;j<4;j++)for(int d=17;d<=46;d++)if(d!=23&&d!=40)for(int z:{0,1})run(j,d,z);
}
