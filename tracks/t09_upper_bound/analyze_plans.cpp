#include <bits/stdc++.h>
using namespace std;

// Quick copy of plan enumeration stats from super_deficit_gpu.cu
static inline int fx(int s){return s&7;} static inline int fy(int s){return s>>3;}
static inline int sq(int x,int y){return (y<<3)|x;} static inline bool inb(int x,int y){return (unsigned)x<8&&(unsigned)y<8;}
static inline int cheb(int a,int b){return max(abs(fx(a)-fx(b)),abs(fy(a)-fy(b)));}
static constexpr int DX[8]={-1,-1,-1,0,0,1,1,1}, DY[8]={-1,0,1,-1,1,-1,0,1}, KX[8]={-2,-2,-1,-1,1,1,2,2}, KY[8]={-1,1,-2,2,-2,2,-1,1};
static inline bool is_diag_dir(int d){return DX[d]!=0&&DY[d]!=0;}
static inline bool is_light_sq(int s){return ((fx(s)+fy(s))&1)!=0;}
enum { T_P=0,T_N=1,T_BL=2,T_BD=3,T_R=4,T_Q=5 };
enum { PT_P=0,PT_N=1,PT_B=2,PT_R=3,PT_Q=4 };
static uint64_t KING_ATT[64],KNIGHT_ATT[64],WP_ATT[64],BETWEEN[64][64]; static int RAY_DIR[64][64];
static void init_tables(){
    for(int s=0;s<64;s++){
        int x=fx(s),y=fy(s); KING_ATT[s]=KNIGHT_ATT[s]=WP_ATT[s]=0;
        for(int d=0;d<8;d++){
            if(inb(x+DX[d],y+DY[d])) KING_ATT[s]|=1ULL<<sq(x+DX[d],y+DY[d]);
            if(inb(x+KX[d],y+KY[d])) KNIGHT_ATT[s]|=1ULL<<sq(x+KX[d],y+KY[d]);
        }
        if(y<7){if(x>0)WP_ATT[s]|=1ULL<<sq(x-1,y+1); if(x<7)WP_ATT[s]|=1ULL<<sq(x+1,y+1);}
        for(int t=0;t<64;t++){BETWEEN[s][t]=0;RAY_DIR[s][t]=-1;}
        for(int d=0;d<8;d++){uint64_t m=0;int cx=x+DX[d],cy=y+DY[d];while(inb(cx,cy)){int t=sq(cx,cy);BETWEEN[s][t]=m;RAY_DIR[s][t]=d;m|=1ULL<<t;cx+=DX[d];cy+=DY[d];}}
    }
}
static inline bool white_hits_ignore_except_L(int pt6,int s,int t,int L){
    if(s==t)return false; if(pt6==T_P)return (WP_ATT[s]>>t)&1; if(pt6==T_N)return (KNIGHT_ATT[s]>>t)&1;
    int d=RAY_DIR[s][t]; if(d<0)return false; if((pt6==T_BL||pt6==T_BD)&&!is_diag_dir(d))return false;
    if(pt6==T_R&&is_diag_dir(d))return false; if((BETWEEN[s][t]>>L)&1)return false; return true;
}
static bool double_check_last_move(int K,int L,int x1,int t1,int x2,int t2,uint64_t &out_empty){
    uint64_t be=0; if(t1>=PT_B)be|=BETWEEN[K][x1]; if(t2>=PT_B)be|=BETWEEN[K][x2];
    uint64_t occ=(1ULL<<K)|(1ULL<<L)|(1ULL<<x1)|(1ULL<<x2); if(be&occ)return false;
    bool found=false; uint64_t ie=~0ULL;
    auto tm=[&](int disc,int td,int mov,int tm){
        if(td<PT_B||cheb(K,disc)<2)return;
        for(uint64_t m=BETWEEN[K][disc];m;m&=m-1){
            int s=__builtin_ctzll(m),sx=fx(s),sy=fy(s),dx=fx(mov)-sx,dy=fy(mov)-sy; if(!dx&&!dy)continue;
            auto co=[&](uint64_t ex){if(ex&occ)return; if(!found){ie=ex;found=true;}else ie&=ex;};
            if(tm==PT_P){if(!dx&&dy==1&&sy>=1)co(0); else if(!dx&&dy==2&&sy==1)co(1ULL<<sq(sx,2)); else if(abs(dx)==1&&dy==1&&sy>=1)co(0);}
            else{if(fy(mov)==7&&sy==6&&abs(dx)<=1)co(0); if(tm==PT_N&&abs(dx*dy)==2)co(0); else if(tm==PT_B&&abs(dx)==abs(dy))co(BETWEEN[s][mov]); else if(tm==PT_R&&(!dx||!dy))co(BETWEEN[s][mov]); else if(tm==PT_Q&&(!dx||!dy||abs(dx)==abs(dy)))co(BETWEEN[s][mov]);}
        }
    }; tm(x1,t1,x2,t2); tm(x2,t2,x1,t1);
    for(int f2=0;f2<8;f2++){int dst=sq(f2,5); for(int df:{-1,1}){int f1=f2+df; if(f1<0||f1>=8)continue;
        int s1=sq(f1,4),s2=sq(f2,4); uint64_t ep=(1ULL<<s1)|(1ULL<<s2);
        if((ep&occ)||dst==K||dst==L||((be>>dst)&1))continue;
        auto ok=[&](int x,int t)->bool{if(x==dst)return t==PT_P; if(t<PT_B)return false; uint64_t bt=BETWEEN[K][x]; if((bt>>dst)&1)return false; return (bt&ep)!=0;};
        if(ok(x1,t1)&&ok(x2,t2)){if(!found){ie=ep;found=true;}else ie&=ep;}
    }}
    if(!found)return false; out_empty=be|ie; return true;
}
static inline bool gcov(int pt5,int x,int e,int K,int L,uint64_t fe){
    if(x==e)return false; if(pt5==PT_P)return (WP_ATT[x]>>e)&1; if(pt5==PT_N)return (KNIGHT_ATT[x]>>e)&1;
    int d=RAY_DIR[x][e]; if(d<0)return false; if(pt5==PT_B&&!is_diag_dir(d))return false; if(pt5==PT_R&&is_diag_dir(d))return false;
    uint64_t bt=BETWEEN[x][e]; if((bt>>L)&1)return false; return (bt&~(fe|(1ULL<<K)))==0;
}

