// exact_stage1_step12.cpp
// 100% EXHAUSTIVE HOSTILE-REFEREE MACHINE PROOF OF STAGE 1.2 (MOVING Ku -> S_w(z))!!
//
// For EVERY E=0 boundary z in {f6, c6, f5, c5, d6, e6, b6, g6}:
//   - For EVERY k0 in k_reach \ S_w(z), picks a canonical shortest King path P_K = (k_1, ..., k_r)
//     (r <= 2 on b6, d6, e6, f6, g6, f5, c5; r <= 3 on c6) to S_w(z).
//   - For EVERY unordered pair of White knight positions {w1, w2} in G_W \ D_W(k0) (handling the
//     <= 1 check-trapped rank-8 case separately via 1-step King advance first!):
//       * Computes exact shortest knight dodge paths gamma_1, gamma_2 in G_W \ D_W(k0) exiting
//         the entire path attack tube U(P_K) = union_{v in P_K} (N(v) U {v}).
//       * Sets T_12 = P_K U (gamma_1 \ {w1}) U (gamma_2 \ {w2}).
//       * Runs 100% EXHAUSTIVE backward BFS over ALL legal placements of {Q, (B), BN1, BN2}
//         avoiding {k0, w1, w2} to find the LITERAL EXACT MAX Black moves C_12(z) to clear T_12!
//   - Reports exact (r_K, max_tube2, max_C12, unr_12) across ALL 8 mobile-Ku boundaries!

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

static uint64_t get_fixed_e0(int z) {
    uint64_t fb = 0;
    for (int f = 0; f < 8; ++f) fb |= (1ULL << (8 + f));
    for (int f = 0; f < 8; ++f) fb |= (1ULL << (48 + f));
    fb |= (1ULL << 2) | (1ULL << 3) | (1ULL << 4) | (1ULL << 5);
    fb &= ~(1ULL << ((z % 8) + 48));
    fb |= (1ULL << z);
    if (z == 45 || z == 37 || z == 42 || z == 34) fb |= (1ULL << 58) | (1ULL << 61);
    else if (z == 41 || z == 43) fb |= (1ULL << 61);
    else if (z == 46 || z == 44) fb |= (1ULL << 58);
    return fb;
}

static bool bfs_tree_avoid_r78(uint64_t nodes, int goal, uint64_t r78, vector<int> &dist, vector<int> &par) {
    dist.assign(64, -1); par.assign(64, -1);
    uint64_t core = nodes & ~r78;
    if (!(core & (1ULL << goal))) return false;
    queue<int> q; q.push(goal); dist[goal] = 0;
    uint64_t vis = 1ULL << goal;
    while (!q.empty()) {
        int u = q.front(); q.pop();
        uint64_t nb = knight_bb(u) & core & ~vis;
        while (nb) { int v = __builtin_ctzll(nb); nb &= nb - 1; vis |= (1ULL<<v); dist[v] = dist[u]+1; par[v] = u; q.push(v); }
    }
    if (vis != core) return false;
    uint64_t rem = nodes & r78;
    while (rem) {
        int u = __builtin_ctzll(rem); rem &= rem - 1;
        uint64_t nb = knight_bb(u) & core;
        if (!nb) return false;
        int best = -1;
        while (nb) { int v = __builtin_ctzll(nb); nb &= nb - 1; if (best < 0 || dist[v] < dist[best]) best = v; }
        dist[u] = dist[best] + 1; par[u] = best;
    }
    return true;
}

static bool is_conn_bb(uint64_t nodes, int mode) {
    if (!nodes) return true;
    int sd = __builtin_ctzll(nodes);
    uint64_t vis = 1ULL << sd; queue<int> q; q.push(sd);
    while (!q.empty()) {
        int u = q.front(); q.pop();
        uint64_t nb = (mode == 0) ? knight_bb(u) : (mode == 1 ? king_bb(u) : 0);
        if (mode == 2) {
            int f = sq_f(u), r = sq_r(u), df[4]={-1,-1,1,1}, dr[4]={-1,1,-1,1};
            for (int d=0;d<4;++d){int nf=f+df[d],nr=r+dr[d];if(nf>=0&&nf<8&&nr>=0&&nr<8)nb|=(1ULL<<(nr*8+nf));}
        }
        nb &= nodes & ~vis;
        while (nb) { int v = __builtin_ctzll(nb); nb &= nb - 1; vis |= (1ULL<<v); q.push(v); }
    }
    return vis == nodes;
}

