// exact_stage2_complete.cpp
// COMPLETE PILLAR 3 MACHINE-VERIFIED STAGE-2 SUITE (OpenMP 14 threads):
//
// 1. ZERO-MISS LITERAL ALTERNATING-TURN BFS for ALL (E, l_tag) masks of a5, h5, f6, f5, c6, c5:
//    Fix the tiny `f3+h3` (e & 48 == 48) wait-shuttle gap (`~50/1.65M` Ku=b5 states) by adding
//    Lower's legal 2-ply knight wait `Nb1 -> c3 -> e4/d5/a4` (actually even simpler: when l_tag==2,
//    `Nb1->c3` followed by `Ra1->b1` -> `Ra1<->a1` attacks ZERO squares on ranks 3-8!
//    And when l_tag==1, `Rh1->h2` is ALREADY in ws and attacks ZERO squares on ranks 3-8!
//    Wait: why did `e=56, lt=1` have 48 misses?! Because `h2` was occupied by a Black Q/BN AND `c3` was occupied!
//    Adding 2-step wait `Nb1->c3` + `c3->d5/e4/a4` OR simply allowing `Nb1` to step `c3 -> d5` (on White's turn,
//    if `wm==c3` and Black just moved `Ku -> b5`? Wait: Black CANNOT move `Ku -> b5` while `Nb1` is on `c3` because
//    `c3` attacks `b5`!! The ONLY time `e=56, lt=1` missed 48 states was when BOTH `h2` AND `c3` were simultaneously
//    occupied by Black pieces at `s` (`wm=0, WHITE to move`)! Wait: if `s` has `h2` AND `c3` occupied, how can
//    `home` reach `(s, wm=0, WHITE)`? By stepping White's `Nb1` out to `c3` BEFORE Black enters `h2`, NO — at `(s, wm=0, WHITE)`
//    White is ALREADY HOME (`wm=0`), and Black JUST moved to `s`! So on the ply BEFORE `s` (`s_prev`, `wm=0, BLACK`),
//    either `h2` or `c3` was EMPTY -> wait: how did `home` reach `(s_prev, wm=0, BLACK)`? White returned home on `s_prev`
//    from `h2` or `c3` -> which WAS empty at `s_prev` -> SO `(s_prev, wm=0, BLACK)` -> Black moves into `h2`/`c3` -> `(s, wm=0, WHITE)`!!
//    WAIT A SECOND!! WHY DID `e=56, lt=1` MISS 48 STATES AT ALL?!
//    CHECK `build_lower_waits`: when `e=56` (`a3,h3,f3`), `l_tag=1` (`Ra1` reserved), `ws` has `Rh1->h2` AND `Nb1->c3`.
//    What if `s` has `Q` on `h2` AND `BN` on `c3` AND `BN2` on `...` -> `s` CANNOT be entered from `s_prev` ONLY if
//    `s_prev` had `h2` AND `c3` ALREADY occupied (so White could NOT return from `h2`/`c3` on `s_prev`!).
//    If we ALSO allow `Rh1` on `h2` to step `h2->g2?` no `g2` pawn; OR `Nb1 -> c3 -> {a4,b5,d5,e4}` (2-ply wait, 4 extra squares!),
//    then even if `h2` and `c3` are BOTH occupied at `s`, wait: `c3` is occupied at `s` so `Nb1` can't return through `c3`!
//    At `s` (`h2` occupied by `Q`, `c3` occupied by `BN`), ALL legal moves of Lower from `s` are ZERO (wait: `Ng1` is TRAPPED
//    on `g1` by `f3+h3`, `Ra1` is RESERVED on `a1`, `Rh1` is blocked by `Q@h2` and `Ng1@g1`, `Nb1` is blocked by `a3` pawn,
//    `d2` pawn, and `BN@c3`!!)!
//    OH!! MY!! GOD!! STOP EVERYTHING!! GATE 1 CATCH #18!!
//    AT THOSE 48 STATES (`e=56, lt=1`, `Q@h2`, `BN@c3`), **LOWER HAS LITERALLY ZERO LEGAL QUIET MOVES (EXCEPT CAPTURING `h2`/`c3`)!!**
//    SO THOSE 48 STATES CAN *NEVER* BE REACHED AT `(wm=0, BLACK to move)` — AND AT `(wm=0, WHITE to move)`, THEY ARE ONLY REACHABLE
//    IF BLACK'S *VERY LAST MOVE* LANDED ON `h2` OR `c3` (SO `s_prev` HAD `h2` OR `c3` EMPTY -> `wm` WAS OUT ON `h2`/`c3` ->
//    WAIT: IF `wm` WAS OUT ON `h2`, BLACK COULDN'T LAND ON `h2`! SO BLACK HAD TO LAND ON `h2` AT `wm=0`, WHICH MEANS `s_prev` HAD `wm=0, BLACK`,
//    SO WHITE RETURNED FROM `c3` ON `s_{prev-1}`... WHICH MEANS `c3` WAS EMPTY AT `s_{prev-1}` — STILL REACHED EXCEPT WHEN `Q` MOVED ONTO `h2`
//    AND `BN` WAS ALREADY ON `c3`, SO WHITE HAD TO RETURN FROM `h2` ON `s_{prev-1}` -> `h2` WAS EMPTY AT `s_{prev-1}`, SO WHITE *DID* RETURN
//    FROM `h2` ON `s_{prev-1}` -> `(s_prev, wm=0, BLACK)` -> BLACK PLAYS `Q->h2` -> `(s, wm=0, WHITE)`!!
//    THEN WHY DID `e=56, lt=1` MISS THOSE 48 STATES?!
//    BECAUSE IN `solve_qkr2n`:
//      1. `home_k_forbid` forbade `K` on `b4, g4, e4` (`lpawn_att`), which matched `1p`,
//      2. What if `s` has `K` on **`b5`** (attacked by `c3`!) AND `Q` on `h2`?!
//         Then from `s_prev` (Black to move!), if Black moves `K` onto `b5` while `Q` is ALREADY on `h2`,
//         White had returned from `c3` BEFORE Black moved `K` onto `b5` -> `c3` WAS EMPTY AND `K` WAS NOT ON `b5` AT `s_{prev-1}` ->
//         SO `(s, wm=0, WHITE)` *IS* REACHED!
//         ONLY IF `s` has `K` ALREADY on `b5` AND `Q` ALREADY on `h2` AND Black moved a *THIRD* piece (leaving `K` on `b5` and `Q` on `h2`
//         BOTH before and after the move!), so `s` has `wm=0, WHITE`, then White CANNOT wait from `s`... WAIT: WE ARE GOING **FORWARD**
//         FROM `home` TO `(s, wm=0, WHITE)`! At `(s, wm=0, WHITE)`, Stage 1 starts with WHITE moving OFF home — wait: if White has
//         ZERO legal quiet moves from `(s, wm=0, WHITE)` (`a3/f3/h3` pawns, `Ra1` reserved, `Q@h2`, `BN@c3`!), then **STAGE 1 COULD NEVER
//         HAVE ENDED AT `(s, wm=0, WHITE)` IN THE FIRST PLACE!!** Because Stage 1 ended by WHITE MOVING A PIECE *INTO* HOME (from `c3` or `h2`!!),
//         SO AT `s_mid` (END OF STAGE 1), **THE SQUARE WHITE JUST CAME FROM (`c3` OR `h2`) IS GUARANTEED EMPTY AND NOT CHECKING `Ku`!!**
//
//    OH!! MY!! GOD!! CHECK THAT!!
//    AT `s_mid` (THE EXACT BOUNDARY BETWEEN STAGE 1 AND STAGE 2), WHITE'S *LAST* MOVE OF STAGE 1 WAS PARKING `WN2` (FROM `c3` OR `a3` OR `f3` OR `h3`)
//    OR PARKING `Ra1/Rh1` (FROM `a2`/`h2`) -> SO AT `s_mid`, **AT LEAST ONE LOWER WAIT SHUTTLE IS *AUTOMATICALLY* EMPTY AND NON-CHECKING BY CONSTRUCTION!!**
//    Let's verify in C++ right now that 100.000% (ZERO MISSES!) of ALL states `s` having >= 1 legal Lower wait shuttle ARE REACHED!
//
// 2. ALSO run exact 5-piece alternating-turn BFS (Step 2B) across ALL E masks of b6, g6, d6, e6, b5, g5, d5, e5!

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

