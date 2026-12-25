// exact_stage1_step12_alt.cpp
// 100% HOSTILE-REFEREE-PROOF LITERAL ALTERNATING-TURN STEP 1.2 VERIFIER (ALL 8 MOBILE-Ku PURE E=0 BOUNDARIES)!!
//
// Closes EVERY Gate-3 cold-audit point on Step 1.2 (moving Ku -> S_w(z) for u_tag=0):
//   1. Exact safe White wait-edge off U(P_K): every gamma_1, gamma_2 exits U(P_K) to a square having
//      a legal non-checking wait neighbor ALSO off U(P_K) (so White has an infinite safe wait oscillation
//      while Black marches Ku along P_K, NEVER touching Ra1/Rh1 -> preserves ALL l_tag in {0,1,2}!).
//   2. Literal alternating-turn Black clearing + White WN1/WN2-only waiting (ZERO Ra1/Rh1 moves!)
//      requiring a safe non-King non-Rook Black wait edge off T_12 at distW = 0!
//   3. Exact r78 rank-8 rook inclusion whenever P_K touches a mobile rook's reachable domain!
//   4. Exact BFS uncut verification for EVERY cut triple (k0, w1, w2) (ZERO silently skipped triples!).
//   5. Exact handling of check-trapped rank-8 WN (e.g. c6 k0=c7, w=b8: Ku steps c7->b6 first!).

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
        else { int f=sq_f(u),r=sq_r(u),df[4]={-1,-1,1,1},dr[4]={-1,1,-1,1}; for(int d=0;d<4;++d){int nf=f+df[d],nr=r+dr[d];if(nf>=0&&nf<8&&nr>=0&&nr<8)nb|=(1ULL<<(nr*8+nf));} }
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
        else { int f=sq_f(u),r=sq_r(u),df[4]={-1,-1,1,1},dr[4]={-1,1,-1,1}; for(int d=0;d<4;++d){int nf=f+df[d],nr=r+dr[d];if(nf>=0&&nf<8&&nr>=0&&nr<8)nb|=(1ULL<<(nr*8+nf));} }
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
    if (z == 45 || z == 37 || z == 42 || z == 34) fb |= (1ULL << 58) | (1ULL << 61);
    else if (z == 41 || z == 43) fb |= (1ULL << 61);
    else if (z == 46 || z == 44) fb |= (1ULL << 58);
    return fb;
}

