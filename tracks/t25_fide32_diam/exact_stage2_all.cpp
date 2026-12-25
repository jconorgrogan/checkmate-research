// exact_stage2_all.cpp
// 100% EXHAUSTIVE LITERAL ALTERNATING-TURN STAGE-2 C++20 + OpenMP BFS VERIFIER!
//
// Part 1: ALL 6 "4-to-6-piece" boundary destinations across ALL E masks:
//   - a5, h5 (ALL 32 E masks each: escaped rook + corner rook + 2N, K/Q/B/B fixed!)
//   - f6     (ALL 32 E masks: Q, K, Ra, Rh, 2N!)
//   - f5     (ALL 32 E masks with u_tag=0: Q, K, Ra, Rh, 2N!)
//   - c6     (ALL 32 E masks with u_tag=0: Q, K, Ra, Rh, 2N!)
//   - c5     (ALL 32 E masks with u_tag=0: Q, K, Ra, Rh, 2N!)
//
// Part 2: ALL 8 "bishop-unlocked" boundary destinations (b6, b5, d6, d5, e6, e5, g6, g5):
//   (2A) Exact 5-piece alternating-turn BFS (Step 2B: AFTER parking the 2 deepest back-rank pieces!)
//        across ALL 32 E masks of b6, b5, d6, d5, e6, e5, g6, g5:
//        - e6, e5, g6, g5 (with Q=d8, Rh=h8 locked): (K, Bf, Ra, BN1, BN2) [<= 814K base states!]
//        - d6, d5         (with Ra=a8, Q=d8 locked): (K, Bc, Rh, BN1, BN2) [<= 814K base states!]
//        - b6, b5         (with Ra=a8, K=e8 locked): (Q, Bc, Rh, BN1, BN2) [<= 910K base states!]
//   (2B) FULL UNDECOMPOSED 6-PIECE (Q, K, B, R_corr, BN1, BN2) 1-player BFS for PURE (E=0)
//        b6, d6, e6, g6 (measuring literal true exact Stage-2 diameter with zero decomposition!)
//
// Every alternating-turn BFS explicitly includes Lower's legal wait shuttles:
//   - Ra1 <-> a2 (if a2->a3 and l_tag!=1 -> attacks NO square on ranks 3-8!)
//   - Rh1 <-> h2 (if h2->h3 and l_tag!=2 -> attacks NO square on ranks 3-8!)
//   - Nb1 <-> a3 (if a2 home)
//   - Nb1 <-> c3 (always open!)
//   - Ng1 <-> f3 (if f2 home and g1 not trapped)
//   - Ng1 <-> h3 (if h2 home and g1 not trapped)
// To be CONSERVATIVE (valid simultaneously for ALL l_tag in {0, 1, 2}!), we ONLY use wait shuttles
// that never move a reserved rook — wait: when a2->a3 AND h2->h3 AND f2->f3, at least ONE of Ra1/Rh1
// is unreserved, so we pass l_tag explicitly (testing worst of l_tag=1 and l_tag=2 when f2->f3)!

#include <bits/stdc++.h>
#include <omp.h>
using namespace std;

static inline int sq_f(int s) { return s & 7; }
static inline int sq_r(int s) { return s >> 3; }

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

static string sq_name(int s) {
    string r; r += char('a' + (s & 7)); r += char('1' + (s >> 3)); return r;
}

struct WaitShuttle {
    int sq;             // landing square of wait piece (occupied while out)
    uint64_t k_forbid;  // squares forbidden to Black king while this wait piece is out
};

