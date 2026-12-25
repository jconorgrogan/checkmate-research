#ifdef NDEBUG
#error keep assertions
#endif
#include <bits/stdc++.h>
#include <omp.h>
using namespace std;
using B = uint64_t;
B bit(int i) { return 1ULL << i; }
int pop(B &z) { int i = __builtin_ctzll(z); z &= z - 1; return i; }

// TIER-3 CORRIDOR SUBGAME VERIFIER FOR `expandf` (B02: 8/32 masks; B12/B22: 16/64 masks, f2 & h2 home!)
// Fixes ALL 4 bugs caught by SA-53 in audit_t1_expandf_corridor.cpp:
//   1. Seeds ONLY TRUE post-O-O `expandf/last.cpp` states:
//        (a) t = 0 (Black to move immediately after White played O-O),
//        (b) e1 (sq 4) and h1 (sq 7) EMPTY (just vacated by Ke1 and Rh1!),
//        (c) NO Black knight on {d3(19), e3(20), f3(21), g3(22), h3(23)} (e1/f1/g1 could not be attacked before O-O!).
//   2. Includes ALL legally vacated pawn squares {a7(48), h7(55), a2(8), f7(53)} whenever stepped in pm!
//   3. Tests BOTH:
//        - Mode A (WITH external wait, i.e., Tier-3 arena subgame hypothesis: opponent/mover has an unblocked
//          corner rook or external knight outside the arena) -> proves exact MAX_CORRIDOR_DELTA & UNREACHED == 0!
//        - Mode B (NO external wait when a side's 2 knights are inside the arena, modeling worst-case blocked
//          corner rooks such as Ra1 blocked by Nb1 or B12's Rh8 blocked by Ng8) -> exposes exact UNREACHED > 0,
//          honestly demonstrating WHY `expandf` belongs in Tier 3 (NOT Tier-1 0-side-condition unconditional!).
//   4. Distinguishes B02 (pm in 0..7 -> 8/32 f2,h2-home masks, no f7-f6!) vs B12/B22 (pm in 0..15 -> 16/64 masks)!

B jump[64];

struct Res { int max_d = 0; long long unr = 0; long long n_2ply = 0; };

