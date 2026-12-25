#ifdef NDEBUG
#error assertions required
#endif
#include <bits/stdc++.h>
using namespace std;
using B=uint64_t;
B bit(int s){return 1ULL<<s;}
int pop(B& b){int s=__builtin_ctzll(b);b&=b-1;return s;}
int corner[]={56,63,0,7}, width[]={1,5,25,125}, king[]={60,4};
B jump[64];
int digit(int m,int j){return m/width[j]%5;}
struct State{int m,t,a,b;};
int key(State s){return (((s.m*2+s.t)*64+s.a)*64+s.b);}
int main(int argc,char** argv){
 assert(argc==3);
 int wing=atoi(argv[1]), mixed=atoi(argv[2]);
 assert((wing==0||wing==1)&&(mixed==0||mixed==1));
 int C=corner[wing],Y=(C^16)^1;
 B free[625]={};
 vector<pair<int,int>> steps[625][2];
 for(int a=0;a<64;a++)for(int b=0;b<64;b++)
   if(abs(a/8-b/8)*abs(a%8-b%8)==2)jump[a]|=bit(b);
 for(int m=0;m<625;m++){
   if(digit(m,wing)>=3)continue;
   B fixed=0xffff00000000ffffULL;
   for(int j=0;j<4;j++)fixed&=~(bit(corner[j])|bit(corner[j]^1)|bit(corner[j]^8));
   for(int j=0;j<4;j++){
     int d=digit(m,j), c=corner[j], rx=d==4 || (j==wing&&d==2)?c^8:d%2?c^1:c;
     fixed|=bit(rx);
     if(j==wing)fixed|=bit(Y);
     else fixed|=bit(c^(d<2?8:16));
     auto edge=[&](int digit,int dest){steps[m][j/2].emplace_back(m+(digit-d)*width[j],dest);};
     if(j==wing){
       if(d==0){edge(1,c^1);edge(2,c^8);}
       if(d==1)edge(0,c);
       if(d==2)edge(0,c);
     }else{
       if(d<2)edge(d+2,c^16);
       if(d==0||d==2)edge(d+1,c^1);
       if(d==1||d==3)edge(d-1,c);
       if(d==2)edge(4,c^8);
       if(d==4)edge(2,c);
     }
   }
   free[m]=~fixed;
 }
 vector<uint8_t> seen(625*2*64*64, 255);
 // Exact 0-1 BFS (using deque with push_front for pawn-reset nd=0, push_back for quiet nd=dep+1,
 // plus stale-entry skip when seen[k] < dep; seeds enter immediately after pawn capture => clock 0!)
 deque<pair<State,int>> q;
 auto mark=[&](State s, int dep){
   if(!mixed&&s.a>s.b)swap(s.a,s.b);
   int k=key(s);
   if(seen[k]<=dep)return;
   assert((free[s.m]&bit(s.a))&&(free[s.m]&bit(s.b))&&s.a!=s.b);
   assert(!(jump[king[1]]&bit(s.a)));
   assert(!(jump[king[mixed?0:1]]&bit(s.b)));
   seen[k]=dep;
   if(dep==0) q.push_front({s,dep}); else q.push_back({s,dep});
 };
 int m,t;B u,l;
 while(cin>>m>>t>>u>>l){
   if(mixed){
     // Rank reflection and color swap turn a missing Lower knight into a missing Upper knight.
     if(t!=1||!(u&bit(Y^56)))continue;
     m=m/25+(m%25)*25;
     if(digit(m,wing)>1)continue;
     u=__builtin_bswap64(u)&~bit(Y);
     l=__builtin_bswap64(l);
     mark({m,1,pop(l),pop(u)}, 0);
   }else{
     if(t!=0||l!=bit(Y)||digit(m,wing)>1)continue;
     int a=pop(u),b=pop(u);
     mark({m,1,a,b}, 0);
   }
 }
 auto nr=q.size();
 long long reached=0;
 int max_reached_d=0;
 while(!q.empty()){
   auto [s,dep]=q.front();q.pop_front();
   if(dep!=seen[key(s)])continue;
   reached++;
   max_reached_d=max(max_reached_d, dep);
   auto [m,t,a,b]=s;
   if(!t||mixed){
     auto move=[&](int source,int other,int which){
       B dest=jump[source]&free[m]&~bit(other)&~jump[king[1-t]];
       while(dest){
         int d=pop(dest);
         if(which==0)mark({m,1-t,d,other}, dep+1);
         else mark({m,1-t,other,d}, dep+1);
       }
     };
     if(!t)move(a,b,0);
     if(mixed?t==1:t==0)move(b,a,1);
   }
   for(auto [mm,d]:steps[m][t])if(d!=a&&d!=b){int nd=dep+1; for(int j=0;j<4;j++)if(j!=wing&&digit(m,j)<2&&digit(mm,j)>=2)nd=0; mark({mm,1-t,a,b}, nd);}
 }
 long long targets=0,miss=0;
 int max_t=0, max_chk=0;
 for(int m=0;m<625;m++)if(digit(m,wing)<2)
   for(B as=free[m];as;){
     int a=pop(as);
     for(B bs=free[m]&~bit(a);bs;){
       int b=pop(bs);
       if(!mixed&&a>b)continue;
       for(int t=0;t<2;t++){
         if(t==0&&!mixed)continue;
         int d=digit(m,wing);
         // d=1 means the trapped knight survives. d=0 means the U rook took it.
         if(d==1&&a!=C&&b!=C)continue;
         if(d==0&&t!=1)continue;
         if((t==0&&(bit(a)&jump[king[1]]))||
            (t==1&&mixed&&(bit(b)&jump[king[0]])))continue;
         bool checked=t==0?(mixed&&(bit(b)&jump[king[0]])):((bit(a)|(!mixed?bit(b):0))&jump[king[1]]);
         int best = seen[key({m,t,a,b})];
         if(checked){
           if(d==0)continue;
           B check=(t==0?bit(b):bit(a)|(!mixed?bit(b):0))&jump[king[t]];
           if(__builtin_popcountll(check)!=1)continue;
           int c=pop(check);
           B back=jump[c]&free[m]&~(bit(a)|bit(b)|bit(C))&~jump[king[t]];
           if(!back)continue;
           while(back){
             int e=pop(back),aa=a==c?e:a,bb=b==c?e:b;
             if(!mixed&&aa>bb)swap(aa,bb);
             int pv=seen[key({m,1-t,aa,bb})];
             if(pv!=255) best=min(best, pv+1);
           }
         }
         targets++;
         if(best==255){miss++;cout<<m<<" "<<t<<" "<<a<<" "<<b<<" "<<checked<<"\n";}
         else { max_t=max(max_t, best); if(checked) max_chk=max(max_chk, best); }
       }
     }
   }
 cout.flush();
 cerr<<wing<<" "<<mixed<<" "<<nr<<" "<<reached<<" "<<targets<<" "<<miss<<" max_reached_d="<<max_reached_d<<" max_t="<<max_t<<" max_chk="<<max_chk<<"\n";
 return miss!=0;
}