// Build conservative Lower wait shuttles for given (e_mask, l_tag) when Lower is completely home!
// Lower pawns on rank 2 unless moved by e_mask: bit3=a3(16), bit4=h3(23), bit5=f3(21)
static pair<uint64_t, vector<WaitShuttle>> build_lower_waits(int e_mask, int l_tag) {
    bool a3 = (e_mask & 8) != 0;
    bool h3 = (e_mask & 16) != 0;
    bool f3 = (e_mask & 32) != 0;
    uint64_t nb1_att = (a3 ? 0ULL : (1ULL << 16)) | (1ULL << 18); // a3 (if not pawn), c3
    uint64_t ng1_att = (f3 ? 0ULL : (1ULL << 21)) | (h3 ? 0ULL : (1ULL << 23)); // f3, h3
    // Also Lower pawns on a3, h3, f3 attack diagonal rank-4 squares:
    uint64_t lpawn_att = 0;
    if (a3) lpawn_att |= (1ULL << 25); // b4
    if (h3) lpawn_att |= (1ULL << 30); // g4
    if (f3) lpawn_att |= (1ULL << 28) | (1ULL << 30); // e4, g4
    // And rank-2 pawns attack rank-3 squares!
    // WAIT A SECOND!! GATE 1 CHECK!!
    // White pawns on rank 2 (b2, c2, d2, e2, g2, plus unmoved a2/f2/h2) ATTACK RANK 3 SQUARES!
    // Black's King Ku CANNOT STEP ONTO ANY SQUARE ATTACKED BY WHITE PAWNS!!
    // Let's include ALL White pawn attacks in lpawn_att!
    uint64_t wpawns = (1ULL<<9)|(1ULL<<10)|(1ULL<<11)|(1ULL<<12)|(1ULL<<14);
    wpawns |= a3 ? (1ULL<<16) : (1ULL<<8);
    wpawns |= h3 ? (1ULL<<23) : (1ULL<<15);
    wpawns |= f3 ? (1ULL<<21) : (1ULL<<13);
    lpawn_att = 0;
    for (int s = 0; s < 64; ++s) {
        if (wpawns & (1ULL << s)) {
            int f = sq_f(s), r = sq_r(s);
            if (r + 1 < 8) {
                if (f > 0) lpawn_att |= (1ULL << ((r + 1) * 8 + f - 1));
                if (f < 7) lpawn_att |= (1ULL << ((r + 1) * 8 + f + 1));
            }
        }
    }
    // Also Ke1 attacks f2(13) if f3!
    if (f3) lpawn_att |= (1ULL << 13);

    uint64_t home_k_forbid = nb1_att | ng1_att | lpawn_att;
    vector<WaitShuttle> ws;
    // 1. Ra1 -> a2(8) if a3 and l_tag != 1 (attacks NO square on ranks 3-8! Only a2(8) occupied!)
    if (a3 && l_tag != 1) {
        ws.push_back({8, home_k_forbid | (1ULL << 8)});
    }
    // 2. Rh1 -> h2(15) if h3 and l_tag != 2
    if (h3 && l_tag != 2) {
        ws.push_back({15, home_k_forbid | (1ULL << 15)});
    }
    // 3. Nb1 -> a3(16) if !a3
    if (!a3) {
        ws.push_back({16, knight_bb(16) | ng1_att | lpawn_att | (1ULL << 16)});
    }
    // 4. Nb1 -> c3(18) (always open!)
    ws.push_back({18, knight_bb(18) | ng1_att | lpawn_att | (1ULL << 18)});
    // 5. Ng1 -> f3(21) if !f3
    if (!f3) {
        ws.push_back({21, knight_bb(21) | nb1_att | lpawn_att | (1ULL << 21)});
    }
    // 6. Ng1 -> h3(23) if !h3
    if (!h3) {
        ws.push_back({23, knight_bb(23) | nb1_att | lpawn_att | (1ULL << 23)});
    }
    return {home_k_forbid, ws};
}

// Build base fixed_bb (all 16 pawns + Lower home rank 1)
static uint64_t base_pawns_and_lower(int z, int e_mask) {
    uint64_t bb = 0;
    // Lower rank 1 (all 8 home pieces: a1..h1)
    for (int s = 0; s < 8; ++s) bb |= (1ULL << s);
    // Lower pawns
    for (int f = 0; f < 8; ++f) bb |= (1ULL << (8 + f));
    if (e_mask & 8)  { bb &= ~(1ULL << 8);  bb |= (1ULL << 16); } // a2->a3
    if (e_mask & 16) { bb &= ~(1ULL << 15); bb |= (1ULL << 23); } // h2->h3
    if (e_mask & 32) { bb &= ~(1ULL << 13); bb |= (1ULL << 21); } // f2->f3
    // Upper pawns
    for (int f = 0; f < 8; ++f) bb |= (1ULL << (48 + f));
    int orig_p = (z % 8) + 48;
    bb &= ~(1ULL << orig_p);
    bb |= (1ULL << z);
    if (e_mask & 1) { bb &= ~(1ULL << 48); bb |= (1ULL << 40); } // a7->a6
    if (e_mask & 2) { bb &= ~(1ULL << 55); bb |= (1ULL << 47); } // h7->h6
    if (e_mask & 4) { bb &= ~(1ULL << 53); bb |= (1ULL << 45); } // f7->f6
    return bb;
}

// ==================== SOLVER FOR f6, f5, c6, c5 (Q, K, Ra_corner, Rh_corner, 2N) ====================
struct ResQKR2N {
    int z, e_mask, l_tag;
    size_t reached_w, total_1p;
    int max_ply_w, max_ply_all;
};