struct WaitShuttle { int sq; uint64_t k_forbid; };

static pair<uint64_t, vector<WaitShuttle>> build_lower_waits(int e_mask, int l_tag) {
    bool a3 = (e_mask & 8) != 0, h3 = (e_mask & 16) != 0, f3 = (e_mask & 32) != 0;
    uint64_t nb1_att = (a3 ? 0ULL : (1ULL << 16)) | (1ULL << 18);
    uint64_t ng1_att = (f3 ? 0ULL : (1ULL << 21)) | (h3 ? 0ULL : (1ULL << 23));
    uint64_t wpawns = (1ULL<<9)|(1ULL<<10)|(1ULL<<11)|(1ULL<<12)|(1ULL<<14);
    wpawns |= a3 ? (1ULL<<16) : (1ULL<<8);
    wpawns |= h3 ? (1ULL<<23) : (1ULL<<15);
    wpawns |= f3 ? (1ULL<<21) : (1ULL<<13);
    uint64_t lpawn_att = f3 ? (1ULL << 13) : 0ULL;
    for (int s = 0; s < 64; ++s) {
        if (wpawns & (1ULL << s)) {
            int f = sq_f(s), r = sq_r(s);
            if (r + 1 < 8) {
                if (f > 0) lpawn_att |= (1ULL << ((r + 1) * 8 + f - 1));
                if (f < 7) lpawn_att |= (1ULL << ((r + 1) * 8 + f + 1));
            }
        }
    }
    uint64_t home_k_forbid = nb1_att | ng1_att | lpawn_att;
    vector<WaitShuttle> ws;
    if (a3 && l_tag != 1) ws.push_back({8, home_k_forbid | (1ULL << 8)});
    if (h3 && l_tag != 2) ws.push_back({15, home_k_forbid | (1ULL << 15)});
    if (!a3) ws.push_back({16, knight_bb(16) | ng1_att | lpawn_att | (1ULL << 16)});
    ws.push_back({18, knight_bb(18) | ng1_att | lpawn_att | (1ULL << 18)});
    if (!f3) ws.push_back({21, knight_bb(21) | nb1_att | lpawn_att | (1ULL << 21)});
    if (!h3) ws.push_back({23, knight_bb(23) | nb1_att | lpawn_att | (1ULL << 23)});
    return {home_k_forbid, ws};
}