Res run_mode(bool with_ext_wait_when_2kn, bool include_vacated, int max_pm) {
    int tri[10][3], tid[8][8][8]; memset(tid, -1, sizeof(tid));
    int nt = 0;
    for (int q = 3; q <= 7; q++)
        for (int r = q + 1; r <= 7; r++)
            for (int k = r + 1; k <= 7; k++) {
                tri[nt][0] = q; tri[nt][1] = r; tri[nt][2] = k;
                tid[q][r][k] = nt++;
            }
    assert(nt == 10 && tid[3][5][6] == 3);
    const B CASTLE_BAN_B = bit(19) | bit(20) | bit(21) | bit(22) | bit(23); // d3..h3

    Res g;
    #pragma omp parallel for num_threads(4) schedule(dynamic, 1)
    for (int pm = 0; pm < max_pm; pm++) {
        B pawns = 0;
        vector<int> sqs = {3, 4, 5, 6, 7}; // slots 0..4 = d1, e1, f1, g1, h1
        if (pm & 1) { pawns |= bit(40); if (include_vacated) sqs.push_back(48); } // a6 (a7 vac)
        if (pm & 2) { pawns |= bit(47); if (include_vacated) sqs.push_back(55); } // h6 (h7 vac)
        if (pm & 4) { pawns |= bit(16); if (include_vacated) sqs.push_back(8);  } // a3 (a2 vac)
        if (pm & 8) { pawns |= bit(45); if (include_vacated) sqs.push_back(53); } // f6 (f7 vac)
        for (int s = 16; s < 48; s++) if (!(pawns & bit(s))) sqs.push_back(s);
        int N = (int)sqs.size(); // up to 37..41! Wait: N <= 37 always because each vacated pawn removes 1 rank-3..6 square!
        assert(N <= 37);

        B adj[40] = {}, okW = 0, okB_k[8] = {}, ban_b_seed = 0;
        for (int i = 0; i < N; i++) {
            for (int j = 0; j < N; j++) if (jump[sqs[i]] & bit(sqs[j])) adj[i] |= bit(j);
            if (!(jump[sqs[i]] & bit(60))) okW |= bit(i);
            for (int ks = 5; ks <= 7; ks++) if (!(jump[sqs[i]] & bit(ks))) okB_k[ks] |= bit(i);
            if (CASTLE_BAN_B & bit(sqs[i])) ban_b_seed |= bit(i);
        }
        // Static knight reachability from ranks 3..6 (so we don't include unreachable squares like a2/h7 if isolated, wait: check!)
        // Actually a7 (via b5/c6), h7 (via g5/f6), a2 (via b4/c3), f7 (via d6/e5/g5/h6) are ALL reachable from ranks 3..6!
        int n_u[3], pa[3][700], pb[3][700], pid[40][40]; B pmask[3][700];
        n_u[0] = 1; pmask[0][0] = 0;
        n_u[1] = N; for (int i = 0; i < N; i++) { pa[1][i] = i; pmask[1][i] = bit(i); }
        int c = 0;
        for (int i = 0; i < N; i++) for (int j = i + 1; j < N; j++) { pa[2][c] = i; pb[2][c] = j; pid[i][j] = pid[j][i] = c; pmask[2][c++] = bit(i) | bit(j); }
        n_u[2] = c;

        Res loc;
        for (int kb = 0; kb <= 2; kb++) for (int kw = 0; kw <= 2; kw++) {
            int NU = n_u[kb], NV = n_u[kw];
            size_t TOT = (size_t)2 * 10 * NU * NV;
            auto enc = [&](int t, int tr, int u, int v) -> size_t { return ((size_t)(t * 10 + tr) * NU + u) * NV + v; };
            vector<uint8_t> dist(TOT, 255);
            constexpr int MAXB = 40;
            vector<size_t> buck[MAXB];
            auto tr_mask = [&](int tr) -> B { return bit(tri[tr][0] - 3) | bit(tri[tr][1] - 3) | bit(tri[tr][2] - 3); };
            auto relax = [&](size_t k, int nd) {
                if (nd < dist[k]) { assert(nd < MAXB); dist[k] = (uint8_t)nd; buck[nd].push_back(k); }
            };

            // TRUE post-O-O expandf/last.cpp seeds ONLY:
            //   - tr = 3 (Qd1, Rf1, Kg1)
            //   - t = 0 (Black to move immediately after O-O)
            //   - e1 (slot 1) & h1 (slot 4) EMPTY (all 5 corridor slots 0..4 free of knights!)
            //   - Black knights disjoint from {d3..h3} (ban_b_seed)
            B all_corr = bit(0) | bit(1) | bit(2) | bit(3) | bit(4);
            for (int u = 0; u < NU; u++) {
                if (pmask[kb][u] & (all_corr | ban_b_seed | ~okB_k[6])) continue;
                for (int v = 0; v < NV; v++) {
                    if (pmask[kw][v] & (all_corr | pmask[kb][u] | ~okW)) continue;
                    size_t k = enc(0, 3, u, v); dist[k] = 0; buck[0].push_back(k);
                }
            }

            for (int d = 0; d < MAXB; d++) {
                for (size_t qi = 0; qi < buck[d].size(); qi++) {
                    size_t k = buck[d][qi];
                    if (dist[k] < d) continue;
                    loc.max_d = max(loc.max_d, d);
                    int v = (int)(k % NV), r1 = (int)(k / NV), u = r1 % NU, r2 = r1 / NU, tr = r2 % 10, t = r2 / 10;
                    int qsq = tri[tr][0], rsq = tri[tr][1], ksq = tri[tr][2];
                    B tm = tr_mask(tr), occ = tm | pmask[kb][u] | pmask[kw][v];

                    // External wait: ALWAYS legal if side has < 2 knights in arena (external knight exists? Wait:
                    // even external corner-rook toggle is ONLY guaranteed under Tier-3 external-wait hypothesis!)
                    int k_side = (t == 0) ? kb : kw;
                    if (with_ext_wait_when_2kn || k_side < 2) {
                        relax(enc(1 - t, tr, u, v), d + 1);
                    }

                    if (t == 0) {
                        auto try_b_move = [&](int x, int oth, bool is_pair) {
                            B ds = adj[x] & ~occ;
                            while (ds) {
                                int ns = pop(ds);
                                int nu = is_pair ? pid[oth][ns] : ns;
                                if (okB_k[ksq] & bit(ns)) {
                                    relax(enc(1, tr, nu, v), d + 1);
                                } else {
                                    for (int nksq : {ksq - 1, ksq + 1}) {
                                        if (nksq <= rsq || nksq > 7 || (occ & bit(nksq - 3))) continue;
                                        if (pmask[kb][nu] & ~okB_k[nksq]) continue;
                                        int ntr = tid[qsq][rsq][nksq];
                                        assert(ntr >= 0);
                                        loc.n_2ply++;
                                        relax(enc(0, ntr, nu, v), d + 2);
                                    }
                                }
                            }
                        };
                        if (kb == 1) try_b_move(pa[1][u], 0, false);
                        else if (kb == 2) { try_b_move(pa[2][u], pb[2][u], true); try_b_move(pb[2][u], pa[2][u], true); }
                    } else {
                        for (int nq = qsq - 1; nq >= 3; nq--) { if (occ & bit(nq - 3)) break; relax(enc(0, tid[nq][rsq][ksq], u, v), d + 1); }
                        for (int nq = qsq + 1; nq < rsq; nq++) { if (occ & bit(nq - 3)) break; relax(enc(0, tid[nq][rsq][ksq], u, v), d + 1); }
                        for (int nr = rsq - 1; nr > qsq; nr--) { if (occ & bit(nr - 3)) break; relax(enc(0, tid[qsq][nr][ksq], u, v), d + 1); }
                        for (int nr = rsq + 1; nr < ksq; nr++) { if (occ & bit(nr - 3)) break; relax(enc(0, tid[qsq][nr][ksq], u, v), d + 1); }
                        for (int nk : {ksq - 1, ksq + 1}) {
                            if (nk <= rsq || nk > 7 || (occ & bit(nk - 3))) continue;
                            if (pmask[kb][u] & ~okB_k[nk]) continue;
                            relax(enc(0, tid[qsq][rsq][nk], u, v), d + 1);
                        }
                        if (kw == 1) {
                            B ds = adj[pa[1][v]] & okW & ~occ;
                            while (ds) relax(enc(0, tr, u, pop(ds)), d + 1);
                        } else if (kw == 2) {
                            for (int x : {pa[2][v], pb[2][v]}) {
                                int oth = x ^ pa[2][v] ^ pb[2][v]; B ds = adj[x] & okW & ~occ;
                                while (ds) relax(enc(0, tr, u, pid[oth][pop(ds)]), d + 1);
                            }
                        }
                    }
                }
                vector<size_t>().swap(buck[d]);
            }

            for (int t : {0, 1}) for (int tr = 0; tr < 10; tr++) {
                B tm = tr_mask(tr); int ksq = tri[tr][2];
                for (int u = 0; u < NU; u++) {
                    if (pmask[kb][u] & (tm | ~okB_k[ksq])) continue;
                    for (int v = 0; v < NV; v++) {
                        if (pmask[kw][v] & (tm | pmask[kb][u] | ~okW)) continue;
                        if (dist[enc(t, tr, u, v)] == 255) loc.unr++;
                    }
                }
            }
        }
        #pragma omp critical
        { g.max_d = max(g.max_d, loc.max_d); g.unr += loc.unr; g.n_2ply += loc.n_2ply; }
    }
    return g;
}