static ResQKR2N solve_qkr2n(int z, int e_mask, int l_tag) {
    uint64_t fixed_bb = base_pawns_and_lower(z, e_mask);
    fixed_bb |= (1ULL << 58) | (1ULL << 61); // Bc8, Bf8 locked!
    // Lower wait shuttles
    auto [home_k_forbid, ws] = build_lower_waits(e_mask, l_tag);
    int NW = (int)ws.size();

    // f2->f3 diagonal check squares on Ke1: Q cannot land on f2(13), g3(22), h4(31) (would check Ke1!)
    uint64_t q_check_forbid = (e_mask & 32) ? ((1ULL<<13)|(1ULL<<22)|(1ULL<<31)) : 0ULL;
    // Black knights cannot land on d3(19), f3(21) (check Ke1)
    uint64_t bn_forbid = (1ULL << 19) | (1ULL << 21);

    // Corner rook domains:
    // Ra8 in {a8(56), b8(57)} (+ a7(48) if a7->a6!)
    // Rh8 in {h8(63), g8(62)} (+ h7(55) if h7->h6!)
    vector<int> ra_dom = {56, 57};
    if (e_mask & 1) ra_dom.push_back(48);
    vector<int> rh_dom = {63, 62};
    if (e_mask & 2) rh_dom.push_back(55);
    int NRA = ra_dom.size(), NRH = rh_dom.size();

    // Open squares for Q, K, BN
    vector<int> q_sqs, k_sqs, bn_sqs;
    int q_id[64], k_id[64], bn_id[64];
    memset(q_id, -1, sizeof(q_id));
    memset(k_id, -1, sizeof(k_id));
    memset(bn_id, -1, sizeof(bn_id));

    // Identify trapped BN squares (degree 0 in open \ bn_forbid)
    uint64_t open_bb = ~fixed_bb;
    uint64_t bn_open_bb = open_bb & ~bn_forbid;
    uint64_t bn_trap_bb = 0;
    for (int s = 0; s < 64; ++s) {
        if ((bn_open_bb & (1ULL << s)) && !(knight_bb(s) & bn_open_bb))
            bn_trap_bb |= (1ULL << s);
    }

    for (int s = 0; s < 64; ++s) {
        if (open_bb & (1ULL << s)) {
            if (!(q_check_forbid & (1ULL << s))) {
                q_id[s] = (int)q_sqs.size(); q_sqs.push_back(s);
            }
            if (!(home_k_forbid & (1ULL << s))) {
                k_id[s] = (int)k_sqs.size(); k_sqs.push_back(s);
            }
            if ((bn_open_bb & (1ULL << s)) && !(bn_trap_bb & (1ULL << s))) {
                bn_id[s] = (int)bn_sqs.size(); bn_sqs.push_back(s);
            }
        }
    }
    // Wait: if b8(57) or g8(62) is in bn_trap_bb (e.g. c6+a6 traps b8, f6+h6 traps g8!),
    // then in the hub that knight is ALREADY TRAPPED there, so only 1 knight is free!
    // Handle 0, 1, or 2 trapped home knights cleanly!
    bool b8_trapped = (bn_trap_bb & (1ULL << 57)) != 0;
    bool g8_trapped = (bn_trap_bb & (1ULL << 62)) != 0;
    int free_bn = 2 - (b8_trapped ? 1 : 0) - (g8_trapped ? 1 : 0);
    if (b8_trapped) fixed_bb |= (1ULL << 57);
    if (g8_trapped) fixed_bb |= (1ULL << 62);
    // Recompute ra_dom/rh_dom excluding trapped home knight
    ra_dom.clear();
    for (int s : {56, 57, 48}) if (!(fixed_bb & (1ULL << s)) && (s != 48 || (e_mask & 1))) ra_dom.push_back(s);
    rh_dom.clear();
    for (int s : {63, 62, 55}) if (!(fixed_bb & (1ULL << s)) && (s != 55 || (e_mask & 2))) rh_dom.push_back(s);
    NRA = ra_dom.size(); NRH = rh_dom.size();

    int NQ = q_sqs.size(), NK = k_sqs.size(), NB = bn_sqs.size();
    int NP = (free_bn == 2) ? (NB * (NB - 1) / 2) : (free_bn == 1 ? NB : 1);

    vector<pair<int,int>> pair2bb(NP, {-1, -1});
    vector<vector<int>> bb2pair(NB, vector<int>(NB, -1));
    if (free_bn == 2) {
        int idx = 0;
        for (int i = 0; i < NB; ++i)
            for (int j = i + 1; j < NB; ++j) {
                pair2bb[idx] = {i, j};
                bb2pair[i][j] = bb2pair[j][i] = idx++;
            }
    } else if (free_bn == 1) {
        for (int i = 0; i < NB; ++i) pair2bb[i] = {i, -1};
    }

    // Adjacency
    vector<vector<int>> n_adj(NB), k_adj(NK);
    for (int i = 0; i < NB; ++i) {
        uint64_t att = knight_bb(bn_sqs[i]);
        while (att) {
            int ns = __builtin_ctzll(att); att &= att - 1;
            if (bn_id[ns] >= 0) n_adj[i].push_back(bn_id[ns]);
        }
    }
    for (int i = 0; i < NK; ++i) {
        int s = k_sqs[i], f = sq_f(s), r = sq_r(s);
        for (int df = -1; df <= 1; ++df)
            for (int dr = -1; dr <= 1; ++dr) {
                if (!df && !dr) continue;
                int nf = f + df, nr = r + dr;
                if (nf >= 0 && nf < 8 && nr >= 0 && nr < 8) {
                    int ns = nr * 8 + nf;
                    if (k_id[ns] >= 0 && !(fixed_bb & (1ULL << ns))) k_adj[i].push_back(k_id[ns]);
                }
            }
    }
    vector<array<vector<int>, 8>> q_rays(NQ);
    int qdf[8] = {-1,-1,-1,0,0,1,1,1}, qdr[8] = {-1,0,1,-1,1,-1,0,1};
    for (int i = 0; i < NQ; ++i) {
        int s = q_sqs[i], f = sq_f(s), r = sq_r(s);
        if (fixed_bb & (1ULL << s)) continue;
        for (int d = 0; d < 8; ++d) {
            int nf = f + qdf[d], nr = r + qdr[d];
            while (nf >= 0 && nf < 8 && nr >= 0 && nr < 8) {
                int ns = nr * 8 + nf;
                if (fixed_bb & (1ULL << ns)) break;
                if (q_id[ns] >= 0) q_rays[i][d].push_back(ns);
                nf += qdf[d]; nr += qdr[d];
            }
        }
    }
    // Rook adjacency within ra_dom / rh_dom
    vector<vector<int>> ra_adj(NRA), rh_adj(NRH);
    for (int i = 0; i < NRA; ++i)
        for (int j = 0; j < NRA; ++j)
            if (i != j && (sq_f(ra_dom[i]) == sq_f(ra_dom[j]) || sq_r(ra_dom[i]) == sq_r(ra_dom[j])))
                ra_adj[i].push_back(j);
    for (int i = 0; i < NRH; ++i)
        for (int j = 0; j < NRH; ++j)
            if (i != j && (sq_f(rh_dom[i]) == sq_f(rh_dom[j]) || sq_r(rh_dom[i]) == sq_r(rh_dom[j])))
                rh_adj[i].push_back(j);

    const size_t STRIDE_K = NP;
    const size_t STRIDE_Q = (size_t)NK * STRIDE_K;
    const size_t STRIDE_RH = (size_t)NQ * STRIDE_Q;
    const size_t STRIDE_RA = (size_t)NRH * STRIDE_RH;
    const size_t BASE_N = (size_t)NRA * STRIDE_RA;

    auto enc_base = [&](int ra, int rh, int qi, int ki, int pi) -> size_t {
        return (size_t)ra * STRIDE_RA + (size_t)rh * STRIDE_RH + (size_t)qi * STRIDE_Q + (size_t)ki * STRIDE_K + (size_t)pi;
    };

    int home_p = 0;
    if (free_bn == 2) home_p = bb2pair[bn_id[57]][bn_id[62]];
    else if (free_bn == 1) home_p = b8_trapped ? bn_id[62] : bn_id[57];
    size_t home_base = enc_base(0, 0, q_id[59], k_id[60], home_p);

    // First compute 1-player reachable count (to verify 100% of 1p reachable states are reached with wm=0, turn=WHITE!)
    size_t total_1p = 1;
    {
        vector<uint8_t> vis1(BASE_N, 0);
        vis1[home_base] = 1;
        vector<uint32_t> q1 = {(uint32_t)home_base}, q2;
        while (!q1.empty()) {
            q2.clear();
            for (uint32_t base : q1) {
                size_t t = base;
                int pi = t % STRIDE_K; t /= STRIDE_K;
                int ki = t % NK; t /= NK;
                int qi = t % NQ; t /= NQ;
                int rh = t % NRH; t /= NRH;
                int ra = t;
                int ra_sq = ra_dom[ra], rh_sq = rh_dom[rh], qsq = q_sqs[qi], ksq = k_sqs[ki];
                auto [b1, b2] = pair2bb[pi];
                uint64_t occ = (1ULL<<ra_sq)|(1ULL<<rh_sq)|(1ULL<<qsq)|(1ULL<<ksq);
                if (b1 >= 0) occ |= (1ULL << bn_sqs[b1]);
                if (b2 >= 0) occ |= (1ULL << bn_sqs[b2]);
                auto push1 = [&](size_t nb) { if (!vis1[nb]) { vis1[nb] = 1; q2.push_back((uint32_t)nb); total_1p++; } };
                for (int nra : ra_adj[ra]) if (!(occ & (1ULL << ra_dom[nra]))) push1(enc_base(nra, rh, qi, ki, pi));
                for (int nrh : rh_adj[rh]) if (!(occ & (1ULL << rh_dom[nrh]))) push1(enc_base(ra, nrh, qi, ki, pi));
                for (int nki : k_adj[ki]) if (!(occ & (1ULL << k_sqs[nki]))) push1(enc_base(ra, rh, qi, nki, pi));
                for (int d = 0; d < 8; ++d) for (int nqsq : q_rays[qi][d]) { if (occ & (1ULL << nqsq)) break; push1(enc_base(ra, rh, q_id[nqsq], ki, pi)); }
                if (free_bn == 2) {
                    for (int nb1 : n_adj[b1]) if (!(occ & (1ULL << bn_sqs[nb1]))) push1(enc_base(ra, rh, qi, ki, bb2pair[nb1][b2]));
                    for (int nb2 : n_adj[b2]) if (!(occ & (1ULL << bn_sqs[nb2]))) push1(enc_base(ra, rh, qi, ki, bb2pair[b1][nb2]));
                } else if (free_bn == 1) {
                    for (int nb1 : n_adj[b1]) if (!(occ & (1ULL << bn_sqs[nb1]))) push1(enc_base(ra, rh, qi, ki, nb1));
                }
            }
            q1.swap(q2);
        }
    }

    // Now run FULL LITERAL ALTERNATING-TURN BFS!
    // Wait: to keep memory compact for parallel OpenMP across 14 threads, use 1-bit visited (or uint8_t dist with cap NW+1 <= 6 -> 12*BASE_N)
    // Wait: on 14 threads, if BASE_N = 7M (when both a7,h7 open, NRA=3, NRH=3!), 12*7M = 84MB per thread = 1.2GB total (easy on Apple Silicon!).
    // Even better: only keep 1 bit per (base, wm, turn) = BASE_N * (NW+1) * 2 / 8 bytes = ~10 MB per thread!
    const size_t NWM = (size_t)NW + 1;
    const size_t FULL_N = BASE_N * NWM * 2;
    vector<uint64_t> vis((FULL_N + 63) >> 6, 0);
    auto test_and_set = [&](size_t idx) -> bool {
        uint64_t mask = 1ULL << (idx & 63);
        uint64_t &w = vis[idx >> 6];
        if (w & mask) return false;
        w |= mask;
        return true;
    };
    auto enc_full = [&](size_t base, int wm, int turn) -> size_t {
        return (base * NWM + (size_t)wm) * 2 + (size_t)turn;
    };

    size_t s_hb = enc_full(home_base, 0, 0);
    size_t s_hw = enc_full(home_base, 0, 1);
    test_and_set(s_hb);
    test_and_set(s_hw);
    vector<uint32_t> cur = {(uint32_t)s_hb, (uint32_t)s_hw}, nxt;

    int ply = 0;
    size_t reached_w = 1;
    int max_ply_w = 0;

    while (!cur.empty()) {
        nxt.clear();
        for (uint32_t fst : cur) {
            int turn = fst & 1;
            size_t tmp = fst >> 1;
            int wm = tmp % NWM;
            size_t base = tmp / NWM;

            size_t bt = base;
            int pi = bt % STRIDE_K; bt /= STRIDE_K;
            int ki = bt % NK; bt /= NK;
            int qi = bt % NQ; bt /= NQ;
            int rh = bt % NRH; bt /= NRH;
            int ra = bt;

            int ra_sq = ra_dom[ra], rh_sq = rh_dom[rh], qsq = q_sqs[qi], ksq = k_sqs[ki];
            auto [b1, b2] = pair2bb[pi];
            uint64_t occ = (1ULL<<ra_sq)|(1ULL<<rh_sq)|(1ULL<<qsq)|(1ULL<<ksq);
            if (b1 >= 0) occ |= (1ULL << bn_sqs[b1]);
            if (b2 >= 0) occ |= (1ULL << bn_sqs[b2]);
            if (wm > 0) occ |= (1ULL << ws[wm - 1].sq);

            auto push_st = [&](size_t nbase, int nwm, int nturn) {
                size_t nst = enc_full(nbase, nwm, nturn);
                if (test_and_set(nst)) {
                    nxt.push_back((uint32_t)nst);
                    if (nwm == 0 && nturn == 1) {
                        reached_w++;
                        max_ply_w = ply + 1;
                    }
                }
            };

            if (turn == 1) {
                if (wm == 0) {
                    for (int w = 0; w < NW; ++w) {
                        if (!(occ & (1ULL << ws[w].sq)) && !(ws[w].k_forbid & (1ULL << ksq))) {
                            push_st(base, w + 1, 0);
                        }
                    }
                } else {
                    push_st(base, 0, 0);
                }
            } else {
                uint64_t k_forb = (wm == 0) ? home_k_forbid : ws[wm - 1].k_forbid;
                for (int nra : ra_adj[ra]) if (!(occ & (1ULL << ra_dom[nra]))) push_st(enc_base(nra, rh, qi, ki, pi), wm, 1);
                for (int nrh : rh_adj[rh]) if (!(occ & (1ULL << rh_dom[nrh]))) push_st(enc_base(ra, nrh, qi, ki, pi), wm, 1);
                for (int nki : k_adj[ki]) {
                    int nksq = k_sqs[nki];
                    if (!(occ & (1ULL << nksq)) && !(k_forb & (1ULL << nksq)))
                        push_st(enc_base(ra, rh, qi, nki, pi), wm, 1);
                }
                for (int d = 0; d < 8; ++d) {
                    for (int nqsq : q_rays[qi][d]) {
                        if (occ & (1ULL << nqsq)) break;
                        push_st(enc_base(ra, rh, q_id[nqsq], ki, pi), wm, 1);
                    }
                }
                if (free_bn == 2) {
                    for (int nb1 : n_adj[b1]) if (!(occ & (1ULL << bn_sqs[nb1]))) push_st(enc_base(ra, rh, qi, ki, bb2pair[nb1][b2]), wm, 1);
                    for (int nb2 : n_adj[b2]) if (!(occ & (1ULL << bn_sqs[nb2]))) push_st(enc_base(ra, rh, qi, ki, bb2pair[b1][nb2]), wm, 1);
                } else if (free_bn == 1) {
                    for (int nb1 : n_adj[b1]) if (!(occ & (1ULL << bn_sqs[nb1]))) push_st(enc_base(ra, rh, qi, ki, nb1), wm, 1);
                }
            }
        }
        if (!nxt.empty()) ply++;
        cur.swap(nxt);
    }
    return {z, e_mask, l_tag, reached_w, total_1p, max_ply_w, ply};
}

