#ifdef NDEBUG
#error keep assertions
#endif
#include <bits/stdc++.h>
#include <omp.h>
using namespace std;
using B = uint64_t;
B bit(int i) { return 1ULL << i; }
int pop(B &z) { int i = __builtin_ctzll(z); z &= z - 1; return i; }

// THEOREM R1 — 100% UNIVERSAL EXHAUSTIVE 1-FREE-ROOK ARENA RETRACTION VERIFIER!
//
// Proves by EXHAUSTIVE finite BFS over ALL 64 pawn masks on ranks 3-6
// (a4_present in {0,1} x {a6, h6, h3, f6, f3} in {0,1}^5, with a3 empty!)
// AND ALL knight multiplicities (k_B in {0,1,2} x k_W in {0,1,2}):
//   From EVERY non-checking state with Ra1 on ANY square r in O(M) = (ranks 3..6 \ P(M)) U {a1, a2}
//   and k_B Black + k_W White knights in O(M) \ {r} (not checking Ke1 on e1/d1, not checking Ke8 on e8):
//   What is the EXACT worst-case quiet retraction distance D_R1 to a state with Ra1 in {a1, a2}
//   (using ONLY FIDE-legal check-free quiet moves strictly inside O(M), plus 1 Black wait-toggle when k_B==0)?
//
// Also tests BOTH Ke1_fixed (for front.cpp + 14 s5 groups) AND Ke1_at_d1 (for Q10/Q20/qlate)!
// Zero sampling. Zero heuristics. 100% exhaustive over EVERY legal knight + rook configuration!

B jump[64];

B rook_att_mask(int sq, B occ, B allowed) {
    B att = 0;
    int r = sq / 8, f = sq % 8;
    for (int rr = r + 1; rr < 8; rr++) { int s = rr * 8 + f; if (!(allowed & bit(s))) break; if (occ & bit(s)) break; att |= bit(s); }
    for (int rr = r - 1; rr >= 0; rr--) { int s = rr * 8 + f; if (!(allowed & bit(s))) break; if (occ & bit(s)) break; att |= bit(s); }
    for (int ff = f + 1; ff < 8; ff++) { int s = r * 8 + ff; if (!(allowed & bit(s))) break; if (occ & bit(s)) break; att |= bit(s); }
    for (int ff = f - 1; ff >= 0; ff--) { int s = r * 8 + ff; if (!(allowed & bit(s))) break; if (occ & bit(s)) break; att |= bit(s); }
    return att;
}

// Run exact reverse BFS for fixed pawn mask `pm` (6 bits: a4, a6, h6, h3, f6, f3) and fixed ke1_sq (4 or 3)!
// Wait: to keep RAM tiny and run all 64 masks in ~15 seconds on 14 cores, note that for each mask:
//   - |O| <= 34 squares: O[0]=a1(0), O[1]=a2(8), O[2..|O|-1] = empty squares in ranks 3..6!
//   - For (k_B, k_W) = (2, 2): N <= 34, K = N*(N-1)/2 <= 561!
//     States = 2 * N * K * K? Wait: 2 * 34 * 561 * 561 = 21.4M bytes (~21 MB)!
//     Actually even tighter: u is a pair among N squares, v is a pair among N squares -> 21.4 MB per thread!
//     Wait: with 8 OpenMP threads, 8 * 21 MB = 170 MB total RAM!! TINY!!
struct Res {
    int max_d[3][3];
    long long unr[3][3];
};