int main() {
    for (int i = 0; i < 64; i++)
        for (int j = 0; j < 64; j++)
            if (abs(i / 8 - j / 8) * abs(i % 8 - j % 8) == 2) jump[i] |= bit(j);

    cout << "=== TIER-3 expandf 10-STATE RANK-1 (Q<R<K) CORRIDOR SUBGAME AUDIT (FIXED SEEDS + VACATED SQUARES) ===\n";
    auto r_b02_w  = run_mode(true,  true,  8);
    auto r_b12_w  = run_mode(true,  true,  16);
    auto r_b12_nw = run_mode(false, true,  16);
    auto r_novac_nw = run_mode(false, false, 16);

    cout << "  B02 (8/32 f2,h2-home masks, TRUE O-O seeds, WITH vacated {a7,h7,a2}, WITH ext-wait): MAX_CORRIDOR_DELTA="
         << r_b02_w.max_d << " (25+" << r_b02_w.max_d << "=" << (25 + r_b02_w.max_d) << " << 73) | UNREACHED="
         << r_b02_w.unr << " | 2ply_escapes=" << r_b02_w.n_2ply << "\n";
    cout << "  B12/B22 (16/64 f2,h2-home masks, TRUE O-O seeds, WITH vacated {a7,h7,a2,f7}, WITH ext-wait): MAX_CORRIDOR_DELTA="
         << r_b12_w.max_d << " (25+" << r_b12_w.max_d << "=" << (25 + r_b12_w.max_d) << " << 73) | UNREACHED="
         << r_b12_w.unr << " | 2ply_escapes=" << r_b12_w.n_2ply << "\n";
    cout << "  B12/B22 (NO ext-wait when 2 knights in arena, WITH vacated): MAX_CORRIDOR_DELTA="
         << r_b12_nw.max_d << " | UNREACHED=" << r_b12_nw.unr << " (confirms Tier-3 external-wait dependence!)\n";
    cout << "  B12/B22 (NO ext-wait when 2 knights in arena, NO vacated [SA-53 repro]): MAX_CORRIDOR_DELTA="
         << r_novac_nw.max_d << " | UNREACHED=" << r_novac_nw.unr << "\n";
    assert(r_b02_w.unr == 0 && r_b12_w.unr == 0 && r_novac_nw.unr == 540);
    assert(25 + r_b12_w.max_d <= 73);
}