int main(){
    init_tables();
    long long plans_by_nesc[9]={0}, subs_by_nesc[9]={0};
    long long tot_naive_sq=0, tot_dfs_sq=0, tot_plans=0, tot_subs=0;
    long long tot_stat_sq=0, tot_dyn_sq=0;
    long long tot_distinct_offray_subs=0;
    for(int ki=0;ki<32;ki++){
        int K=sq(ki&3, ki>>2);
        for(int L=0;L<64;L++) if(L!=K && cheb(L,K)>=2){
            uint64_t esc_all = KING_ATT[K] & ~KING_ATT[L];
            struct Chk{int x,pt,rid;}; vector<Chk> chks;
            for(int x=0;x<64;x++){if(x==K||x==L)continue; int dx=fx(x)-fx(K),dy=fy(x)-fy(K);
                if(abs(dx)==1&&dy==-1&&fy(x)>=2)chks.push_back({x,PT_P,8+x});
                if(abs(dx*dy)==2)chks.push_back({x,PT_N,8+x});
                int d=RAY_DIR[K][x]; if(d>=0&&!((BETWEEN[K][x]>>L)&1)){if(is_diag_dir(d)){chks.push_back({x,PT_B,d});chks.push_back({x,PT_Q,d});}else{chks.push_back({x,PT_R,d});chks.push_back({x,PT_Q,d});}}
            }
            auto proc = [&](uint64_t occ_fixed, uint64_t fe, uint64_t ac){
                uint64_t em = esc_all & ~ac;
                int esq[8], ne=0; for(uint64_t m=em;m;m&=m-1) esq[ne++]=__builtin_ctzll(m);
                plans_by_nesc[ne]++; subs_by_nesc[ne]+=(1LL<<ne);
                tot_plans++; tot_subs+=(1LL<<ne);
                uint64_t fmask = occ_fixed | fe;
                int nfree = 64 - __builtin_popcountll(fmask);
                tot_naive_sq += (1LL<<ne) * nfree;
                // Compute highest escape bit dependency of each square
                int depth_cnt[9]={0};
                int nstat=0, ndyn=0;
                for(int s=0;s<64;s++){
                    if((fmask>>s)&1) continue;
                    int dep=0;
                    for(int r=0;r<ne;r++){
                        if(esq[r]==s) dep |= 1<<r;
                        for(int pt=0;pt<6;pt++) if(white_hits_ignore_except_L(pt,s,esq[r],L)) dep |= 1<<r;
                    }
                    if(dep==0){ nstat++; depth_cnt[0]++; }
                    else { ndyn++; int hi = 31 - __builtin_clz(dep); depth_cnt[hi+1]++; }
                }
                tot_stat_sq += (1LL<<ne)*nstat; tot_dyn_sq += (1LL<<ne)*ndyn;
                for(int d=0;d<=ne;d++) tot_dfs_sq += (1LL<<d) * depth_cnt[d];
            };
            map<tuple<int,int,uint64_t,uint64_t>,uint8_t> sg;
            for(auto &c:chks){uint64_t fe=(c.pt>=PT_B)?BETWEEN[K][c.x]:0ULL, ac=0;
                for(uint64_t m=esc_all;m;m&=m-1){int e=__builtin_ctzll(m); if(gcov(c.pt,c.x,e,K,L,fe))ac|=1ULL<<e;}
                sg[{c.x,c.pt==PT_P?1:0,fe,ac}]|=(1<<c.pt);}
            for(auto &[k,tm]:sg){auto [x,isp,fe,ac]=k; proc((1ULL<<K)|(1ULL<<L)|(1ULL<<x), fe, ac);}
            map<tuple<int,int,int,int,uint64_t,uint64_t>,uint8_t> d1;
            for(size_t i=0;i<chks.size();i++) for(size_t j=i+1;j<chks.size();j++){
                auto &c1=chks[i],&c2=chks[j]; if(c1.x==c2.x||(c1.rid<8&&c1.rid==c2.rid))continue;
                uint64_t fe=0; if(!double_check_last_move(K,L,c1.x,c1.pt,c2.x,c2.pt,fe))continue;
                uint64_t ac=0; for(uint64_t m=esc_all;m;m&=m-1){int e=__builtin_ctzll(m); if(gcov(c1.pt,c1.x,e,K,L,fe)||gcov(c2.pt,c2.x,e,K,L,fe))ac|=1ULL<<e;}
                d1[{c1.x,c2.x,c1.pt,c2.pt==PT_P?1:0,fe,ac}]|=(1<<c2.pt);}
            map<tuple<int,int,int,uint8_t,uint64_t,uint64_t>,uint8_t> d2;
            for(auto &[k,t2m]:d1){auto [x1,x2,t1,isp2,fe,ac]=k; d2[{x1,x2,t1==PT_P?1:0,t2m,fe,ac}]|=(1<<t1);}
            for(auto &[k,t1m]:d2){auto [x1,x2,isp1,t2m,fe,ac]=k; proc((1ULL<<K)|(1ULL<<L)|(1ULL<<x1)|(1ULL<<x2), fe, ac);}
        }
    }
    cout << "Total plans=" << tot_plans << " subsets=" << tot_subs << "\n";
    for(int ne=0;ne<=8;ne++) cout << "  n_esc=" << ne << ": plans=" << plans_by_nesc[ne] << " subs=" << subs_by_nesc[ne] << " (" << (100.0*subs_by_nesc[ne]/tot_subs) << "%)\n";
    cout << "Naive sq-updates: " << tot_naive_sq << " (avg " << (double)tot_naive_sq/tot_subs << "/sub)\n";
    cout << "Static sq fraction: " << (100.0*tot_stat_sq/tot_naive_sq) << "%  Dynamic: " << (100.0*tot_dyn_sq/tot_naive_sq) << "%\n";
    cout << "Tree-DFS sq-updates: " << tot_dfs_sq << " (avg " << (double)tot_dfs_sq/tot_subs << "/sub) -> SPEEDUP = " << (double)tot_naive_sq/tot_dfs_sq << "x\n";
}