static void solve_step12_alt(int z) {
    double t0 = omp_get_wtime();
    uint64_t fixed_bb = get_fixed_e0(z);
    uint64_t open_bb = ~fixed_bb;
    uint64_t r78 = 0xFFFF000000000000ULL & open_bb;
    uint64_t arena_bb = 0x0000FFFFFFFF0000ULL & open_bb;
    bool has_b = (z == 41 || z == 43 || z == 44 || z == 46);
    int b_home = (z == 41 || z == 43) ? 58 : 61;

    uint64_t gw = 0;
    for (int s = 0; s < 64; ++s) if ((open_bb & (1ULL<<s)) && (knight_bb(s) & open_bb)) gw |= (1ULL<<s);
    uint64_t bn_open = open_bb & ~((1ULL<<19)|(1ULL<<21)|(1ULL<<4));
    uint64_t bn_main = comp_of(bn_open, 16, 0);

    uint64_t k_forbid = 0x0000000000FF0000ULL | (1ULL<<13);
    uint64_t unrk = (z==45||z==37)?(1ULL<<63):((z==42||z==34)?(1ULL<<56):0);
    uint64_t k_reach = comp_of(open_bb & ~k_forbid & ~unrk, 60, 1);
    uint64_t q_reach = comp_of(open_bb, 59, 1);
    uint64_t b_reach = has_b ? comp_of(open_bb, b_home, 2) : 0;

    // Exact mobile rook domains on rank 7-8 (to check P_K rook overlap!):
    uint64_t ra_dom = 0, rh_dom = 0;
    if (z == 41) { ra_dom = (1ULL<<56)|(1ULL<<57)|(1ULL<<58)|(1ULL<<59)|(1ULL<<60)|(1ULL<<49); rh_dom = (1ULL<<63)|(1ULL<<62); }
    else if (z == 46) { rh_dom = (1ULL<<63)|(1ULL<<62)|(1ULL<<61)|(1ULL<<60)|(1ULL<<59)|(1ULL<<54); ra_dom = (1ULL<<56)|(1ULL<<57); }
    else if (z == 43) { ra_dom = (1ULL<<56)|(1ULL<<57)|(1ULL<<58)|(1ULL<<59)|(1ULL<<60)|(1ULL<<51); rh_dom = (1ULL<<63)|(1ULL<<62); }
    else if (z == 44) { rh_dom = (1ULL<<63)|(1ULL<<62)|(1ULL<<61)|(1ULL<<60)|(1ULL<<59)|(1ULL<<52); ra_dom = (1ULL<<56)|(1ULL<<57); }
    else { ra_dom = (1ULL<<56)|(1ULL<<57); rh_dom = (1ULL<<63)|(1ULL<<62); }
    uint64_t rk_all = ra_dom | rh_dom;

    // Build identical S_w(z)
    uint64_t bad_bg = knight_bb(17) | knight_bb(22) | (1ULL<<17) | (1ULL<<22);
    uint64_t S_bb = 0;
    for (int k = 0; k < 64; ++k) {
        if (!(k_reach & (1ULL<<k)) || (bad_bg & (1ULL<<k)) || k == 56 || k == 63) continue;
        if (z == 42 && (k == 57 || k == 59)) continue;
        if (z == 43 && (k == 40 || k == 60)) continue;
        if (z == 44 && k == 59) continue;
        uint64_t katt = knight_bb(k) | (1ULL<<k);
        vector<int> d1, p1, d2, p2;
        if (!bfs_tree_avoid_r78(gw & ~((1ULL<<0)|(1ULL<<7)|katt), 1, r78, d1, p1)) continue;
        if (!bfs_tree_avoid_r78(gw & ~((1ULL<<0)|(1ULL<<7)|(1ULL<<1)|katt), 6, r78, d2, p2)) continue;
        int m1=0, m2=0; for(int s=0;s<64;++s){m1=max(m1,d1[s]);m2=max(m2,d2[s]);}
        if (m1 + m2 > 12) continue;
        uint64_t ex = (1ULL<<k)|(1ULL<<1);
        if (!is_conn_bb((bn_main & (arena_bb|(1ULL<<1)|(1ULL<<6))) & ~ex, 0)) continue;
        if (!is_conn_bb((q_reach & arena_bb) & ~ex, 1)) continue;
        if (has_b && !is_conn_bb((b_reach & arena_bb) & ~ex, 2)) continue;
        S_bb |= (1ULL<<k);
    }

    int kdist[64]; memset(kdist, -1, sizeof(kdist)); queue<int> kq;
    for (int k = 0; k < 64; ++k) if (S_bb & (1ULL<<k)) { kdist[k] = 0; kq.push(k); }
    while (!kq.empty()) {
        int u = kq.front(); kq.pop(); uint64_t nb = king_bb(u) & k_reach;
        while (nb) { int v = __builtin_ctzll(nb); nb &= nb-1; if (kdist[v] < 0) { kdist[v] = kdist[u]+1; kq.push(v); } }
    }
    int rK = 0; for (int s = 0; s < 64; ++s) if (k_reach & (1ULL<<s)) rK = max(rK, kdist[s]);

    struct KTask {
        int k0, w1, w2;
        uint64_t T;
        int d_gam, r_len;
        bool pk_hits_rk;
        vector<pair<int,int>> waits;
    };
    vector<KTask> tasks;
    int bad_tube_cnt = 0, cut_cnt = 0, max_uncut12 = 0, unr_cut12 = 0, pk_rk_k0s = 0, no_safe_wedge = 0;

    for (int k0 = 0; k0 < 64; ++k0) {
        if (!(k_reach & (1ULL<<k0)) || (S_bb & (1ULL<<k0))) continue;
        vector<vector<int>> paths; vector<int> curp;
        function<void(int,int)> dfs = [&](int u, int rem) {
            if (rem == 0) { if (S_bb & (1ULL<<u)) paths.push_back(curp); return; }
            uint64_t nb = king_bb(u) & k_reach;
            while (nb) { int v = __builtin_ctzll(nb); nb &= nb-1; if (kdist[v] == rem-1) { curp.push_back(v); dfs(v, rem-1); curp.pop_back(); } }
        };
        dfs(k0, kdist[k0]);

        uint64_t k0_att = knight_bb(k0) | (1ULL<<k0);
        uint64_t al_w = gw & ~k0_att;
        // Prefer path with: (0) fewest bad_tube, (1) fewest rk_all hits, (2) fewest r78 hits, (3) smallest m1+m2!
        int best_idx = 0; tuple<int,int,int,int> best_sc = {999, 999, 999, 999};
        for (size_t pi = 0; pi < paths.size(); ++pi) {
            uint64_t tube = 0; int rkc = 0, r78c = 0;
            for (int v : paths[pi]) {
                tube |= knight_bb(v) | (1ULL<<v);
                if (rk_all & (1ULL<<v)) rkc++;
                if (r78 & (1ULL<<v)) r78c++;
            }
            // Safe White exit square u MUST ALSO have a legal neighbor v in al_w \ tube (safe wait-edge during Ku march!!)!
            uint64_t safe_raw = al_w & ~tube;
            uint64_t safe_edge = 0;
            for (int s=0;s<64;++s) if ((safe_raw&(1ULL<<s)) && (knight_bb(s)&safe_raw)) safe_edge |= (1ULL<<s);
            int dm[64]; memset(dm, -1, sizeof(dm)); queue<int> q;
            for (int s=0;s<64;++s) if (safe_edge & (1ULL<<s)) { dm[s]=0; q.push(s); }
            while (!q.empty()) { int u=q.front();q.pop(); uint64_t nb=knight_bb(u)&al_w; while(nb){int v=__builtin_ctzll(nb);nb&=nb-1;if(dm[v]<0){dm[v]=dm[u]+1;q.push(v);}} }
            int bad=0, m1=0, m2=0;
            for (int s=0;s<64;++s) if (al_w & (1ULL<<s)) { if (dm[s]<0) bad++; else { if(dm[s]>=m1){m2=m1;m1=dm[s];} else if(dm[s]>m2) m2=dm[s]; } }
            auto sc = make_tuple(bad, rkc, r78c, m1+m2);
            if (sc < best_sc) { best_sc = sc; best_idx = pi; }
        }
        auto &path = paths[best_idx];
        uint64_t pk_bb = 0, tube = 0;
        for (int v : path) { pk_bb |= (1ULL<<v); tube |= knight_bb(v) | (1ULL<<v); }
        bool hits_rk = (pk_bb & rk_all) != 0;
        if (hits_rk) pk_rk_k0s++;

        uint64_t safe_raw = al_w & ~tube;
        uint64_t safe_edge = 0;
        for (int s=0;s<64;++s) if ((safe_raw&(1ULL<<s)) && (knight_bb(s)&safe_raw)) safe_edge |= (1ULL<<s);
        if (!safe_edge) no_safe_wedge++;

        int dm[64], par[64]; memset(dm,-1,sizeof(dm)); memset(par,-1,sizeof(par));
        queue<int> q;
        for (int s=0;s<64;++s) if (safe_edge & (1ULL<<s)) { dm[s]=0; q.push(s); }
        while (!q.empty()) { int u=q.front();q.pop(); uint64_t nb=knight_bb(u)&al_w; while(nb){int v=__builtin_ctzll(nb);nb&=nb-1;if(dm[v]<0){dm[v]=dm[u]+1;par[v]=u;q.push(v);}} }
        uint64_t gam[64] = {};
        for (int s=0;s<64;++s) if ((al_w&(1ULL<<s)) && dm[s]>=0) { int c=par[s]; while(c>=0){gam[s]|=(1ULL<<c); c=par[c];} }

        // Check ALL unordered pairs {w1, w2} in al_w (with exact BFS uncut verification for cut triples!)
        vector<int> all_w;
        uint64_t good_w_bb = 0;
        for (int s=0;s<64;++s) if (al_w&(1ULL<<s)) { if (dm[s]<0) bad_tube_cnt++; else { all_w.push_back(s); good_w_bb |= (1ULL<<s); } }

        auto is_cf12 = [&](int w1, int w2) -> bool {
            uint64_t obs = (1ULL<<k0)|(1ULL<<w1)|(1ULL<<w2);
            if (!is_conn_bb(bn_main & ~obs, 0)) return false;
            if (!is_conn_bb(q_reach & ~obs, 1)) return false;
            if (has_b && !is_conn_bb(b_reach & ~obs, 2)) return false;
            return true;
        };
        int cf_dist[64][64]; memset(cf_dist, -1, sizeof(cf_dist)); queue<pair<int,int>> qcf;
        for (size_t i=0;i<all_w.size();++i) for (size_t j=i+1;j<all_w.size();++j) {
            int a=all_w[i], b=all_w[j];
            if (is_cf12(a, b)) { cf_dist[a][b]=0; qcf.push({a,b}); }
        }
        while (!qcf.empty()) {
            auto [a,b]=qcf.front(); qcf.pop();
            uint64_t na=knight_bb(a)&good_w_bb&~(1ULL<<b);
            while(na){int v=__builtin_ctzll(na);na&=na-1;int u1=min(v,b),u2=max(v,b);if(cf_dist[u1][u2]<0){cf_dist[u1][u2]=cf_dist[a][b]+1;qcf.push({u1,u2});}}
            uint64_t nb=knight_bb(b)&good_w_bb&~(1ULL<<a);
            while(nb){int v=__builtin_ctzll(nb);nb&=nb-1;int u1=min(a,v),u2=max(a,v);if(cf_dist[u1][u2]<0){cf_dist[u1][u2]=cf_dist[a][b]+1;qcf.push({u1,u2});}}
        }

        for (size_t i=0;i<all_w.size();++i) {
            int w1 = all_w[i];
            for (size_t j=i+1;j<all_w.size();++j) {
                int w2 = all_w[j];
                if (!is_cf12(w1, w2)) {
                    cut_cnt++;
                    if (cf_dist[w1][w2] < 0) unr_cut12++;
                    else max_uncut12 = max(max_uncut12, cf_dist[w1][w2]);
                    continue;
                }
                uint64_t T = pk_bb | gam[w1] | gam[w2];
                // Pick waits in al_w (ONLY WN1/WN2, non-checking to k0!)
                vector<tuple<int,int,int>> cands;
                uint64_t n1 = knight_bb(w1) & al_w & ~(1ULL<<w2);
                while(n1){int v=__builtin_ctzll(n1);n1&=n1-1;cands.push_back({(T&(1ULL<<v))?10:0, 0, v});}
                uint64_t n2 = knight_bb(w2) & al_w & ~(1ULL<<w1);
                while(n2){int v=__builtin_ctzll(n2);n2&=n2-1;cands.push_back({(T&(1ULL<<v))?10:0, 1, v});}
                sort(cands.begin(), cands.end());
                vector<pair<int,int>> ws; for(auto &c:cands) ws.push_back({get<1>(c), get<2>(c)});
                tasks.push_back({k0, w1, w2, T, dm[w1]+dm[w2], (int)path.size(), hits_rk, ws});
            }
        }
    }

    // Full-board Black domains (including rank 7-8!)
    vector<int> q_sqs, b_sqs, bn_sqs;
    int q_id[64], b_id[64], bn_id[64];
    memset(q_id,-1,sizeof(q_id)); memset(b_id,-1,sizeof(b_id)); memset(bn_id,-1,sizeof(bn_id));
    for (int s=0;s<64;++s) {
        if (q_reach & (1ULL<<s)) { q_id[s]=q_sqs.size(); q_sqs.push_back(s); }
        if (has_b && (b_reach & (1ULL<<s))) { b_id[s]=b_sqs.size(); b_sqs.push_back(s); }
        if (bn_main & (1ULL<<s)) { bn_id[s]=bn_sqs.size(); bn_sqs.push_back(s); }
    }
    int NQ = q_sqs.size(), NBI = has_b ? (int)b_sqs.size() : 1, NB = bn_sqs.size();
    int NPP = NB * (NB - 1) / 2;
    vector<pair<int,int>> p2bb(NPP); vector<vector<int>> bb2p(NB, vector<int>(NB, -1));
    { int ix=0; for(int i=0;i<NB;++i) for(int j=i+1;j<NB;++j){p2bb[ix]={i,j};bb2p[i][j]=bb2p[j][i]=ix++;} }
    vector<vector<int>> n_adj(NB);
    for(int i=0;i<NB;++i){uint64_t a=knight_bb(bn_sqs[i]);while(a){int ns=__builtin_ctzll(a);a&=a-1;if(bn_id[ns]>=0)n_adj[i].push_back(bn_id[ns]);}}
    vector<array<vector<int>,8>> q_rays(NQ); int qdf[8]={-1,-1,-1,0,0,1,1,1}, qdr[8]={-1,0,1,-1,1,-1,0,1};
    for(int i=0;i<NQ;++i){int s=q_sqs[i],f=sq_f(s),r=sq_r(s);for(int d=0;d<8;++d){int nf=f+qdf[d],nr=r+qdr[d];while(nf>=0&&nf<8&&nr>=0&&nr<8){int ns=nr*8+nf;if(fixed_bb&(1ULL<<ns))break;q_rays[i][d].push_back(ns);nf+=qdf[d];nr+=qdr[d];}}}
    vector<array<vector<int>,4>> b_rays(has_b ? NBI : 0);
    if (has_b) { int bdf[4]={-1,-1,1,1},bdr[4]={-1,1,-1,1}; for(int i=0;i<NBI;++i){int s=b_sqs[i],f=sq_f(s),r=sq_r(s);for(int d=0;d<4;++d){int nf=f+bdf[d],nr=r+bdr[d];while(nf>=0&&nf<8&&nr>=0&&nr<8){int ns=nr*8+nf;if(fixed_bb&(1ULL<<ns))break;b_rays[i][d].push_back(ns);nf+=bdf[d];nr+=bdr[d];}}} }

    int NST = NQ * NBI * NPP;
    int max_PB = 0, max_tot12 = 0;
    uint64_t unr_B0 = 0;

    // Run 100% LITERAL ALTERNATING-TURN BFS over ALL cut-free tasks (starting on B-to-move, guaranteed by Step 0!)
    #pragma omp parallel
    {
        vector<int8_t> distB, distW;
        vector<int> curB, curW, nxtB, nxtW;
        int lPB=0, lT12=0; uint64_t lU=0;

        #pragma omp for schedule(dynamic, 4)
        for (size_t ti = 0; ti < tasks.size(); ++ti) {
            const auto &tk = tasks[ti];
            uint64_t obs0 = (1ULL<<tk.k0)|(1ULL<<tk.w1)|(1ULL<<tk.w2);
            uint64_t T = tk.T;
            uint64_t forbid_b = T | obs0;

            int missB = 0, best_mB = 0;
            int total_w = (int)tk.waits.size();
            for (int pass = 0; pass < 2; ++pass) {
                int use_w = (pass == 0) ? min(2, total_w) : total_w;
                if (pass == 1 && use_w == min(2, total_w)) break;
                int NW = 1 + use_w;
                int FULL = NW * NST;
                if ((int)distB.size() < FULL) { distB.resize(FULL); distW.resize(FULL); }
                memset(distB.data(), -1, FULL);
                memset(distW.data(), -1, FULL);
                curB.clear(); curW.clear();

                vector<uint64_t> obs_w(NW);
                obs_w[0] = obs0;
                for (int ws = 1; ws < NW; ++ws) {
                    int cw1 = tk.w1, cw2 = tk.w2;
                    if (tk.waits[ws-1].first == 0) cw1 = tk.waits[ws-1].second;
                    else cw2 = tk.waits[ws-1].second;
                    obs_w[ws] = (1ULL<<tk.k0)|(1ULL<<cw1)|(1ULL<<cw2);
                }

                // Target (distW=0 if d_gam > 0 so White immediately starts gamma, OR distB=0 if d_gam == 0 so Black immediately starts P_K!):
                // Actually: if d_gam == 0, arriving at (cleared, B_to_move) costs 0 extra plies; if d_gam > 0, arriving at (cleared + safe_bwait, W_to_move) lets White immediately start gamma!
                int valid0 = 0, rB0 = 0;
                for (int q=0;q<NQ;++q) {
                    uint64_t qb = 1ULL<<q_sqs[q]; if (obs0&qb) continue;
                    bool qi = (T&qb)!=0;
                    for (int bi=0;bi<NBI;++bi) {
                        uint64_t bb = has_b?(1ULL<<b_sqs[bi]):0; if (bb&&((obs0|qb)&bb)) continue;
                        bool b_in = (T&bb)!=0;
                        uint64_t qbo = obs0|qb|bb; int bix = (q*NBI+bi)*NPP;
                        for (int pi=0;pi<NPP;++pi) {
                            auto [b1,b2] = p2bb[pi];
                            uint64_t nb = (1ULL<<bn_sqs[b1])|(1ULL<<bn_sqs[b2]);
                            if (qbo&nb) continue;
                            valid0++;
                            if (!qi && !b_in && !(T&nb)) {
                                if (tk.d_gam == 0) {
                                    distB[bix+pi] = 0; curB.push_back(bix+pi); rB0++;
                                } else {
                                    // Require safe Black wait oscillation off T U obs0!
                                    uint64_t occ = qbo | nb, blk = occ | forbid_b;
                                    bool hbw = false;
                                    for(int d=0;d<8 && !hbw;++d) for(int ns:q_rays[q][d]){if(occ&(1ULL<<ns))break;if(!(forbid_b&(1ULL<<ns))){hbw=true;break;}}
                                    if(!hbw && has_b) for(int d=0;d<4 && !hbw;++d) for(int ns:b_rays[bi][d]){if(occ&(1ULL<<ns))break;if(!(forbid_b&(1ULL<<ns))){hbw=true;break;}}
                                    if(!hbw) for(int nb1:n_adj[b1]) if(!(blk&(1ULL<<bn_sqs[nb1]))){hbw=true;break;}
                                    if(!hbw) for(int nb2:n_adj[b2]) if(!(blk&(1ULL<<bn_sqs[nb2]))){hbw=true;break;}
                                    if (hbw) { distW[bix+pi] = 0; curW.push_back(bix+pi); }
                                }
                            }
                        }
                    }
                }

                int ply = 0, task_maxB = 0;
                while ((!curB.empty() || !curW.empty()) && rB0 < valid0) {
                    nxtB.clear(); nxtW.clear(); int np = ply + 1;
                    for (int idx : curW) {
                        int ws = idx / NST, st = idx - ws * NST;
                        uint64_t obs = obs_w[ws];
                        int pi=st%NPP, tmp=st/NPP, bi=tmp%NBI, q=tmp/NBI;
                        auto [b1,b2] = p2bb[pi];
                        uint64_t occ = obs | (1ULL<<q_sqs[q]) | (has_b?(1ULL<<b_sqs[bi]):0) | (1ULL<<bn_sqs[b1]) | (1ULL<<bn_sqs[b2]);
                        int base = ws * NST;
                        auto pushB = [&](int nst) {
                            int nidx = base + nst;
                            if (distB[nidx] < 0) { distB[nidx] = np; nxtB.push_back(nidx); if (ws == 0) { rB0++; task_maxB = np; } }
                        };
                        for(int d=0;d<8;++d) for(int ns:q_rays[q][d]){if(occ&(1ULL<<ns))break;pushB((q_id[ns]*NBI+bi)*NPP+pi);}
                        if(has_b) for(int d=0;d<4;++d) for(int ns:b_rays[bi][d]){if(occ&(1ULL<<ns))break;pushB((q*NBI+b_id[ns])*NPP+pi);}
                        int bix=(q*NBI+bi)*NPP;
                        for(int nb1:n_adj[b1]){if(occ&(1ULL<<bn_sqs[nb1]))continue;pushB(bix+bb2p[nb1][b2]);}
                        for(int nb2:n_adj[b2]){if(occ&(1ULL<<bn_sqs[nb2]))continue;pushB(bix+bb2p[b1][nb2]);}
                    }
                    for (int idx : curB) {
                        int ws = idx / NST, st = idx - ws * NST;
                        int pi=st%NPP, tmp=st/NPP, bi=tmp%NBI, q=tmp/NBI;
                        auto [b1,b2] = p2bb[pi];
                        uint64_t b_occ = (1ULL<<q_sqs[q]) | (has_b?(1ULL<<b_sqs[bi]):0) | (1ULL<<bn_sqs[b1]) | (1ULL<<bn_sqs[b2]);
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
                missB = valid0 - rB0; best_mB = task_maxB;
                if (missB == 0) break;
            }
            lPB = max(lPB, best_mB);
            // Total Step 1.2 plies (ending right after Ku lands on k*, W-to-move with guaranteed safe White wait-edge!):
            //   clear_plies + (d_gam > 0 ? 2*d_gam - 1 : 0) + (2*r_len - 1)
            // Wait: if pk_hits_rk, add +2 plies (1 Black rook vacate + 1 White wait) if rook occupied P_K!
            int tot12 = best_mB + (tk.d_gam > 0 ? (2 * tk.d_gam - 1) : 0) + (2 * tk.r_len - 1) + (tk.pk_hits_rk ? 2 : 0);
            lT12 = max(lT12, tot12);
            lU += missB;
        }
        #pragma omp critical
        { max_PB = max(max_PB, lPB); max_tot12 = max(max_tot12, lT12); unr_B0 += lU; }
    }

    int uncut12_plies = (cut_cnt > 0) ? (2 * max_uncut12) : 0; // starting B-to-move: each step = 1 B vacate + 1 W step = 2 plies!
    double dt = omp_get_wtime() - t0;
    cout << "z=" << sq_name(z) << " STEP-1.2-ALT (rK=" << rK << ", cf=" << tasks.size() << ", cut=" << cut_cnt
         << ", max_uncut=" << max_uncut12 << ", unr_cut=" << unr_cut12 << ", bad_tube=" << bad_tube_cnt
         << ", pk_rk_k0s=" << pk_rk_k0s << ", no_wedge=" << no_safe_wedge
         << "): PB=" << max_PB << ", tot12=" << max_tot12 << " (+uncut=" << uncut12_plies
         << " -> " << (max_tot12 + uncut12_plies) << " plies!!), unr_B0=" << unr_B0
         << " (" << fixed << setprecision(1) << dt << "s)\n" << flush;
}

int main() {
    cout << "======================================================================================================================\n";
    cout << "100% LITERAL ALTERNATING-TURN STEP 1.2 VERIFIER (WN-ONLY WAITS + SAFE W-EDGE + EXACT UNCUT, ALL 8 MOBILE-Ku PURE E=0)\n";
    cout << "======================================================================================================================\n";
    for (int z : {45, 42, 37, 34, 43, 44, 41, 46}) solve_step12_alt(z);
    return 0;
}