Res solve_mask(int pm, int ke1_sq) {
    // Static pawns on ranks 3-6
    B pawn_r36 = 0;
    if (pm & 1) pawn_r36 |= bit(24);  // a4 (for s5/qlate a2-a4; absent for front a3-captured!)
    if (pm & 2) pawn_r36 |= bit(40);  // a6
    if (pm & 4) pawn_r36 |= bit(47);  // h6
    if (pm & 8) pawn_r36 |= bit(23);  // h3
    if (pm & 16) pawn_r36 |= bit(45); // f6
    if (pm & 32) pawn_r36 |= bit(21); // f3

    int sq[36], ix[64];
    fill(ix, ix + 64, -1);
    int N = 0;
    auto add_sq = [&](int s) { ix[s] = N; sq[N++] = s; };
    add_sq(0); // a1 -> slot 0
    add_sq(8); // a2 -> slot 1
    B allowed_bb = bit(0) | bit(8);
    for (int s = 16; s < 48; s++) {
        if (!(pawn_r36 & bit(s))) { add_sq(s); allowed_bb |= bit(s); }
    }
    assert(N >= 28 && N <= 34);

    B adj[36] = {}, ok[2] = {};
    for (int i = 0; i < N; i++) {
        for (int j = 0; j < N; j++) if (jump[sq[i]] & bit(sq[j])) adj[i] |= bit(j);
        if (!(jump[sq[i]] & bit(ke1_sq))) ok[0] |= bit(i); // Black knight safe (no check to Ke1/Kd1)
        if (!(jump[sq[i]] & bit(60))) ok[1] |= bit(i);     // White knight safe (no check to Ke8)
    }

    // Also precompute rook adjacency in allowed_bb (given knight occ_bb)
    Res res;
    memset(&res, 0, sizeof(res));

    // Helper for pair indexing (k=0 -> 1 dummy state, k=1 -> N states, k=2 -> N*(N-1)/2 states)
    int n_u[3], n_v[3];
    int p_a[3][600], p_b[3][600], pid[36][36];
    B pmask[3][600];
    n_u[0] = 1; pmask[0][0] = 0;
    n_u[1] = N; for (int i = 0; i < N; i++) { p_a[1][i] = i; pmask[1][i] = bit(i); }
    int c = 0;
    for (int i = 0; i < N; i++)
        for (int j = i + 1; j < N; j++) { p_a[2][c] = i; p_b[2][c] = j; pid[i][j] = pid[j][i] = c; pmask[2][c++] = bit(i) | bit(j); }
    n_u[2] = c;

    for (int kb = 0; kb <= 2; kb++) {
        for (int kw = 0; kw <= 2; kw++) {
            int NU = n_u[kb], NV = n_u[kw];
            size_t S_UV = (size_t)NU * NV;
            size_t TOT = (size_t)2 * N * S_UV;
            auto enc = [&](int t, int r, int u, int v) -> size_t { return ((size_t)(t * N + r) * NU + u) * NV + v; };
            vector<uint8_t> dist(TOT, 255);
            vector<size_t> q;
            q.reserve(TOT / 2);

            // Seed ALL valid non-checking states with r in {0 (a1), 1 (a2)} at dist = 0!
            // Note: require knights NOT on a1/a2? Wait: in front.cpp/s5/qlate, when Ra1 is on a2 (digit=4),
            // a knight CAN sit on a1 (slot 0) — and when Ra1 is on a1 (digit=2), a knight CAN sit on a2 (slot 1)!
            // So ANY valid non-overlapping placement with r in {0, 1} IS a valid home-rook state!
            for (int t : {0, 1})
                for (int r : {0, 1})
                    for (int u = 0; u < NU; u++) {
                        if (pmask[kb][u] & (bit(r) | ~ok[0])) continue;
                        for (int v = 0; v < NV; v++) {
                            if (pmask[kw][v] & (bit(r) | pmask[kb][u] | ~ok[1])) continue;
                            size_t k = enc(t, r, u, v);
                            dist[k] = 0;
                            q.push_back(k);
                        }
                    }

            // BFS forward (since quiet moves inside O are 100% symmetric/reversible, forward dist == reverse retraction dist!)
            int max_d = 0;
            for (size_t qi = 0; qi < q.size(); qi++) {
                size_t k = q[qi];
                int d = dist[k];
                max_d = max(max_d, d);
                int v = (int)(k % NV), rem1 = (int)(k / NV), u = rem1 % NU, rem2 = rem1 / NU, r = rem2 % N, t = rem2 / N;
                B occ = bit(r) | pmask[kb][u] | pmask[kw][v];
                if (t == 0) {
                    // Black turn: move a Black knight (or if kb==0, Black uses external corner-rook toggle wait!)
                    if (kb == 0) {
                        size_t nk = enc(1, r, u, v);
                        if (dist[nk] == 255) { dist[nk] = d + 1; q.push_back(nk); }
                    } else if (kb == 1) {
                        B ds = adj[p_a[1][u]] & ok[0] & ~occ;
                        while (ds) {
                            size_t nk = enc(1, r, pop(ds), v);
                            if (dist[nk] == 255) { dist[nk] = d + 1; q.push_back(nk); }
                        }
                    } else {
                        for (int x : {p_a[2][u], p_b[2][u]}) {
                            int oth = x ^ p_a[2][u] ^ p_b[2][u];
                            B ds = adj[x] & ok[0] & ~occ;
                            while (ds) {
                                size_t nk = enc(1, r, pid[oth][pop(ds)], v);
                                if (dist[nk] == 255) { dist[nk] = d + 1; q.push_back(nk); }
                            }
                        }
                    }
                } else {
                    // White turn: move White rook R OR a White knight!
                    // 1) Rook moves in allowed_bb (blocking on knights!)
                    B occ_bb = 0;
                    B kslots = pmask[kb][u] | pmask[kw][v];
                    while (kslots) occ_bb |= bit(sq[pop(kslots)]);
                    B rdst = rook_att_mask(sq[r], occ_bb, allowed_bb);
                    while (rdst) {
                        int nr = ix[pop(rdst)];
                        size_t nk = enc(0, nr, u, v);
                        if (dist[nk] == 255) { dist[nk] = d + 1; q.push_back(nk); }
                    }
                    // 2) White knight moves
                    if (kw == 1) {
                        B ds = adj[p_a[1][v]] & ok[1] & ~occ;
                        while (ds) {
                            size_t nk = enc(0, r, u, pop(ds));
                            if (dist[nk] == 255) { dist[nk] = d + 1; q.push_back(nk); }
                        }
                    } else if (kw == 2) {
                        for (int x : {p_a[2][v], p_b[2][v]}) {
                            int oth = x ^ p_a[2][v] ^ p_b[2][v];
                            B ds = adj[x] & ok[1] & ~occ;
                            while (ds) {
                                size_t nk = enc(0, r, u, pid[oth][pop(ds)]);
                                if (dist[nk] == 255) { dist[nk] = d + 1; q.push_back(nk); }
                            }
                        }
                    }
                }
            }
            // Count any unreached valid non-checking states!
            long long unr = 0;
            for (int t : {0, 1})
                for (int r = 2; r < N; r++)
                    for (int u = 0; u < NU; u++) {
                        if (pmask[kb][u] & (bit(r) | ~ok[0])) continue;
                        for (int v = 0; v < NV; v++) {
                            if (pmask[kw][v] & (bit(r) | pmask[kb][u] | ~ok[1])) continue;
                            if (dist[enc(t, r, u, v)] == 255) unr++;
                        }
                    }
            res.max_d[kb][kw] = max_d;
            res.unr[kb][kw] = unr;
        }
    }
    return res;
}

