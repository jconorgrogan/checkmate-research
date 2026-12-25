#include <bits/stdc++.h>
using namespace std;
static inline int fx(int s){return s&7;} static inline int fy(int s){return s>>3;}
static inline int sq(int x,int y){return (y<<3)|x;}
static inline bool inb(int x,int y){return (unsigned)x<8&&(unsigned)y<8;}
static inline int cheb(int a,int b){return max(abs(fx(a)-fx(b)),abs(fy(a)-fy(b)));}
static constexpr int DX[8]={-1,-1,-1,0,0,1,1,1}, DY[8]={-1,0,1,-1,1,-1,0,1};
static constexpr int KX[8]={-2,-2,-1,-1,1,1,2,2}, KY[8]={-1,1,-2,2,-2,2,-1,1};
enum {PT_P=0,PT_N=1,PT_B=2,PT_R=3,PT_Q=4};
uint64_t KING_ATT[64], KNIGHT_ATT[64], WP_ATT[64], BETWEEN[64][64];
int RAY_DIR[64][64];
static inline bool is_diag_dir(int d){return DX[d]!=0&&DY[d]!=0;}
void init(){
    for(int s=0;s<64;s++){
        int x=fx(s),y=fy(s);
        for(int d=0;d<8;d++){
            if(inb(x+DX[d],y+DY[d]))KING_ATT[s]|=1ULL<<sq(x+DX[d],y+DY[d]);
            if(inb(x+KX[d],y+KY[d]))KNIGHT_ATT[s]|=1ULL<<sq(x+KX[d],y+KY[d]);
        }
        if(y<7){if(x>0)WP_ATT[s]|=1ULL<<sq(x-1,y+1);if(x<7)WP_ATT[s]|=1ULL<<sq(x+1,y+1);}
        for(int t=0;t<64;t++){BETWEEN[s][t]=0;RAY_DIR[s][t]=-1;}
        for(int d=0;d<8;d++){
            uint64_t m=0;int cx=x+DX[d],cy=y+DY[d];
            while(inb(cx,cy)){int t=sq(cx,cy);BETWEEN[s][t]=m;RAY_DIR[s][t]=d;m|=1ULL<<t;cx+=DX[d];cy+=DY[d];}
        }
    }
}
bool dbl_lm(int K,int L,int x1,int t1,int x2,int t2,uint64_t &out_e){
    uint64_t be=0; if(t1>=PT_B)be|=BETWEEN[K][x1]; if(t2>=PT_B)be|=BETWEEN[K][x2];
    uint64_t occ=(1ULL<<K)|(1ULL<<L)|(1ULL<<x1)|(1ULL<<x2);
    if(be&occ)return false;
    bool fnd=false; uint64_t ie=~0ULL;
    auto tr=[&](int disc,int td,int mov,int tm){
        if(td<PT_B||cheb(K,disc)<2)return;
        for(uint64_t m=BETWEEN[K][disc];m;m&=m-1){
            int s=__builtin_ctzll(m),sx=fx(s),sy=fy(s),dx=fx(mov)-sx,dy=fy(mov)-sy;
            if(!dx&&!dy)continue;
            auto con=[&](uint64_t ex){if(ex&occ)return;if(!fnd){ie=ex;fnd=true;}else ie&=ex;};
            if(tm==PT_P){
                if(dx==0&&dy==1&&sy>=1)con(0);
                else if(dx==0&&dy==2&&sy==1)con(1ULL<<sq(sx,2));
                else if(abs(dx)==1&&dy==1&&sy>=1)con(0);
            }else{
                if(fy(mov)==7&&sy==6&&abs(dx)<=1)con(0);
                if(tm==PT_N&&abs(dx*dy)==2)con(0);
                else if(tm==PT_B&&abs(dx)==abs(dy))con(BETWEEN[s][mov]);
                else if(tm==PT_R&&(dx==0||dy==0))con(BETWEEN[s][mov]);
                else if(tm==PT_Q&&(dx==0||dy==0||abs(dx)==abs(dy)))con(BETWEEN[s][mov]);
            }
        }
    };
    tr(x1,t1,x2,t2); tr(x2,t2,x1,t1);
    for(int f2=0;f2<8;f2++){
        int dst=sq(f2,5);
        for(int df:{-1,1}){
            int f1=f2+df; if(f1<0||f1>=8)continue;
            int s1=sq(f1,4),s2=sq(f2,4); uint64_t epe=(1ULL<<s1)|(1ULL<<s2);
            if((epe&occ)||dst==K||dst==L||((be>>dst)&1))continue;
            auto ok=[&](int x,int t){if(x==dst)return t==PT_P;if(t<PT_B)return false;uint64_t bt=BETWEEN[K][x];if((bt>>dst)&1)return false;return (bt&epe)!=0;};
            if(ok(x1,t1)&&ok(x2,t2)){if(!fnd){ie=epe;fnd=true;}else ie&=epe;}
        }
    }
    if(!fnd)return false; out_e=be|ie; return true;
}
bool gcov(int pt,int x,int e,int K,int L,uint64_t fe){
    if(x==e)return false;
    if(pt==PT_P)return (WP_ATT[x]>>e)&1;
    if(pt==PT_N)return (KNIGHT_ATT[x]>>e)&1;
    int d=RAY_DIR[x][e]; if(d<0)return false;
    if(pt==PT_B&&!is_diag_dir(d))return false;
    if(pt==PT_R&&is_diag_dir(d))return false;
    uint64_t bt=BETWEEN[x][e]; if((bt>>L)&1)return false;
    return (bt&~(fe|(1ULL<<K)))==0;
}
int main(){
    init();
    long long s_plans=0,s_subs=0,d_plans=0,d_subs=0;
    long long s_plans_m=0,s_subs_m=0,d_plans_m=0,d_subs_m=0;
    for(int kx=0;kx<4;kx++)for(int ky=0;ky<8;ky++){
        int K=sq(kx,ky);
        for(int L=0;L<64;L++)if(L!=K&&cheb(L,K)>=2){
            uint64_t esc=KING_ATT[K]&~KING_ATT[L];
            struct Chk{int x,pt,rid;}; vector<Chk> chks;
            for(int x=0;x<64;x++)if(x!=K&&x!=L){
                int dx=fx(x)-fx(K),dy=fy(x)-fy(K);
                if(abs(dx)==1&&dy==-1&&fy(x)>=2)chks.push_back({x,PT_P,8+x});
                if(abs(dx*dy)==2)chks.push_back({x,PT_N,8+x});
                int d=RAY_DIR[K][x];
                if(d>=0&&!((BETWEEN[K][x]>>L)&1)){
                    if(is_diag_dir(d)){chks.push_back({x,PT_B,d});chks.push_back({x,PT_Q,d});}
                    else{chks.push_back({x,PT_R,d});chks.push_back({x,PT_Q,d});}
                }
            }
            for(auto &c:chks){
                uint64_t fe=(c.pt>=PT_B)?BETWEEN[K][c.x]:0, ac=0;
                for(uint64_t m=esc;m;m&=m-1){int e=__builtin_ctzll(m);if(gcov(c.pt,c.x,e,K,L,fe))ac|=1ULL<<e;}
                s_plans++; s_subs+=1LL<<__builtin_popcountll(esc&~ac);
            }
            for(size_t i=0;i<chks.size();i++)for(size_t j=i+1;j<chks.size();j++){
                auto &c1=chks[i],&c2=chks[j];
                if(c1.x==c2.x||(c1.rid<8&&c1.rid==c2.rid))continue;
                uint64_t fe=0; if(!dbl_lm(K,L,c1.x,c1.pt,c2.x,c2.pt,fe))continue;
                uint64_t ac=0;
                for(uint64_t m=esc;m;m&=m-1){int e=__builtin_ctzll(m);if(gcov(c1.pt,c1.x,e,K,L,fe)||gcov(c2.pt,c2.x,e,K,L,fe))ac|=1ULL<<e;}
                d_plans++; d_subs+=1LL<<__builtin_popcountll(esc&~ac);
            }
        }
    }
    cout<<"Unmerged Single: plans="<<s_plans<<" subs="<<s_subs<<"\n";
    cout<<"Unmerged Double: plans="<<d_plans<<" subs="<<d_subs<<"\n";
    cout<<"TOTAL Unmerged : plans="<<(s_plans+d_plans)<<" subs="<<(s_subs+d_subs)<<"\n";
}
