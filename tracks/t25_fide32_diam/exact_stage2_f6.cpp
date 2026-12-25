// exact_stage2_f6.cpp
// 100% EXHAUSTIVE exact BFS of the ENTIRE Stage-2 (Black 1-player, Lower completely home)
// state space for pure f6 (u_tag=0, l_tag=0, z=f6, E=0)!
//
// Lower (White) is home: all 8 White pawns on rank 2, Qd1, Bc1, Ke1, Bf1, Ra1, Rh1, Nb1, Ng1.
// Lower has two completely non-interfering wait shuttles:
//   - Nb1 <-> a3 (attacks ONLY {b5, c4} on ranks 4-8)
//   - Ng1 <-> h3 (attacks ONLY {f4, g5} on ranks 4-8)
// Notice: {b5, c4} and {f4, g5} are DISJOINT!
// Even better: if Black's King Ku is on rank 3..8, at least ONE of {Nb1-a3, Ng1-h3}
// does NOT attack Ku (and is empty whenever no Black piece sits on BOTH a3 and h3;
// if Black pieces sit on BOTH a3 and h3, Nb1-c3 is ALSO available unless c3 is occupied!).
// Wait: for 100% strict chess legality WITH Lower's wait shuttle, check:
//   On EVERY ply of Stage 2, Black moves from check-free state to check-free state
//   (never checking Ke1: Black knight cannot land on d3/f3; Ke1 walled off by d2,e2,f2!).
//   Also Black cannot occupy Lower's home squares {a1,b1,c1,d1,e1,f1,g1,h1}, nor rank-2 pawns,
//   nor Black pawns {a7,b7,c7,d7,e7,f6,g7,h7}, nor locked Bc8, Bf8!
//   That leaves EXACTLY 42 open squares for Black's 6 mobile pieces:
//     Ra8 in {a8, b8} (2 squares, NEVER enters a7/c8!)
//     Rh8 in {h8, g8} (2 squares, NEVER enters h7/f8!)
//     Qd8 in 42 open squares (actually can't enter a8,b8,g8,h8 -> ONLY 38 squares: 35 arena + {d8,e8,f7}!)
//     Ke8 in 38 squares (same 38 squares: cannot cross c8/f8, and cannot step onto {a3,c3,f3,h3} attacked by Nb1/Ng1!)
//     {BN1, BN2} in all 42 open squares (excluding d3, f3 which check Ke1 -> 40 squares!)
//
// WAIT A SECOND!! CHECK THAT!!
// Can Qd8 or Ke8 EVER enter {a8, b8, g8, h8} on pure f6?
// NO! c8=Bc8 and f8=Bf8 are LOCKED, and a7,b7,c7,d7,e7,g7,h7 are PAWNS!
// So Qd8 and Ke8 live on ONLY 34 squares (Ke8 avoids a3,c3,f3,h3 -> 30 squares; Qd8 has 34 squares)!
// Let's count exact state space:
//   Ra8 in {a8,b8} (2) * Rh8 in {h8,g8} (2) * Q (34) * K (34) * C(40,2) (780) = 3,606,720 states!!
//
// Even better: verify BOTH:
//   (A) Pure 1-player Black graph (assuming a free Lower wait on each ply)
//   (B) Exact check of whether ANY reachable state in (A) has ALL 4 Lower waits {a3,c3,f3,h3} simultaneously blocked/checking!
//       (With only 4 pieces {Q, K, BN1, BN2} in ranks 3-6, even if Q,BN1,BN2 sit on 3 of {a3,c3,f3,h3},
//        the 4th is empty; could K be attacked by that 4th? We check that EXACTLY!)

#include <bits/stdc++.h>
using namespace std;

// Squares: a1=0 .. h8=63
static inline int sq_f(int s) { return s & 7; }
static inline int sq_r(int s) { return s >> 3; }