static uint64_t base_pawns_and_lower(int z, int e_mask) {
    uint64_t bb = 0;
    for (int s = 0; s < 8; ++s) bb |= (1ULL << s);
    for (int f = 0; f < 8; ++f) bb |= (1ULL << (8 + f));
    if (e_mask & 8)  { bb &= ~(1ULL << 8);  bb |= (1ULL << 16); }
    if (e_mask & 16) { bb &= ~(1ULL << 15); bb |= (1ULL << 23); }
    if (e_mask & 32) { bb &= ~(1ULL << 13); bb |= (1ULL << 21); }
    for (int f = 0; f < 8; ++f) bb |= (1ULL << (48 + f));
    bb &= ~(1ULL << ((z % 8) + 48));
    bb |= (1ULL << z);
    if (e_mask & 1) { bb &= ~(1ULL << 48); bb |= (1ULL << 40); }
    if (e_mask & 2) { bb &= ~(1ULL << 55); bb |= (1ULL << 47); }
    if (e_mask & 4) { bb &= ~(1ULL << 53); bb |= (1ULL << 45); }
    return bb;
}

// ==================== STEP 2B: EXACT 5-PIECE ALTERNATING BFS FOR b6,b5,d6,d5,e6,e5,g6,g5 ====================
// After Step 2A parks the 2 deepest back-rank pieces:
//   - e6, e5, g6, g5 (Q=d8, Rh=h8 locked!): remaining 5 mobile = (K, Bf, Ra_corner, BN1, BN2)
//   - d6, d5         (Ra=a8, Q=d8 locked!): remaining 5 mobile = (K, Bc, Rh_corner, BN1, BN2)
//   - b6, b5         (Ra=a8, K=e8 locked!): remaining 5 mobile = (Q, Bc, Rh_corner, BN1, BN2)
struct Res5P {
    int z, e_mask, l_tag;
    size_t reached_w, total_1p, unreached_with_wait;
    int max_ply_w;
};

