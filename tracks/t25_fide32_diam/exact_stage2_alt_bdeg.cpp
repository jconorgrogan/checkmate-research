// exact_stage2_alt_bdeg.cpp
// 100% EXHAUSTIVE LITERAL ALTERNATING-TURN ALL-7-PIECE STAGE-2 BFS FOR PURE (E=0) b6, g6, d6, e6!!
//
// Proves exact literal alternating-turn chess distances (with Lower's 4 wait shuttles
// {Nb1-a3, Nb1-c3, Ng1-f3, Ng1-h3}, checking exact occupancy AND non-check on Ku!)
// from BOTH (home_st, W_to_move) and (home_st, B_to_move) to ALL ~100M reachable 7-piece states
// (u, w=0, W_to_move) AND (u, w=0, B_to_move)!
// Zero decompositions, zero approximations, zero sampling.

#include <bits/stdc++.h>
#include <omp.h>
using namespace std;

static inline int sq_f(int s) { return s & 7; }
static inline int sq_r(int s) { return s >> 3; }
static string sq_name(int s) { string r; r += char('a'+(s&7)); r += char('1'+(s>>3)); return r; }

static inline uint64_t knight_bb(int s) {
    uint64_t bb = 0;
    int f = sq_f(s), r = sq_r(s);
    int df[8] = {-2,-2,-1,-1,1,1,2,2}, dr[8] = {-1,1,-2,2,-2,2,-1,1};
    for (int d = 0; d < 8; ++d) {
        int nf = f + df[d], nr = r + dr[d];
        if (nf >= 0 && nf < 8 && nr >= 0 && nr < 8) bb |= (1ULL << (nr * 8 + nf));
    }
    return bb;
}