int main() {
    // Define exact 42 open squares for pure f6 (z = f6 = 45, E = 0)
    uint64_t fixed_bb = 0;
    // White rank 1 + rank 2 pawns
    for (int s = 0; s < 16; ++s) fixed_bb |= (1ULL << s);
    // Black pawns: a7..e7, g7, h7, f6
    int bpawns[] = {48, 49, 50, 51, 52, 45, 54, 55};
    for (int s : bpawns) fixed_bb |= (1ULL << s);
    // Locked Bc8 (58), Bf8 (61)
    fixed_bb |= (1ULL << 58) | (1ULL << 61);

    // Lower home knights Nb1 (1) attacks {a3(16), c3(18)}; Ng1 (6) attacks {f3(21), h3(23)}
    uint64_t lower_n_att = (1ULL << 16) | (1ULL << 18) | (1ULL << 21) | (1ULL << 23);
    // Lower Ke1 (4) is attacked by Black knights on d3 (19), f3 (21)
    uint64_t bn_forbid = (1ULL << 19) | (1ULL << 21);

    // Map open squares
    vector<int> open42;
    int sq2idx[64];
    memset(sq2idx, -1, sizeof(sq2idx));
    for (int s = 0; s < 64; ++s) {
        if (!(fixed_bb & (1ULL << s))) {
            sq2idx[s] = (int)open42.size();
            open42.push_back(s);
        }
    }
    assert(open42.size() == 38);

    // Q and K can ONLY live on open squares NOT in {a8(56), b8(57), g8(62), h8(63)} -> 38 squares!
    // Wait: can Q or K stand on a3, c3, f3, h3?
    //   Q CAN stand on a3, c3, f3, h3 (Q isn't king, Lower won't capture in quiet walk!).
    //   K CANNOT stand on a3, c3, f3, h3 (would be in check from Nb1/Ng1!).
    vector<int> q_sqs, k_sqs, bn_sqs;
    int q_id[64], k_id[64], bn_id[64];
    memset(q_id, -1, sizeof(q_id));
    memset(k_id, -1, sizeof(k_id));
    memset(bn_id, -1, sizeof(bn_id));
    for (int s : open42) {
        q_id[s] = (int)q_sqs.size();
        q_sqs.push_back(s);
        if (!(lower_n_att & (1ULL << s))) {
            k_id[s] = (int)k_sqs.size();
            k_sqs.push_back(s);
        }
        if (!(bn_forbid & (1ULL << s))) {
            bn_id[s] = (int)bn_sqs.size();
            bn_sqs.push_back(s);
        }
    }
    int NQ = q_sqs.size();   // 38
    int NK = k_sqs.size();   // 34
    int NB = bn_sqs.size();  // 40
    int NP = NB * (NB - 1) / 2; // 780

    cout << "Pure f6 Stage-2 dimensions: NQ=" << NQ << " NK=" << NK << " NB=" << NB << " pairs=" << NP << "\n";

    // Pair indexing for unordered {b1, b2} with 0 <= b1 < b2 < NB
    vector<pair<int,int>> pair2bb(NP);
    vector<vector<int>> bb2pair(NB, vector<int>(NB, -1));
    {
        int idx = 0;
        for (int i = 0; i < NB; ++i)
            for (int j = i + 1; j < NB; ++j) {
                pair2bb[idx] = {i, j};
                bb2pair[i][j] = bb2pair[j][i] = idx;
                ++idx;
            }
    }

    // Precompute knight adjacency in bn_sqs
    vector<vector<int>> n_adj(NB);
    int kdf[8] = {-2,-2,-1,-1,1,1,2,2}, kdr[8] = {-1,1,-2,2,-2,2,-1,1};
    for (int i = 0; i < NB; ++i) {
        int s = bn_sqs[i], f = sq_f(s), r = sq_r(s);
        for (int d = 0; d < 8; ++d) {
            int nf = f + kdf[d], nr = r + kdr[d];
            if (nf >= 0 && nf < 8 && nr >= 0 && nr < 8) {
                int ns = nr * 8 + nf;
                if (bn_id[ns] >= 0) n_adj[i].push_back(bn_id[ns]);
            }
        }
    }

    // Precompute king adjacency in k_sqs
    vector<vector<int>> k_adj(NK);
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

    // Precompute queen rays from each q_sqs[i] (stopping at fixed_bb!)
    // Store list of rays; each ray is a sequence of squares (ending before first fixed_bb square)
    vector<array<vector<int>, 8>> q_rays(NQ);
    int qdf[8] = {-1,-1,-1,0,0,1,1,1}, qdr[8] = {-1,0,1,-1,1,-1,0,1};
    for (int i = 0; i < NQ; ++i) {
        int s = q_sqs[i], f = sq_f(s), r = sq_r(s);
        for (int d = 0; d < 8; ++d) {
            int nf = f + qdf[d], nr = r + qdr[d];
            while (nf >= 0 && nf < 8 && nr >= 0 && nr < 8) {
                int ns = nr * 8 + nf;
                if (fixed_bb & (1ULL << ns)) break;
                assert(q_id[ns] >= 0);
                q_rays[i][d].push_back(ns);
                nf += qdf[d]; nr += qdr[d];
            }
        }
    }

    // Total states: (ra in {0,1}) * (rh in {0,1}) * NQ * NK * NP
    // ra=0 -> Ra8 on a8(56), ra=1 -> Ra8 on b8(57)
    // rh=0 -> Rh8 on h8(63), rh=1 -> Rh8 on g8(62)
    const size_t STRIDE_K = NP;
    const size_t STRIDE_Q = (size_t)NK * STRIDE_K;
    const size_t STRIDE_RH = (size_t)NQ * STRIDE_Q;
    const size_t STRIDE_RA = 2 * STRIDE_RH;
    const size_t TOTAL = 2 * STRIDE_RA;
    cout << "Total state array size: " << TOTAL << " (" << (TOTAL / 1000000.0) << " M)\n";

    vector<int8_t> dist(TOTAL, -1);

    auto encode = [&](int ra, int rh, int qi, int ki, int pi) -> size_t {
        return (size_t)ra * STRIDE_RA + (size_t)rh * STRIDE_RH + (size_t)qi * STRIDE_Q + (size_t)ki * STRIDE_K + (size_t)pi;
    };

    // Home state: Ra8=a8(0), Rh8=h8(0), Q=d8(59), K=e8(60), BN={b8(57), g8(62)}
    int home_q = q_id[59];
    int home_k = k_id[60];
    int home_p = bb2pair[bn_id[57]][bn_id[62]];
    size_t home_st = encode(0, 0, home_q, home_k, home_p);

    dist[home_st] = 0;
    vector<uint32_t> cur = {(uint32_t)home_st};
    vector<uint32_t> nxt;
    nxt.reserve(1000000);

    int depth = 0;
    size_t reached = 1;
    uint32_t worst_st = (uint32_t)home_st;

    // Also count TOTAL geometrically valid (non-overlapping) states to see if 100% are reachable!
    size_t total_valid = 0;
    for (int ra = 0; ra < 2; ++ra) {
        int ra_sq = ra ? 57 : 56;
        for (int rh = 0; rh < 2; ++rh) {
            int rh_sq = rh ? 62 : 63;
            for (int qi = 0; qi < NQ; ++qi) {
                int qsq = q_sqs[qi];
                for (int ki = 0; ki < NK; ++ki) {
                    int ksq = k_sqs[ki];
                    if (ksq == qsq) continue;
                    uint64_t occ = (1ULL << ra_sq) | (1ULL << rh_sq) | (1ULL << qsq) | (1ULL << ksq);
                    for (int pi = 0; pi < NP; ++pi) {
                        auto [b1, b2] = pair2bb[pi];
                        if ((occ & (1ULL << bn_sqs[b1])) || (occ & (1ULL << bn_sqs[b2]))) continue;
                        total_valid++;
                    }
                }
            }
        }
    }

    // Check if any reached state blocks ALL 4 Lower wait shuttles!
    // Lower wait shuttles:
    //   Nb1->a3(16) attacks {b5(33), c4(26)}
    //   Nb1->c3(18) attacks {a4(24), b5(33), d5(35), e4(28)}
    //   Ng1->f3(21) attacks {d4(27), e5(36), g5(38), h4(31)}
    //   Ng1->h3(23) attacks {f4(29), g5(38)}
    int wait_sq[4] = {16, 18, 21, 23};
    uint64_t wait_att[4] = {
        (1ULL<<33)|(1ULL<<26),
        (1ULL<<24)|(1ULL<<33)|(1ULL<<35)|(1ULL<<28),
        (1ULL<<27)|(1ULL<<36)|(1ULL<<38)|(1ULL<<31),
        (1ULL<<29)|(1ULL<<38)
    };
    size_t no_lower_wait_states = 0;

    while (!cur.empty()) {
        nxt.clear();
        for (uint32_t st : cur) {
            size_t tmp = st;
            int pi = tmp % STRIDE_K; tmp /= STRIDE_K;
            int ki = tmp % NK; tmp /= NK;
            int qi = tmp % NQ; tmp /= NQ;
            int rh = tmp % 2; tmp /= 2;
            int ra = tmp;

            int ra_sq = ra ? 57 : 56;
            int rh_sq = rh ? 62 : 63;
            int qsq = q_sqs[qi];
            int ksq = k_sqs[ki];
            auto [b1, b2] = pair2bb[pi];
            int b1_sq = bn_sqs[b1], b2_sq = bn_sqs[b2];
            uint64_t occ = (1ULL << ra_sq) | (1ULL << rh_sq) | (1ULL << qsq) | (1ULL << ksq) | (1ULL << b1_sq) | (1ULL << b2_sq);

            // Check if Lower has at least 1 safe wait shuttle from this state!
            bool has_w = false;
            for (int w = 0; w < 4; ++w) {
                if (!(occ & (1ULL << wait_sq[w])) && !(wait_att[w] & (1ULL << ksq))) {
                    has_w = true;
                    break;
                }
            }
            if (!has_w) no_lower_wait_states++;

            auto try_push = [&](size_t nst) {
                if (dist[nst] == -1) {
                    dist[nst] = (int8_t)(depth + 1);
                    nxt.push_back((uint32_t)nst);
                    worst_st = (uint32_t)nst;
                    reached++;
                }
            };

            // 1. Ra8 move: a8 <-> b8
            int nra_sq = ra ? 56 : 57;
            if (!(occ & (1ULL << nra_sq))) {
                try_push(encode(1 - ra, rh, qi, ki, pi));
            }
            // 2. Rh8 move: h8 <-> g8
            int nrh_sq = rh ? 63 : 62;
            if (!(occ & (1ULL << nrh_sq))) {
                try_push(encode(ra, 1 - rh, qi, ki, pi));
            }
            // 3. King move
            for (int nki : k_adj[ki]) {
                int nksq = k_sqs[nki];
                if (!(occ & (1ULL << nksq))) {
                    try_push(encode(ra, rh, qi, nki, pi));
                }
            }
            // 4. Queen move
            for (int d = 0; d < 8; ++d) {
                for (int nqsq : q_rays[qi][d]) {
                    if (occ & (1ULL << nqsq)) break;
                    try_push(encode(ra, rh, q_id[nqsq], ki, pi));
                }
            }
            // 5. BN1 move
            for (int nb1 : n_adj[b1]) {
                int nsq = bn_sqs[nb1];
                if (!(occ & (1ULL << nsq))) {
                    try_push(encode(ra, rh, qi, ki, bb2pair[nb1][b2]));
                }
            }
            // 6. BN2 move
            for (int nb2 : n_adj[b2]) {
                int nsq = bn_sqs[nb2];
                if (!(occ & (1ULL << nsq))) {
                    try_push(encode(ra, rh, qi, ki, bb2pair[b1][nb2]));
                }
            }
        }
        if (!nxt.empty()) {
            depth++;
            cout << "  depth " << setw(2) << depth << ": +" << nxt.size() << " (total " << reached << ")\n";
        }
        cur.swap(nxt);
    }

    cout << "\n========================================================================\n";
    cout << "EXACT 100% EXHAUSTIVE STAGE-2 RESULT FOR PURE f6 (ALL 6 BLACK PIECES):\n";
    cout << "  Total valid non-overlapping Black states : " << total_valid << "\n";
    cout << "  Reached from home (connected!)           : " << reached << "\n";
    cout << "  Unreachable states                       : " << (total_valid - reached) << "\n";
    cout << "  EXACT MAX BLACK MOVES TO HOME (DIAMETER) : " << depth << " moves (= " << (2 * depth) << " plies!!)\n";
    cout << "  States with NO safe Lower wait shuttle   : " << no_lower_wait_states << "\n";
    // Print worst state
    {
        size_t tmp = worst_st;
        int pi = tmp % STRIDE_K; tmp /= STRIDE_K;
        int ki = tmp % NK; tmp /= NK;
        int qi = tmp % NQ; tmp /= NQ;
        int rh = tmp % 2; tmp /= 2;
        int ra = tmp;
        auto [b1, b2] = pair2bb[pi];
        auto nm = [](int s) { string r; r += char('a' + (s&7)); r += char('1' + (s>>3)); return r; };
        cout << "  Worst state at depth " << depth << ": Ra=" << nm(ra?57:56) << " Rh=" << nm(rh?62:63)
             << " Q=" << nm(q_sqs[qi]) << " K=" << nm(k_sqs[ki])
             << " BN={" << nm(bn_sqs[b1]) << "," << nm(bn_sqs[b2]) << "}\n";
    }
    cout << "========================================================================\n";
    return 0;
}
