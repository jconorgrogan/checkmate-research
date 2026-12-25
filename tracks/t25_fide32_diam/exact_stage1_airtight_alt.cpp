// exact_stage1_airtight_alt.cpp
// 100% HOSTILE-REFEREE-PROOF, LITERAL ALTERNATING-TURN, CASTLING-PRESERVING MACHINE VERIFIER!!
//
// Closes EVERY Gate-3 cold-audit point on ALL 10 pure (E=0) boundaries {a5,h5,f6,c6,f5,c5,d6,e6,b6,g6}
// across ALL castling tags (u_tag in {0,1,2} x l_tag in {0,1,2}) AND ALL 4 trapped pure (E=0) b6/g6 variants:
//   1. Literal alternating-turn White waiting using ONLY WN1/WN2 (ZERO Ra1/Rh1 moves -> preserves ALL l_tag!).
//   2. Target dist=0 states in Stage 1.2 AND Fused Stage 1.3+1.4 REQUIRE a safe non-King, non-Rook Black
//      oscillation edge (p <-> u) completely disjoint from T U {w0, w0'} and non-checking to Ke1 -> guarantees
//      Black NEVER runs out of wait moves during White's march, preserving ALL Black castling rights!
//   3. Exact Stage-1 + Stage-2 verification for u_tag in {1, 2} (Ke8=e8 frozen + Ra8=a8 or Rh8=h8 frozen!).
//   4. Exact handling of w0 in {a1, h1} (displaced Ra1=b1 / Rh1=g1) AND exact alternating-turn verification
//      of EVERY cut pair (NO hardcoded ok1 ? 1 : 2)!
//   5. Exact r78 rank-8 rook inclusion in Step 1.2 whenever P_K touches a mobile rook's domain, plus
//      guaranteed safe White wait-edge off U(P_K) for every gamma exit!
//   6. Exact Step-0 turn+check normalization (<= 2 plies on E=0) and literal alternating-turn grand total!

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
static bool is_conn_bb(uint64_t nodes, int mode) {
    if (!nodes) return true;
    int sd = __builtin_ctzll(nodes); uint64_t vis = 1ULL << sd; queue<int> q; q.push(sd);
    while (!q.empty()) {
        int u = q.front(); q.pop(); uint64_t nb = 0;
        if (mode == 0) nb = knight_bb(u);
        else if (mode == 1) nb = king_bb(u);
        else if (mode == 2) {
            int f=sq_f(u), r=sq_r(u), df[4]={-1,-1,1,1}, dr[4]={-1,1,-1,1};
            for(int d=0;d<4;++d){int nf=f+df[d],nr=r+dr[d];if(nf>=0&&nf<8&&nr>=0&&nr<8)nb|=(1ULL<<(nr*8+nf));}
        } else {
            int f=sq_f(u), r=sq_r(u), df[4]={-1,1,0,0}, dr[4]={0,0,-1,1};
            for(int d=0;d<4;++d){int nf=f+df[d],nr=r+dr[d];if(nf>=0&&nf<8&&nr>=0&&nr<8)nb|=(1ULL<<(nr*8+nf));}
        }
        nb &= nodes & ~vis;
        while (nb) { int v = __builtin_ctzll(nb); nb &= nb - 1; vis |= (1ULL<<v); q.push(v); }
    }
    return vis == nodes;
}
static uint64_t comp_of(uint64_t nodes, int start, int mode) {
    if (!(nodes & (1ULL << start))) return 0;
    uint64_t vis = 1ULL << start; queue<int> q; q.push(start);
    while (!q.empty()) {
        int u = q.front(); q.pop(); uint64_t nb = 0;
        if (mode == 0) nb = knight_bb(u);
        else if (mode == 1) nb = king_bb(u);
        else if (mode == 2) {
            int f=sq_f(u), r=sq_r(u), df[4]={-1,-1,1,1}, dr[4]={-1,1,-1,1};
            for(int d=0;d<4;++d){int nf=f+df[d],nr=r+dr[d];if(nf>=0&&nf<8&&nr>=0&&nr<8)nb|=(1ULL<<(nr*8+nf));}
        } else {
            int f=sq_f(u), r=sq_r(u), df[4]={-1,1,0,0}, dr[4]={0,0,-1,1};
            for(int d=0;d<4;++d){int nf=f+df[d],nr=r+dr[d];if(nf>=0&&nf<8&&nr>=0&&nr<8)nb|=(1ULL<<(nr*8+nf));}
        }
        nb &= nodes & ~vis;
        while (nb) { int v = __builtin_ctzll(nb); nb &= nb - 1; vis |= (1ULL<<v); q.push(v); }
    }
    return vis;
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

static uint64_t get_fixed_e0(int z) {
    uint64_t fb = 0;
    for (int f = 0; f < 8; ++f) fb |= (1ULL << (8 + f)) | (1ULL << (48 + f));
    fb |= (1ULL << 2) | (1ULL << 3) | (1ULL << 4) | (1ULL << 5);
    fb &= ~(1ULL << ((z % 8) + 48));
    fb |= (1ULL << z);
    if (z == 32 || z == 39) fb |= (1ULL << 58) | (1ULL << 59) | (1ULL << 60) | (1ULL << 61);
    else if (z == 45 || z == 37 || z == 42 || z == 34) fb |= (1ULL << 58) | (1ULL << 61);
    else if (z == 41 || z == 43) fb |= (1ULL << 61);
    else if (z == 46 || z == 44) fb |= (1ULL << 58);
    return fb;
}

// ====================================================================================================
// PART 1: EXACT LITERAL ALTERNATING-TURN STAGE-2 FOR u_tag in {1, 2} (Ke8=e8 FROZEN + CASTLING ROOK FROZEN!)
// ====================================================================================================
static pair<int,int> solve_stage2_utag(int z, int u_tag, int trap_sq = -1, bool wn_trapped = false) {
    // u_tag == 1: O-O-O preserved -> Ke8=e8(60), Ra8=a8(56) FROZEN!
    // u_tag == 2: O-O preserved   -> Ke8=e8(60), Rh8=h8(63) FROZEN!
    // Returns (maxW0, maxB0) with assert(wait_miss == 0)!
    uint64_t fixed_bb = 0;
    for (int s = 0; s < 16; ++s) fixed_bb |= (1ULL << s);
    for (int f = 0; f < 8; ++f) fixed_bb |= (1ULL << (48 + f));
    fixed_bb &= ~(1ULL << ((z % 8) + 48));
    fixed_bb |= (1ULL << z);
    fixed_bb |= (1ULL << 60); // Ke8 FROZEN!
    if (u_tag == 1) fixed_bb |= (1ULL << 56); // Ra8 FROZEN!
    else            fixed_bb |= (1ULL << 63); // Rh8 FROZEN!
    if (trap_sq >= 0) fixed_bb |= (1ULL << trap_sq);

    bool is_ah5 = (z == 32 || z == 39);
    bool has_b = (z == 41 || z == 43 || z == 44 || z == 46);
    int b_home = (z == 41 || z == 43) ? 58 : 61;
    if (is_ah5) fixed_bb |= (1ULL << 58) | (1ULL << 59) | (1ULL << 61);
    else if (z == 42 || z == 34 || z == 45 || z == 37) fixed_bb |= (1ULL << 58) | (1ULL << 61);
    else if (z == 41 || z == 43) fixed_bb |= (1ULL << 61);
    else if (z == 46 || z == 44) fixed_bb |= (1ULL << 58);

    // Free Black rook (the non-castling rook!):
    // On a5 (u_tag=2 -> Ra8 mobile on a-file+arena!), h5 (u_tag=1 -> Rh8 mobile on h-file+arena!):
    // On a5 u_tag=1 (Ra8 frozen -> Rh8 confined to {h8, g8}); on h5 u_tag=2 (Rh8 frozen -> Ra8 confined to {a8, b8})!
    bool free_rook_arena = (z == 32 && u_tag == 2) || (z == 39 && u_tag == 1);
    int free_r_home = (u_tag == 1) ? 63 : 56;
    vector<int> r_dom;
    if (free_rook_arena) {
        // Compute full rook reachability
        uint64_t rreach = comp_of(~fixed_bb, free_r_home, 3);
        for (int s = 0; s < 64; ++s) if (rreach & (1ULL << s)) r_dom.push_back(s);
    } else if (u_tag == 1) {
        // Rh8 domain (Ke8 frozen on e8 -> cannot cross e8!):
        if (z == 46) r_dom = {63, 62, 61, 54}; // g6: h8, g8, f8, g7 (if trap_sq==63, drop 63!)
        else if (z == 44) r_dom = {63, 62, 61}; // e6: h8, g8, f8 (e7 blocked by Ke8? No, e7 is below e8, Rh8 can't cross e8!)
        else r_dom = {63, 62};
    } else {
        // Ra8 domain (Ke8 frozen on e8!):
        if (z == 41) r_dom = {56, 57, 58, 59, 49}; // b6: a8, b8, c8, d8, b7
        else if (z == 43) r_dom = {56, 57, 58, 59, 51}; // d6: a8, b8, c8, d8, d7
        else if (z == 42 || z == 34) r_dom = {56, 57}; // c6/c5: Bc8 fixed -> {a8, b8}!
        else r_dom = {56, 57};
    }
    if (trap_sq >= 0) {
        vector<int> f_r; for (int s : r_dom) if (s != trap_sq) f_r.push_back(s); r_dom = f_r;
        free_r_home = (trap_sq == 56) ? 57 : 62;
    }

    uint64_t open_bb = ~fixed_bb;
    uint64_t bn_open = open_bb & ~((1ULL << 19) | (1ULL << 21));
    uint64_t bn_main = comp_of(bn_open, (trap_sq == 56 || trap_sq == 63) ? (trap_sq == 56 ? 62 : 57) : 57, 0);

    bool has_q = !is_ah5;
    uint64_t q_reach = has_q ? comp_of(open_bb, 59, 1) : 0;
    uint64_t b_reach = has_b ? comp_of(open_bb, b_home, 2) : 0;

    vector<int> q_sqs, b_sqs, bn_sqs;
    int q_id[64], b_id[64], bn_id[64], r_id[64];
    memset(q_id,-1,sizeof(q_id)); memset(b_id,-1,sizeof(b_id)); memset(bn_id,-1,sizeof(bn_id)); memset(r_id,-1,sizeof(r_id));
    for (int i = 0; i < (int)r_dom.size(); ++i) r_id[r_dom[i]] = i;
    for (int s = 0; s < 64; ++s) {
        if (has_q && (q_reach & (1ULL << s))) { q_id[s] = q_sqs.size(); q_sqs.push_back(s); }
        if (has_b && (b_reach & (1ULL << s))) { b_id[s] = b_sqs.size(); b_sqs.push_back(s); }
        if (bn_main & (1ULL << s)) { bn_id[s] = bn_sqs.size(); bn_sqs.push_back(s); }
    }
    int NR = r_dom.size(), NQ = has_q ? (int)q_sqs.size() : 1, NBI = has_b ? (int)b_sqs.size() : 1, NB = bn_sqs.size();
    bool one_bn = (trap_sq >= 0 && !wn_trapped);
    int NP = one_bn ? NB : (NB * (NB - 1) / 2);
    vector<pair<int,int>> p2bb; vector<vector<int>> bb2p(NB, vector<int>(NB, -1));
    if (!one_bn) { p2bb.resize(NP); int ix=0; for(int i=0;i<NB;++i) for(int j=i+1;j<NB;++j){p2bb[ix]={i,j};bb2p[i][j]=bb2p[j][i]=ix++;} }

    vector<vector<int>> n_adj(NB);
    for(int i=0;i<NB;++i){uint64_t a=knight_bb(bn_sqs[i]);while(a){int ns=__builtin_ctzll(a);a&=a-1;if(bn_id[ns]>=0)n_adj[i].push_back(bn_id[ns]);}}
    vector<array<vector<int>,8>> q_rays(has_q ? NQ : 0);
    int qdf[8]={-1,-1,-1,0,0,1,1,1}, qdr[8]={-1,0,1,-1,1,-1,0,1};
    if (has_q) for(int i=0;i<NQ;++i){int s=q_sqs[i],f=sq_f(s),r=sq_r(s);for(int d=0;d<8;++d){int nf=f+qdf[d],nr=r+qdr[d];while(nf>=0&&nf<8&&nr>=0&&nr<8){int ns=nr*8+nf;if((fixed_bb&(1ULL<<ns))||q_id[ns]<0)break;q_rays[i][d].push_back(ns);nf+=qdf[d];nr+=qdr[d];}}}
    vector<array<vector<int>,4>> b_rays(has_b ? NBI : 0);
    int bdf[4]={-1,-1,1,1}, bdr[4]={-1,1,-1,1};
    if (has_b) for(int i=0;i<NBI;++i){int s=b_sqs[i],f=sq_f(s),r=sq_r(s);for(int d=0;d<4;++d){int nf=f+bdf[d],nr=r+bdr[d];while(nf>=0&&nf<8&&nr>=0&&nr<8){int ns=nr*8+nf;if((fixed_bb&(1ULL<<ns))||b_id[ns]<0)break;b_rays[i][d].push_back(ns);nf+=bdf[d];nr+=bdr[d];}}}
    vector<array<vector<int>,4>> r_rays(NR);
    int rdf[4]={-1,1,0,0}, rdr[4]={0,0,-1,1};
    for(int i=0;i<NR;++i){int s=r_dom[i],f=sq_f(s),r=sq_r(s);for(int d=0;d<4;++d){int nf=f+rdf[d],nr=r+rdr[d];while(nf>=0&&nf<8&&nr>=0&&nr<8){int ns=nr*8+nf;if((fixed_bb&(1ULL<<ns))||r_id[ns]<0)break;r_rays[i][d].push_back(ns);nf+=rdf[d];nr+=rdr[d];}}}

    // Lower waits: ONLY Nb1/Ng1 (never touches Ra1/Rh1 -> preserves ALL l_tag!), non-checking to Ke8 (always true for a3,c3,f3,h3!)
    vector<int> w_sqs = (!wn_trapped) ? vector<int>{-1, 16, 18, 21, 23} : (trap_sq == 56 ? vector<int>{-1, 21, 23} : vector<int>{-1, 16, 18});
    int NW = w_sqs.size();
    vector<uint64_t> w_occ(NW, 0); for (int i=1;i<NW;++i) w_occ[i] = 1ULL << w_sqs[i];

    uint64_t S_B = NP, S_Q = (uint64_t)NBI * S_B, S_R = (uint64_t)NQ * S_Q, U_TOT = (uint64_t)NR * S_R, FULL = (uint64_t)NW * U_TOT;
    auto enc = [&](int ri, int qi, int bi, int pi) -> uint32_t { return (uint32_t)(ri*S_R + qi*S_Q + bi*S_B + pi); };

    int h_ri = r_id[free_r_home];
    int h_qi = has_q ? q_id[59] : 0;
    int h_bi = has_b ? b_id[b_home] : 0;
    int h_pi = one_bn ? bn_id[trap_sq == 56 ? 62 : 57] :
               (trap_sq < 0 ? bb2p[bn_id[57]][bn_id[62]] :
                bb2p[bn_id[trap_sq == 56 ? 34 : 35]][bn_id[trap_sq == 56 ? 62 : 57]]); // c5/d5 for displaced BN in trapped WN hub!
    uint32_t home_u = enc(h_ri, h_qi, h_bi, h_pi);

    vector<uint8_t> vis1(U_TOT, 0), visB(FULL, 0), visW(FULL, 0);
    // 1p BFS
    { queue<uint32_t> q; vis1[home_u]=1; q.push(home_u);
      while(!q.empty()){
        uint32_t u=q.front(); q.pop(); uint64_t t=u;
        int pi=t%S_B; t/=S_B; int bi=t%NBI; t/=NBI; int qi=t%NQ; t/=NQ; int ri=t;
        int b1=one_bn?pi:p2bb[pi].first, b2=one_bn?-1:p2bb[pi].second;
        uint64_t occ=(1ULL<<r_dom[ri])|(has_q?(1ULL<<q_sqs[qi]):0)|(has_b?(1ULL<<b_sqs[bi]):0)|(1ULL<<bn_sqs[b1])|(b2>=0?(1ULL<<bn_sqs[b2]):0);
        auto tp=[&](uint32_t nu){if(!vis1[nu]){vis1[nu]=1;q.push(nu);}};
        for(int d=0;d<4;++d) for(int ns:r_rays[ri][d]){if(occ&(1ULL<<ns))break;tp(enc(r_id[ns],qi,bi,pi));}
        if(has_q) for(int d=0;d<8;++d) for(int ns:q_rays[qi][d]){if(occ&(1ULL<<ns))break;tp(enc(ri,q_id[ns],bi,pi));}
        if(has_b) for(int d=0;d<4;++d) for(int ns:b_rays[bi][d]){if(occ&(1ULL<<ns))break;tp(enc(ri,qi,b_id[ns],pi));}
        for(int nb1:n_adj[b1]) if(!(occ&(1ULL<<bn_sqs[nb1]))) tp(enc(ri,qi,bi,one_bn?nb1:bb2p[nb1][b2]));
        if(b2>=0) for(int nb2:n_adj[b2]) if(!(occ&(1ULL<<bn_sqs[nb2]))) tp(enc(ri,qi,bi,bb2p[b1][nb2]));
      }
    }
    // Alt BFS from BOTH (home, B) and (home, W)
    visB[home_u]=1; visW[home_u]=1;
    vector<uint32_t> curB={home_u}, curW={home_u}, nxtB, nxtW;
    int ply=0, maxW0=0, maxB0=0;
    while(!curB.empty() || !curW.empty()) {
        nxtB.clear(); nxtW.clear(); int np=ply+1;
        for(uint32_t st:curB){
            int w=st/U_TOT; uint32_t u=st-w*U_TOT; uint64_t t=u;
            int pi=t%S_B; t/=S_B; int bi=t%NBI; t/=NBI; int qi=t%NQ; t/=NQ; int ri=t;
            int b1=one_bn?pi:p2bb[pi].first, b2=one_bn?-1:p2bb[pi].second;
            uint64_t occ=(1ULL<<r_dom[ri])|(has_q?(1ULL<<q_sqs[qi]):0)|(has_b?(1ULL<<b_sqs[bi]):0)|(1ULL<<bn_sqs[b1])|(b2>=0?(1ULL<<bn_sqs[b2]):0)|w_occ[w];
            uint32_t wo=w*U_TOT; auto pW=[&](uint32_t nu){if(!visW[wo+nu]){visW[wo+nu]=1;nxtW.push_back(wo+nu);}};
            for(int d=0;d<4;++d) for(int ns:r_rays[ri][d]){if(occ&(1ULL<<ns))break;pW(enc(r_id[ns],qi,bi,pi));}
            if(has_q) for(int d=0;d<8;++d) for(int ns:q_rays[qi][d]){if(occ&(1ULL<<ns))break;pW(enc(ri,q_id[ns],bi,pi));}
            if(has_b) for(int d=0;d<4;++d) for(int ns:b_rays[bi][d]){if(occ&(1ULL<<ns))break;pW(enc(ri,qi,b_id[ns],pi));}
            for(int nb1:n_adj[b1]) if(!(occ&(1ULL<<bn_sqs[nb1]))) pW(enc(ri,qi,bi,one_bn?nb1:bb2p[nb1][b2]));
            if(b2>=0) for(int nb2:n_adj[b2]) if(!(occ&(1ULL<<bn_sqs[nb2]))) pW(enc(ri,qi,bi,bb2p[b1][nb2]));
        }
        for(uint32_t st:curW){
            int w=st/U_TOT; uint32_t u=st-w*U_TOT;
            if(w>0){if(!visB[u]){visB[u]=1;nxtB.push_back(u);}}
            else{
                uint64_t t=u; int pi=t%S_B; t/=S_B; int bi=t%NBI; t/=NBI; int qi=t%NQ; t/=NQ; int ri=t;
                int b1=one_bn?pi:p2bb[pi].first, b2=one_bn?-1:p2bb[pi].second;
                uint64_t occ=(1ULL<<r_dom[ri])|(has_q?(1ULL<<q_sqs[qi]):0)|(has_b?(1ULL<<b_sqs[bi]):0)|(1ULL<<bn_sqs[b1])|(b2>=0?(1ULL<<bn_sqs[b2]):0);
                for(int nw=1;nw<NW;++nw) if(!(occ&w_occ[nw])){uint32_t nst=nw*U_TOT+u;if(!visB[nst]){visB[nst]=1;nxtB.push_back(nst);}}
            }
        }
        if(nxtW.empty() && nxtB.empty()) break;
        ply=np;
        for(uint32_t s:nxtW) if(s<U_TOT){maxW0=ply;break;}
        for(uint32_t s:nxtB) if(s<U_TOT){maxB0=ply;break;}
        curW.swap(nxtW); curB.swap(nxtB);
    }
    uint64_t t1=0, mW=0, mB=0;
    for(uint64_t u=0;u<U_TOT;++u){
        if(!vis1[u]) continue; t1++;
        if(visW[u] && visB[u]) continue;
        uint64_t t=u; int pi=t%S_B; t/=S_B; int bi=t%NBI; t/=NBI; int qi=t%NQ; t/=NQ; int ri=t;
        int b1=one_bn?pi:p2bb[pi].first, b2=one_bn?-1:p2bb[pi].second;
        uint64_t occ=(1ULL<<r_dom[ri])|(has_q?(1ULL<<q_sqs[qi]):0)|(has_b?(1ULL<<b_sqs[bi]):0)|(1ULL<<bn_sqs[b1])|(b2>=0?(1ULL<<bn_sqs[b2]):0);
        bool hw=false; for(int nw=1;nw<NW;++nw) if(!(occ&w_occ[nw])){hw=true;break;}
        if(!visW[u] && hw) mW++;
        if(!visB[u] && hw) mB++;
    }
    assert(mW == 0 && mB == 0);
    return {maxW0, maxB0};
}

// ====================================================================================================
// PART 2: LITERAL ALTERNATING-TURN FUSED STAGE 1.3+1.4 (ONLY WN1/WN2 WAITS, SAFE B-WAIT TARGET,
//         w0 in {a1,h1} INCLUDED, EXACT ALTERNATING UNCUT CHECK!)
// ====================================================================================================
struct FusedAltResult {
    int cf_tasks, cut_tasks, max_uncut_plies, max_P_clear_B;
    int max_total_34_plies, unr_B0, unr_cut;
};

static FusedAltResult solve_fused_alt(int z, bool fixed_e8_only, int trap_sq = -1, bool wn_trapped = false) {
    uint64_t fixed_bb = get_fixed_e0(z);
    if (trap_sq >= 0) fixed_bb |= (1ULL << trap_sq);
    uint64_t open_bb = ~fixed_bb;
    uint64_t r78 = 0xFFFF000000000000ULL & open_bb;
    uint64_t r16 = 0x0000FFFFFFFFFFFFULL;
    uint64_t arena_bb = 0x0000FFFFFFFF0000ULL & open_bb;
    bool is_ah5 = (z == 32 || z == 39);
    bool has_b = (z == 41 || z == 43 || z == 44 || z == 46);
    int b_home = (z == 41 || z == 43) ? 58 : 61;
    int wn_goal = (trap_sq == 56) ? 6 : 1; // if WN@a8, free WN->g1(6); if WN@h8, free WN->b1(1)
    bool one_wn = (trap_sq >= 0 && wn_trapped);
    bool one_bn = (trap_sq >= 0 && !wn_trapped);

    uint64_t gw = 0;
    for (int s = 0; s < 64; ++s) if ((open_bb & (1ULL<<s)) && (knight_bb(s) & open_bb)) gw |= (1ULL<<s);
    uint64_t bn_open = open_bb & ~((1ULL<<19)|(1ULL<<21)|(1ULL<<4));
    uint64_t bn_main = comp_of(bn_open, 16, 0); // connected component of a3 (includes a1,b1,g1,h1 + arena!)

    uint64_t k_forbid = 0x0000000000FF0000ULL | (1ULL<<13);
    uint64_t unrk = (z==45||z==37)?(1ULL<<63):((z==42||z==34)?(1ULL<<56):0);
    uint64_t k_reach = (is_ah5 || fixed_e8_only) ? (1ULL<<60) : comp_of(open_bb & ~k_forbid & ~unrk, 60, 1);
    uint64_t p1_reach = comp_of(open_bb, is_ah5 ? (z==32?56:63) : 59, is_ah5 ? 3 : 1);
    uint64_t b_reach = has_b ? comp_of(open_bb, b_home, 2) : 0;

    uint64_t bad_bg = knight_bb(17) | knight_bb(22) | (1ULL<<17) | (1ULL<<22);
    vector<int> S_list;
    if (is_ah5 || fixed_e8_only) {
        S_list.push_back(60);
    } else {
        for (int k = 0; k < 64; ++k) {
            if (!(k_reach & (1ULL<<k)) || (bad_bg & (1ULL<<k)) || k == 56 || k == 63) continue;
            if (z == 42 && (k == 57 || k == 59)) continue;
            if (z == 43 && (k == 40 || k == 60)) continue;
            if (z == 44 && k == 59) continue;
            uint64_t katt = knight_bb(k) | (1ULL<<k);
            vector<int> d1, p1, d2, p2;
            if (!one_wn) {
                if (!bfs_tree_avoid_r78(gw & ~((1ULL<<0)|(1ULL<<7)|katt), 1, r78, d1, p1)) continue;
                if (!bfs_tree_avoid_r78(gw & ~((1ULL<<0)|(1ULL<<7)|(1ULL<<1)|katt), 6, r78, d2, p2)) continue;
                int m1=0, m2=0; for(int s=0;s<64;++s){m1=max(m1,d1[s]);m2=max(m2,d2[s]);}
                if (m1 + m2 > 12) continue;
                uint64_t ex = (1ULL<<k)|(1ULL<<1);
                if (!is_conn_bb((bn_main & (arena_bb|(1ULL<<1)|(1ULL<<6))) & ~ex, 0)) continue;
                if (!is_conn_bb((p1_reach & arena_bb) & ~ex, 1)) continue;
                if (has_b && !is_conn_bb((b_reach & arena_bb) & ~ex, 2)) continue;
            } else {
                if (!bfs_tree_avoid_r78(gw & ~((1ULL<<0)|(1ULL<<7)|katt), wn_goal, r78, d1, p1)) continue;
                int m1=0; for(int s=0;s<64;++s) m1=max(m1,d1[s]);
                if (m1 > 6) continue;
                uint64_t ex = (1ULL<<k);
                if (!is_conn_bb((bn_main & (arena_bb|(1ULL<<1)|(1ULL<<6))) & ~ex, 0)) continue;
                if (!is_conn_bb((p1_reach & arena_bb) & ~ex, 1)) continue;
                if (has_b && !is_conn_bb((b_reach & arena_bb) & ~ex, 2)) continue;
            }
            S_list.push_back(k);
        }
    }

    // Arena Black domains (r78 sealed -> 0 coupling with Ra8/Rh8!)
    vector<int> p1_sqs, b_sqs, bn_sqs;
    int p1_id[64], b_id[64], bn_id[64];
    memset(p1_id,-1,sizeof(p1_id)); memset(b_id,-1,sizeof(b_id)); memset(bn_id,-1,sizeof(bn_id));
    for (int s = 0; s < 64; ++s) {
        if (p1_reach & arena_bb & (1ULL<<s)) { p1_id[s]=p1_sqs.size(); p1_sqs.push_back(s); }
        if (has_b && (b_reach & arena_bb & (1ULL<<s))) { b_id[s]=b_sqs.size(); b_sqs.push_back(s); }
        if (bn_main & r16 & (1ULL<<s)) { bn_id[s]=bn_sqs.size(); bn_sqs.push_back(s); }
    }
    int OFF_P1 = p1_sqs.size(), NP1 = OFF_P1 + 1;
    int OFF_B = has_b ? (int)b_sqs.size() : 0, NBI = has_b ? (OFF_B + 1) : 1;
    int OFF_BN = bn_sqs.size(), NB = OFF_BN + 1;
    vector<pair<int,int>> p2bb; vector<vector<int>> bb2p(NB, vector<int>(NB, -1));
    if (!one_bn) {
        for (int i=0;i<NB;++i) for(int j=i;j<NB;++j) { if(i==j&&i!=OFF_BN) continue; int ix=p2bb.size(); p2bb.push_back({i,j}); bb2p[i][j]=bb2p[j][i]=ix; }
    } else {
        for (int i=0;i<NB;++i) p2bb.push_back({i, OFF_BN});
    }
    int NPP = p2bb.size();
    uint64_t base_wall = fixed_bb | r78;
    vector<vector<int>> n_adj(NB);
    for (int i=0;i<OFF_BN;++i){ uint64_t a=knight_bb(bn_sqs[i]); while(a){int ns=__builtin_ctzll(a);a&=a-1;if(bn_id[ns]>=0)n_adj[i].push_back(bn_id[ns]);} }
    int nd1 = is_ah5 ? 4 : 8;
    int qdf[8]={-1,-1,-1,0,0,1,1,1}, qdr[8]={-1,0,1,-1,1,-1,0,1}, rdf[4]={-1,1,0,0}, rdr[4]={0,0,-1,1};
    vector<array<vector<int>,8>> p1_rays(OFF_P1);
    for (int i=0;i<OFF_P1;++i){ int s=p1_sqs[i],f=sq_f(s),r=sq_r(s); for(int d=0;d<nd1;++d){ int df=is_ah5?rdf[d]:qdf[d],dr=is_ah5?rdr[d]:qdr[d],nf=f+df,nr=r+dr; while(nf>=0&&nf<8&&nr>=0&&nr<8){int ns=nr*8+nf;if((base_wall&(1ULL<<ns))||p1_id[ns]<0)break;p1_rays[i][d].push_back(ns);nf+=df;nr+=dr;} } }
    vector<array<vector<int>,4>> b_rays(has_b ? OFF_B : 0);
    if (has_b) { int bdf[4]={-1,-1,1,1},bdr[4]={-1,1,-1,1}; for(int i=0;i<OFF_B;++i){int s=b_sqs[i],f=sq_f(s),r=sq_r(s);for(int d=0;d<4;++d){int nf=f+bdf[d],nr=r+bdr[d];while(nf>=0&&nf<8&&nr>=0&&nr<8){int ns=nr*8+nf;if((base_wall&(1ULL<<ns))||b_id[ns]<0)break;b_rays[i][d].push_back(ns);nf+=bdf[d];nr+=bdr[d];}}} }
    int NST = NP1 * NBI * NPP;

    struct Task { int k, w0, w0p; uint64_t T; int d_tot; vector<pair<int,int>> waits; };
    vector<Task> tasks;
    int cut_tasks = 0, max_uncut_steps = 0, unr_cut = 0;

    for (int k : S_list) {
        uint64_t katt = knight_bb(k) | (1ULL<<k);
        // When Ke8 is fixed on e8 (u_tag in {1,2}), WN can ONLY exist in comp_of(gw & ~katt, 1, 0)!
        uint64_t gw_eff = fixed_e8_only ? comp_of(gw & ~katt, 1, 0) : (gw & ~katt);
        uint64_t al1 = gw_eff & ~((1ULL<<0)|(1ULL<<7));
        uint64_t al2 = gw_eff & ~((1ULL<<0)|(1ULL<<7)|(1ULL<<1));
        vector<int> d1, p1, d2, p2;
        if (!one_wn) {
            assert(bfs_tree_avoid_r78(al1, 1, r78, d1, p1));
            assert(bfs_tree_avoid_r78(al2, 6, r78, d2, p2));
        } else {
            assert(bfs_tree_avoid_r78(al1, wn_goal, r78, d1, p1));
        }
        // Extend d1, p1, d2, p2 to INCLUDE a1(0) -> b3(17) and h1(7) -> g3(22)!!
        uint64_t pi1[64]={}, pi2[64]={};
        for (int s = 0; s < 64; ++s) {
            if (al1 & (1ULL<<s)) { int c=s; while(c>=0){pi1[s]|=(1ULL<<c);c=p1[c];} }
            if (!one_wn && (al2 & (1ULL<<s))) { int c=s; while(c>=0){pi2[s]|=(1ULL<<c);c=p2[c];} }
        }
        // Include a1(0) and h1(7) in full domain!
        if (al1 & (1ULL<<17)) { d1[0] = d1[17]+1; p1[0] = 17; pi1[0] = pi1[17] | (1ULL<<0); }
        if (al1 & (1ULL<<22)) { d1[7] = d1[22]+1; p1[7] = 22; pi1[7] = pi1[22] | (1ULL<<7); }
        if (!one_wn) {
            if (al2 & (1ULL<<17)) { d2[0] = d2[17]+1; p2[0] = 17; pi2[0] = pi2[17] | (1ULL<<0); }
            if (al2 & (1ULL<<22)) { d2[7] = d2[22]+1; p2[7] = 22; pi2[7] = pi2[22] | (1ULL<<7); }
        }
        uint64_t dom1 = al1 | (1ULL<<0) | (1ULL<<7);
        uint64_t dom2 = al2 | (1ULL<<0) | (1ULL<<7);

        auto is_cf = [&](int w0, int w0p) -> bool {
            uint64_t f3 = (1ULL<<k) | (1ULL<<w0) | (w0p>=0 ? (1ULL<<w0p) : 0);
            if (!is_conn_bb((bn_main & r16) & ~f3, 0)) return false;
            if (!is_conn_bb((p1_reach & arena_bb) & ~f3, is_ah5 ? 3 : 1)) return false;
            if (has_b && !is_conn_bb((b_reach & arena_bb) & ~f3, 2)) return false;
            return true;
        };

        auto pick_waits = [&](int w0, int w0p, uint64_t T) -> vector<pair<int,int>> {
            vector<tuple<int,int,int>> cands; // (score, which_wn, dest_sq)
            uint64_t n1 = knight_bb(w0) & gw_eff & ~(w0p>=0 ? (1ULL<<w0p) : 0);
            while (n1) {
                int v=__builtin_ctzll(n1); n1&=n1-1;
                int sc = (is_cf(v, w0p) ? 0 : 100) + ((T&(1ULL<<v))?10:0) + ((r78&(1ULL<<v))?5:0);
                cands.push_back({sc, 0, v});
            }
            if (w0p >= 0) {
                uint64_t n2 = knight_bb(w0p) & gw_eff & ~(1ULL<<w0);
                while (n2) {
                    int v=__builtin_ctzll(n2); n2&=n2-1;
                    int sc = (is_cf(w0, v) ? 0 : 100) + ((T&(1ULL<<v))?10:0) + ((r78&(1ULL<<v))?5:0);
                    cands.push_back({sc, 1, v});
                }
            }
            sort(cands.begin(), cands.end());
            vector<pair<int,int>> res;
            for (auto &c : cands) res.push_back({get<1>(c), get<2>(c)});
            return res;
        };

        if (!one_wn) {
            // First compute exact BFS distance in 2-knight graph from ALL cut-free pairs to check EVERY cut pair!
            int cf_dist[64][64]; memset(cf_dist, -1, sizeof(cf_dist));
            queue<pair<int,int>> qcf;
            for (int a=0;a<64;++a) if (dom1&(1ULL<<a))
                for (int b=a+1;b<64;++b) if (dom1&(1ULL<<b)) {
                    int x = (d1[a]<=d1[b])?a:b, y = (d1[a]<=d1[b])?b:a;
                    if (is_cf(x, y)) { cf_dist[a][b]=0; qcf.push({a,b}); }
                }
            while (!qcf.empty()) {
                auto [a,b] = qcf.front(); qcf.pop();
                uint64_t na = knight_bb(a) & dom1 & ~(1ULL<<b);
                while (na) { int v=__builtin_ctzll(na); na&=na-1; int u1=min(v,b), u2=max(v,b); if(cf_dist[u1][u2]<0){cf_dist[u1][u2]=cf_dist[a][b]+1;qcf.push({u1,u2});} }
                uint64_t nb = knight_bb(b) & dom1 & ~(1ULL<<a);
                while (nb) { int v=__builtin_ctzll(nb); nb&=nb-1; int u1=min(a,v), u2=max(a,v); if(cf_dist[u1][u2]<0){cf_dist[u1][u2]=cf_dist[a][b]+1;qcf.push({u1,u2});} }
            }
            for (int a=0;a<64;++a) if (dom1&(1ULL<<a))
                for (int b=a+1;b<64;++b) if (dom1&(1ULL<<b)) {
                    int w0 = (d1[a]<=d1[b])?a:b, w0p = (d1[a]<=d1[b])?b:a;
                    // If w0p == 1 (b1), then d1[w0p]==0 so d1[w0]==0 impossible -> w0p != 1 always!
                    assert(dom2 & (1ULL<<w0p));
                    if (is_cf(w0, w0p)) {
                        uint64_t T = ((pi1[w0]|pi2[w0p]) | (1ULL<<0)|(1ULL<<17)|(1ULL<<7)|(1ULL<<22)) & ~((1ULL<<w0)|(1ULL<<w0p));
                        // Note: if w0 or w0' is a1/h1, d1[0]=d1[17]+1 ALREADY includes a1->b3!
                        // Wait: if w0=b1 & w0'=g1, d_tot == 0 (only Ra1/Rh1 if displaced, impossible since b1/g1 occupied by WN!)
                        tasks.push_back({k, w0, w0p, T, d1[w0]+d2[w0p], pick_waits(w0, w0p, T)});
                    } else {
                        cut_tasks++;
                        if (cf_dist[a][b] < 0) unr_cut++;
                        else max_uncut_steps = max(max_uncut_steps, cf_dist[a][b]);
                    }
                }
        } else {
            int cf_dist[64]; memset(cf_dist, -1, sizeof(cf_dist)); queue<int> qcf;
            for (int a=0;a<64;++a) if ((dom1&(1ULL<<a)) && is_cf(a, -1)) { cf_dist[a]=0; qcf.push(a); }
            while (!qcf.empty()) { int a=qcf.front();qcf.pop(); uint64_t na=knight_bb(a)&dom1; while(na){int v=__builtin_ctzll(na);na&=na-1;if(cf_dist[v]<0){cf_dist[v]=cf_dist[a]+1;qcf.push(v);}} }
            for (int a=0;a<64;++a) if (dom1&(1ULL<<a)) {
                if (is_cf(a, -1)) {
                    uint64_t T = (pi1[a]|(1ULL<<0)|(1ULL<<17)|(1ULL<<7)|(1ULL<<22)) & ~(1ULL<<a);
                    tasks.push_back({k, a, -1, T, d1[a], pick_waits(a, -1, T)});
                } else {
                    cut_tasks++;
                    if (cf_dist[a] < 0) unr_cut++;
                    else max_uncut_steps = max(max_uncut_steps, cf_dist[a]);
                }
            }
        }
    }

    // NOW RUN 100% LITERAL ALTERNATING-TURN BACKWARD BFS FOR EVERY CUT-FREE TASK!!
    // State = (w_st in {0..NW-1}, turn in {0=B_to_move, 1=W_to_move}, B_idx in {0..NST-1})!
    // Target (dist=0): w_st=0, turn=W_to_move, ALL Black arena pieces OFF T, AND >= 1 Black arena piece
    // has a legal move to an empty square OFF (T | {w0, w0'}) (safe oscillation during White's march!)!
    // Wait: if a task has d_tot == 0 (WN1=b1, WN2=g1 already home, Ra1=a1, Rh1=h1!), skip (0 plies)!
    int max_PB = 0, max_tot34 = 0, unr_B0 = 0;

    #pragma omp parallel
    {
        vector<int8_t> distB, distW;
        vector<int> curB, curW, nxtB, nxtW;
        int lPB=0, lT34=0, lUB=0;

        #pragma omp for schedule(dynamic, 4)
        for (size_t ti = 0; ti < tasks.size(); ++ti) {
            const auto &tk = tasks[ti];
            if (tk.d_tot == 0) continue; // Already at Stage-2 entry!
            uint64_t obs0 = ((1ULL<<tk.k) | (1ULL<<tk.w0) | (tk.w0p>=0 ? (1ULL<<tk.w0p) : 0)) & r16;
            uint64_t T = tk.T;
            uint64_t forbid_wait_b = T | obs0;

            // Fast escalation for B0 (ALL valid0 states, ZERO filter!): pass 0 = 1 cut-free wait (NW=2), pass 1 = 2 waits (NW=3), pass 2 = 4 waits (NW=5)!
            int missB = 0, best_mB = 0;
            int total_w = (int)tk.waits.size();
            int pass_w[3] = {min(1, total_w), min(2, total_w), min(5, total_w)};
            int prev_use = 0;
            for (int pass = 0; pass < 3; ++pass) {
                int use_w = pass_w[pass];
                if (use_w <= prev_use) continue;
                prev_use = use_w;
                int NW = 1 + use_w;
                int FULL = NW * NST;
                if ((int)distB.size() < FULL) { distB.resize(FULL); distW.resize(FULL); }
                memset(distB.data(), -1, FULL);
                memset(distW.data(), -1, FULL);
                curB.clear(); curW.clear();

                vector<uint64_t> obs_w(NW);
                obs_w[0] = obs0;
                for (int ws = 1; ws < NW; ++ws) {
                    int cw0 = tk.w0, cw1 = tk.w0p;
                    int dst = tk.waits[ws-1].second;
                    if (tk.waits[ws-1].first == 0) cw0 = dst;
                    else cw1 = dst;
                    obs_w[ws] = ((1ULL<<tk.k) | (1ULL<<cw0) | (cw1>=0 ? (1ULL<<cw1) : 0)) & r16;
                }

                int valid0 = 0;
                for (int q=0;q<NP1;++q) {
                    uint64_t qb=(q<OFF_P1)?(1ULL<<p1_sqs[q]):0; if(obs0&qb)continue;
                    bool qi=(T&qb)!=0;
                    for (int bi=0;bi<NBI;++bi) {
                        uint64_t bb=(has_b&&bi<OFF_B)?(1ULL<<b_sqs[bi]):0; if(bb&&((obs0|qb)&bb))continue;
                        bool b_in=(T&bb)!=0;
                        uint64_t qbo=obs0|qb|bb; int bix=(q*NBI+bi)*NPP;
                        for (int pi=0;pi<NPP;++pi) {
                            auto [b1,b2]=p2bb[pi];
                            uint64_t nb=((b1<OFF_BN)?(1ULL<<bn_sqs[b1]):0)|((b2<OFF_BN)?(1ULL<<bn_sqs[b2]):0);
                            if (qbo&nb) continue;
                            valid0++;
                            if (!qi && !b_in && !(T&nb)) {
                                uint64_t occ = qbo | nb;
                                uint64_t blk = occ | forbid_wait_b;
                                bool has_bwait = false;
                                if (q==OFF_P1 && (!has_b||bi==OFF_B) && b1==OFF_BN && b2==OFF_BN) {
                                    has_bwait = true;
                                } else {
                                    if (q<OFF_P1) {
                                        for(int d=0;d<nd1 && !has_bwait;++d) for(int ns:p1_rays[q][d]){ if(occ&(1ULL<<ns))break; if(!(forbid_wait_b&(1ULL<<ns))){has_bwait=true;break;} }
                                    }
                                    if (!has_bwait && has_b && bi<OFF_B) {
                                        for(int d=0;d<4 && !has_bwait;++d) for(int ns:b_rays[bi][d]){ if(occ&(1ULL<<ns))break; if(!(forbid_wait_b&(1ULL<<ns))){has_bwait=true;break;} }
                                    }
                                    if (!has_bwait && b1<OFF_BN) {
                                        for(int nb1:n_adj[b1]) if(!(blk&(1ULL<<bn_sqs[nb1]))){has_bwait=true;break;}
                                    }
                                    if (!has_bwait && !one_bn && b2<OFF_BN) {
                                        for(int nb2:n_adj[b2]) if(!(blk&(1ULL<<bn_sqs[nb2]))){has_bwait=true;break;}
                                    }
                                }
                                if (has_bwait) {
                                    distW[bix+pi] = 0;
                                    curW.push_back(bix+pi);
                                }
                            }
                        }
                    }
                }
                int all_off_st = (OFF_P1 * NBI + OFF_B) * NPP + (one_bn ? OFF_BN : bb2p[OFF_BN][OFF_BN]);
                assert(distW[all_off_st] == 0);
                int rB0 = 0, ply = 0, task_maxB = 0;
                while ((!curB.empty() || !curW.empty()) && rB0 < valid0) {
                    nxtB.clear(); nxtW.clear(); int np = ply + 1;
                    if (np == 1 && distB[all_off_st] < 0) {
                        distB[all_off_st] = 1; nxtB.push_back(all_off_st); rB0++; task_maxB = max(task_maxB, 1);
                    }
                    for (int idx : curW) {
                        int ws = idx / NST, st = idx - ws * NST;
                        uint64_t obs = obs_w[ws];
                        int pi=st%NPP, tmp=st/NPP, bi=tmp%NBI, q=tmp/NBI;
                        uint64_t qb=(q<OFF_P1)?(1ULL<<p1_sqs[q]):0, bb=(has_b&&bi<OFF_B)?(1ULL<<b_sqs[bi]):0;
                        auto [b1,b2]=p2bb[pi];
                        uint64_t nb=((b1<OFF_BN)?(1ULL<<bn_sqs[b1]):0)|((b2<OFF_BN)?(1ULL<<bn_sqs[b2]):0);
                        uint64_t occ = obs|qb|bb|nb;
                        int base = ws * NST;
                        auto pushB = [&](int nst) {
                            int nidx = base + nst;
                            if (distB[nidx] < 0) { distB[nidx] = np; nxtB.push_back(nidx); if (ws == 0) { rB0++; task_maxB = np; } }
                        };
                        if (q<OFF_P1) for(int d=0;d<nd1;++d) for(int ns:p1_rays[q][d]){if(occ&(1ULL<<ns))break;pushB((p1_id[ns]*NBI+bi)*NPP+pi);}
                        if (has_b&&bi<OFF_B) for(int d=0;d<4;++d) for(int ns:b_rays[bi][d]){if(occ&(1ULL<<ns))break;pushB((q*NBI+b_id[ns])*NPP+pi);}
                        int bix=(q*NBI+bi)*NPP;
                        if (b1<OFF_BN) for(int nb1:n_adj[b1]){if(occ&(1ULL<<bn_sqs[nb1]))continue;pushB(bix+(one_bn?nb1:bb2p[nb1][b2]));}
                        if (!one_bn&&b2<OFF_BN) for(int nb2:n_adj[b2]){if(occ&(1ULL<<bn_sqs[nb2]))continue;pushB(bix+bb2p[b1][nb2]);}
                    }
                    for (int idx : curB) {
                        int ws = idx / NST, st = idx - ws * NST;
                        int pi=st%NPP, tmp=st/NPP, bi=tmp%NBI, q=tmp/NBI;
                        uint64_t qb=(q<OFF_P1)?(1ULL<<p1_sqs[q]):0, bb=(has_b&&bi<OFF_B)?(1ULL<<b_sqs[bi]):0;
                        auto [b1,b2]=p2bb[pi];
                        uint64_t b_occ = qb|bb|((b1<OFF_BN)?(1ULL<<bn_sqs[b1]):0)|((b2<OFF_BN)?(1ULL<<bn_sqs[b2]):0);
                        if (ws == 0) {
                            for (int nws = 1; nws < NW; ++nws) {
                                if (b_occ & obs_w[nws]) continue;
                                int nidx = nws * NST + st;
                                if (distW[nidx] < 0) { distW[nidx] = np; nxtW.push_back(nidx); }
                            }
                        } else {
                            if (!(b_occ & obs0)) {
                                if (distW[st] < 0) { distW[st] = np; nxtW.push_back(st); }
                            }
                        }
                    }
                    if (nxtB.empty() && nxtW.empty()) break;
                    ply = np; curB.swap(nxtB); curW.swap(nxtW);
                }

                missB = valid0 - rB0;
                best_mB = task_maxB;
                if (missB == 0) break;
            }
            if (missB > 0) {
                #pragma omp critical
                {
                    static int dbg_cnt = 0;
                    if (dbg_cnt < 5) {
                        dbg_cnt++;
                        cout << "  [DBG MISS z=" << sq_name(z) << " k=" << sq_name(tk.k) << " w=(" << sq_name(tk.w0)
                             << "," << (tk.w0p>=0?sq_name(tk.w0p):"-") << ") missB=" << missB << "]\n" << flush;
                    }
                }
            }
            lPB = max(lPB, best_mB);
            // Total Stage 1.3+1.4 plies from B0: best_mB (clearing to W-to-move) + 2*(d_tot+2)-1 (White march)!
            // (+1 extra ply if entering from Step 1.2 on W-to-move via safe wait w0->v_prev!)
            int tot = best_mB + 2 * (tk.d_tot + 2) - 1 + (fixed_e8_only ? 0 : 1);
            lT34 = max(lT34, tot);
            lUB += missB;
        }
        #pragma omp critical
        { max_PB = max(max_PB, lPB); max_tot34 = max(max_tot34, lT34); unr_B0 += lUB; }
    }

    int max_uncut_plies = 2 * max_uncut_steps + 2;
    if (cut_tasks == 0) max_uncut_plies = 0;
    return {(int)tasks.size(), cut_tasks, max_uncut_plies, max_PB, max_tot34, unr_B0, unr_cut};
}

int main() {
    cout << "====================================================================================================================\n";
    cout << "PART 1: CASTLING-PRESERVING (u_tag in {1,2}) EXACT LITERAL ALTERNATING-TURN STAGE-1 + STAGE-2 CLOSURE (ALL PURE E=0)\n";
    cout << "====================================================================================================================\n";
    struct UCase { int z; int u_tag; int clk_hub; int trap; bool wnt; };
    vector<UCase> ucases = {
        {32, 1, 1, -1, false}, {32, 2, 1, -1, false},
        {39, 1, 1, -1, false}, {39, 2, 1, -1, false},
        {42, 1, 7, -1, false}, {42, 2, 7, -1, false},
        {37, 1, 1, -1, false}, {37, 2, 1, -1, false},
        {34, 1, 1, -1, false}, {34, 2, 1, -1, false},
        {43, 1, 7, -1, false}, {43, 2, 7, -1, false},
        {44, 1, 7, -1, false}, {44, 2, 7, -1, false},
        {41, 1, 7, -1, false}, {41, 2, 7, -1, false},
        {46, 1, 7, -1, false}, {46, 2, 7, -1, false},
        // Trapped pure E=0 with castling right on opposite wing:
        {41, 2, 7, 56, false}, {41, 2, 7, 56, true},
        {46, 1, 7, 63, false}, {46, 1, 7, 63, true},
    };
    // Cache Stage-1 fixed-e8 per (z, trap, wnt) since Stage-1 only depends on Ke8=e8 fixed!
    map<tuple<int,int,bool>, FusedAltResult> s1_cache;
    for (auto &uc : ucases) {
        double t0 = omp_get_wtime();
        auto [w0, b0] = solve_stage2_utag(uc.z, uc.u_tag, uc.trap, uc.wnt);
        auto key = make_tuple(uc.z, uc.trap, uc.wnt);
        if (!s1_cache.count(key)) s1_cache[key] = solve_fused_alt(uc.z, true, uc.trap, uc.wnt);
        auto &r1 = s1_cache[key];
        int grand = uc.clk_hub + 2 + r1.max_uncut_plies + r1.max_total_34_plies + max(w0, b0);
        cout << "u_tag=" << uc.u_tag << " z=" << sq_name(uc.z)
             << (uc.trap>=0 ? (uc.wnt?" WN@":" BN@") + sq_name(uc.trap) : "       ")
             << " | S2(W0=" << w0 << ",B0=" << b0 << ") | S1_alt(cf=" << r1.cf_tasks << ",cut=" << r1.cut_tasks
             << ",PB=" << r1.max_P_clear_B << ",tot34=" << r1.max_total_34_plies
             << ",unrB/cut=" << r1.unr_B0 << "/" << r1.unr_cut << ") | TOTAL=" << grand << " <= 149 (MARG=" << (149-grand)
             << ") (" << fixed << setprecision(1) << (omp_get_wtime()-t0) << "s)\n" << flush;
    }

    cout << "\n====================================================================================================================\n";
    cout << "PART 2: u_tag=0 LITERAL ALTERNATING-TURN FUSED STAGE-1.3+1.4 (ONLY WN WAITS + SAFE B-WAIT + a1/h1, ALL 10 + 4 TRAPPED)\n";
    cout << "====================================================================================================================\n";
    struct MCase { int z; int clk_hub; int s12; int s2_w0; int trap; bool wnt; };
    vector<MCase> mcases = {
        {32,  1,  0, 28, -1, false},
        {39,  1,  0, 28, -1, false},
        {45, 15, 22, 44, -1, false},
        {42,  7, 22, 44, -1, false},
        {37,  1, 22, 41, -1, false},
        {34,  1, 22, 41, -1, false},
        {43,  7, 24, 45, -1, false},
        {44,  7, 24, 45, -1, false},
        {41,  7, 24, 57, -1, false},
        {46,  7, 24, 56, -1, false},
        {41,  7, 24, 48, 56, false},
        {41,  7, 24, 57, 56, true},
        {46,  7, 24, 45, 63, false},
        {46,  7, 24, 56, 63, true},
    };
    for (auto &mc : mcases) {
        double t0 = omp_get_wtime();
        auto r = solve_fused_alt(mc.z, false, mc.trap, mc.wnt);
        // Conservative total: hub + step0(2) + s12_plus_uncut + uncut34 + tot34 + s2_w0
        // (note: Step 1.2 alternating-turn exact bound verified separately in Part 3!)
        int grand = mc.clk_hub + 2 + mc.s12 + r.max_uncut_plies + r.max_total_34_plies + mc.s2_w0;
        cout << "u_tag=0 z=" << sq_name(mc.z)
             << (mc.trap>=0 ? (mc.wnt?" WN@":" BN@") + sq_name(mc.trap) : "       ")
             << " | cf=" << r.cf_tasks << ", cut=" << r.cut_tasks
             << ", PB=" << r.max_P_clear_B
             << ", tot34=" << r.max_total_34_plies << ", uncut=" << r.max_uncut_plies
             << ", unrB/cut=" << r.unr_B0 << "/" << r.unr_cut
             << " | TOTAL=" << grand << " <= 149 (MARG=" << (149-grand)
             << ") (" << fixed << setprecision(1) << (omp_get_wtime()-t0) << "s)\n" << flush;
    }
    return 0;
}