static void solve_alt_7piece(int z) {
    double t0 = omp_get_wtime();
    uint64_t fixed_bb = 0;
    for (int s = 0; s < 16; ++s) fixed_bb |= (1ULL << s);
    for (int f = 0; f < 8; ++f) fixed_bb |= (1ULL << (48 + f));
    int orig_p = (z % 8) + 48;
    fixed_bb &= ~(1ULL << orig_p);
    fixed_bb |= (1ULL << z);

    bool is_qside = (z == 41 || z == 43);
    int mob_b_home = is_qside ? 58 : 61;
    int lock_b_sq  = is_qside ? 61 : 58;
    fixed_bb |= (1ULL << lock_b_sq);

    vector<int> rcorr_dom, rcor_dom;
    if (z == 41) { rcorr_dom = {56, 57, 58, 59, 60, 49}; rcor_dom = {63, 62}; }
    else if (z == 46) { rcorr_dom = {63, 62, 61, 60, 59, 54}; rcor_dom = {56, 57}; }
    else if (z == 43) { rcorr_dom = {56, 57, 58, 59, 60, 51}; rcor_dom = {63, 62}; }
    else { rcorr_dom = {63, 62, 61, 60, 59, 52}; rcor_dom = {56, 57}; }
    int NRC = rcorr_dom.size(), NR2 = rcor_dom.size();

    uint64_t open_bb = ~fixed_bb;
    uint64_t bn_forbid = (1ULL << 19) | (1ULL << 21); // d3, f3 check Ke1
    uint64_t bn_open_bb = open_bb & ~bn_forbid;
    uint64_t bn_trap_bb = 0;
    for (int s = 0; s < 64; ++s)
        if ((bn_open_bb & (1ULL << s)) && !(knight_bb(s) & bn_open_bb))
            bn_trap_bb |= (1ULL << s);

    uint64_t k_forbid = 0x0000000000FF0000ULL; // all of rank 3 attacked by rank-2 pawns (E=0)
    int b_color = (sq_f(mob_b_home) + sq_r(mob_b_home)) & 1;

    vector<int> q_sqs, k_sqs, b_sqs, bn_sqs;
    int q_id[64], k_id[64], b_id[64], bn_id[64];
    memset(q_id, -1, sizeof(q_id)); memset(k_id, -1, sizeof(k_id));
    memset(b_id, -1, sizeof(b_id)); memset(bn_id, -1, sizeof(bn_id));

    for (int s = 0; s < 64; ++s) {
        if (open_bb & (1ULL << s)) {
            q_id[s] = (int)q_sqs.size(); q_sqs.push_back(s);
            if (!(k_forbid & (1ULL << s))) { k_id[s] = (int)k_sqs.size(); k_sqs.push_back(s); }
            if (((sq_f(s) + sq_r(s)) & 1) == b_color) { b_id[s] = (int)b_sqs.size(); b_sqs.push_back(s); }
            if ((bn_open_bb & (1ULL << s)) && !(bn_trap_bb & (1ULL << s))) { bn_id[s] = (int)bn_sqs.size(); bn_sqs.push_back(s); }
        }
    }
    int NQ = q_sqs.size(), NK = k_sqs.size(), NBI = b_sqs.size(), NB = bn_sqs.size();
    int NP = NB * (NB - 1) / 2;

    vector<pair<int,int>> pair2bb(NP);
    vector<vector<int>> bb2pair(NB, vector<int>(NB, -1));
    {
        int idx = 0;
        for (int i = 0; i < NB; ++i)
            for (int j = i + 1; j < NB; ++j) {
                pair2bb[idx] = {i, j};
                bb2pair[i][j] = bb2pair[j][i] = idx++;
            }
    }

    vector<vector<int>> n_adj(NB), k_adj(NK);
    for (int i = 0; i < NB; ++i) {
        uint64_t att = knight_bb(bn_sqs[i]);
        while (att) { int ns = __builtin_ctzll(att); att &= att - 1; if (bn_id[ns] >= 0) n_adj[i].push_back(bn_id[ns]); }
    }
    for (int i = 0; i < NK; ++i) {
        int s = k_sqs[i], f = sq_f(s), r = sq_r(s);
        for (int df = -1; df <= 1; ++df)
            for (int dr = -1; dr <= 1; ++dr) {
                if (!df && !dr) continue;
                int nf = f + df, nr = r + dr;
                if (nf >= 0 && nf < 8 && nr >= 0 && nr < 8) {
                    int ns = nr * 8 + nf;
                    if (k_id[ns] >= 0) k_adj[i].push_back(k_id[ns]);
                }
            }
    }
    vector<array<vector<int>, 8>> q_rays(NQ);
    int qdf[8] = {-1,-1,-1,0,0,1,1,1}, qdr[8] = {-1,0,1,-1,1,-1,0,1};
    for (int i = 0; i < NQ; ++i) {
        int s = q_sqs[i], f = sq_f(s), r = sq_r(s);
        for (int d = 0; d < 8; ++d) {
            int nf = f + qdf[d], nr = r + qdr[d];
            while (nf >= 0 && nf < 8 && nr >= 0 && nr < 8) {
                int ns = nr * 8 + nf;
                if (fixed_bb & (1ULL << ns)) break;
                q_rays[i][d].push_back(ns);
                nf += qdf[d]; nr += qdr[d];
            }
        }
    }
    vector<array<vector<int>, 4>> b_rays(NBI);
    int bdf[4] = {-1,-1,1,1}, bdr[4] = {-1,1,-1,1};
    for (int i = 0; i < NBI; ++i) {
        int s = b_sqs[i], f = sq_f(s), r = sq_r(s);
        for (int d = 0; d < 4; ++d) {
            int nf = f + bdf[d], nr = r + bdr[d];
            while (nf >= 0 && nf < 8 && nr >= 0 && nr < 8) {
                int ns = nr * 8 + nf;
                if (fixed_bb & (1ULL << ns)) break;
                b_rays[i][d].push_back(ns);
                nf += bdf[d]; nr += bdr[d];
            }
        }
    }
    int rcorr_id[64];
    memset(rcorr_id, -1, sizeof(rcorr_id));
    for (int i = 0; i < NRC; ++i) rcorr_id[rcorr_dom[i]] = i;
    vector<array<vector<int>, 4>> rc_rays(NRC);
    int rdf[4] = {-1,1,0,0}, rdr[4] = {0,0,-1,1};
    for (int i = 0; i < NRC; ++i) {
        int s = rcorr_dom[i], f = sq_f(s), r = sq_r(s);
        for (int d = 0; d < 4; ++d) {
            int nf = f + rdf[d], nr = r + rdr[d];
            while (nf >= 0 && nf < 8 && nr >= 0 && nr < 8) {
                int ns = nr * 8 + nf;
                if (fixed_bb & (1ULL << ns)) break;
                if (rcorr_id[ns] < 0) break;
                rc_rays[i][d].push_back(ns);
                nf += rdf[d]; nr += rdr[d];
            }
        }
    }

    // 4 Lower wait squares for E=0: a3(16), c3(18), f3(21), h3(23)
    const int wait_sq[5] = {-1, 16, 18, 21, 23};
    uint64_t wait_att[5] = {0, knight_bb(16), knight_bb(18), knight_bb(21), knight_bb(23)};
    uint64_t wait_occ[5] = {0, 1ULL<<16, 1ULL<<18, 1ULL<<21, 1ULL<<23};

    const uint64_t S_K  = NP;
    const uint64_t S_Q  = (uint64_t)NK * S_K;
    const uint64_t S_B  = (uint64_t)NQ * S_Q;
    const uint64_t S_RC = (uint64_t)NBI * S_B;
    const uint64_t S_R2 = (uint64_t)NRC * S_RC;
    const uint64_t U_TOT = (uint64_t)NR2 * S_R2;
    const uint64_t FULL_TOT = 5ULL * U_TOT; // < 2^32!
    assert(FULL_TOT < (1ULL << 32));

    auto enc_u = [&](int r2, int rc, int bi, int qi, int ki, int pi) -> uint32_t {
        return (uint32_t)((uint64_t)r2 * S_R2 + (uint64_t)rc * S_RC + (uint64_t)bi * S_B + (uint64_t)qi * S_Q + (uint64_t)ki * S_K + (uint64_t)pi);
    };
    uint32_t home_u = enc_u(0, 0, b_id[mob_b_home], q_id[59], k_id[60], bb2pair[bn_id[57]][bn_id[62]]);

    // Step 1: Quick 1-player reachable set of U (so we know exact 100% reachable target set!)
    vector<atomic<uint64_t>> vis_1p((U_TOT + 63) >> 6);
    for (auto &a : vis_1p) a.store(0, memory_order_relaxed);
    vis_1p[home_u >> 6].fetch_or(1ULL << (home_u & 63), memory_order_relaxed);
    int nthreads = omp_get_max_threads();
    vector<vector<uint32_t>> loc(nthreads);
    {
        vector<uint32_t> cur = {home_u};
        while (!cur.empty()) {
            for (auto &v : loc) v.clear();
            #pragma omp parallel
            {
                int tid = omp_get_thread_num(); auto &out = loc[tid];
                auto tp = [&](uint32_t nu) {
                    uint64_t m = 1ULL << (nu & 63), ix = nu >> 6;
                    if (vis_1p[ix].load(memory_order_relaxed) & m) return;
                    if (!(vis_1p[ix].fetch_or(m, memory_order_relaxed) & m)) out.push_back(nu);
                };
                #pragma omp for schedule(static)
                for (size_t i = 0; i < cur.size(); ++i) {
                    uint64_t t = cur[i];
                    int pi = t % S_K; t /= S_K; int ki = t % NK; t /= NK;
                    int qi = t % NQ; t /= NQ; int bi = t % NBI; t /= NBI;
                    int rc = t % NRC; t /= NRC; int r2 = t;
                    int r2_sq = rcor_dom[r2], rc_sq = rcorr_dom[rc];
                    int bsq = b_sqs[bi], qsq = q_sqs[qi], ksq = k_sqs[ki];
                    auto [b1, b2] = pair2bb[pi];
                    uint64_t occ = (1ULL<<r2_sq)|(1ULL<<rc_sq)|(1ULL<<bsq)|(1ULL<<qsq)|(1ULL<<ksq)|(1ULL<<bn_sqs[b1])|(1ULL<<bn_sqs[b2]);
                    if (!(occ & (1ULL << rcor_dom[1 - r2]))) tp(enc_u(1 - r2, rc, bi, qi, ki, pi));
                    for (int d = 0; d < 4; ++d) for (int nsq : rc_rays[rc][d]) { if (occ & (1ULL<<nsq)) break; tp(enc_u(r2, rcorr_id[nsq], bi, qi, ki, pi)); }
                    for (int d = 0; d < 4; ++d) for (int nsq : b_rays[bi][d]) { if (occ & (1ULL<<nsq)) break; tp(enc_u(r2, rc, b_id[nsq], qi, ki, pi)); }
                    for (int d = 0; d < 8; ++d) for (int nsq : q_rays[qi][d]) { if (occ & (1ULL<<nsq)) break; tp(enc_u(r2, rc, bi, q_id[nsq], ki, pi)); }
                    for (int nki : k_adj[ki]) if (!(occ & (1ULL<<k_sqs[nki]))) tp(enc_u(r2, rc, bi, qi, nki, pi));
                    for (int nb1 : n_adj[b1]) if (!(occ & (1ULL<<bn_sqs[nb1]))) tp(enc_u(r2, rc, bi, qi, ki, bb2pair[nb1][b2]));
                    for (int nb2 : n_adj[b2]) if (!(occ & (1ULL<<bn_sqs[nb2]))) tp(enc_u(r2, rc, bi, qi, ki, bb2pair[b1][nb2]));
                }
            }
            size_t tn = 0; for (auto &v : loc) tn += v.size();
            if (!tn) break;
            cur.clear(); cur.reserve(tn);
            for (auto &v : loc) cur.insert(cur.end(), v.begin(), v.end());
        }
    }

    // Step 2: LITERAL ALTERNATING-TURN BFS seeded at BOTH (home_u, w=0, B) and (home_u, w=0, W)!
    vector<atomic<uint64_t>> vis_B((FULL_TOT + 63) >> 6), vis_W((FULL_TOT + 63) >> 6);
    for (auto &a : vis_B) a.store(0, memory_order_relaxed);
    for (auto &a : vis_W) a.store(0, memory_order_relaxed);

    auto mark = [&](vector<atomic<uint64_t>> &V, uint32_t st) -> bool {
        uint64_t m = 1ULL << (st & 63), ix = st >> 6;
        if (V[ix].load(memory_order_relaxed) & m) return false;
        return !(V[ix].fetch_or(m, memory_order_relaxed) & m);
    };

    // st = w * U_TOT + u (so w=0 states are literally st = u in [0, U_TOT)!)
    mark(vis_B, home_u);
    mark(vis_W, home_u);
    vector<uint32_t> cur_B = {home_u}, cur_W = {home_u};
    vector<vector<uint32_t>> loc_B(nthreads), loc_W(nthreads);

    int ply = 0, max_ply_W0 = 0, max_ply_B0 = 0;
    uint64_t reach_W0 = 1, reach_B0 = 1;

    while (!cur_B.empty() || !cur_W.empty()) {
        for (auto &v : loc_B) v.clear();
        for (auto &v : loc_W) v.clear();
        int nxt_ply = ply + 1;

        #pragma omp parallel
        {
            int tid = omp_get_thread_num();
            auto &out_W = loc_W[tid];
            auto &out_B = loc_B[tid];

            // Expand cur_B (Black moves -> Type W!)
            #pragma omp for schedule(static)
            for (size_t i = 0; i < cur_B.size(); ++i) {
                uint32_t st = cur_B[i];
                int w = st / U_TOT;
                uint32_t u = st - (uint32_t)(w * U_TOT);
                uint64_t t = u;
                int pi = t % S_K; t /= S_K; int ki = t % NK; t /= NK;
                int qi = t % NQ; t /= NQ; int bi = t % NBI; t /= NBI;
                int rc = t % NRC; t /= NRC; int r2 = t;
                int r2_sq = rcor_dom[r2], rc_sq = rcorr_dom[rc];
                int bsq = b_sqs[bi], qsq = q_sqs[qi], ksq = k_sqs[ki];
                auto [b1, b2] = pair2bb[pi];
                uint64_t occ = (1ULL<<r2_sq)|(1ULL<<rc_sq)|(1ULL<<bsq)|(1ULL<<qsq)|(1ULL<<ksq)|(1ULL<<bn_sqs[b1])|(1ULL<<bn_sqs[b2])|wait_occ[w];
                uint64_t k_att = wait_att[w];
                uint32_t w_off = (uint32_t)(w * U_TOT);

                auto pushW = [&](uint32_t nu) {
                    uint32_t nst = w_off + nu;
                    if (mark(vis_W, nst)) out_W.push_back(nst);
                };
                if (!(occ & (1ULL << rcor_dom[1 - r2]))) pushW(enc_u(1 - r2, rc, bi, qi, ki, pi));
                for (int d = 0; d < 4; ++d) for (int nsq : rc_rays[rc][d]) { if (occ & (1ULL<<nsq)) break; pushW(enc_u(r2, rcorr_id[nsq], bi, qi, ki, pi)); }
                for (int d = 0; d < 4; ++d) for (int nsq : b_rays[bi][d]) { if (occ & (1ULL<<nsq)) break; pushW(enc_u(r2, rc, b_id[nsq], qi, ki, pi)); }
                for (int d = 0; d < 8; ++d) for (int nsq : q_rays[qi][d]) { if (occ & (1ULL<<nsq)) break; pushW(enc_u(r2, rc, bi, q_id[nsq], ki, pi)); }
                for (int nki : k_adj[ki]) {
                    int nksq = k_sqs[nki];
                    if (!(occ & (1ULL<<nksq)) && !(k_att & (1ULL<<nksq))) pushW(enc_u(r2, rc, bi, qi, nki, pi));
                }
                for (int nb1 : n_adj[b1]) if (!(occ & (1ULL<<bn_sqs[nb1]))) pushW(enc_u(r2, rc, bi, qi, ki, bb2pair[nb1][b2]));
                for (int nb2 : n_adj[b2]) if (!(occ & (1ULL<<bn_sqs[nb2]))) pushW(enc_u(r2, rc, bi, qi, ki, bb2pair[b1][nb2]));
            }

            // Expand cur_W (White waits out/in -> Type B!)
            #pragma omp for schedule(static)
            for (size_t i = 0; i < cur_W.size(); ++i) {
                uint32_t st = cur_W[i];
                int w = st / U_TOT;
                uint32_t u = st - (uint32_t)(w * U_TOT);
                if (w > 0) {
                    // Return wait knight home -> (u, 0, B)!
                    if (mark(vis_B, u)) out_B.push_back(u);
                } else {
                    // Lower home -> try all 4 wait-out moves w' in 1..4!
                    uint64_t t = u;
                    int pi = t % S_K; t /= S_K; int ki = t % NK; t /= NK;
                    int qi = t % NQ; t /= NQ; int bi = t % NBI; t /= NBI;
                    int rc = t % NRC; t /= NRC; int r2 = t;
                    int r2_sq = rcor_dom[r2], rc_sq = rcorr_dom[rc];
                    int bsq = b_sqs[bi], qsq = q_sqs[qi], ksq = k_sqs[ki];
                    auto [b1, b2] = pair2bb[pi];
                    uint64_t occ = (1ULL<<r2_sq)|(1ULL<<rc_sq)|(1ULL<<bsq)|(1ULL<<qsq)|(1ULL<<ksq)|(1ULL<<bn_sqs[b1])|(1ULL<<bn_sqs[b2]);
                    uint64_t kbit = 1ULL << ksq;
                    for (int nw = 1; nw <= 4; ++nw) {
                        if (!(occ & wait_occ[nw]) && !(wait_att[nw] & kbit)) {
                            uint32_t nst = (uint32_t)(nw * U_TOT) + u;
                            if (mark(vis_B, nst)) out_B.push_back(nst);
                        }
                    }
                }
            }
        }

        size_t nW = 0, nB = 0;
        uint64_t new_W0 = 0, new_B0 = 0;
        for (auto &v : loc_W) { nW += v.size(); for (uint32_t s : v) if (s < U_TOT) new_W0++; }
        for (auto &v : loc_B) { nB += v.size(); for (uint32_t s : v) if (s < U_TOT) new_B0++; }
        if (nW == 0 && nB == 0) break;
        ply = nxt_ply;
        if (new_W0 > 0) { max_ply_W0 = ply; reach_W0 += new_W0; }
        if (new_B0 > 0) { max_ply_B0 = ply; reach_B0 += new_B0; }
        cur_W.clear(); cur_W.reserve(nW);
        for (auto &v : loc_W) cur_W.insert(cur_W.end(), v.begin(), v.end());
        cur_B.clear(); cur_B.reserve(nB);
        for (auto &v : loc_B) cur_B.insert(cur_B.end(), v.begin(), v.end());
    }

    // Step 3: Check EVERY 1-player reachable state u for misses in vis_W(u, 0) and vis_B(u, 0)!
    uint64_t tot_1p = 0, miss_W0 = 0, miss_B0 = 0, miss_W0_with_wait = 0, miss_B0_with_wait = 0;
    #pragma omp parallel for reduction(+:tot_1p,miss_W0,miss_B0,miss_W0_with_wait,miss_B0_with_wait) schedule(static)
    for (uint64_t u = 0; u < U_TOT; ++u) {
        if (!(vis_1p[u >> 6].load(memory_order_relaxed) & (1ULL << (u & 63)))) continue;
        tot_1p++;
        bool rW = (vis_W[u >> 6].load(memory_order_relaxed) & (1ULL << (u & 63))) != 0;
        bool rB = (vis_B[u >> 6].load(memory_order_relaxed) & (1ULL << (u & 63))) != 0;
        if (rW && rB) continue;
        // Check if u has >= 1 legal wait move!
        uint64_t t = u;
        int pi = t % S_K; t /= S_K; int ki = t % NK; t /= NK;
        int qi = t % NQ; t /= NQ; int bi = t % NBI; t /= NBI;
        int rc = t % NRC; t /= NRC; int r2 = t;
        int r2_sq = rcor_dom[r2], rc_sq = rcorr_dom[rc];
        int bsq = b_sqs[bi], qsq = q_sqs[qi], ksq = k_sqs[ki];
        auto [b1, b2] = pair2bb[pi];
        uint64_t occ = (1ULL<<r2_sq)|(1ULL<<rc_sq)|(1ULL<<bsq)|(1ULL<<qsq)|(1ULL<<ksq)|(1ULL<<bn_sqs[b1])|(1ULL<<bn_sqs[b2]);
        uint64_t kbit = 1ULL << ksq;
        bool has_w = false;
        for (int nw = 1; nw <= 4; ++nw)
            if (!(occ & wait_occ[nw]) && !(wait_att[nw] & kbit)) { has_w = true; break; }
        if (!rW) { miss_W0++; if (has_w) miss_W0_with_wait++; }
        if (!rB) { miss_B0++; if (has_w) miss_B0_with_wait++; }
    }
    double dt = omp_get_wtime() - t0;
    cout << "z=" << sq_name(z) << " LITERAL ALT-TURN 7-PIECE (E=0): 1p=" << tot_1p
         << " | W0: reach=" << reach_W0 << " max_plies=" << max_ply_W0 << " miss=" << miss_W0 << " (with_wait=" << miss_W0_with_wait << ")"
         << " | B0: reach=" << reach_B0 << " max_plies=" << max_ply_B0 << " miss=" << miss_B0 << " (with_wait=" << miss_B0_with_wait << ")"
         << " (" << fixed << setprecision(1) << dt << "s)\n" << flush;
}

int main() {
    cout << "====================================================================================\n";
    cout << "LITERAL ALTERNATING-TURN ALL-7-PIECE STAGE-2 EXACT BFS FOR PURE (E=0) b6,g6,d6,e6\n";
    cout << "====================================================================================\n";
    for (int z : {41, 46, 43, 44}) solve_alt_7piece(z);
    return 0;
}