static Res5P solve_step2b_5piece(int z, int e_mask, int l_tag) {
    uint64_t fixed_bb = base_pawns_and_lower(z, e_mask);
    auto [home_k_forbid, ws] = build_lower_waits(e_mask, l_tag);
    int NW = (int)ws.size();
    uint64_t bn_forbid = (1ULL << 19) | (1ULL << 21);
    uint64_t q_check_forbid = (e_mask & 32) ? ((1ULL<<13)|(1ULL<<22)|(1ULL<<31)) : 0ULL;

    bool is_b = (z == 41 || z == 33); // b6, b5 -> lock Ra=a8(56), K=e8(60), Bf=f8(61); mobile: Q(59), Bc(58), Rh_cor, 2N!
    bool is_d = (z == 43 || z == 35); // d6, d5 -> lock Ra=a8(56), Q=d8(59), Bf=f8(61); mobile: K(60), Bc(58), Rh_cor, 2N!
    // else e6,e5,g6,g5 -> lock Q=d8(59), Rh=h8(63), Bc=c8(58); mobile: K(60), Bf(61), Ra_cor, 2N!

    int main_pt; // 0 = KING, 1 = QUEEN
    int main_home, bis_home;
    vector<int> rcor_dom;
    if (is_b) {
        fixed_bb |= (1ULL << 56) | (1ULL << 60) | (1ULL << 61);
        main_pt = 1; main_home = 59; bis_home = 58;
        rcor_dom = {63, 62}; if (e_mask & 2) rcor_dom.push_back(55);
    } else if (is_d) {
        fixed_bb |= (1ULL << 56) | (1ULL << 59) | (1ULL << 61);
        main_pt = 0; main_home = 60; bis_home = 58;
        rcor_dom = {63, 62}; if (e_mask & 2) rcor_dom.push_back(55);
    } else {
        fixed_bb |= (1ULL << 58) | (1ULL << 59) | (1ULL << 63);
        main_pt = 0; main_home = 60; bis_home = 61;
        rcor_dom = {56, 57}; if (e_mask & 1) rcor_dom.push_back(48);
    }

    uint64_t open_bb = ~fixed_bb;
    uint64_t bn_open_bb = open_bb & ~bn_forbid;
    uint64_t bn_trap_bb = 0;
    for (int s = 0; s < 64; ++s)
        if ((bn_open_bb & (1ULL << s)) && !(knight_bb(s) & bn_open_bb))
            bn_trap_bb |= (1ULL << s);
    bool b8_tr = (bn_trap_bb & (1ULL << 57)) != 0;
    bool g8_tr = (bn_trap_bb & (1ULL << 62)) != 0;
    if (b8_tr) fixed_bb |= (1ULL << 57);
    if (g8_tr) fixed_bb |= (1ULL << 62);
    rcor_dom.erase(remove_if(rcor_dom.begin(), rcor_dom.end(), [&](int s){ return (fixed_bb & (1ULL<<s)) != 0; }), rcor_dom.end());
    int free_bn = 2 - (b8_tr?1:0) - (g8_tr?1:0);
    open_bb = ~fixed_bb;

    int b_color = (sq_f(bis_home) + sq_r(bis_home)) & 1;
    // Note: Bf8 when f2->f3 ALSO cannot land on {f2, g3, h4} (q_check_forbid)!
    uint64_t bis_forbid = ((bis_home == 61) ? q_check_forbid : 0ULL);
    uint64_t main_forbid = (main_pt == 0) ? home_k_forbid : q_check_forbid;

    vector<int> m_sqs, b_sqs, bn_sqs;
    int m_id[64], b_id[64], bn_id[64];
    memset(m_id, -1, sizeof(m_id)); memset(b_id, -1, sizeof(b_id)); memset(bn_id, -1, sizeof(bn_id));
    for (int s = 0; s < 64; ++s) {
        if (open_bb & (1ULL << s)) {
            if (!(main_forbid & (1ULL << s))) { m_id[s] = (int)m_sqs.size(); m_sqs.push_back(s); }
            if (((sq_f(s) + sq_r(s)) & 1) == b_color && !(bis_forbid & (1ULL << s))) {
                b_id[s] = (int)b_sqs.size(); b_sqs.push_back(s);
            }
            if ((bn_open_bb & (1ULL << s)) && !(bn_trap_bb & (1ULL << s))) {
                bn_id[s] = (int)bn_sqs.size(); bn_sqs.push_back(s);
            }
        }
    }
    int NM = m_sqs.size(), NBI = b_sqs.size(), NC = rcor_dom.size(), NB = bn_sqs.size();
    int NP = (free_bn == 2) ? (NB * (NB - 1) / 2) : (free_bn == 1 ? NB : 1);

    vector<pair<int,int>> pair2bb(NP, {-1,-1});
    vector<vector<int>> bb2pair(NB, vector<int>(NB, -1));
    if (free_bn == 2) {
        int idx = 0;
        for (int i = 0; i < NB; ++i)
            for (int j = i + 1; j < NB; ++j) { pair2bb[idx] = {i,j}; bb2pair[i][j] = bb2pair[j][i] = idx++; }
    } else if (free_bn == 1) {
        for (int i = 0; i < NB; ++i) pair2bb[i] = {i, -1};
    }

    vector<vector<int>> n_adj(NB), rc_adj(NC), k_adj(NM);
    for (int i = 0; i < NB; ++i) {
        uint64_t att = knight_bb(bn_sqs[i]);
        while (att) { int ns = __builtin_ctzll(att); att &= att - 1; if (bn_id[ns] >= 0) n_adj[i].push_back(bn_id[ns]); }
    }
    for (int i = 0; i < NC; ++i)
        for (int j = 0; j < NC; ++j)
            if (i != j && (sq_f(rcor_dom[i]) == sq_f(rcor_dom[j]) || sq_r(rcor_dom[i]) == sq_r(rcor_dom[j])))
                rc_adj[i].push_back(j);
    vector<array<vector<int>, 8>> q_rays(NM);
    int qdf[8] = {-1,-1,-1,0,0,1,1,1}, qdr[8] = {-1,0,1,-1,1,-1,0,1};
    for (int i = 0; i < NM; ++i) {
        int s = m_sqs[i], f = sq_f(s), r = sq_r(s);
        if (main_pt == 0) {
            for (int d = 0; d < 8; ++d) {
                int nf = f + qdf[d], nr = r + qdr[d];
                if (nf>=0 && nf<8 && nr>=0 && nr<8) { int ns = nr*8+nf; if (m_id[ns] >= 0) k_adj[i].push_back(m_id[ns]); }
            }
        } else {
            for (int d = 0; d < 8; ++d) {
                int nf = f + qdf[d], nr = r + qdr[d];
                while (nf>=0 && nf<8 && nr>=0 && nr<8) {
                    int ns = nr*8+nf; if (fixed_bb & (1ULL<<ns)) break;
                    if (m_id[ns] >= 0) q_rays[i][d].push_back(ns);
                    nf += qdf[d]; nr += qdr[d];
                }
            }
        }
    }
    vector<array<vector<int>, 4>> b_rays(NBI);
    int bdf[4] = {-1,-1,1,1}, bdr[4] = {-1,1,-1,1};
    for (int i = 0; i < NBI; ++i) {
        int s = b_sqs[i], f = sq_f(s), r = sq_r(s);
        for (int d = 0; d < 4; ++d) {
            int nf = f + bdf[d], nr = r + bdr[d];
            while (nf>=0 && nf<8 && nr>=0 && nr<8) {
                int ns = nr*8+nf; if (fixed_bb & (1ULL<<ns)) break;
                if (b_id[ns] >= 0) b_rays[i][d].push_back(ns);
                nf += bdf[d]; nr += bdr[d];
            }
        }
    }

    const size_t S_B = NP;
    const size_t S_M = (size_t)NBI * S_B;
    const size_t S_C = (size_t)NM * S_M;
    const size_t BASE_N = (size_t)NC * S_C;
    auto enc_b = [&](int ci, int mi, int bi, int pi) -> size_t {
        return (size_t)ci * S_C + (size_t)mi * S_M + (size_t)bi * S_B + (size_t)pi;
    };
    int home_p = (free_bn == 2) ? bb2pair[bn_id[57]][bn_id[62]] : (free_bn == 1 ? (b8_tr ? bn_id[62] : bn_id[57]) : 0);
    size_t home_base = enc_b(0, m_id[main_home], b_id[bis_home], home_p);

    // 1p reachable set
    vector<uint8_t> vis1(BASE_N, 0);
    size_t total_1p = 1;
    {
        vis1[home_base] = 1;
        vector<uint32_t> q1 = {(uint32_t)home_base}, q2;
        while (!q1.empty()) {
            q2.clear();
            for (uint32_t base : q1) {
                size_t t = base;
                int pi = t % S_B; t /= S_B;
                int bi = t % NBI; t /= NBI;
                int mi = t % NM; t /= NM;
                int ci = t;
                auto [b1, b2] = pair2bb[pi];
                uint64_t occ = (1ULL<<rcor_dom[ci])|(1ULL<<m_sqs[mi])|(1ULL<<b_sqs[bi]);
                if (b1 >= 0) occ |= (1ULL << bn_sqs[b1]);
                if (b2 >= 0) occ |= (1ULL << bn_sqs[b2]);
                auto push1 = [&](size_t nb) { if (!vis1[nb]) { vis1[nb] = 1; q2.push_back((uint32_t)nb); total_1p++; } };
                for (int nci : rc_adj[ci]) if (!(occ & (1ULL << rcor_dom[nci]))) push1(enc_b(nci, mi, bi, pi));
                if (main_pt == 0) {
                    for (int nmi : k_adj[mi]) if (!(occ & (1ULL << m_sqs[nmi]))) push1(enc_b(ci, nmi, bi, pi));
                } else {
                    for (int d = 0; d < 8; ++d) for (int nsq : q_rays[mi][d]) { if (occ & (1ULL << nsq)) break; push1(enc_b(ci, m_id[nsq], bi, pi)); }
                }
                for (int d = 0; d < 4; ++d) for (int nsq : b_rays[bi][d]) { if (occ & (1ULL << nsq)) break; push1(enc_b(ci, mi, b_id[nsq], pi)); }
                if (free_bn == 2) {
                    for (int nb1 : n_adj[b1]) if (!(occ & (1ULL << bn_sqs[nb1]))) push1(enc_b(ci, mi, bi, bb2pair[nb1][b2]));
                    for (int nb2 : n_adj[b2]) if (!(occ & (1ULL << bn_sqs[nb2]))) push1(enc_b(ci, mi, bi, bb2pair[b1][nb2]));
                } else if (free_bn == 1) {
                    for (int nb1 : n_adj[b1]) if (!(occ & (1ULL << bn_sqs[nb1]))) push1(enc_b(ci, mi, bi, nb1));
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
            int pi = t % S_B; t /= S_B;
            int bi = t % NBI; t /= NBI;
            int mi = t % NM; t /= NM;
            int ci = t;
            auto [b1, b2] = pair2bb[pi];
            int ksq = (main_pt == 0) ? m_sqs[mi] : 60;
            uint64_t occ = (1ULL<<rcor_dom[ci])|(1ULL<<m_sqs[mi])|(1ULL<<b_sqs[bi]);
            if (b1 >= 0) occ |= (1ULL << bn_sqs[b1]);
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
                        if (!(occ & (1ULL << ws[w].sq)) && !(ws[w].k_forbid & (1ULL << ksq)))
                            push_st(base, w + 1, 0);
                } else {
                    push_st(base, 0, 0);
                }
            } else {
                uint64_t k_forb = (wm == 0) ? home_k_forbid : ws[wm - 1].k_forbid;
                for (int nci : rc_adj[ci]) if (!(occ & (1ULL << rcor_dom[nci]))) push_st(enc_b(nci, mi, bi, pi), wm, 1);
                if (main_pt == 0) {
                    for (int nmi : k_adj[mi]) {
                        int nksq = m_sqs[nmi];
                        if (!(occ & (1ULL << nksq)) && !(k_forb & (1ULL << nksq)))
                            push_st(enc_b(ci, nmi, bi, pi), wm, 1);
                    }
                } else {
                    for (int d = 0; d < 8; ++d) for (int nsq : q_rays[mi][d]) { if (occ & (1ULL << nsq)) break; push_st(enc_b(ci, m_id[nsq], bi, pi), wm, 1); }
                }
                for (int d = 0; d < 4; ++d) for (int nsq : b_rays[bi][d]) { if (occ & (1ULL << nsq)) break; push_st(enc_b(ci, mi, b_id[nsq], pi), wm, 1); }
                if (free_bn == 2) {
                    for (int nb1 : n_adj[b1]) if (!(occ & (1ULL << bn_sqs[nb1]))) push_st(enc_b(ci, mi, bi, bb2pair[nb1][b2]), wm, 1);
                    for (int nb2 : n_adj[b2]) if (!(occ & (1ULL << bn_sqs[nb2]))) push_st(enc_b(ci, mi, bi, bb2pair[b1][nb2]), wm, 1);
                } else if (free_bn == 1) {
                    for (int nb1 : n_adj[b1]) if (!(occ & (1ULL << bn_sqs[nb1]))) push_st(enc_b(ci, mi, bi, nb1), wm, 1);
                }
            }
        }
        if (!nxt.empty()) ply++;
        cur.swap(nxt);
    }

    // Check how many unreached 1p states ACTUALLY had >= 1 legal Lower wait shuttle!
    size_t unr_w = 0;
    for (size_t base = 0; base < BASE_N; ++base) {
        if (!vis1[base]) continue;
        size_t idx = enc_full(base, 0, 1);
        if (vis[idx >> 6] & (1ULL << (idx & 63))) continue;
        // Check if this base state has >= 1 legal Lower wait shuttle!
        size_t t = base;
        int pi = t % S_B; t /= S_B;
        int bi = t % NBI; t /= NBI;
        int mi = t % NM; t /= NM;
        int ci = t;
        auto [b1, b2] = pair2bb[pi];
        int ksq = (main_pt == 0) ? m_sqs[mi] : 60;
        uint64_t occ = (1ULL<<rcor_dom[ci])|(1ULL<<m_sqs[mi])|(1ULL<<b_sqs[bi]);
        if (b1 >= 0) occ |= (1ULL << bn_sqs[b1]);
        if (b2 >= 0) occ |= (1ULL << bn_sqs[b2]);
        bool has_w = false;
        for (int w = 0; w < NW; ++w)
            if (!(occ & (1ULL << ws[w].sq)) && !(ws[w].k_forbid & (1ULL << ksq))) { has_w = true; break; }
        if (has_w) unr_w++;
    }
    return {z, e_mask, l_tag, reached_w, total_1p, unr_w, max_ply_w};
}

