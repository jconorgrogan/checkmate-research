#include <algorithm>
#include <array>
#include <cassert>
#include <cstdint>
#include <cstring>
#include <iostream>
#include <sstream>
#include <string>
#include <vector>
#include <omp.h>
using namespace std;
using B = uint64_t;
inline B bit(int i) { return 1ULL << i; }
inline int pop(B &z) { int i = __builtin_ctzll(z); z &= z - 1; return i; }

// SA-53 Cold Adversarial Clean-Room Audit of SA-35's `audit_t1_expandf_corridor.cpp`!
// Tests TWO independent defects in SA-35's proof:
//   Mode 0 (SA-35 original): seeds ALL (Qd1,Rf1,Kg1) states (incl. e1/h1 occupied, t=1,
//                            Black knights on d3/e3/f3/g3!) AND assumes unconditional external wait!
//   Mode 1 (TRUE expandf endpoints, WITH external wait):
//          seeds ONLY genuine post-O-O expandf endpoints: t=0 (Black to move),
//          e1 & h1 EMPTY, and NO Black knight on {d3,e3,f3,g3,h3} (since e1,f1,g1 unattacked at O-O!).
//   Mode 2 (TRUE expandf endpoints, NO external wait when side's 2 knights are in arena,
//          representing blocked Ra1 by Nb1 or blocked Rh8 by Ng8 with u_tag=1!):
//   Mode 3 (SA-35 seeds, NO external wait when side's 2 knights are in arena — pure external-wait test!).

B jump[64];