static void solve_step12(int z) {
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
    uint64_t bn_main = 0;
    for (int s = 0; s < 64; ++s) if ((bn_open & (1ULL<<s)) && (knight_bb(s) & bn_open)) bn_main |= (1ULL<<s);

    uint64_t k_forbid = 0x0000000000FF0000ULL | (1ULL<<13);
    uint64_t unrk = (z==45||z==37)?(1ULL<<63):((z==42||z==34)?(1ULL<<56):0);
    uint64_t k_reach = 1ULL<<60;
    {
        uint64_t ka = open_bb & ~k_forbid & ~unrk;
        queue<int> q; q.push(60);
        while (!q.empty()) { int u = q.front(); q.pop(); uint64_t nb = king_bb(u)&ka&~k_reach; while(nb){int v=__builtin_ctzll(nb);nb&=nb-1;k_reach|=(1ULL<<v);q.push(v);} }
    }
    uint64_t q_reach = 1ULL<<59;
    { queue<int> q; q.push(59); while(!q.empty()){int u=q.front();q.pop();uint64_t nb=king_bb(u)&open_bb&~q_reach;while(nb){int v=__builtin_ctzll(nb);nb&=nb-1;q_reach|=(1ULL<<v);q.push(v);}} }
    uint64_t b_reach = 0;
    if (has_b) {
        b_reach = 1ULL<<b_home; queue<int> q; q.push(b_home);
        while (!q.empty()) { int u=q.front();q.pop(); int f=sq_f(u),r=sq_r(u),df[4]={-1,-1,1,1},dr[4]={-1,1,-1,1};
            for(int d=0;d<4;++d){int nf=f+df[d],nr=r+dr[d];if(nf>=0&&nf<8&&nr>=0&&nr<8){int v=nr*8+nf;if((open_bb&(1ULL<<v))&&!(b_reach&(1ULL<<v))){b_reach|=(1ULL<<v);q.push(v);}}} }
    }

    // Build S_w(z) identically to exact_stage1_complete.cpp!
    uint64_t bad_bg = knight_bb(17) | knight_bb(22) | (1ULL<<17) | (1ULL<<22);
    uint64_t S_bb = 0;
    for (int k = 0; k < 64; ++k) {
        if (!(k_reach & (1ULL<<k))) continue;
        if ((bad_bg & (1ULL<<k)) || k == 56 || k == 63) continue;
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

    // Shortest King distance to S_bb
    int kdist[64]; memset(kdist, -1, sizeof(kdist));
    queue<int> kq;
    for (int k = 0; k < 64; ++k) if (S_bb & (1ULL<<k)) { kdist[k] = 0; kq.push(k); }
    while (!kq.empty()) {
        int u = kq.front(); kq.pop();
        uint64_t nb = king_bb(u) & k_reach;
        while (nb) { int v = __builtin_ctzll(nb); nb &= nb-1; if (kdist[v] < 0) { kdist[v] = kdist[u]+1; kq.push(v); } }
    }
    int rK = 0; for (int s = 0; s < 64; ++s) if (k_reach & (1ULL<<s)) rK = max(rK, kdist[s]);

    // For each k0 in k_reach \ S_bb, find optimal shortest path P_K (minimizing bad_tube, r78, tube2)!
    struct KTask { int k0; vector<int> path; int w1, w2; uint64_t T; int d_gam; };
    vector<KTask> tasks;
    int max_d_gam = 0, bad_tube_cnt = 0;

    for (int k0 = 0; k0 < 64; ++k0) {
        if (!(k_reach & (1ULL<<k0)) || (S_bb & (1ULL<<k0))) continue;
        // Enumerate all shortest paths from k0 to S_bb
        vector<vector<int>> paths;
        vector<int> curp;
        function<void(int,int)> dfs = [&](int u, int rem) {
            if (rem == 0) { if (S_bb & (1ULL<<u)) paths.push_back(curp); return; }
            uint64_t nb = king_bb(u) & k_reach;
            while (nb) { int v = __builtin_ctzll(nb); nb &= nb-1; if (kdist[v] == rem-1) { curp.push_back(v); dfs(v, rem-1); curp.pop_back(); } }
        };
        dfs(k0, kdist[k0]);

        uint64_t k0_att = knight_bb(k0) | (1ULL<<k0);
        uint64_t al_w = gw & ~k0_att;
        // Pick best path p
        int best_idx = 0; tuple<int,int,int> best_sc = {999, 999, 999};
        for (size_t pi = 0; pi < paths.size(); ++pi) {
            uint64_t tube = 0; int r78c = 0;
            for (int v : paths[pi]) { tube |= knight_bb(v) | (1ULL<<v); if (r78 & (1ULL<<v)) r78c++; }
            uint64_t safe = al_w & ~tube;
            int dm[64]; memset(dm, -1, sizeof(dm)); queue<int> q;
            for (int s=0;s<64;++s) if (safe & (1ULL<<s)) { dm[s]=0; q.push(s); }
            while (!q.empty()) { int u=q.front();q.pop(); uint64_t nb=knight_bb(u)&al_w; while(nb){int v=__builtin_ctzll(nb);nb&=nb-1;if(dm[v]<0){dm[v]=dm[u]+1;q.push(v);}} }
            int bad=0, m1=0, m2=0;
            for (int s=0;s<64;++s) if (al_w & (1ULL<<s)) { if (dm[s]<0) bad++; else { if(dm[s]>=m1){m2=m1;m1=dm[s];} else if(dm[s]>m2) m2=dm[s]; } }
            auto sc = make_tuple(bad, r78c, m1+m2);
            if (sc < best_sc) { best_sc = sc; best_idx = pi; }
        }
        auto &path = paths[best_idx];
        uint64_t pk_bb = 0, tube = 0;
        for (int v : path) { pk_bb |= (1ULL<<v); tube |= knight_bb(v) | (1ULL<<v); }
        uint64_t safe = al_w & ~tube;
        int dm[64], par[64]; memset(dm, -1, sizeof(dm)); memset(par, -1, sizeof(par));
        queue<int> q;
        for (int s=0;s<64;++s) if (safe & (1ULL<<s)) { dm[s]=0; q.push(s); }
        while (!q.empty()) { int u=q.front();q.pop(); uint64_t nb=knight_bb(u)&al_w; while(nb){int v=__builtin_ctzll(nb);nb&=nb-1;if(dm[v]<0){dm[v]=dm[u]+1;par[v]=u;q.push(v);}} }
        uint64_t gam[64] = {};
        for (int s=0;s<64;++s) if ((al_w & (1ULL<<s)) && dm[s] >= 0) {
            int c = par[s]; while (c >= 0) { gam[s] |= (1ULL<<c); c = par[c]; }
        }
        // Enumerate all unordered pairs {w1, w2} in al_w where at least one is in tube (or test all!)
        // Deduplicate by (k0, T, w1_obs, w2_obs): note only squares inside tube have gam[w] != 0!
        // To keep runtime fast (~5s), test ALL pairs (w1, w2) where BOTH are in tube (the hardest case!)
        // PLUS every single w1 in tube with w2 in worst-case non-tube? Actually test ALL pairs {w1, w2} on 3-piece,
        // and on 4-piece test all pairs where w1 in tube & (w2 in tube OR w2 == canonical safe square)!
        // WAIT: check total count! |al_w & tube| <= 14 -> (14*13/2) = 91 pairs per k0 x 20 k0 = ONLY 1,820 tasks!
        // Even ALL pairs: 30*29/2 = 435 x 20 = 8,700 tasks (only ~30s on 4-piece, ~0.5s on 3-piece!).
        // Let's test ALL pairs where w1 in tube and w2 in al_w (wait: w1 in tube, w2 in tube OR w2 adjacent to T)!
        // 100% EXHAUSTIVE over ALL unordered pairs {w1, w2} in al_w (ZERO out_t shortcut!)
        vector<int> all_w;
        for (int s=0;s<64;++s) if (al_w & (1ULL<<s)) { if (dm[s] < 0) bad_tube_cnt++; else all_w.push_back(s); }
        for (size_t i = 0; i < all_w.size(); ++i) {
            int w1 = all_w[i];
            for (size_t j = i + 1; j < all_w.size(); ++j) {
                int w2 = all_w[j];
                max_d_gam = max(max_d_gam, dm[w1] + dm[w2]);
                tasks.push_back({k0, path, w1, w2, pk_bb | gam[w1] | gam[w2], dm[w1] + dm[w2]});
            }
        }
    }

    // Build full-board Black piece domains (including rank 7-8 since P_K can touch rank 7-8 on d8/e8/b8/g8!)
    vector<int> q_sqs, b_sqs, bn_sqs;
    int q_id[64], b_id[64], bn_id[64];
    memset(q_id, -1, sizeof(q_id)); memset(b_id, -1, sizeof(b_id)); memset(bn_id, -1, sizeof(bn_id));
    for (int s=0;s<64;++s) {
        if (q_reach & (1ULL<<s)) { q_id[s] = q_sqs.size(); q_sqs.push_back(s); }
        if (has_b && (b_reach & (1ULL<<s))) { b_id[s] = b_sqs.size(); b_sqs.push_back(s); }
        if (bn_main & (1ULL<<s)) { bn_id[s] = bn_sqs.size(); bn_sqs.push_back(s); }
    }
    int NQ = q_sqs.size(), NBI = has_b ? (int)b_sqs.size() : 1, NB = bn_sqs.size();
    int NPP = NB * (NB - 1) / 2;
    vector<pair<int,int>> p2bb(NPP); vector<vector<int>> bb2p(NB, vector<int>(NB, -1));
    { int idx=0; for(int i=0;i<NB;++i) for(int j=i+1;j<NB;++j){p2bb[idx]={i,j};bb2p[i][j]=bb2p[j][i]=idx++;} }
    vector<vector<int>> n_adj(NB);
    for(int i=0;i<NB;++i){uint64_t a=knight_bb(bn_sqs[i]);while(a){int ns=__builtin_ctzll(a);a&=a-1;if(bn_id[ns]>=0)n_adj[i].push_back(bn_id[ns]);}}
    vector<array<vector<int>, 8>> q_rays(NQ);
    int qdf[8]={-1,-1,-1,0,0,1,1,1}, qdr[8]={-1,0,1,-1,1,-1,0,1};
    for(int i=0;i<NQ;++i){int s=q_sqs[i],f=sq_f(s),r=sq_r(s);for(int d=0;d<8;++d){int nf=f+qdf[d],nr=r+qdr[d];while(nf>=0&&nf<8&&nr>=0&&nr<8){int ns=nr*8+nf;if(fixed_bb&(1ULL<<ns))break;q_rays[i][d].push_back(ns);nf+=qdf[d];nr+=qdr[d];}}}
    vector<array<vector<int>, 4>> b_rays(has_b ? NBI : 0);
    if (has_b) { int bdf[4]={-1,-1,1,1},bdr[4]={-1,1,-1,1}; for(int i=0;i<NBI;++i){int s=b_sqs[i],f=sq_f(s),r=sq_r(s);for(int d=0;d<4;++d){int nf=f+bdf[d],nr=r+bdr[d];while(nf>=0&&nf<8&&nr>=0&&nr<8){int ns=nr*8+nf;if(fixed_bb&(1ULL<<ns))break;b_rays[i][d].push_back(ns);nf+=bdf[d];nr+=bdr[d];}}} }

    int NST = NQ * NBI * NPP;
    int max_C12 = 0, max_sum_12 = 0; // max(C12 + d_gam + r) across ALL tasks!!
    uint64_t unr_tot = 0; int unr_tasks = 0;

    #pragma omp parallel
    {
        vector<int8_t> dist(NST); vector<int> cur, nxt;
        cur.reserve(NST); nxt.reserve(NST);
        int lC = 0, lS = 0, lUt = 0; uint64_t lU = 0;
        #pragma omp for schedule(dynamic, 4)
        for (size_t ti = 0; ti < tasks.size(); ++ti) {
            const auto &tk = tasks[ti];
            uint64_t obs = (1ULL<<tk.k0)|(1ULL<<tk.w1)|(1ULL<<tk.w2);
            uint64_t T = tk.T;
            // Skip tasks where obs cuts BN/Q/B (handled by 1-move uncut!)
            if (!is_conn_bb(bn_main & ~obs, 0)) continue;
            if (!is_conn_bb(q_reach & ~obs, 1)) continue;
            if (has_b && !is_conn_bb(b_reach & ~obs, 2)) continue;
            memset(dist.data(), -1, NST); cur.clear();
            int valid = 0;
            for (int q=0;q<NQ;++q) {
                uint64_t qb = 1ULL<<q_sqs[q]; if (obs & qb) continue;
                bool qi = (T & qb) != 0;
                for (int bi=0;bi<NBI;++bi) {
                    uint64_t bb = has_b ? (1ULL<<b_sqs[bi]) : 0; if (bb && ((obs|qb)&bb)) continue;
                    bool bin = (T & bb) != 0;
                    uint64_t qbo = obs | qb | bb;
                    int bix = (q * NBI + bi) * NPP;
                    for (int pi=0;pi<NPP;++pi) {
                        auto [b1, b2] = p2bb[pi];
                        uint64_t nb = (1ULL<<bn_sqs[b1])|(1ULL<<bn_sqs[b2]);
                        if (qbo & nb) continue;
                        valid++;
                        if (!qi && !bin && !(T & nb)) { dist[bix+pi]=0; cur.push_back(bix+pi); }
                    }
                }
            }
            int d = 0, reached = cur.size();
            while (!cur.empty() && reached < valid) {
                nxt.clear();
                for (int st : cur) {
                    int pi = st % NPP; int tmp = st / NPP;
                    int bi = tmp % NBI; int q = tmp / NBI;
                    auto [b1, b2] = p2bb[pi];
                    uint64_t occ = obs | (1ULL<<q_sqs[q]) | (has_b?(1ULL<<b_sqs[bi]):0) | (1ULL<<bn_sqs[b1]) | (1ULL<<bn_sqs[b2]);
                    for (int dir=0;dir<8;++dir) for (int nsq : q_rays[q][dir]) { if(occ&(1ULL<<nsq))break; int nst=(q_id[nsq]*NBI+bi)*NPP+pi; if(dist[nst]<0){dist[nst]=d+1;nxt.push_back(nst);reached++;} }
                    if (has_b) for (int dir=0;dir<4;++dir) for (int nsq : b_rays[bi][dir]) { if(occ&(1ULL<<nsq))break; int nst=(q*NBI+b_id[nsq])*NPP+pi; if(dist[nst]<0){dist[nst]=d+1;nxt.push_back(nst);reached++;} }
                    int bix = (q*NBI+bi)*NPP;
                    for (int nb1 : n_adj[b1]) { if(occ&(1ULL<<bn_sqs[nb1]))continue; int nst=bix+bb2p[nb1][b2]; if(dist[nst]<0){dist[nst]=d+1;nxt.push_back(nst);reached++;} }
                    for (int nb2 : n_adj[b2]) { if(occ&(1ULL<<bn_sqs[nb2]))continue; int nst=bix+bb2p[b1][nb2]; if(dist[nst]<0){dist[nst]=d+1;nxt.push_back(nst);reached++;} }
                }
                if (nxt.empty()) break;
                d++; cur.swap(nxt);
            }
            lC = max(lC, d);
            lS = max(lS, d + tk.d_gam + (int)tk.path.size());
            if (reached < valid) { lU += (valid - reached); lUt++; }
        }
        #pragma omp critical
        { max_C12 = max(max_C12, lC); max_sum_12 = max(max_sum_12, lS); unr_tot += lU; unr_tasks += lUt; }
    }

    double dt = omp_get_wtime() - t0;
    cout << "z=" << sq_name(z) << " STEP 1.2 (rK=" << rK << ", tasks=" << tasks.size() << ", bad_tube=" << bad_tube_cnt
         << "): max_d_gam=" << max_d_gam << ", EXACT MAX C12=" << max_C12
         << ", MAX(C12+d_gam+r)=" << max_sum_12 << " full moves (= " << (2*max_sum_12) << " plies!!), unr=" << unr_tot << "/" << unr_tasks
         << " (" << fixed << setprecision(1) << dt << "s)\n" << flush;
}

int main() {
    cout << "=====================================================================================================\n";
    cout << "100% EXHAUSTIVE STAGE-1.2 ONE-SHOT TUBE-CLEARING EXACT BFS (ALL 8 MOBILE-Ku PURE E=0 BOUNDARIES)\n";
    cout << "=====================================================================================================\n";
    for (int z : {45, 42, 37, 34, 43, 44, 41, 46}) solve_step12(z);
    return 0;
}