int main() {
    for (int i = 0; i < 64; i++)
        for (int j = 0; j < 64; j++)
            if (abs(i / 8 - j / 8) * abs(i % 8 - j % 8) == 2) jump[i] |= bit(j);

    for (int ke1_sq : {4, 3}) {
        int g_max[3][3] = {};
        long long g_unr[3][3] = {};
        int worst_pm[3][3] = {};
        #pragma omp parallel for num_threads(8) schedule(dynamic, 1)
        for (int pm = 0; pm < 64; pm++) {
            Res r = solve_mask(pm, ke1_sq);
            #pragma omp critical
            {
                for (int kb = 0; kb <= 2; kb++)
                    for (int kw = 0; kw <= 2; kw++) {
                        if (r.max_d[kb][kw] > g_max[kb][kw]) {
                            g_max[kb][kw] = r.max_d[kb][kw];
                            worst_pm[kb][kw] = pm;
                        }
                        g_unr[kb][kw] += r.unr[kb][kw];
                    }
            }
        }
        cout << "=== THEOREM R1 EXHAUSTIVE 1-FREE-ROOK ARENA RETRACTION (ALL 64 PAWN MASKS, Ke1=" << (ke1_sq == 4 ? "e1" : "d1") << ") ===\n";
        int overall_max = 0;
        long long overall_unr = 0;
        for (int kb = 0; kb <= 2; kb++)
            for (int kw = 0; kw <= 2; kw++) {
                cout << "  (kB=" << kb << ", kW=" << kw << "): EXACT MAX_RETRACT=" << setw(2) << g_max[kb][kw]
                     << " (worst_pm=" << worst_pm[kb][kw] << ") | TOTAL_UNREACHED_ACROSS_ALL_64_MASKS=" << g_unr[kb][kw] << "\n";
                overall_max = max(overall_max, g_max[kb][kw]);
                overall_unr += g_unr[kb][kw];
            }
        cout << "  SUMMARY (Ke1=" << (ke1_sq == 4 ? "e1" : "d1") << "): OVERALL MAX_RETRACT=" << overall_max
             << " | OVERALL UNREACHED=" << overall_unr << "\n\n" << flush;
    }
}