void run_mode(int mode, const char *label) {
    int tri[10][3];
    int tid[8][8][8]; memset(tid, -1, sizeof(tid));
    int nt = 0;
    for (int q = 3; q <= 7; q++)
        for (int r = q + 1; r <= 7; r++)
            for (int k = r + 1; k <= 7; k++) {
                tri[nt][0] = q; tri[nt][1] = r; tri[nt][2] = k;
                tid[q][r][k] = nt++;
            }

    int global_max_d = 0;
    long long global_unr = 0;
    string sample_unr;

    // Squares attacking e1(4), f1(5), g1(6) in ranks 3..6: d3(19), e3(20), f3(21), g3(22), h3(23)
    B castling_chk_bb = bit(19) | bit(20) | bit(21) | bit(22) | bit(23);
    B eh1_bb = bit(4) | bit(7);

    #pragma omp parallel for num_threads(4) schedule(dynamic, 1)
    for (int pm = 0; pm < 16; pm++) {
        B pawns = 0;
        if (pm & 1) pawns |= bit(40); // a6
        if (pm & 2) pawns |= bit(47); // h6
        if (pm & 4) pawns |= bit(16); // a3
        if (pm & 8) pawns |= bit(45); // f6
        vector<int> sqs = {3, 4, 5, 6, 7};
        for (int s = 16; s < 48; s++) if (!(pawns & bit(s))) sqs.push_back(s);
        int N = (int)sqs.size();
        B adj[40] = {}, okW = 0, okB_k[8] = {}, eh1_slots = 0, cchk_slots = 0;
        for (int i = 0; i < N; i++) {
            for (int j = 0; j < N; j++) if (jump[sqs[i]] & bit(sqs[j])) adj[i] |= bit(j);
            if (!(jump[sqs[i]] & bit(60))) okW |= bit(i);
            for (int ks = 5; ks <= 7; ks++) if (!(jump[sqs[i]] & bit(ks))) okB_k[ks] |= bit(i);
            if (eh1_bb & bit(sqs[i])) eh1_slots |= bit(i);
            if (castling_chk_bb & bit(sqs[i])) cchk_slots |= bit(i);
        }
        int n_u[3], pa[3][700], pb[3][700], pid[40][40]; B pmask[3][700];
        n_u[0] = 1; pmask[0][0] = 0;
        n_u[1] = N; for (int i = 0; i < N; i++) { pa[1][i] = i; pmask[1][i] = bit(i); }
        int c = 0;
        for (int i = 0; i < N; i++) for (int j = i + 1; j < N; j++) {
            pa[2][c] = i; pb[2][c] = j; pid[i][j] = pid[j][i] = c; pmask[2][c++] = bit(i) | bit(j);
        }
        n_u[2] = c;

        int loc_max = 0; long long loc_unr = 0; string loc_samp;
        for (int kb = 0; kb <= 2; kb++) for (int kw = 0; kw <= 2; kw++) {
            int NU = n_u[kb], NV = n_u[kw];
            size_t TOT = (size_t)2 * 10 * NU * NV;
            auto enc = [&](int t, int tr, int u, int v) -> size_t { return ((size_t)(t * 10 + tr) * NU + u) * NV + v; };
            vector<uint8_t> dist(TOT, 255);
            auto tr_mask = [&](int tr) -> B { return bit(tri[tr][0] - 3) | bit(tri[tr][1] - 3) | bit(tri[tr][2] - 3); };

            constexpr int MAXB = 80;
            vector<size_t> buck[MAXB];
            auto relax = [&](size_t k, int nd) {
                if (nd < MAXB && nd < dist[k]) { dist[k] = (uint8_t)nd; buck[nd].push_back(k); }
            };

            B m3 = tr_mask(3);
            bool true_seeds = (mode == 1 || mode == 2);
            for (int t : {0, 1}) {
                if (true_seeds && t != 0) continue; // expandf post-O-O endpoints have t=0 (Black to move) ONLY!
                for (int u = 0; u < NU; u++) {
                    if (pmask[kb][u] & (m3 | ~okB_k[6])) continue;
                    if (true_seeds && (pmask[kb][u] & (eh1_slots | cchk_slots))) continue;
                    for (int v = 0; v < NV; v++) {
                        if (pmask[kw][v] & (m3 | pmask[kb][u] | ~okW)) continue;
                        if (true_seeds && (pmask[kw][v] & eh1_slots)) continue;
                        relax(enc(t, 3, u, v), 0);
                    }
                }
            }

            bool no_ext_when_full = (mode == 2 || mode == 3);
            for (int d = 0; d < MAXB; d++) {
                for (size_t qi = 0; qi < buck[d].size(); qi++) {
                    size_t k = buck[d][qi];
                    if (dist[k] < d) continue;
                    loc_max = max(loc_max, d);
                    int v = (int)(k % NV), r1 = (int)(k / NV), u = r1 % NU, r2 = r1 / NU, tr = r2 % 10, t = r2 / 10;
                    int qsq = tri[tr][0], rsq = tri[tr][1], ksq = tri[tr][2];
                    B tm = tr_mask(tr), occ = tm | pmask[kb][u] | pmask[kw][v];

                    // External wait: in real chess, if all 2 knights of side t are inside arena AND corner rook is blocked (e.g. Nb1 or Ng8), NO external wait exists!
                    bool can_ext = true;
                    if (no_ext_when_full) {
                        if (t == 0 && kb == 2) can_ext = false;
                        if (t == 1 && kw == 2) can_ext = false;
                    }
                    if (can_ext) relax(enc(1 - t, tr, u, v), d + 1);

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
                                        if (nksq <= rsq || nksq > 7) continue;
                                        if (occ & bit(nksq - 3)) continue;
                                        if (pmask[kb][nu] & ~okB_k[nksq]) continue;
                                        int ntr = tid[qsq][rsq][nksq];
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
                        if (dist[enc(t, tr, u, v)] == 255) {
                            loc_unr++;
                            if (loc_samp.empty()) {
                                ostringstream os;
                                os << "pm=" << pm << " kb=" << kb << " kw=" << kw << " t=" << t
                                   << " tri=(" << tri[tr][0] << "," << tri[tr][1] << "," << tri[tr][2] << ")";
                                if (kb>=1) os << " u1=" << sqs[pa[kb][u]];
                                if (kb==2) os << " u2=" << sqs[pb[kb][u]];
                                if (kw>=1) os << " v1=" << sqs[pa[kw][v]];
                                if (kw==2) os << " v2=" << sqs[pb[kw][v]];
                                loc_samp = os.str();
                            }
                        }
                    }
                }
            }
        }
        #pragma omp critical
        {
            global_max_d = max(global_max_d, loc_max);
            global_unr += loc_unr;
            if (sample_unr.empty() && !loc_samp.empty()) sample_unr = loc_samp;
        }
    }
    cout << "MODE " << mode << " (" << label << "): MAX_D=" << global_max_d
         << " | UNREACHED=" << global_unr
         << (sample_unr.empty() ? "" : (" | sample: " + sample_unr)) << "\n" << flush;
}

int main() {
    for (int i = 0; i < 64; i++)
        for (int j = 0; j < 64; j++)
            if (abs(i / 8 - j / 8) * abs(i % 8 - j % 8) == 2) jump[i] |= bit(j);
    run_mode(0, "SA-35 original (bogus e1/h1/d3-h3/t=1 seeds + unconditional ext wait)");
    run_mode(1, "TRUE expandf O-O seeds (t=0, e1/h1 empty, d3-h3 clear), WITH ext wait");
    run_mode(2, "TRUE expandf O-O seeds, NO ext wait when side's 2 knights in arena");
    run_mode(3, "SA-35 bogus seeds, NO ext wait when side's 2 knights in arena");
}
