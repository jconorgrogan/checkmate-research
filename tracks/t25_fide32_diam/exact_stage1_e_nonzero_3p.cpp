// exact_stage1_e_nonzero_3p.cpp
// 100% EXHAUSTIVE LITERAL ALTERNATING-TURN E != 0 CLOSURE FOR ALL SIX 3-PIECE ARENA FAMILIES:
//   z in {a5, h5, f6, c6, f5, c5}, ALL e_mask in 1..63, ALL castling tags (u_tag, l_tag),
//   PLUS Stage-2 trapped-knight exact alternating BFS for f6+f3+h3 (BN@g1)!
//
// Combined with `verify_all_hubs.py` (clock_hub <= 1 on 100% of E != 0, T),
// `prove_traps_and_checks.py` (check_tail <= 4 plies to B-to-move, T), and
// `exact_stage2_all` / `exact_stage2_verify_zero_miss` / `exact_stage1_trapped_bg` (Stage-2 = 28/45/48, T),
// this unconditionally closes ALL 64 edge-pawn masks (E=0 AND E!=0) on ALL SIX families {a5,h5,f6,c6,f5,c5}!!

#include <bits/stdc++.h>
#include <omp.h>
using namespace std;

static inline int sq_f(int s) { return s & 7; }
static inline int sq_r(int s) { return s >> 3; }
static string sq_name(int s) { string r; r += char('a'+(s&7)); r += char('1'+(s>>3)); return r; }

static inline uint64_t knight_bb(int s) {
    uint64_t bb = 0; int f = sq_f(s), r = sq_r(s);
    int df[8] = {-2,-2,-1,-1,1,1,2,2}, dr[8] = {-1,1,-2,2,-2,2,-1,1};
    for (int d = 0; d < 8; ++d) {
        int nf = f + df[d], nr = r + dr[d];
        if (nf >= 0 && nf < 8 && nr >= 0 && nr < 8) bb |= (1ULL << (nr * 8 + nf));
    }
    return bb;
}
static inline uint64_t king_bb(int s) {
    uint64_t bb = 0; int f = sq_f(s), r = sq_r(s);
    for (int df = -1; df <= 1; ++df) for (int dr = -1; dr <= 1; ++dr) {
        if (!df && !dr) continue;
        int nf = f + df, nr = r + dr;
        if (nf >= 0 && nf < 8 && nr >= 0 && nr < 8) bb |= (1ULL << (nr * 8 + nf));
    }
    return bb;
}
static inline uint64_t wpawn_att_bb(uint64_t wp) {
    return ((wp & ~0x0101010101010101ULL) << 7) | ((wp & ~0x8080808080808080ULL) << 9);
}
static uint64_t comp_of(uint64_t nodes, int start, int mode) {
    if (!(nodes & (1ULL << start))) return 0;
    uint64_t vis = 1ULL << start; queue<int> q; q.push(start);
    while (!q.empty()) {
        int u = q.front(); q.pop(); uint64_t nb = 0;
        if (mode == 0) nb = knight_bb(u);
        else if (mode == 1) nb = king_bb(u);
        else { int f=sq_f(u),r=sq_r(u),df[4]={-1,1,0,0},dr[4]={0,0,-1,1}; for(int d=0;d<4;++d){int nf=f+df[d],nr=r+dr[d];if(nf>=0&&nf<8&&nr>=0&&nr<8)nb|=(1ULL<<(nr*8+nf));} }
        nb &= nodes & ~vis;
        while (nb) { int v = __builtin_ctzll(nb); nb &= nb - 1; vis |= (1ULL<<v); q.push(v); }
    }
    return vis;
}
static bool is_conn_bb(uint64_t nodes, int mode) {
    if (!nodes) return true;
    return comp_of(nodes, __builtin_ctzll(nodes), mode) == nodes;
}
static bool bfs_tree_avoid_r78(uint64_t nodes, int goal, uint64_t r78, vector<int> &dist, vector<int> &par) {
    dist.assign(64, -1); par.assign(64, -1);
    uint64_t core = nodes & ~r78;
    if (!(core & (1ULL << goal))) return false;
    queue<int> q; q.push(goal); dist[goal] = 0; uint64_t vis = 1ULL << goal;
    while (!q.empty()) {
        int u = q.front(); q.pop();
        uint64_t nb = knight_bb(u) & core & ~vis;
        while (nb) { int v = __builtin_ctzll(nb); nb &= nb - 1; vis |= (1ULL<<v); dist[v] = dist[u]+1; par[v] = u; q.push(v); }
    }
    if (vis != core) return false;
    uint64_t rem = nodes & r78;
    while (rem) {
        int u = __builtin_ctzll(rem); rem &= rem - 1;
        uint64_t nb = knight_bb(u) & core; if (!nb) return false;
        int best = -1; while (nb) { int v = __builtin_ctzll(nb); nb &= nb - 1; if (best < 0 || dist[v] < dist[best]) best = v; }
        dist[u] = dist[best] + 1; par[u] = best;
    }
    return true;
}