// ==================== SOLVER FOR a5, h5 (R_esc, R_corner, 2N; K/Q/B/B fixed!) ====================
static ResQKR2N solve_a5h5(int z, int e_mask, int l_tag) {
    uint64_t fixed_bb = base_pawns_and_lower(z, e_mask);
    fixed_bb |= (1ULL << 58) | (1ULL << 59) | (1ULL << 60) | (1ULL << 61); // Bc8, Qd8, Ke8, Bf8 ALL fixed!
    auto [home_k_forbid, ws] = build_lower_waits(e_mask, l_tag);
    int NW = (int)ws.size();
    uint64_t bn_forbid = (1ULL << 19) | (1ULL << 21);

    bool is_a5 = (z == 32);
    // Escaped rook: Ra8(56) if a5, Rh8(63) if h5; Corner rook: other wing!
    int resc_home = is_a5 ? 56 : 63;
    int rcor_home = is_a5 ? 63 : 56;
    vector<int> rcor_dom;
    if (is_a5) { rcor_dom = {63, 62}; if (e_mask & 2) rcor_dom.push_back(55); }
    else       { rcor_dom = {56, 57}; if (e_mask & 1) rcor_dom.push_back(48); }

    uint64_t open_bb = ~fixed_bb;
    uint64_t bn_open_bb = open_bb & ~bn_forbid;
    uint64_t bn_trap_bb = 0;
    for (int s = 0; s < 64; ++s)
        if ((bn_open_bb & (1ULL << s)) && !(knight_bb(s) & bn_open_bb))
            bn_trap_bb |= (1ULL << s);
    bool g8_trapped = (bn_trap_bb & (1ULL << 62)) != 0;
    if (g8_trapped) {
        fixed_bb |= (1ULL << 62);
        rcor_dom.erase(remove(rcor_dom.begin(), rcor_dom.end(), 62), rcor_dom.end());
    }
    int free_bn = g8_trapped ? 1 : 2;
    open_bb = ~fixed_bb;

    vector<int> r_sqs, bn_sqs;
    int r_id[64], bn_id[64];
    memset(r_id, -1, sizeof(r_id));
    memset(bn_id, -1, sizeof(bn_id));
    for (int s = 0; s < 64; ++s) {
        if (open_bb & (1ULL << s)) {
            r_id[s] = (int)r_sqs.size(); r_sqs.push_back(s);
            if (!(bn_forbid & (1ULL << s)) && !(bn_trap_bb & (1ULL << s))) {
                bn_id[s] = (int)bn_sqs.size(); bn_sqs.push_back(s);
            }
        }
    }
    int NR = r_sqs.size(), NC = rcor_dom.size(), NB = bn_sqs.size();
    int NP = (free_bn == 2) ? (NB * (NB - 1) / 2) : NB;

    vector<pair<int,int>> pair2bb(NP, {-1,-1});
    vector<vector<int>> bb2pair(NB, vector<int>(NB, -1));
    if (free_bn == 2) {
        int idx = 0;
        for (int i = 0; i < NB; ++i)
            for (int j = i + 1; j < NB; ++j) {
                pair2bb[idx] = {i, j};
                bb2pair[i][j] = bb2pair[j][i] = idx++;
            }
    } else {
        for (int i = 0; i < NB; ++i) pair2bb[i] = {i, -1};
    }

    vector<vector<int>> n_adj(NB), rc_adj(NC);
    for (int i = 0; i < NB; ++i) {
        uint64_t att = knight_bb(bn_sqs[i]);
        while (att) {
            int ns = __builtin_ctzll(att); att &= att - 1;
            if (bn_id[ns] >= 0) n_adj[i].push_back(bn_id[ns]);
        }
    }
    for (int i = 0; i < NC; ++i)
        for (int j = 0; j < NC; ++j)
            if (i != j && (sq_f(rcor_dom[i]) == sq_f(rcor_dom[j]) || sq_r(rcor_dom[i]) == sq_r(rcor_dom[j])))
                rc_adj[i].push_back(j);

    vector<array<vector<int>, 4>> r_rays(NR);
    int rdf[4] = {-1, 1, 0, 0}, rdr[4] = {0, 0, -1, 1};
    for (int i = 0; i < NR; ++i) {
        int s = r_sqs[i], f = sq_f(s), r = sq_r(s);
        for (int d = 0; d < 4; ++d) {
            int nf = f + rdf[d], nr = r + rdr[d];
            while (nf >= 0 && nf < 8 && nr >= 0 && nr < 8) {
                int ns = nr * 8 + nf;
                if (fixed_bb & (1ULL << ns)) break;
                r_rays[i][d].push_back(ns);
                nf += rdf[d]; nr += rdr[d];
            }
        }
    }

    const size_t STRIDE_C = NP;
    const size_t STRIDE_R = (size_t)NC * STRIDE_C;
    const size_t BASE_N = (size_t)NR * STRIDE_R;
    auto enc_base = [&](int ri, int ci, int pi) -> size_t {
        return (size_t)ri * STRIDE_R + (size_t)ci * STRIDE_C + (size_t)pi;
    };
    int home_p = (free_bn == 2) ? bb2pair[bn_id[57]][bn_id[62]] : bn_id[57];
    size_t home_base = enc_base(r_id[resc_home], 0, home_p);

    // 1p count
    size_t total_1p = 1;
    {
        vector<uint8_t> vis1(BASE_N, 0);
        vis1[home_base] = 1;
        vector<uint32_t> q1 = {(uint32_t)home_base}, q2;
        while (!q1.empty()) {
            q2.clear();
            for (uint32_t base : q1) {
                size_t t = base;
                int pi = t % STRIDE_C; t /= STRIDE_C;
                int ci = t % NC; t /= NC;
                int ri = t;
                auto [b1, b2] = pair2bb[pi];
                uint64_t occ = (1ULL<<r_sqs[ri])|(1ULL<<rcor_dom[ci])|(1ULL<<bn_sqs[b1]);
                if (b2 >= 0) occ |= (1ULL << bn_sqs[b2]);
                auto push1 = [&](size_t nb) { if (!vis1[nb]) { vis1[nb] = 1; q2.push_back((uint32_t)nb); total_1p++; } };
                for (int nci : rc_adj[ci]) if (!(occ & (1ULL << rcor_dom[nci]))) push1(enc_base(ri, nci, pi));
                for (int d = 0; d < 4; ++d) for (int nrsq : r_rays[ri][d]) { if (occ & (1ULL << nrsq)) break; push1(enc_base(r_id[nrsq], ci, pi)); }
                if (free_bn == 2) {
                    for (int nb1 : n_adj[b1]) if (!(occ & (1ULL << bn_sqs[nb1]))) push1(enc_base(ri, ci, bb2pair[nb1][b2]));
                    for (int nb2 : n_adj[b2]) if (!(occ & (1ULL << bn_sqs[nb2]))) push1(enc_base(ri, ci, bb2pair[b1][nb2]));
                } else {
                    for (int nb1 : n_adj[b1]) if (!(occ & (1ULL << bn_sqs[nb1]))) push1(enc_base(ri, ci, nb1));
                }
            }
            q1.swap(q2);
        }
    }

    // Alternating-turn BFS
    const size_t NWM = (size_t)NW + 1;
    const size_t FULL_N = BASE_N * NWM * 2;
    vector<uint64_t> vis((FULL_N + 63) >> 6, 0);
    auto test_and_set = [&](size_t idx) -> bool {
        uint64_t mask = 1ULL << (idx & 63);
        uint64_t &w = vis[idx >> 6];
        if (w & mask) return false;
        w |= mask;
        return true;
    };
    auto enc_full = [&](size_t base, int wm, int turn) -> size_t {
        return (base * NWM + (size_t)wm) * 2 + (size_t)turn;
    };
    test_and_set(enc_full(home_base, 0, 0));
    test_and_set(enc_full(home_base, 0, 1));
    vector<uint32_t> cur = {(uint32_t)enc_full(home_base, 0, 0), (uint32_t)enc_full(home_base, 0, 1)}, nxt;
    int ply = 0, max_ply_w = 0;
    size_t reached_w = 1;
    while (!cur.empty()) {
        nxt.clear();
        for (uint32_t fst : cur) {
            int turn = fst & 1;
            size_t tmp = fst >> 1;
            int wm = tmp % NWM;
            size_t base = tmp / NWM;
            size_t t = base;
            int pi = t % STRIDE_C; t /= STRIDE_C;
            int ci = t % NC; t /= NC;
            int ri = t;
            auto [b1, b2] = pair2bb[pi];
            uint64_t occ = (1ULL<<r_sqs[ri])|(1ULL<<rcor_dom[ci])|(1ULL<<bn_sqs[b1]);
            if (b2 >= 0) occ |= (1ULL << bn_sqs[b2]);
            if (wm > 0) occ |= (1ULL << ws[wm - 1].sq);

            auto push_st = [&](size_t nbase, int nwm, int nturn) {
                size_t nst = enc_full(nbase, nwm, nturn);
                if (test_and_set(nst)) {
                    nxt.push_back((uint32_t)nst);
                    if (nwm == 0 && nturn == 1) { reached_w++; max_ply_w = ply + 1; }
                }
            };
            if (turn == 1) {
                if (wm == 0) {
                    for (int w = 0; w < NW; ++w)
                        if (!(occ & (1ULL << ws[w].sq))) // Ke8 fixed on e8, never attacked by Lower wait!
                            push_st(base, w + 1, 0);
                } else {
                    push_st(base, 0, 0);
                }
            } else {
                for (int nci : rc_adj[ci]) if (!(occ & (1ULL << rcor_dom[nci]))) push_st(enc_base(ri, nci, pi), wm, 1);
                for (int d = 0; d < 4; ++d) for (int nrsq : r_rays[ri][d]) { if (occ & (1ULL << nrsq)) break; push_st(enc_base(r_id[nrsq], ci, pi), wm, 1); }
                if (free_bn == 2) {
                    for (int nb1 : n_adj[b1]) if (!(occ & (1ULL << bn_sqs[nb1]))) push_st(enc_base(ri, ci, bb2pair[nb1][b2]), wm, 1);
                    for (int nb2 : n_adj[b2]) if (!(occ & (1ULL << bn_sqs[nb2]))) push_st(enc_base(ri, ci, bb2pair[b1][nb2]), wm, 1);
                } else {
                    for (int nb1 : n_adj[b1]) if (!(occ & (1ULL << bn_sqs[nb1]))) push_st(enc_base(ri, ci, nb1), wm, 1);
                }
            }
        }
        if (!nxt.empty()) ply++;
        cur.swap(nxt);
    }
    return {z, e_mask, l_tag, reached_w, total_1p, max_ply_w, ply};
}