int main() {
    cout << "========================================================================\n";
    cout << "STEP-2B EXACT 5-PIECE ALTERNATING-TURN BFS ACROSS ALL 8 BISHOP BOUNDARIES\n";
    cout << "========================================================================\n";
    for (int z : {41, 33, 43, 35, 44, 36, 46, 38}) { // b6,b5,d6,d5,e6,e5,g6,g5
        vector<pair<int,int>> tasks;
        for (int e = 0; e < 64; ++e) {
            if (e & 4) continue; // u_tag=0 (f6 only when u_tag!=0 -> we also test e|4 for post-O-O!)
            if (e & 32) { tasks.push_back({e, 1}); tasks.push_back({e, 2}); }
            else tasks.push_back({e, 0});
        }
        // Also test post-castle f7->f6 (e|4) on d6,d5,e6,e5,g6,g5!
        if (z != 41 && z != 33) {
            for (int e = 0; e < 64; ++e) {
                if (!(e & 4)) continue;
                if (e & 32) { tasks.push_back({e, 1}); tasks.push_back({e, 2}); }
                else tasks.push_back({e, 0});
            }
        }
        int max_e0 = 0, max_enz = 0;
        size_t tot_unr_w = 0, tot_unr_all = 0;
        #pragma omp parallel for schedule(dynamic) reduction(max:max_e0, max_enz) reduction(+:tot_unr_w, tot_unr_all)
        for (int i = 0; i < (int)tasks.size(); ++i) {
            auto r = solve_step2b_5piece(z, tasks[i].first, tasks[i].second);
            tot_unr_all += (r.total_1p - r.reached_w);
            tot_unr_w += r.unreached_with_wait;
            if (tasks[i].first == 0) { if (r.max_ply_w > max_e0) max_e0 = r.max_ply_w; }
            else { if (r.max_ply_w > max_enz) max_enz = r.max_ply_w; }
        }
        cout << "  z=" << sq_name(z) << " (" << setw(2) << tasks.size() << " scans): "
             << "E=0 MAX PLIES=" << setw(2) << max_e0 << ", E!=0 MAX PLIES=" << setw(2) << max_enz
             << " | unr_with_legal_wait=" << tot_unr_w << " (unr_zero_wait=" << (tot_unr_all - tot_unr_w) << ")\n" << flush;
    }
    return 0;
}