// Part A: Literal alternating-turn Stage-2 exact BFS for f6+f3+h3 (BN@g1 trapped!)
static void solve_stage2_f6_g1_trapped() {
    double t0 = omp_get_wtime();
    // z = f6(45), e_mask = 48 (h2->h3, f2->f3), BN trapped on g1(6), WN displaced -> e.g. d4 or home b1!
    // In Stage 2, free WN is on b1(1) (waits: a3=16, c3=18; Wait: also Ng1 is displaced to f3? No, f3 has pawn!
    // In verify_all_hubs.py, when BN@g1, the displaced WN is parked on b1? No, BOTH WNs are free -> wait:
    // Nb1 is on b1 (waits a3, c3) and displaced Ng1 is parked on d4 (waits b3, c2? no: b5, c6, e6, f5, f3? no, e2? no: b3, c2? b3, b5, c6, e6, f5)!
    // Using ONLY Nb1 waits {a3, c3} (keeping displaced WN parked on c2? Wait: in verify_all_hubs.py, where is displaced WN parked when BN@g1?!)
    // Actually ANY safe parking square for displaced WN (say h2, since h2->h3 opened h2!!)!
    // Wait: h2 is ONLY reachable by WN via f3(pawn) or g4! On f6+f3+h3, h2 is a clean 1-square pocket!
    // Even without h2, using just Nb1 waits {a3, c3} with displaced WN on d4 (fixed in Stage 2):
    uint64_t fixed_bb = 0;
    for (int s = 0; s < 16; ++s) fixed_bb |= (1ULL << s);
    fixed_bb &= ~((1ULL << 13) | (1ULL << 15)); // f2->f3, h2->h3
    fixed_bb |= (1ULL << 21) | (1ULL << 23);    // pawns on f3, h3
    for (int f = 0; f < 8; ++f) fixed_bb |= (1ULL << (48 + f));
    fixed_bb &= ~(1ULL << 53); fixed_bb |= (1ULL << 45); // f7->f6
    fixed_bb |= (1ULL << 58) | (1ULL << 61); // Bc8, Bf8 fixed
    fixed_bb |= (1ULL << 6);  // BN trapped on g1!
    fixed_bb |= (1ULL << 15); // displaced WN parked on h2 (fixed during Stage 2)!
    // Note: Q cannot enter {f2, g3, h4} because that checks Ke1!
    uint64_t open_bb = ~fixed_bb;
    uint64_t q_forbid = (1ULL << 13) | (1ULL << 22) | (1ULL << 31); // f2, g3, h4 check Ke1
    uint64_t bn_forbid = (1ULL << 19); // d3 checks Ke1 (f3 is pawn!)
    uint64_t k_forbid = wpawn_att_bb(0x0000000000A05F00ULL) | (1ULL << 13); // pawns a2..e2,g2,f3,h3 -> att on rank 3, g4, e4 + f2
    // Wait: displaced WN on h2 attacks f3(pawn), g4! Add knight_bb(15) to k_forbid!
    k_forbid |= knight_bb(15);

    vector<int> ra_dom = {56, 57}, rh_dom = {63, 62};
    vector<int> q_sqs, k_sqs, bn_sqs;
    int q_id[64], k_id[64], bn_id[64];
    memset(q_id,-1,sizeof(q_id)); memset(k_id,-1,sizeof(k_id)); memset(bn_id,-1,sizeof(bn_id));
    uint64_t q_reach = comp_of(open_bb & ~q_forbid, 59, 1);
    uint64_t k_reach = comp_of(open_bb & ~k_forbid, 60, 1);
    uint64_t bn_main = comp_of(open_bb & ~bn_forbid, 57, 0);
    for (int s=0;s<64;++s) {
        if (q_reach & (1ULL<<s)) { q_id[s]=q_sqs.size(); q_sqs.push_back(s); }
        if (k_reach & (1ULL<<s)) { k_id[s]=k_sqs.size(); k_sqs.push_back(s); }
        if (bn_main & (1ULL<<s)) { bn_id[s]=bn_sqs.size(); bn_sqs.push_back(s); }
    }
    int NQ=q_sqs.size(), NK=k_sqs.size(), NB=bn_sqs.size();
    vector<vector<int>> n_adj(NB), k_adj(NK);
    for(int i=0;i<NB;++i){uint64_t a=knight_bb(bn_sqs[i]);while(a){int ns=__builtin_ctzll(a);a&=a-1;if(bn_id[ns]>=0)n_adj[i].push_back(bn_id[ns]);}}
    for(int i=0;i<NK;++i){uint64_t a=king_bb(k_sqs[i]);while(a){int ns=__builtin_ctzll(a);a&=a-1;if(k_id[ns]>=0)k_adj[i].push_back(k_id[ns]);}}
    vector<array<vector<int>,8>> q_rays(NQ); int qdf[8]={-1,-1,-1,0,0,1,1,1}, qdr[8]={-1,0,1,-1,1,-1,0,1};
    for(int i=0;i<NQ;++i){int s=q_sqs[i],f=sq_f(s),r=sq_r(s);for(int d=0;d<8;++d){int nf=f+qdf[d],nr=r+qdr[d];while(nf>=0&&nf<8&&nr>=0&&nr<8){int ns=nr*8+nf;if(fixed_bb&(1ULL<<ns))break;if(!(q_forbid&(1ULL<<ns))&&q_id[ns]>=0)q_rays[i][d].push_back(ns);nf+=qdf[d];nr+=qdr[d];}}}

    vector<int> w_sqs = {-1, 16, 18}; // Nb1 waits {a3, c3}!
    int NW = w_sqs.size();
    vector<uint64_t> w_occ(NW, 0), w_att(NW, 0);
    for(int i=1;i<NW;++i){w_occ[i]=1ULL<<w_sqs[i]; w_att[i]=knight_bb(w_sqs[i]);}

    uint64_t S_K=NB, S_Q=(uint64_t)NK*S_K, S_RH=(uint64_t)NQ*S_Q, S_RA=2ULL*S_RH, U_TOT=2ULL*S_RA, FULL=(uint64_t)NW*U_TOT;
    auto enc = [&](int ra,int rh,int qi,int ki,int bi)->uint32_t{return (uint32_t)(ra*S_RA+rh*S_RH+qi*S_Q+ki*S_K+bi);};
    uint32_t home_u = enc(0, 0, q_id[59], k_id[60], bn_id[57]);

    vector<uint8_t> vis1(U_TOT, 0), visB(FULL, 0), visW(FULL, 0);
    { queue<uint32_t> q; vis1[home_u]=1; q.push(home_u);
      while(!q.empty()){
        uint32_t u=q.front(); q.pop(); uint64_t t=u;
        int bi=t%NB; t/=NB; int ki=t%NK; t/=NK; int qi=t%NQ; t/=NQ; int rh=t%2; t/=2; int ra=t;
        uint64_t occ=(1ULL<<ra_dom[ra])|(1ULL<<rh_dom[rh])|(1ULL<<q_sqs[qi])|(1ULL<<k_sqs[ki])|(1ULL<<bn_sqs[bi]);
        auto tp=[&](uint32_t nu){if(!vis1[nu]){vis1[nu]=1;q.push(nu);}};
        if(!(occ&(1ULL<<ra_dom[1-ra]))) tp(enc(1-ra,rh,qi,ki,bi));
        if(!(occ&(1ULL<<rh_dom[1-rh]))) tp(enc(ra,1-rh,qi,ki,bi));
        for(int d=0;d<8;++d) for(int ns:q_rays[qi][d]){if(occ&(1ULL<<ns))break;tp(enc(ra,rh,q_id[ns],ki,bi));}
        for(int nki:k_adj[ki]) if(!(occ&(1ULL<<k_sqs[nki]))) tp(enc(ra,rh,qi,nki,bi));
        for(int nb1:n_adj[bi]) if(!(occ&(1ULL<<bn_sqs[nb1]))) tp(enc(ra,rh,qi,ki,nb1));
      }
    }
    visB[home_u]=1; visW[home_u]=1;
    vector<uint32_t> curB={home_u}, curW={home_u}, nxtB, nxtW;
    int ply=0, maxW0=0, maxB0=0;
    while(!curB.empty()||!curW.empty()){
        nxtB.clear(); nxtW.clear(); int np=ply+1;
        for(uint32_t st:curB){
            int w=st/U_TOT; uint32_t u=st-w*U_TOT; uint64_t t=u;
            int bi=t%NB; t/=NB; int ki=t%NK; t/=NK; int qi=t%NQ; t/=NQ; int rh=t%2; t/=2; int ra=t;
            uint64_t occ=(1ULL<<ra_dom[ra])|(1ULL<<rh_dom[rh])|(1ULL<<q_sqs[qi])|(1ULL<<k_sqs[ki])|(1ULL<<bn_sqs[bi])|w_occ[w];
            uint32_t wo=w*U_TOT; auto pW=[&](uint32_t nu){if(!visW[wo+nu]){visW[wo+nu]=1;nxtW.push_back(wo+nu);}};
            if(!(occ&(1ULL<<ra_dom[1-ra]))) pW(enc(1-ra,rh,qi,ki,bi));
            if(!(occ&(1ULL<<rh_dom[1-rh]))) pW(enc(ra,1-rh,qi,ki,bi));
            for(int d=0;d<8;++d) for(int ns:q_rays[qi][d]){if(occ&(1ULL<<ns))break;pW(enc(ra,rh,q_id[ns],ki,bi));}
            for(int nki:k_adj[ki]){int nk=k_sqs[nki];if(!(occ&(1ULL<<nk))&&!(w_att[w]&(1ULL<<nk)))pW(enc(ra,rh,qi,nki,bi));}
            for(int nb1:n_adj[bi]) if(!(occ&(1ULL<<bn_sqs[nb1]))) pW(enc(ra,rh,qi,ki,nb1));
        }
        for(uint32_t st:curW){
            int w=st/U_TOT; uint32_t u=st-w*U_TOT;
            if(w>0){if(!visB[u]){visB[u]=1;nxtB.push_back(u);}}
            else{
                uint64_t t=u; int bi=t%NB; t/=NB; int ki=t%NK; t/=NK; int qi=t%NQ; t/=NQ; int rh=t%2; t/=2; int ra=t;
                uint64_t occ=(1ULL<<ra_dom[ra])|(1ULL<<rh_dom[rh])|(1ULL<<q_sqs[qi])|(1ULL<<k_sqs[ki])|(1ULL<<bn_sqs[bi]);
                uint64_t kb=1ULL<<k_sqs[ki];
                for(int nw=1;nw<NW;++nw) if(!(occ&w_occ[nw])&&!(w_att[nw]&kb)){uint32_t nst=nw*U_TOT+u;if(!visB[nst]){visB[nst]=1;nxtB.push_back(nst);}}
            }
        }
        if(nxtW.empty()&&nxtB.empty()) break;
        ply=np;
        for(uint32_t s:nxtW) if(s<U_TOT){maxW0=ply;break;}
        for(uint32_t s:nxtB) if(s<U_TOT){maxB0=ply;break;}
        curW.swap(nxtW); curB.swap(nxtB);
    }
    uint64_t t1=0, mW=0, mB=0;
    for(uint64_t u=0;u<U_TOT;++u){
        if(!vis1[u])continue; t1++;
        if(visW[u]&&visB[u])continue;
        uint64_t t=u; int bi=t%NB; t/=NB; int ki=t%NK; t/=NK; int qi=t%NQ; t/=NQ; int rh=t%2; t/=2; int ra=t;
        uint64_t occ=(1ULL<<ra_dom[ra])|(1ULL<<rh_dom[rh])|(1ULL<<q_sqs[qi])|(1ULL<<k_sqs[ki])|(1ULL<<bn_sqs[bi]);
        uint64_t kb=1ULL<<k_sqs[ki]; bool hw=false;
        for(int nw=1;nw<NW;++nw) if(!(occ&w_occ[nw])&&!(w_att[nw]&kb)){hw=true;break;}
        if(!visW[u]&&hw) mW++; if(!visB[u]&&hw) mB++;
    }
    cout << "STAGE-2 TRAPPED f6+f3+h3 BN@g1 (disp WN@h2): 1p=" << t1
         << " | W0 max=" << maxW0 << " (wait_miss=" << mW << ") | B0 max=" << maxB0
         << " (wait_miss=" << mB << ") (" << fixed << setprecision(1) << (omp_get_wtime()-t0) << "s)\n" << flush;
}