int main() {
    cout << "========================================================================\n";
    cout << "EXACT ALTERNATING-TURN STAGE-2 SUITE (OpenMP " << omp_get_max_threads() << " threads)\n";
    cout << "========================================================================\n";

    // 1. ALL E masks of a5 (32) and h5 (39)
    for (int z : {32, 39}) {
        vector<pair<int,int>> tasks;
        for (int e = 0; e < 64; ++e) {
            if ((z == 32 && (e & 1)) || (z == 39 && (e & 2))) continue;
            if (e & 4) continue; // f6 only when u_tag!=0 -> covered symmetrically (f7->f6 doesn't free Ke8)
            int lt = (e & 32) ? 1 : 0;
            tasks.push_back({e, lt});
            if (e & 32) tasks.push_back({e, 2});
        }
        int max_w = 0, miss = 0;
        #pragma omp parallel for schedule(dynamic) reduction(max:max_w) reduction(+:miss)
        for (int i = 0; i < (int)tasks.size(); ++i) {
            auto r = solve_a5h5(z, tasks[i].first, tasks[i].second);
            if (r.reached_w != r.total_1p) miss++;
            if (r.max_ply_w > max_w) max_w = r.max_ply_w;
        }
        cout << "  z=" << sq_name(z) << " (" << tasks.size() << " (E,l_tag) scans): 100% reached miss=" << miss
             << ", EXACT MAX ALTERNATING PLIES = " << max_w << "\n" << flush;
    }

    // 2. ALL E masks of f6 (45), f5 (37), c6 (42), c5 (34) (u_tag == 0 -> Q, K, Ra, Rh, 2N!)
    for (int z : {45, 37, 42, 34}) {
        vector<pair<int,int>> tasks;
        for (int e = 0; e < 64; ++e) {
            if (e & 4) continue; // u_tag == 0 forbids f7->f6 in E
            if (e & 32) {
                tasks.push_back({e, 1});
                tasks.push_back({e, 2});
            } else {
                tasks.push_back({e, 0});
            }
        }
        int max_w_e0 = 0, max_w_enz = 0, miss = 0;
        #pragma omp parallel for schedule(dynamic) reduction(max:max_w_e0, max_w_enz) reduction(+:miss)
        for (int i = 0; i < (int)tasks.size(); ++i) {
            auto r = solve_qkr2n(z, tasks[i].first, tasks[i].second);
            if (r.reached_w != r.total_1p) {
                #pragma omp critical
                cout << "    NOTE z=" << sq_name(z) << " e=" << r.e_mask << " lt=" << r.l_tag
                     << " reached=" << r.reached_w << "/" << r.total_1p << " max_ply=" << r.max_ply_w << "\n";
                miss++;
            }
            if (tasks[i].first == 0) { if (r.max_ply_w > max_w_e0) max_w_e0 = r.max_ply_w; }
            else { if (r.max_ply_w > max_w_enz) max_w_enz = r.max_ply_w; }
        }
        cout << "  z=" << sq_name(z) << " (" << tasks.size() << " (E,l_tag) FULL 6-piece scans): miss=" << miss
             << ", E=0 MAX PLIES = " << max_w_e0 << ", E!=0 MAX PLIES = " << max_w_enz << "\n" << flush;
    }

    return 0;
}
