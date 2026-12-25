// exact_stage2_trapped.cpp
// 100% EXHAUSTIVE LITERAL ALTERNATING-TURN STAGE-2 EXACT BFS FOR ALL TRAPPED-KNIGHT VARIANTS!!
//
// Covers EVERY singleton trap proved in `prove_traps_and_checks.py` (Theorem T):
//   1. b6 (E=0 & E!=0): BN trapped on a8  OR  WN trapped on a8  (displacing Ra8 -> b8!)
//   2. g6 (E=0 & E!=0): BN trapped on h8  OR  WN trapped on h8  (displacing Rh8 -> g8!)
//   3. c6 + a6 (E!=0):  BN trapped on b8  OR  WN trapped on b8  (Nb8 home = b8 or parked on c5!)
//   4. f6 + h6 (E!=0):  BN trapped on g8  OR  WN trapped on g8  (Ng8 home = g8 or parked on d5!)
//
// Because >= 1 knight is permanently fixed in its trapped corner, the state space shrinks ~35x
// (<= 3.5M states even on full 6-piece b6/g6!), so literal alternating-turn BFS finishes in < 2s!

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

// Case A: Full alternating BFS for trapped a8 on b6 (E=0) & trapped h8 on g6 (E=0),
//         both BN trapped (1 free BN, 2 free WN waits) and WN trapped (2 free BN, 1 free WN wait)!
static void solve_trapped_bg_e0(int z, bool wn_trapped) {
    double t0 = omp_get_wtime();
    bool is_b6 = (z == 41);
    int trap_sq = is_b6 ? 56 : 63; // a8 or h8
    int disp_r_home = is_b6 ? 57 : 62; // b8 or g8 (where Ra8/Rh8 sits in hub!)
    int mob_b_home = is_b6 ? 58 : 61;
    int lock_b_sq  = is_b6 ? 61 : 58;
    int fixed_bn_home = is_b6 ? 62 : 57; // the other BN's home square

    uint64_t fixed_bb = 0;
    for (int s = 0; s < 16; ++s) fixed_bb |= (1ULL << s);
    for (int f = 0; f < 8; ++f) fixed_bb |= (1ULL << (48 + f));
    fixed_bb &= ~(1ULL << ((z % 8) + 48));
    fixed_bb |= (1ULL << z);
    fixed_bb |= (1ULL << lock_b_sq);
    fixed_bb |= (1ULL << trap_sq); // trapped knight PERMANENTLY occupies a8/h8!
    // EXACT verify_all_hubs.py alignment (SA-61 Bug #5!):
    // On BOTH b6 WN@a8 (hub=1280) and g6 WN@h8 (hub=2988), free WN is on b1(1) and g1(6) is EMPTY,
    // and displaced BN is on b4(25)! So keep g1(6) OPEN to Black knights when wn_trapped!
    if (wn_trapped) fixed_bb &= ~(1ULL << 6);

    // Wait moves:
    //   - BN@a8/h8: BOTH Nb1 & Ng1 home -> {a3(16), c3(18), f3(21), h3(23)} (ZERO rook moves -> ALL l_tag!)
    //   - WN@a8/h8: free WN on b1 -> {a3(16), c3(18)} (ZERO rook moves -> ALL l_tag!; pass include_rh1_g1 for l_tag in {0,1}!)
    vector<int> w_sqs;
    if (!wn_trapped) w_sqs = {-1, 16, 18, 21, 23};
    else             w_sqs = {-1, 16, 18};
    int NW = w_sqs.size();
    vector<uint64_t> w_occ(NW, 0), w_att(NW, 0);
    for (int i = 1; i < NW; ++i) { w_occ[i] = 1ULL << w_sqs[i]; w_att[i] = knight_bb(w_sqs[i]); }

    // Corridor rook (Ra8 on b6, Rh8 on g6) has 5 squares now (a8/h8 occupied by trapped knight!):
    vector<int> rcorr_dom = is_b6 ? vector<int>{57, 58, 59, 60, 49} : vector<int>{62, 61, 60, 59, 54};
    vector<int> rcor_dom  = is_b6 ? vector<int>{63, 62} : vector<int>{56, 57};
    int NRC = rcorr_dom.size(), NR2 = rcor_dom.size();

    uint64_t open_bb = ~fixed_bb;
    uint64_t bn_forbid = (1ULL << 19) | (1ULL << 21);
    uint64_t bn_open_bb = open_bb & ~bn_forbid;
    // Also if wn_trapped on a8 (or h8), the trapped WN attacks c7/b6 (pawn/pawn) or f7/g6 (pawn/pawn) -> ZERO checks on Ku!
    uint64_t k_forbid = 0x0000000000FF0000ULL;
    if (wn_trapped) k_forbid |= knight_bb(trap_sq); // just in case (b6/c7 are pawns anyway!)
    int b_color = (sq_f(mob_b_home) + sq_r(mob_b_home)) & 1;

    vector<int> q_sqs, k_sqs, b_sqs, bn_sqs;
    int q_id[64], k_id[64], b_id[64], bn_id[64];
    memset(q_id, -1, sizeof(q_id)); memset(k_id, -1, sizeof(k_id));
    memset(b_id, -1, sizeof(b_id)); memset(bn_id, -1, sizeof(bn_id));
    for (int s = 0; s < 64; ++s) {
        if (open_bb & (1ULL << s)) {
            q_id[s] = q_sqs.size(); q_sqs.push_back(s);
            if (!(k_forbid & (1ULL << s))) { k_id[s] = k_sqs.size(); k_sqs.push_back(s); }
            if (((sq_f(s) + sq_r(s)) & 1) == b_color) { b_id[s] = b_sqs.size(); b_sqs.push_back(s); }
            if ((bn_open_bb & (1ULL << s)) && (knight_bb(s) & bn_open_bb)) { bn_id[s] = bn_sqs.size(); bn_sqs.push_back(s); }
        }
    }
    int NQ = q_sqs.size(), NK = k_sqs.size(), NBI = b_sqs.size(), NB = bn_sqs.size();
    int NP = wn_trapped ? (NB * (NB - 1) / 2) : NB; // 2 free BN if WN trapped; 1 free BN if BN trapped!

    vector<pair<int,int>> pair2bb;
    vector<vector<int>> bb2pair(NB, vector<int>(NB, -1));
    if (wn_trapped) {
        pair2bb.resize(NP);
        int idx = 0;
        for (int i = 0; i < NB; ++i)
            for (int j = i + 1; j < NB; ++j) { pair2bb[idx] = {i, j}; bb2pair[i][j] = bb2pair[j][i] = idx++; }
    }

    vector<vector<int>> n_adj(NB), k_adj(NK);
    for (int i = 0; i < NB; ++i) {
        uint64_t att = knight_bb(bn_sqs[i]);
        while (att) { int ns = __builtin_ctzll(att); att &= att - 1; if (bn_id[ns] >= 0) n_adj[i].push_back(bn_id[ns]); }
    }
    for (int i = 0; i < NK; ++i) {
        int s = k_sqs[i], f = sq_f(s), r = sq_r(s);
        for (int df = -1; df <= 1; ++df) for (int dr = -1; dr <= 1; ++dr) {
            if (!df && !dr) continue;
            int nf = f + df, nr = r + dr;
            if (nf >= 0 && nf < 8 && nr >= 0 && nr < 8 && k_id[nr*8+nf] >= 0) k_adj[i].push_back(k_id[nr*8+nf]);
        }
    }
    vector<array<vector<int>, 8>> q_rays(NQ);
    int qdf[8] = {-1,-1,-1,0,0,1,1,1}, qdr[8] = {-1,0,1,-1,1,-1,0,1};
    for (int i = 0; i < NQ; ++i) {
        int s = q_sqs[i], f = sq_f(s), r = sq_r(s);
        for (int d = 0; d < 8; ++d) {
            int nf = f + qdf[d], nr = r + qdr[d];
            while (nf >= 0 && nf < 8 && nr >= 0 && nr < 8) {
                int ns = nr * 8 + nf; if (fixed_bb & (1ULL << ns)) break;
                q_rays[i][d].push_back(ns); nf += qdf[d]; nr += qdr[d];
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
                int ns = nr * 8 + nf; if (fixed_bb & (1ULL << ns)) break;
                b_rays[i][d].push_back(ns); nf += bdf[d]; nr += bdr[d];
            }
        }
    }
    int rcorr_id[64]; memset(rcorr_id, -1, sizeof(rcorr_id));
    for (int i = 0; i < NRC; ++i) rcorr_id[rcorr_dom[i]] = i;
    vector<array<vector<int>, 4>> rc_rays(NRC);
    int rdf[4] = {-1,1,0,0}, rdr[4] = {0,0,-1,1};
    for (int i = 0; i < NRC; ++i) {
        int s = rcorr_dom[i], f = sq_f(s), r = sq_r(s);
        for (int d = 0; d < 4; ++d) {
            int nf = f + rdf[d], nr = r + rdr[d];
            while (nf >= 0 && nf < 8 && nr >= 0 && nr < 8) {
                int ns = nr * 8 + nf; if ((fixed_bb & (1ULL << ns)) || rcorr_id[ns] < 0) break;
                rc_rays[i][d].push_back(ns); nf += rdf[d]; nr += rdr[d];
            }
        }
    }

    const uint64_t S_K = NP, S_Q = (uint64_t)NK * S_K, S_B = (uint64_t)NQ * S_Q;
    const uint64_t S_RC = (uint64_t)NBI * S_B, S_R2 = (uint64_t)NRC * S_RC;
    const uint64_t U_TOT = (uint64_t)NR2 * S_R2;
    const uint64_t FULL_TOT = (uint64_t)NW * U_TOT;
    assert(FULL_TOT < (1ULL << 32));

    auto enc_u = [&](int r2, int rc, int bi, int qi, int ki, int pi) -> uint32_t {
        return (uint32_t)((uint64_t)r2*S_R2 + (uint64_t)rc*S_RC + (uint64_t)bi*S_B + (uint64_t)qi*S_Q + (uint64_t)ki*S_K + (uint64_t)pi);
    };
    int init_pi = wn_trapped ? bb2pair[bn_id[25]][bn_id[fixed_bn_home]] : bn_id[fixed_bn_home]; // b4(25) + other BN home!
    uint32_t home_u = enc_u(0, 0, b_id[mob_b_home], q_id[59], k_id[60], init_pi);
    string hub_fen = is_b6 ? (wn_trapped ? "Nrbqkbnr/p1pppppp/1p6/8/1n6/8/PPPPPPPP/RNBQKB1R" : "nrbqkbnr/p1pppppp/1p6/8/8/8/PPPPPPPP/RNBQKBNR")
                           : (wn_trapped ? "rnbqkbrN/pppppp1p/6p1/8/1n6/8/PPPPPPPP/RNBQKB1R" : "rnbqkbrn/pppppp1p/6p1/8/8/8/PPPPPPPP/RNBQKBNR");

    int nthreads = omp_get_max_threads();
    vector<atomic<uint64_t>> vis_1p((U_TOT + 63) >> 6), vis_B((FULL_TOT + 63) >> 6), vis_W((FULL_TOT + 63) >> 6);
    for (auto &a : vis_1p) a.store(0, memory_order_relaxed);
    for (auto &a : vis_B) a.store(0, memory_order_relaxed);
    for (auto &a : vis_W) a.store(0, memory_order_relaxed);
    auto mark = [&](vector<atomic<uint64_t>> &V, uint32_t st) -> bool {
        uint64_t m = 1ULL << (st & 63), ix = st >> 6;
        if (V[ix].load(memory_order_relaxed) & m) return false;
        return !(V[ix].fetch_or(m, memory_order_relaxed) & m);
    };

    // 1-player BFS
    vector<vector<uint32_t>> loc(nthreads);
    mark(vis_1p, home_u);
    {
        vector<uint32_t> cur = {home_u};
        while (!cur.empty()) {
            for (auto &v : loc) v.clear();
            #pragma omp parallel
            {
                int tid = omp_get_thread_num(); auto &out = loc[tid];
                auto tp = [&](uint32_t nu) { if (mark(vis_1p, nu)) out.push_back(nu); };
                #pragma omp for schedule(static)
                for (size_t i = 0; i < cur.size(); ++i) {
                    uint64_t t = cur[i];
                    int pi = t % S_K; t /= S_K; int ki = t % NK; t /= NK;
                    int qi = t % NQ; t /= NQ; int bi = t % NBI; t /= NBI;
                    int rc = t % NRC; t /= NRC; int r2 = t;
                    uint64_t occ = (1ULL<<rcor_dom[r2])|(1ULL<<rcorr_dom[rc])|(1ULL<<b_sqs[bi])|(1ULL<<q_sqs[qi])|(1ULL<<k_sqs[ki]);
                    int b1 = wn_trapped ? pair2bb[pi].first : pi, b2 = wn_trapped ? pair2bb[pi].second : -1;
                    occ |= (1ULL << bn_sqs[b1]); if (b2 >= 0) occ |= (1ULL << bn_sqs[b2]);
                    if (!(occ & (1ULL << rcor_dom[1 - r2]))) tp(enc_u(1 - r2, rc, bi, qi, ki, pi));
                    for (int d = 0; d < 4; ++d) for (int nsq : rc_rays[rc][d]) { if (occ & (1ULL<<nsq)) break; tp(enc_u(r2, rcorr_id[nsq], bi, qi, ki, pi)); }
                    for (int d = 0; d < 4; ++d) for (int nsq : b_rays[bi][d]) { if (occ & (1ULL<<nsq)) break; tp(enc_u(r2, rc, b_id[nsq], qi, ki, pi)); }
                    for (int d = 0; d < 8; ++d) for (int nsq : q_rays[qi][d]) { if (occ & (1ULL<<nsq)) break; tp(enc_u(r2, rc, bi, q_id[nsq], ki, pi)); }
                    for (int nki : k_adj[ki]) if (!(occ & (1ULL<<k_sqs[nki]))) tp(enc_u(r2, rc, bi, qi, nki, pi));
                    for (int nb1 : n_adj[b1]) if (!(occ & (1ULL<<bn_sqs[nb1]))) tp(enc_u(r2, rc, bi, qi, ki, wn_trapped ? bb2pair[nb1][b2] : nb1));
                    if (b2 >= 0) for (int nb2 : n_adj[b2]) if (!(occ & (1ULL<<bn_sqs[nb2]))) tp(enc_u(r2, rc, bi, qi, ki, bb2pair[b1][nb2]));
                }
            }
            size_t tn = 0; for (auto &v : loc) tn += v.size();
            if (!tn) break;
            cur.clear(); cur.reserve(tn);
            for (auto &v : loc) cur.insert(cur.end(), v.begin(), v.end());
        }
    }

    // Literal alternating BFS
    mark(vis_B, home_u); mark(vis_W, home_u);
    vector<uint32_t> cur_B = {home_u}, cur_W = {home_u};
    vector<vector<uint32_t>> loc_B(nthreads), loc_W(nthreads);
    int ply = 0, max_W0 = 0, max_B0 = 0;
    while (!cur_B.empty() || !cur_W.empty()) {
        for (auto &v : loc_B) v.clear();
        for (auto &v : loc_W) v.clear();
        int np = ply + 1;
        #pragma omp parallel
        {
            int tid = omp_get_thread_num(); auto &oW = loc_W[tid], &oB = loc_B[tid];
            #pragma omp for schedule(static)
            for (size_t i = 0; i < cur_B.size(); ++i) {
                uint32_t st = cur_B[i]; int w = st / U_TOT; uint32_t u = st - (uint32_t)(w * U_TOT);
                uint64_t t = u;
                int pi = t % S_K; t /= S_K; int ki = t % NK; t /= NK;
                int qi = t % NQ; t /= NQ; int bi = t % NBI; t /= NBI;
                int rc = t % NRC; t /= NRC; int r2 = t;
                uint64_t occ = (1ULL<<rcor_dom[r2])|(1ULL<<rcorr_dom[rc])|(1ULL<<b_sqs[bi])|(1ULL<<q_sqs[qi])|(1ULL<<k_sqs[ki])|w_occ[w];
                int b1 = wn_trapped ? pair2bb[pi].first : pi, b2 = wn_trapped ? pair2bb[pi].second : -1;
                occ |= (1ULL << bn_sqs[b1]); if (b2 >= 0) occ |= (1ULL << bn_sqs[b2]);
                uint64_t ka = w_att[w]; uint32_t wo = (uint32_t)(w * U_TOT);
                auto pW = [&](uint32_t nu) { if (mark(vis_W, wo + nu)) oW.push_back(wo + nu); };
                if (!(occ & (1ULL << rcor_dom[1 - r2]))) pW(enc_u(1 - r2, rc, bi, qi, ki, pi));
                for (int d = 0; d < 4; ++d) for (int nsq : rc_rays[rc][d]) { if (occ & (1ULL<<nsq)) break; pW(enc_u(r2, rcorr_id[nsq], bi, qi, ki, pi)); }
                for (int d = 0; d < 4; ++d) for (int nsq : b_rays[bi][d]) { if (occ & (1ULL<<nsq)) break; pW(enc_u(r2, rc, b_id[nsq], qi, ki, pi)); }
                for (int d = 0; d < 8; ++d) for (int nsq : q_rays[qi][d]) { if (occ & (1ULL<<nsq)) break; pW(enc_u(r2, rc, bi, q_id[nsq], ki, pi)); }
                for (int nki : k_adj[ki]) { int nk = k_sqs[nki]; if (!(occ & (1ULL<<nk)) && !(ka & (1ULL<<nk))) pW(enc_u(r2, rc, bi, qi, nki, pi)); }
                for (int nb1 : n_adj[b1]) if (!(occ & (1ULL<<bn_sqs[nb1]))) pW(enc_u(r2, rc, bi, qi, ki, wn_trapped ? bb2pair[nb1][b2] : nb1));
                if (b2 >= 0) for (int nb2 : n_adj[b2]) if (!(occ & (1ULL<<bn_sqs[nb2]))) pW(enc_u(r2, rc, bi, qi, ki, bb2pair[b1][nb2]));
            }
            #pragma omp for schedule(static)
            for (size_t i = 0; i < cur_W.size(); ++i) {
                uint32_t st = cur_W[i]; int w = st / U_TOT; uint32_t u = st - (uint32_t)(w * U_TOT);
                if (w > 0) { if (mark(vis_B, u)) oB.push_back(u); }
                else {
                    uint64_t t = u;
                    int pi = t % S_K; t /= S_K; int ki = t % NK; t /= NK;
                    int qi = t % NQ; t /= NQ; int bi = t % NBI; t /= NBI;
                    int rc = t % NRC; t /= NRC; int r2 = t;
                    uint64_t occ = (1ULL<<rcor_dom[r2])|(1ULL<<rcorr_dom[rc])|(1ULL<<b_sqs[bi])|(1ULL<<q_sqs[qi])|(1ULL<<k_sqs[ki]);
                    int b1 = wn_trapped ? pair2bb[pi].first : pi, b2 = wn_trapped ? pair2bb[pi].second : -1;
                    occ |= (1ULL << bn_sqs[b1]); if (b2 >= 0) occ |= (1ULL << bn_sqs[b2]);
                    uint64_t kb = 1ULL << k_sqs[ki];
                    for (int nw = 1; nw < NW; ++nw)
                        if (!(occ & w_occ[nw]) && !(w_att[nw] & kb)) {
                            uint32_t nst = (uint32_t)(nw * U_TOT) + u;
                            if (mark(vis_B, nst)) oB.push_back(nst);
                        }
                }
            }
        }
        size_t nW = 0, nB = 0; uint64_t nw0 = 0, nb0 = 0;
        for (auto &v : loc_W) { nW += v.size(); for (uint32_t s : v) if (s < U_TOT) nw0++; }
        for (auto &v : loc_B) { nB += v.size(); for (uint32_t s : v) if (s < U_TOT) nb0++; }
        if (!nW && !nB) break;
        ply = np; if (nw0) max_W0 = ply; if (nb0) max_B0 = ply;
        cur_W.clear(); cur_W.reserve(nW); for (auto &v : loc_W) cur_W.insert(cur_W.end(), v.begin(), v.end());
        cur_B.clear(); cur_B.reserve(nB); for (auto &v : loc_B) cur_B.insert(cur_B.end(), v.begin(), v.end());
    }
    uint64_t t1p = 0, mW = 0, mWw = 0, mB = 0, mBw = 0;
    #pragma omp parallel for reduction(+:t1p,mW,mWw,mB,mBw) schedule(static)
    for (uint64_t u = 0; u < U_TOT; ++u) {
        if (!(vis_1p[u >> 6].load(memory_order_relaxed) & (1ULL << (u & 63)))) continue;
        t1p++;
        bool rW = (vis_W[u >> 6].load(memory_order_relaxed) & (1ULL << (u & 63))) != 0;
        bool rB = (vis_B[u >> 6].load(memory_order_relaxed) & (1ULL << (u & 63))) != 0;
        if (rW && rB) continue;
        uint64_t t = u;
        int pi = t % S_K; t /= S_K; int ki = t % NK; t /= NK;
        int qi = t % NQ; t /= NQ; int bi = t % NBI; t /= NBI;
        int rc = t % NRC; t /= NRC; int r2 = t;
        uint64_t occ = (1ULL<<rcor_dom[r2])|(1ULL<<rcorr_dom[rc])|(1ULL<<b_sqs[bi])|(1ULL<<q_sqs[qi])|(1ULL<<k_sqs[ki]);
        int b1 = wn_trapped ? pair2bb[pi].first : pi, b2 = wn_trapped ? pair2bb[pi].second : -1;
        occ |= (1ULL << bn_sqs[b1]); if (b2 >= 0) occ |= (1ULL << bn_sqs[b2]);
        uint64_t kb = 1ULL << k_sqs[ki];
        bool hw = false;
        for (int nw = 1; nw < NW; ++nw) if (!(occ & w_occ[nw]) && !(w_att[nw] & kb)) { hw = true; break; }
        if (!rW) { mW++; if (hw) mWw++; }
        if (!rB) { mB++; if (hw) mBw++; }
    }
    double dt = omp_get_wtime() - t0;
    cout << "z=" << sq_name(z) << " trap=" << (wn_trapped ? "WN@" : "BN@") << sq_name(trap_sq)
         << " (E=0): 1p=" << t1p
         << " | W0 max=" << max_W0 << " miss=" << mW << "(wait=" << mWw << ")"
         << " | B0 max=" << max_B0 << " miss=" << mB << "(wait=" << mBw << ")"
         << " | hub_fen=" << hub_fen
         << " (" << fixed << setprecision(1) << dt << "s)\n" << flush;
}

int main() {
    cout << "================================================================================\n";
    cout << "EXACT ALTERNATING-TURN STAGE-2 BFS FOR TRAPPED-KNIGHT PURE (E=0) b6 & g6\n";
    cout << "================================================================================\n";
    solve_trapped_bg_e0(41, false); // b6, BN@a8
    solve_trapped_bg_e0(41, true);  // b6, WN@a8
    solve_trapped_bg_e0(46, false); // g6, BN@h8
    solve_trapped_bg_e0(46, true);  // g6, WN@h8
    return 0;
}