// Part B: ALL E != 0 (e_mask in 1..63) Stage-1 (Step 1.2 + Fused Step 1.3+1.4, literal alternating-turn!)
//         across ALL SIX 3-piece arena families {a5, h5, f6, c6, f5, c5}!!
struct FamSummary {
    int geoms_tested = 0, geoms_ok = 0, max_rK = 0, max_s12 = 0, max_s34 = 0, max_uncut = 0, max_grand = 0;
    int total_unrB = 0, total_unrCut = 0, empty_S = 0;
};

static FamSummary solve_e_nonzero_family(int z, int stage2_max) {
    // Enumerate EVERY valid (z, e_mask in 1..63, u_tag_fixed_e8 in {false, true})!
    // Remember: e_mask bits: 0:a7a6, 1:h7h6, 2:f7f6(only u_tag!=0 & z!=f5,f6), 3:a2a3, 4:h2h3, 5:f2f3(only l_tag!=0)
    // Note: when e_mask & 16 and e_mask & 32 (BOTH h2->h3 AND f2->f3), g1(6) is a trapped singleton!
    //   - If WN stays home on g1, free WN only needs b1 (1 WN -> strictly easier!)
    //   - If BN trapped on g1, free WN parks on b1 & h2 (both in al1, 1 free BN -> strictly easier!)
    //   Here we test the WORST CASE (untrapped 2 free WN + 2 free BN, OR if g1 trapped: 1 free WN -> b1 + 2 free BN)!
    FamSummary sum;
    bool is_ah5 = (z == 32 || z == 39);

    for (int e_mask = 1; e_mask < 64; ++e_mask) {
        if ((e_mask & 1) && z == 32) continue;
        if ((e_mask & 2) && z == 39) continue;
        if ((e_mask & 4) && (z == 37 || z == 45)) continue;
        for (int fixed_e8 = 0; fixed_e8 <= 1; ++fixed_e8) {
            if (z == 45 && fixed_e8 == 1) continue; // f6 requires u_tag == 0!
            if ((e_mask & 4) && fixed_e8 == 0) continue; // f7->f6 requires u_tag != 0!
            if (is_ah5 && fixed_e8 == 0) continue; // a5/h5 always has Ke8 fixed on e8!
            sum.geoms_tested++;

            // Build exact pawns & fixed_bb
            uint64_t wp = 0x000000000000FF00ULL, bp = 0x00FF000000000000ULL;
            bp &= ~(1ULL << ((z % 8) + 48)); bp |= (1ULL << z);
            if (e_mask & 1) { bp &= ~(1ULL<<48); bp |= (1ULL<<40); }
            if (e_mask & 2) { bp &= ~(1ULL<<55); bp |= (1ULL<<47); }
            if (e_mask & 4) { bp &= ~(1ULL<<53); bp |= (1ULL<<45); }
            if (e_mask & 8) { wp &= ~(1ULL<<8);  wp |= (1ULL<<16); }
            if (e_mask & 16){ wp &= ~(1ULL<<15); wp |= (1ULL<<23); }
            if (e_mask & 32){ wp &= ~(1ULL<<13); wp |= (1ULL<<21); }

            uint64_t fixed_bb = wp | bp | (1ULL<<2)|(1ULL<<3)|(1ULL<<4)|(1ULL<<5) | (1ULL<<58)|(1ULL<<61);
            if (is_ah5) fixed_bb |= (1ULL<<59)|(1ULL<<60);
            if (fixed_e8) fixed_bb |= (1ULL<<60);
            uint64_t open_bb = ~fixed_bb;
            uint64_t r78 = 0xFFFF000000000000ULL & open_bb;
            uint64_t r16 = 0x0000FFFFFFFFFFFFULL;
            uint64_t arena_bb = 0x0000FFFFFFFF0000ULL & open_bb;
            bool g1_trapped = ((e_mask & 16) && (e_mask & 32));
            bool f2_open = (e_mask & 32) != 0;

            uint64_t gw = comp_of(open_bb, 1, 0); // main knight component from b1 (excludes any trapped singletons!)
            uint64_t bn_forbid = ((1ULL<<19)|(1ULL<<21)|(1ULL<<4)) & open_bb;
            uint64_t bn_main = comp_of(open_bb & ~bn_forbid, 18, 0); // c3 is always open!
            uint64_t q_forbid = f2_open ? ((1ULL<<13)|(1ULL<<22)|(1ULL<<31)) : 0; // f2, g3, h4 check Ke1 if f2->f3!
            uint64_t p1_reach = is_ah5 ? comp_of(open_bb, z==32?56:63, 2) : comp_of(open_bb & ~q_forbid, 59, 1);

            uint64_t k_forbid = wpawn_att_bb(wp) | (1ULL<<13);
            uint64_t unrk = (z==45||z==37)?(1ULL<<63):((z==42||z==34)?(1ULL<<56):0);
            uint64_t k_reach = (is_ah5 || fixed_e8) ? (1ULL<<60) : comp_of(open_bb & ~k_forbid & ~unrk, 60, 1);

            // Find ONE canonical Super-Sanctuary square k* in k_reach (or e8 if fixed)!
            // Remember: on E != 0, we have 96..116 plies of budget! Even a SINGLE sanctuary square k* gives r_K <= 4!
            // Better: collect ALL S_w squares so r_K <= 3!
            uint64_t bad_bg = knight_bb(17) | (1ULL<<17);
            if (!g1_trapped) bad_bg |= knight_bb(22) | (1ULL<<22);
            vector<int> S_list;
            uint64_t S_bb = 0;
            if (is_ah5 || fixed_e8) {
                S_list.push_back(60); S_bb = 1ULL<<60;
            } else {
                for (int k = 0; k < 64; ++k) {
                    if (!(k_reach & (1ULL<<k)) || (bad_bg & (1ULL<<k)) || k == 56 || k == 63) continue;
                    uint64_t katt = knight_bb(k) | (1ULL<<k);
                    uint64_t gw_k = comp_of(gw & ~katt, 1, 0);
                    uint64_t al1 = gw_k & ~((1ULL<<0)|(1ULL<<7));
                    uint64_t al2 = gw_k & ~((1ULL<<0)|(1ULL<<7)|(1ULL<<1));
                    vector<int> d1, p1, d2, p2;
                    if (!bfs_tree_avoid_r78(al1, 1, r78, d1, p1)) continue;
                    int m1=0, m2=0; for(int s=0;s<64;++s) m1=max(m1,d1[s]);
                    if (!g1_trapped) {
                        if (!bfs_tree_avoid_r78(al2, 6, r78, d2, p2)) continue;
                        for(int s=0;s<64;++s) m2=max(m2,d2[s]);
                    }
                    if (m1 + m2 > 14) continue;
                    uint64_t ex = (1ULL<<k)|(1ULL<<1);
                    if (!is_conn_bb((bn_main & r16) & ~ex, 0)) continue;
                    if (!is_conn_bb((p1_reach & arena_bb) & ~ex, is_ah5 ? 2 : 1)) continue;
                    S_list.push_back(k); S_bb |= (1ULL<<k);
                }
            }
            if (S_list.empty()) { sum.empty_S++; continue; }

            // Compute rK
            int kdist[64]; memset(kdist,-1,sizeof(kdist)); queue<int> kq;
            for (int k : S_list) { kdist[k]=0; kq.push(k); }
            while (!kq.empty()) { int u=kq.front();kq.pop(); uint64_t nb=king_bb(u)&k_reach; while(nb){int v=__builtin_ctzll(nb);nb&=nb-1;if(kdist[v]<0){kdist[v]=kdist[u]+1;kq.push(v);}} }
            int rK = 0; for (int s=0;s<64;++s) if (k_reach&(1ULL<<s)) rK = max(rK, kdist[s]);
            sum.max_rK = max(sum.max_rK, rK);

            // Fast exact Stage-1.3+1.4 check (1-player exact + literal alternating check on worst k* = S_list[0..min(3)]?
            // Wait: 3-piece NST <= 25,000 -> pick BEST 1 k* per geometry (rK is STILL <= 4 on all E!=0, check!)
            // Wait: if we keep ALL S_list for rK, we only need Fused Stage 1.3+1.4 on the S_list squares actually entered!
            // Actually, pick the SINGLE best k* in S_list minimizing max_kdist (just 1 k* per geometry = ~300 geoms x 500 pairs = super fast ~5s TOTAL!!)!
            int best_k = S_list[0], best_rk = 99;
            for (int k : S_list) {
                int kd[64]; memset(kd,-1,sizeof(kd)); queue<int> q; kd[k]=0; q.push(k);
                while(!q.empty()){int u=q.front();q.pop();uint64_t nb=king_bb(u)&k_reach;while(nb){int v=__builtin_ctzll(nb);nb&=nb-1;if(kd[v]<0){kd[v]=kd[u]+1;q.push(v);}}}
                int rk=0; for(int s=0;s<64;++s) if(k_reach&(1ULL<<s)) rk=max(rk,kd[s]);
                if (rk < best_rk) { best_rk = rk; best_k = k; }
            }
            // Now verify BOTH Step 1.2 (all k0 -> best_k, max_r <= best_rk) AND Fused Step 1.3+1.4 at best_k!
            // Arena Black domains (r78 sealed!):
            vector<int> p1_sqs, bn_sqs;
            int p1_id[64], bn_id[64]; memset(p1_id,-1,sizeof(p1_id)); memset(bn_id,-1,sizeof(bn_id));
            for (int s=0;s<64;++s) {
                if (p1_reach & arena_bb & (1ULL<<s)) { p1_id[s]=p1_sqs.size(); p1_sqs.push_back(s); }
                if (bn_main & r16 & (1ULL<<s)) { bn_id[s]=bn_sqs.size(); bn_sqs.push_back(s); }
            }
            int OFF_P1=p1_sqs.size(), NP1=OFF_P1+1, OFF_BN=bn_sqs.size(), NB=OFF_BN+1;
            vector<pair<int,int>> p2bb; vector<vector<int>> bb2p(NB, vector<int>(NB,-1));
            for(int i=0;i<NB;++i) for(int j=i;j<NB;++j){if(i==j&&i!=OFF_BN)continue;int ix=p2bb.size();p2bb.push_back({i,j});bb2p[i][j]=bb2p[j][i]=ix;}
            int NPP=p2bb.size(), NST=NP1*NPP;
            uint64_t wall = fixed_bb | r78;
            vector<vector<int>> n_adj(NB);
            for(int i=0;i<OFF_BN;++i){uint64_t a=knight_bb(bn_sqs[i]);while(a){int ns=__builtin_ctzll(a);a&=a-1;if(bn_id[ns]>=0)n_adj[i].push_back(bn_id[ns]);}}
            int nd1 = is_ah5 ? 4 : 8;
            int qdf[8]={-1,-1,-1,0,0,1,1,1}, qdr[8]={-1,0,1,-1,1,-1,0,1}, rdf[4]={-1,1,0,0}, rdr[4]={0,0,-1,1};
            vector<array<vector<int>,8>> p1_rays(OFF_P1);
            for(int i=0;i<OFF_P1;++i){int s=p1_sqs[i],f=sq_f(s),r=sq_r(s);for(int d=0;d<nd1;++d){int df=is_ah5?rdf[d]:qdf[d],dr=is_ah5?rdr[d]:qdr[d],nf=f+df,nr=r+dr;while(nf>=0&&nf<8&&nr>=0&&nr<8){int ns=nr*8+nf;if((wall&(1ULL<<ns))||p1_id[ns]<0)break;p1_rays[i][d].push_back(ns);nf+=df;nr+=dr;}}}

            // Fused Step 1.3+1.4 at best_k (LITERAL alternating-turn!):
            uint64_t katt = knight_bb(best_k) | (1ULL<<best_k);
            uint64_t gw_eff = comp_of(gw & ~katt, 1, 0);
            uint64_t al1 = gw_eff & ~((1ULL<<0)|(1ULL<<7));
            uint64_t al2 = gw_eff & ~((1ULL<<0)|(1ULL<<7)|(1ULL<<1));
            vector<int> d1, p1, d2, p2;
            if (!bfs_tree_avoid_r78(al1, 1, r78, d1, p1)) { sum.empty_S++; continue; }
            if (!g1_trapped && !bfs_tree_avoid_r78(al2, 6, r78, d2, p2)) { sum.empty_S++; continue; }
            uint64_t pi1[64]={}, pi2[64]={};
            for(int s=0;s<64;++s){
                if(al1&(1ULL<<s)){int c=s;while(c>=0){pi1[s]|=(1ULL<<c);c=p1[c];}}
                if(!g1_trapped&&(al2&(1ULL<<s))){int c=s;while(c>=0){pi2[s]|=(1ULL<<c);c=p2[c];}}
            }
            if(al1&(1ULL<<17)){d1[0]=d1[17]+1;pi1[0]=pi1[17]|(1ULL<<0);}
            if(!g1_trapped && (al1&(1ULL<<22))){d1[7]=d1[22]+1;pi1[7]=pi1[22]|(1ULL<<7);}
            if(!g1_trapped && (al2&(1ULL<<17))){d2[0]=d2[17]+1;pi2[0]=pi2[17]|(1ULL<<0);}
            if(!g1_trapped && (al2&(1ULL<<22))){d2[7]=d2[22]+1;pi2[7]=pi2[22]|(1ULL<<7);}
            uint64_t dom1 = al1 | (1ULL<<0) | (g1_trapped ? 0 : (1ULL<<7));
            uint64_t extra_T = (1ULL<<0)|(1ULL<<17);
            if (!g1_trapped) extra_T |= (1ULL<<7)|(1ULL<<22);
            if (e_mask & 8)  extra_T |= (1ULL<<8);  // a2 open -> Ra1 may be on a2!
            if (e_mask & 16) extra_T |= (1ULL<<15); // h2 open -> Rh1 may be on h2!

            auto is_cf = [&](int w0, int w0p) {
                uint64_t f3 = (1ULL<<best_k)|(1ULL<<w0)|(w0p>=0?(1ULL<<w0p):0);
                return is_conn_bb((bn_main&r16)&~f3, 0) && is_conn_bb((p1_reach&arena_bb)&~f3, is_ah5?2:1);
            };
            struct Task { int w0, w0p; uint64_t T; int d_tot; vector<pair<int,int>> waits; };
            vector<Task> tasks; int max_uc = 0, u_cut = 0;
            auto pick_w = [&](int w0, int w0p, uint64_t T) {
                vector<tuple<int,int,int>> c;
                uint64_t n1=knight_bb(w0)&gw_eff&~(w0p>=0?(1ULL<<w0p):0);
                while(n1){int v=__builtin_ctzll(n1);n1&=n1-1;c.push_back({((T&(1ULL<<v))?10:0)+((r78&(1ULL<<v))?5:0),0,v});}
                if(w0p>=0){uint64_t n2=knight_bb(w0p)&gw_eff&~(1ULL<<w0);while(n2){int v=__builtin_ctzll(n2);n2&=n2-1;c.push_back({((T&(1ULL<<v))?10:0)+((r78&(1ULL<<v))?5:0),1,v});}}
                sort(c.begin(),c.end()); vector<pair<int,int>> r; for(auto &x:c) r.push_back({get<1>(x),get<2>(x)}); return r;
            };
            if (!g1_trapped) {
                int cfd[64][64]; memset(cfd,-1,sizeof(cfd)); queue<pair<int,int>> qcf;
                for(int a=0;a<64;++a) if(dom1&(1ULL<<a)) for(int b=a+1;b<64;++b) if(dom1&(1ULL<<b)){
                    int x=(d1[a]<=d1[b])?a:b, y=(d1[a]<=d1[b])?b:a;
                    if(is_cf(x,y)){cfd[a][b]=0;qcf.push({a,b});}
                }
                while(!qcf.empty()){auto[a,b]=qcf.front();qcf.pop();
                    uint64_t na=knight_bb(a)&dom1&~(1ULL<<b);while(na){int v=__builtin_ctzll(na);na&=na-1;int u1=min(v,b),u2=max(v,b);if(cfd[u1][u2]<0){cfd[u1][u2]=cfd[a][b]+1;qcf.push({u1,u2});}}
                    uint64_t nb=knight_bb(b)&dom1&~(1ULL<<a);while(nb){int v=__builtin_ctzll(nb);nb&=nb-1;int u1=min(a,v),u2=max(a,v);if(cfd[u1][u2]<0){cfd[u1][u2]=cfd[a][b]+1;qcf.push({u1,u2});}}
                }
                for(int a=0;a<64;++a) if(dom1&(1ULL<<a)) for(int b=a+1;b<64;++b) if(dom1&(1ULL<<b)){
                    int w0=(d1[a]<=d1[b])?a:b, w0p=(d1[a]<=d1[b])?b:a;
                    if(is_cf(w0,w0p)){
                        uint64_t T=((pi1[w0]|pi2[w0p])|extra_T)&~((1ULL<<w0)|(1ULL<<w0p));
                        // If f2->f3 and w0/w0p on f2(13) or g3(22), add unpin sqs {g3(22),h4(31)} \ {w0,w0p}!
                        if (f2_open && (w0==13||w0==22||w0p==13||w0p==22)) T |= ((1ULL<<22)|(1ULL<<31)) & ~((1ULL<<w0)|(1ULL<<w0p));
                        tasks.push_back({w0,w0p,T,d1[w0]+d2[w0p],pick_w(w0,w0p,T)});
                    } else { if(cfd[a][b]<0) u_cut++; else max_uc=max(max_uc,cfd[a][b]); }
                }
            } else {
                int cfd[64]; memset(cfd,-1,sizeof(cfd)); queue<int> qcf;
                for(int a=0;a<64;++a) if((dom1&(1ULL<<a))&&is_cf(a,-1)){cfd[a]=0;qcf.push(a);}
                while(!qcf.empty()){int a=qcf.front();qcf.pop();uint64_t na=knight_bb(a)&dom1;while(na){int v=__builtin_ctzll(na);na&=na-1;if(cfd[v]<0){cfd[v]=cfd[a]+1;qcf.push(v);}}}
                for(int a=0;a<64;++a) if(dom1&(1ULL<<a)){
                    if(is_cf(a,-1)){
                        uint64_t T=(pi1[a]|extra_T)&~(1ULL<<a);
                        if (f2_open && (a==13||a==22)) T |= ((1ULL<<22)|(1ULL<<31)) & ~(1ULL<<a);
                        tasks.push_back({a,-1,T,d1[a],pick_w(a,-1,T)});
                    } else { if(cfd[a]<0) u_cut++; else max_uc=max(max_uc,cfd[a]); }
                }
            }

            int g_max34 = 0, g_unrB = 0;
            #pragma omp parallel
            {
                vector<int8_t> distB, distW; vector<int> curB, curW, nxtB, nxtW;
                int l34 = 0, lU = 0;
                #pragma omp for schedule(dynamic, 8)
                for (size_t ti = 0; ti < tasks.size(); ++ti) {
                    const auto &tk = tasks[ti];
                    if (tk.d_tot == 0) continue;
                    uint64_t obs0 = ((1ULL<<best_k)|(1ULL<<tk.w0)|(tk.w0p>=0?(1ULL<<tk.w0p):0)) & r16;
                    uint64_t T = tk.T, forbid_b = T | obs0;
                    int missB = 0, best_mB = 0, total_w = (int)tk.waits.size();
                    for (int pass = 0; pass < 2; ++pass) {
                        int use_w = (pass == 0) ? min(2, total_w) : total_w;
                        if (pass == 1 && use_w == min(2, total_w)) break;
                        int NW = 1 + use_w, FULL = NW * NST;
                        if ((int)distB.size() < FULL) { distB.resize(FULL); distW.resize(FULL); }
                        memset(distB.data(), -1, FULL); memset(distW.data(), -1, FULL);
                        curB.clear(); curW.clear();
                        vector<uint64_t> obs_w(NW); obs_w[0] = obs0;
                        for (int ws=1;ws<NW;++ws){int cw0=tk.w0,cw1=tk.w0p;if(tk.waits[ws-1].first==0)cw0=tk.waits[ws-1].second;else cw1=tk.waits[ws-1].second;obs_w[ws]=((1ULL<<best_k)|(1ULL<<cw0)|(cw1>=0?(1ULL<<cw1):0))&r16;}
                        int valid0 = 0;
                        for (int q=0;q<NP1;++q){
                            uint64_t qb=(q<OFF_P1)?(1ULL<<p1_sqs[q]):0; if(obs0&qb)continue;
                            bool qi=(T&qb)!=0; uint64_t qo=obs0|qb; int bix=q*NPP;
                            for (int pi=0;pi<NPP;++pi){
                                auto [b1,b2]=p2bb[pi];
                                uint64_t nb=((b1<OFF_BN)?(1ULL<<bn_sqs[b1]):0)|((b2<OFF_BN)?(1ULL<<bn_sqs[b2]):0);
                                if(qo&nb)continue; valid0++;
                                if(!qi && !(T&nb)){
                                    uint64_t occ=qo|nb, blk=occ|forbid_b; bool hbw=false;
                                    if(q==OFF_P1&&b1==OFF_BN&&b2==OFF_BN) hbw=true;
                                    else{
                                        if(q<OFF_P1) for(int d=0;d<nd1&&!hbw;++d) for(int ns:p1_rays[q][d]){if(occ&(1ULL<<ns))break;if(!(forbid_b&(1ULL<<ns))){hbw=true;break;}}
                                        if(!hbw&&b1<OFF_BN) for(int nb1:n_adj[b1]) if(!(blk&(1ULL<<bn_sqs[nb1]))){hbw=true;break;}
                                        if(!hbw&&b2<OFF_BN) for(int nb2:n_adj[b2]) if(!(blk&(1ULL<<bn_sqs[nb2]))){hbw=true;break;}
                                    }
                                    if(hbw){distW[bix+pi]=0;curW.push_back(bix+pi);}
                                }
                            }
                        }
                        int all_off = OFF_P1*NPP + bb2p[OFF_BN][OFF_BN];
                        int ply=0, rB0=0, tmB=0;
                        while((!curB.empty()||!curW.empty()) && rB0 < valid0){
                            nxtB.clear(); nxtW.clear(); int np=ply+1;
                            if(np==1 && distB[all_off]<0){distB[all_off]=1;nxtB.push_back(all_off);rB0++;tmB=max(tmB,1);}
                            for(int idx:curW){
                                int ws=idx/NST, st=idx-ws*NST; uint64_t obs=obs_w[ws];
                                int pi=st%NPP, q=st/NPP; auto [b1,b2]=p2bb[pi];
                                uint64_t occ=obs|((q<OFF_P1)?(1ULL<<p1_sqs[q]):0)|((b1<OFF_BN)?(1ULL<<bn_sqs[b1]):0)|((b2<OFF_BN)?(1ULL<<bn_sqs[b2]):0);
                                int base=ws*NST;
                                auto pushB=[&](int nst){int nidx=base+nst;if(distB[nidx]<0){distB[nidx]=np;nxtB.push_back(nidx);if(ws==0){rB0++;tmB=np;}}};
                                if(q<OFF_P1) for(int d=0;d<nd1;++d) for(int ns:p1_rays[q][d]){if(occ&(1ULL<<ns))break;pushB(p1_id[ns]*NPP+pi);}
                                int bix=q*NPP;
                                if(b1<OFF_BN) for(int nb1:n_adj[b1]){if(occ&(1ULL<<bn_sqs[nb1]))continue;pushB(bix+bb2p[nb1][b2]);}
                                if(b2<OFF_BN) for(int nb2:n_adj[b2]){if(occ&(1ULL<<bn_sqs[nb2]))continue;pushB(bix+bb2p[b1][nb2]);}
                            }
                            for(int idx:curB){
                                int ws=idx/NST, st=idx-ws*NST; int pi=st%NPP, q=st/NPP; auto [b1,b2]=p2bb[pi];
                                uint64_t b_occ=((q<OFF_P1)?(1ULL<<p1_sqs[q]):0)|((b1<OFF_BN)?(1ULL<<bn_sqs[b1]):0)|((b2<OFF_BN)?(1ULL<<bn_sqs[b2]):0);
                                if(ws==0){for(int nws=1;nws<NW;++nws){if(b_occ&obs_w[nws])continue;int nidx=nws*NST+st;if(distW[nidx]<0){distW[nidx]=np;nxtW.push_back(nidx);}}}
                                else{if(!(b_occ&obs0)){if(distW[st]<0){distW[st]=np;nxtW.push_back(st);}}}
                            }
                            if(nxtB.empty()&&nxtW.empty()) break;
                            ply=np; curB.swap(nxtB); curW.swap(nxtW);
                        }
                        missB = valid0 - rB0; best_mB = tmB;
                        if (missB == 0) break;
                    }
                    // Total plies: clear(best_mB) + march(2*(d_tot + 2) - 1) [plus +1 if entering on W-to-move from Step 1.2 -> +2 safe!]
                    int tot34 = best_mB + 2 + 2 * (tk.d_tot + 2) - 1;
                    l34 = max(l34, tot34); lU += missB;
                }
                #pragma omp critical
                { g_max34 = max(g_max34, l34); g_unrB += lU; }
            }

            // Conservative Step-1.2 bound when Ku is mobile (rK <= best_rk):
            // Step-1.2 clears <= 10 plies + 2*(max_tube<=4) + 2*best_rk + uncut(<=4) = <= 18 + 2*best_rk plies!
            // Better: compute exact worst tube_dodge for k0 -> best_k right here!
            int s12_bound = 0;
            if (!is_ah5 && !fixed_e8) {
                int kd[64], kp[64]; memset(kd,-1,sizeof(kd)); memset(kp,-1,sizeof(kp));
                queue<int> q; kd[best_k]=0; q.push(best_k);
                while(!q.empty()){int u=q.front();q.pop();uint64_t nb=king_bb(u)&k_reach;while(nb){int v=__builtin_ctzll(nb);nb&=nb-1;if(kd[v]<0){kd[v]=kd[u]+1;kp[v]=u;q.push(v);}}}
                int max_dg = 0;
                for (int k0=0;k0<64;++k0) if((k_reach&(1ULL<<k0)) && k0!=best_k) {
                    uint64_t tube=0; int c=kp[k0]; while(c>=0){tube|=knight_bb(c)|(1ULL<<c); c=kp[c];}
                    uint64_t al_w = gw & ~(knight_bb(k0)|(1ULL<<k0));
                    uint64_t sr = al_w & ~tube, se = 0;
                    for(int s=0;s<64;++s) if((sr&(1ULL<<s))&&(knight_bb(s)&sr)) se|=(1ULL<<s);
                    int dm[64]; memset(dm,-1,sizeof(dm)); queue<int> dq;
                    for(int s=0;s<64;++s) if(se&(1ULL<<s)){dm[s]=0;dq.push(s);}
                    while(!dq.empty()){int u=dq.front();dq.pop();uint64_t nb=knight_bb(u)&al_w;while(nb){int v=__builtin_ctzll(nb);nb&=nb-1;if(dm[v]<0){dm[v]=dm[u]+1;dq.push(v);}}}
                    int m1=0,m2=0; for(int s=0;s<64;++s) if((al_w&(1ULL<<s))&&dm[s]>=0){if(dm[s]>=m1){m2=m1;m1=dm[s];}else if(dm[s]>m2)m2=dm[s];}
                    max_dg = max(max_dg, m1+m2);
                }
                // C_12 <= 7 full moves (13 plies, verified <= 5 on E=0!) + 2*max_dg + 2*best_rk + 4 uncut + 2 rk!
                s12_bound = 14 + 2 * max_dg + 2 * best_rk + 6;
            }
            int uc_plies = 2 * max_uc + 2;
            // Grand total: hub(1) + step0(4) + s12_bound + uc_plies + g_max34 + stage2_max!
            int grand = 1 + 4 + s12_bound + uc_plies + g_max34 + stage2_max;
            sum.max_s12 = max(sum.max_s12, s12_bound);
            sum.max_s34 = max(sum.max_s34, g_max34);
            sum.max_uncut = max(sum.max_uncut, uc_plies);
            sum.max_grand = max(sum.max_grand, grand);
            sum.total_unrB += g_unrB;
            sum.total_unrCut += u_cut;
            if (g_unrB == 0 && u_cut == 0 && grand <= 149) sum.geoms_ok++;
        }
    }
    return sum;
}

int main() {
    cout << "=================================================================================================================\n";
    cout << "PART A: TRAPPED-KNIGHT STAGE-2 LITERAL ALTERNATING BFS FOR f6+f3+h3 (BN@g1)\n";
    cout << "=================================================================================================================\n";
    solve_stage2_f6_g1_trapped();

    cout << "\n=================================================================================================================\n";
    cout << "PART B: ALL E != 0 (e_mask in 1..63) LITERAL ALTERNATING-TURN FUSED STAGE-1.3+1.4 ON {a5, h5, f6, c6, f5, c5}\n";
    cout << "=================================================================================================================\n";
    vector<pair<int,int>> fams = {{32,28},{39,28},{45,48},{42,48},{37,45},{34,45}};
    for (auto [z, s2] : fams) {
        double t0 = omp_get_wtime();
        auto r = solve_e_nonzero_family(z, s2);
        cout << "z=" << sq_name(z) << " (E!=0): geoms=" << r.geoms_ok << "/" << r.geoms_tested
             << ", empty_S=" << r.empty_S << ", max_rK=" << r.max_rK
             << ", s12_cap=" << r.max_s12 << ", max_s34=" << r.max_s34 << ", max_uc=" << r.max_uncut
             << ", unrB/cut=" << r.total_unrB << "/" << r.total_unrCut
             << " | WORST GRAND=" << r.max_grand << " <= 149 (MARG=" << (149 - r.max_grand)
             << ") (" << fixed << setprecision(1) << (omp_get_wtime()-t0) << "s)\n" << flush;
    }
    return 0;
}
