// SA-62 Cold Adversarial Red-Team Probe for `erasure/second.cpp` 4-Part 1-Free-Rook Proof
// Hunts for:
//  1. Unreached states in Case 2 (`k_opp == 1`, `turn_forward == opp_col`) where `r_can == false`!
//  2. Corner-lock unblock (`audit_second_part2_exact`) flaws:
//     (a) `kn` sitting on `s` (`O_bb` vs `O_mid`) omitted!
//     (b) 1-ply unblock landing `R` on `s` with `v == {b6, g6}` trap!
//     (c) 2-ply post-unblock state `Y2` actually hitting `dist == 255` in Case 2!
//     (d) Exact worst-case retraction depth (`12` vs `13` when `opp_col == White` uses `Ke1 <-> Kd1` or when `k_opp == 0` corner-lock has `turn_rev == opp_col`, OR when `Ke1 <-> Kd1` is ILLEGAL due to Black knight check/occupancy on `ke1^7`!)
//  3. 2-ply check-escape reachable nonchecking states (e.g., `Black N->f3+`, `Ke1-d1`) with ZERO nonchecking predecessors!
#ifdef NDEBUG
#error Assertions must stay enabled!
#endif
#include "/Users/computer/checkmate-work/tracks/t20_cleanroom_qc/clean_chess.hpp"
#include <bits/stdc++.h>
using namespace std;
using namespace clean_chess;
using B = uint64_t;
inline B bit(int i) { return 1ULL << i; }
inline int pop(B &z) { int i = __builtin_ctzll(z); z &= z - 1; return i; }

const int H[4] = {56, 63, 0, 7};
const int MULT[4] = {1, 5, 25, 125};
const int ALL_EP[4] = {48, 55, 8, 15};
const int ALL_PUSH[4] = {40, 47, 16, 23};
B jump[64];

inline int dig(int r, int j) { return r / MULT[j] % 5; }
inline int rsq_of(int j, int d) { return H[j] ^ (d == 4 ? 8 : (d == 1 || d == 3) ? 1 : 0); }

B rook_slide(int sq, B occ_bb, B allowed_bb) {
    B att = 0; int r = sq / 8, f = sq % 8;
    const int dr[4] = {1, -1, 0, 0}, df[4] = {0, 0, 1, -1};
    for (int d = 0; d < 4; d++) for (int k = 1; k < 8; k++) {
        int nr = r + k * dr[d], nf = f + k * df[d];
        if (nr < 0 || nr >= 8 || nf < 0 || nf >= 8) break;
        int ns = nr * 8 + nf;
        if (!(allowed_bb & bit(ns)) || (occ_bb & bit(ns))) break;
        att |= bit(ns);
    }
    return att;
}

int main() {
    for (int i = 0; i < 64; i++) for (int j = 0; j < 64; j++)
        if (abs(i / 8 - j / 8) * abs(i % 8 - j % 8) == 2) jump[i] |= bit(j);

    const int wings[4] = {8, 15, 48, 55};
    const int widx[4] = {2, 3, 0, 1};
    const char *wnames[4] = {"a2", "h2", "a7", "h7"};

    cout << "=== PROBE 1: Inspect ALL dist==255 states in Case 2 (k_opp >= 1, kb+kw <= 2, ZERO ext wait) ===\n";
    long long total_unr_kopp1_turn_opp = 0;
    long long total_unr_kopp1_turn_rc  = 0;
    long long total_unr_kopp2 = 0;
    long long total_unr_kopp0 = 0;
    int shown_u = 0;

    // Store Case 2 `k_opp == 1` dist tables per (wi, cfg, k_own) for Probe 2!
    struct C2Table {
        int N;
        int ix[64];
        int n_u[3], pid[36][36];
        vector<uint8_t> dist[2]; // dist[k_own] for k_opp==1
    };
    C2Table c2[4][16];

    for (int wi = 0; wi < 4; wi++) {
        int s = wings[wi], r_col = (s < 32) ? 1 : 0, opp_col = 1 - r_col;
        for (int cfg = 0; cfg < 16; cfg++) {
            int pm = cfg & 7, ke1_sq = (cfg & 8) ? 3 : 4;
            B pushed_bb = 0; int n_ep = 0;
            for (int j = 0; j < 4; j++) {
                if (ALL_EP[j] == s) continue;
                if ((pm >> n_ep) & 1) pushed_bb |= bit(ALL_PUSH[j]);
                n_ep++;
            }
            vector<int> sqs = {s}; B allowed_bb = bit(s);
            for (int sq = 16; sq < 48; sq++) if (!(pushed_bb & bit(sq))) { sqs.push_back(sq); allowed_bb |= bit(sq); }
            int N = (int)sqs.size(); int ix[64]; fill(ix, ix+64, -1);
            for (int i = 0; i < N; i++) ix[sqs[i]] = i;
            int idx_b6 = ix[41], idx_g6 = ix[46];
            B adj[36] = {}, ok[2] = {};
            for (int i = 0; i < N; i++) {
                for (int j = 0; j < N; j++) if (jump[sqs[i]] & bit(sqs[j])) adj[i] |= bit(j);
                if (!(jump[sqs[i]] & bit(ke1_sq))) ok[0] |= bit(i);
                if (!(jump[sqs[i]] & bit(60))) ok[1] |= bit(i);
            }
            int n_u[3], p_a[3][600], p_b[3][600], pid[36][36]; B pmask[3][600];
            n_u[0]=1; pmask[0][0]=0; n_u[1]=N; for(int i=0;i<N;i++){p_a[1][i]=i; pmask[1][i]=bit(i);}
            int c=0; for(int i=0;i<N;i++) for(int j=i+1;j<N;j++){p_a[2][c]=i;p_b[2][c]=j;pid[i][j]=pid[j][i]=c;pmask[2][c++]=bit(i)|bit(j);}
            n_u[2]=c;

            c2[wi][cfg].N = N;
            memcpy(c2[wi][cfg].ix, ix, sizeof(ix));
            memcpy(c2[wi][cfg].n_u, n_u, sizeof(n_u));
            memcpy(c2[wi][cfg].pid, pid, sizeof(pid));

            for (int kb = 0; kb <= 2; kb++) for (int kw = 0; kw <= 2; kw++) {
                if (kb + kw > 2) continue;
                int k_opp = (opp_col == 0) ? kb : kw;
                int k_own = (r_col == 0) ? kb : kw;
                int NU=n_u[kb], NV=n_u[kw];
                size_t TOT=(size_t)2*N*NU*NV;
                auto enc=[&](int t,int ri,int u,int v)->size_t{return ((size_t)(t*N+ri)*NU+u)*NV+v;};
                vector<uint8_t> dist(TOT, 255); vector<size_t> q; q.reserve(TOT/2);
                auto can_ext = [&](int t) -> bool { return (k_opp == 0 && t == opp_col); };
                B trap_v = bit(idx_b6) | bit(idx_g6);
                for (int t:{0,1}) for(int u=0;u<NU;u++) if(!(pmask[kb][u]&(bit(0)|~ok[0])))
                    for(int v=0;v<NV;v++) if(!(pmask[kw][v]&(bit(0)|pmask[kb][u]|~ok[1]))) {
                        if (kw==2 && pmask[kw][v]==trap_v) continue;
                        size_t k=enc(t,0,u,v); dist[k]=0; q.push_back(k);
                    }
                for (size_t qi=0;qi<q.size();qi++) {
                    size_t k=q[qi]; int d=dist[k];
                    int v=k%NV, r1=k/NV, u=r1%NU, r2=r1/NU, ri=r2%N, t=r2/N;
                    B occ=bit(ri)|pmask[kb][u]|pmask[kw][v];
                    if (can_ext(t)) { size_t nk=enc(1-t,ri,u,v); if(dist[nk]==255){dist[nk]=d+1;q.push_back(nk);} }
                    if (t==r_col) {
                        B occ_bb=0, ks=pmask[kb][u]|pmask[kw][v]; while(ks) occ_bb|=bit(sqs[pop(ks)]);
                        B rdst=rook_slide(sqs[ri],occ_bb,allowed_bb);
                        while(rdst){int nri=ix[pop(rdst)]; size_t nk=enc(1-t,nri,u,v); if(dist[nk]==255){dist[nk]=d+1;q.push_back(nk);}}
                    }
                    if (t==0) {
                        if(kb==1){B ds=adj[p_a[1][u]]&ok[0]&~occ; while(ds){size_t nk=enc(1,ri,pop(ds),v); if(dist[nk]==255){dist[nk]=d+1;q.push_back(nk);}}}
                        else if(kb==2){for(int x:{p_a[2][u],p_b[2][u]}){int oth=x^p_a[2][u]^p_b[2][u]; B ds=adj[x]&ok[0]&~occ; while(ds){size_t nk=enc(1,ri,pid[oth][pop(ds)],v); if(dist[nk]==255){dist[nk]=d+1;q.push_back(nk);}}}}
                    } else {
                        if(kw==1){B ds=adj[p_a[1][v]]&ok[1]&~occ; while(ds){size_t nk=enc(0,ri,u,pop(ds)); if(dist[nk]==255){dist[nk]=d+1;q.push_back(nk);}}}
                        else if(kw==2){for(int x:{p_a[2][v],p_b[2][v]}){int oth=x^p_a[2][v]^p_b[2][v]; B ds=adj[x]&ok[1]&~occ; while(ds){size_t nk=enc(0,ri,u,pid[oth][pop(ds)]); if(dist[nk]==255){dist[nk]=d+1;q.push_back(nk);}}}}
                    }
                }
                if (k_opp == 1) c2[wi][cfg].dist[k_own] = dist;

                for(int ri=1;ri<N;ri++) for(int u=0;u<NU;u++) if(!(pmask[kb][u]&(bit(ri)|~ok[0])))
                    for(int v=0;v<NV;v++) if(!(pmask[kw][v]&(bit(ri)|pmask[kb][u]|~ok[1]))) {
                        for (int t : {0, 1}) if (dist[enc(t, ri, u, v)] == 255) {
                            if (k_opp == 1) {
                                if (t == opp_col) total_unr_kopp1_turn_opp++;
                                else total_unr_kopp1_turn_rc++;
                            } else if (k_opp == 2) total_unr_kopp2++;
                            else total_unr_kopp0++;
                            if (shown_u < 10) {
                                shown_u++;
                                cout << "  unr_sample wi=" << wnames[wi] << " pm=" << pm << " ke1=" << square_name(ke1_sq)
                                     << " kb=" << kb << " kw=" << kw << " t=" << t << " R=" << square_name(sqs[ri]);
                                if (kb >= 1) cout << " u=" << square_name(sqs[p_a[kb][u]]);
                                if (kb == 2) cout << "," << square_name(sqs[p_b[kb][u]]);
                                if (kw >= 1) cout << " v=" << square_name(sqs[p_a[kw][v]]);
                                if (kw == 2) cout << "," << square_name(sqs[p_b[kw][v]]);
                                cout << "\n";
                            }
                        }
                    }
            }
        }
    }
    cout << "  unr_kopp1(t==opp)=" << total_unr_kopp1_turn_opp
         << " unr_kopp1(t==rc)=" << total_unr_kopp1_turn_rc
         << " unr_kopp2=" << total_unr_kopp2
         << " unr_kopp0=" << total_unr_kopp0 << "\n\n";

    cout << "=== PROBE 2: End-to-End Corner-Lock Verification (including kn on s, trap v={b6,g6}, actual dist[Y2], & Ke1<->Kd1 legality!) ===\n";
    long long tot_corner_locks = 0;
    long long tested_with_s = 0;
    long long bad_2ply_not_reached = 0;
    long long bad_ke1_blocked_or_checked_when_opp_white = 0;
    long long bad_turn_opp_needs_13_or_unr = 0;
    int max_actual_retract = 0;
    int shown_b = 0;

    for (int wi = 0; wi < 4; wi++) {
        int s = wings[wi], sw = widx[wi], r_col = (s < 32) ? 1 : 0, opp_col = 1 - r_col;
        for (int ke1 : {4, 3}) {
            B safe_col[2] = {~jump[ke1], ~jump[60]};
            int other_ke1 = (ke1 == 4 ? 3 : 4);
            for (int r = 0; r < 625; r++) {
                if (dig(r, sw) != 2) continue;
                int pm = 0, n_ep = 0;
                B pushed = 0, fixed = bit(ke1) | bit(60) | bit(59) | bit(2) | bit(5) | bit(58) | bit(61);
                B pawns = (0x00FF00000000FF00ULL ^ bit(s));
                B opp_rook_alts[2] = {0, 0}; int n_opp_r = 0;
                for (int j = 0; j < 4; j++) {
                    if (j == sw) continue;
                    int d = dig(r, j), h = H[j];
                    if (d >= 2) { pawns ^= bit(h ^ 8); pawns |= bit(h ^ 16); pushed |= bit(h ^ 16); pm |= (1 << n_ep); }
                    n_ep++;
                    fixed |= bit(rsq_of(j, d));
                    if (j / 2 == opp_col) {
                        B alts = 0;
                        if (d == 0 || d == 2) alts |= bit(h ^ 1);
                        if (d == 1 || d == 3) alts |= bit(h);
                        if (d == 2) alts |= bit(h ^ 8);
                        if (d == 4) alts |= bit(h);
                        opp_rook_alts[n_opp_r++] = alts;
                    }
                }
                int cfg = pm | ((ke1 == 3) ? 8 : 0);
                const auto &T = c2[wi][cfg];

                B O_bb = bit(s);
                for (int sq = 16; sq < 48; sq++) if (!(pushed & bit(sq))) O_bb |= bit(sq);
                B O_mid = O_bb & ~bit(s);
                B ext_bb = ~(fixed | pawns | O_bb);
                vector<int> ext_sqs, o_all_sqs, o_mid_sqs;
                for (B z = ext_bb; z; ) ext_sqs.push_back(pop(z));
                for (B z = O_bb; z; ) o_all_sqs.push_back(pop(z));
                for (B z = O_mid; z; ) o_mid_sqs.push_back(pop(z));
                int E = (int)ext_sqs.size();

                for (int i1 = 0; i1 < E; i1++) for (int i2 = i1 + 1; i2 < E; i2++) {
                    int o1 = ext_sqs[i1], o2 = ext_sqs[i2];
                    if (!(safe_col[opp_col] & bit(o1)) || !(safe_col[opp_col] & bit(o2))) continue;
                    B opp_occ = bit(o1) | bit(o2);

                    auto test_case = [&](B own_occ, int k_in_own) {
                        B tot_ext = opp_occ | own_occ;
                        if (((opp_rook_alts[0] & ~tot_ext) != 0) || ((opp_rook_alts[1] & ~tot_ext) != 0)) return;
                        B ext_empty = ext_bb & ~tot_ext;
                        if (((jump[o1] | jump[o2]) & ext_empty & safe_col[opp_col]) != 0) return;

                        B entries = ((jump[o1] | jump[o2]) & O_bb & safe_col[opp_col]);
                        int n_ent = __builtin_popcountll(entries);
                        if (n_ent > 1 + k_in_own) return;
                        tot_corner_locks++;

                        // Check if White can toggle Ke1 <-> Kd1 (only when opp_col == 1 = White):
                        // Blocked if `other_ke1` is occupied by ANY external knight (`tot_ext`), OR attacked by Black knights!
                        // Wait: if `opp_col == 1` (White), Black knights are `own_occ` (ext) and `kn_bb` (in O)!
                        bool other_ke1_empty = !(tot_ext & bit(other_ke1));
                        bool ext_b_attacks_other = (opp_col == 1) && (((own_occ) & jump[other_ke1]) != 0);

                        vector<int> ent_sqs;
                        for (B z = entries; z; ) ent_sqs.push_back(pop(z));

                        auto lookup_c2 = [&](int t_fwd, int r_sq, int opp_sq, B own_kn_bb) -> int {
                            if (r_sq == s) {
                                // Landed directly on R == s! Check trap v == {b6, g6}!
                                B w_kn = (r_col == 1) ? own_kn_bb : bit(opp_sq);
                                if (w_kn == (bit(B6) | bit(G6))) return 255;
                                return 0;
                            }
                            if (k_in_own == 2) {
                                // k_opp==1, k_own==2 => kb+kw==3! Covered by Part 1 (global_unr=0, dist<=10)!
                                return 10;
                            }
                            int ri = T.ix[r_sq]; assert(ri >= 1);
                            int kb = (opp_col == 0) ? 1 : k_in_own;
                            int kw = (opp_col == 1) ? 1 : k_in_own;
                            int NU = T.n_u[kb], NV = T.n_u[kw];
                            int u_idx = 0, v_idx = 0;
                            if (opp_col == 0) {
                                u_idx = T.ix[opp_sq];
                                if (k_in_own == 1) v_idx = T.ix[__builtin_ctzll(own_kn_bb)];
                            } else {
                                v_idx = T.ix[opp_sq];
                                if (k_in_own == 1) u_idx = T.ix[__builtin_ctzll(own_kn_bb)];
                            }
                            size_t key = ((size_t)(t_fwd * T.N + ri) * NU + u_idx) * NV + v_idx;
                            return T.dist[k_in_own][key];
                        };

                        auto verify_blocked_O = [&](int r_sq, B kn_bb) {
                            tested_with_s++;
                            B occ_in = bit(r_sq) | kn_bb;
                            assert((occ_in & entries) == entries);
                            // Check if White `opp_col == 1` has legal `Ke1 <-> Kd1` here!
                            bool ke1_toggle_legal = (opp_col == 1) && other_ke1_empty && !ext_b_attacks_other && !(kn_bb & jump[other_ke1]);

                            // Find BEST forward path reaching (Y, t_fwd = opp_col) [i.e. r_col moved last into Y!]:
                            // Backward: r_col moves in O (1 ply) -> opp_col jumps o1/o2 into vacated ent (1 ply) -> Case 2 (t_fwd = opp_col)!
                            int best_d = 999;
                            // Option 1: R moves off r_sq (if r_sq in entries)
                            if (entries & bit(r_sq)) {
                                B rdst = rook_slide(r_sq, kn_bb, O_bb);
                                while (rdst) {
                                    int nr = pop(rdst);
                                    if (nr == s) {
                                        // Landed at R == s in 1 ply (no opp jump needed)! Check trap!
                                        B w_kn = (r_col == 1) ? kn_bb : 0ULL;
                                        if (w_kn != (bit(B6) | bit(G6))) best_d = min(best_d, 1);
                                    } else {
                                        // Now r_sq is vacated and in entries! opp_col jumps into r_sq!
                                        int d2 = lookup_c2(opp_col, nr, r_sq, kn_bb);
                                        if (d2 < 255) best_d = min(best_d, d2 + 2);
                                    }
                                }
                            }
                            // Option 2: own knight on entries jumps off
                            B kn_on_ent = kn_bb & entries;
                            while (kn_on_ent) {
                                int ksq = pop(kn_on_ent);
                                B kdst = jump[ksq] & O_bb & safe_col[r_col] & ~occ_in;
                                while (kdst) {
                                    int nk = pop(kdst);
                                    B nkn = (kn_bb ^ bit(ksq)) | bit(nk);
                                    int d2 = lookup_c2(opp_col, r_sq, ksq, nkn);
                                    if (d2 < 255) best_d = min(best_d, d2 + 2);
                                }
                            }
                            if (best_d == 999) {
                                bad_2ply_not_reached++;
                                if (shown_b < 5) {
                                    shown_b++;
                                    cout << "  FAIL_2PLY wi=" << wnames[wi] << " ke1=" << square_name(ke1) << " r=" << r
                                         << " o1=" << square_name(o1) << " o2=" << square_name(o2)
                                         << " R=" << square_name(r_sq) << " kn_bb=0x" << hex << kn_bb << dec << "\n";
                                }
                            } else {
                                max_actual_retract = max(max_actual_retract, best_d);
                                // Now check the OTHER turn: (Y, t_fwd = r_col), meaning opp_col moved last into Y!
                                // If opp_col == White and ke1_toggle_legal, White could have just played Ke1 <-> Kd1!
                                // Then its distance is `1 + best_d(at other_ke1)`!
                                if (opp_col == 1) {
                                    if (ke1_toggle_legal) {
                                        if (best_d + 1 > 12) bad_turn_opp_needs_13_or_unr++;
                                    } else {
                                        // opp_col == White has ZERO quiet nonchecking moves here!
                                        // Wait: could White have just escaped check via Kd1->e1 or Ke1->d1?!
                                        // YES if `kn_bb & jump[other_ke1]` != 0 (a Black knight attacks other_ke1!) AND other_ke1_empty!
                                        if (other_ke1_empty && (ext_b_attacks_other || (kn_bb & jump[other_ke1]))) {
                                            bad_ke1_blocked_or_checked_when_opp_white++;
                                        }
                                    }
                                }
                            }
                        };

                        // Enumerate ALL placements of R in O_mid and k_in_own knights in O_bb (INCLUDING s!) covering entries!
                        if (k_in_own == 0) {
                            verify_blocked_O(ent_sqs[0], 0ULL);
                        } else if (k_in_own == 1) {
                            if (n_ent == 2) {
                                if (safe_col[r_col] & bit(ent_sqs[1])) verify_blocked_O(ent_sqs[0], bit(ent_sqs[1]));
                                if (safe_col[r_col] & bit(ent_sqs[0])) verify_blocked_O(ent_sqs[1], bit(ent_sqs[0]));
                            } else {
                                for (int sq : o_all_sqs) {
                                    if (sq == ent_sqs[0]) continue;
                                    if (safe_col[r_col] & bit(sq)) verify_blocked_O(ent_sqs[0], bit(sq));
                                    if (sq != s && (safe_col[r_col] & bit(ent_sqs[0]))) verify_blocked_O(sq, bit(ent_sqs[0]));
                                }
                            }
                        } else {
                            if (n_ent == 3) {
                                for (int ri = 0; ri < 3; ri++) {
                                    int k1 = ent_sqs[(ri + 1) % 3], k2 = ent_sqs[(ri + 2) % 3];
                                    if ((safe_col[r_col] & bit(k1)) && (safe_col[r_col] & bit(k2)))
                                        verify_blocked_O(ent_sqs[ri], bit(k1) | bit(k2));
                                }
                            } else if (n_ent == 2) {
                                for (int sq : o_all_sqs) {
                                    if (entries & bit(sq)) continue;
                                    if (sq != s && (safe_col[r_col] & bit(ent_sqs[0])) && (safe_col[r_col] & bit(ent_sqs[1])))
                                        verify_blocked_O(sq, bit(ent_sqs[0]) | bit(ent_sqs[1]));
                                    if ((safe_col[r_col] & bit(ent_sqs[1])) && (safe_col[r_col] & bit(sq)))
                                        verify_blocked_O(ent_sqs[0], bit(ent_sqs[1]) | bit(sq));
                                    if ((safe_col[r_col] & bit(ent_sqs[0])) && (safe_col[r_col] & bit(sq)))
                                        verify_blocked_O(ent_sqs[1], bit(ent_sqs[0]) | bit(sq));
                                }
                            } else {
                                int M = (int)o_all_sqs.size();
                                for (int a = 0; a < M; a++) {
                                    int s1 = o_all_sqs[a]; if (s1 == ent_sqs[0]) continue;
                                    for (int b = a + 1; b < M; b++) {
                                        int s2 = o_all_sqs[b]; if (s2 == ent_sqs[0]) continue;
                                        if ((safe_col[r_col] & bit(s1)) && (safe_col[r_col] & bit(s2)))
                                            verify_blocked_O(ent_sqs[0], bit(s1) | bit(s2));
                                        if (s1 != s && (safe_col[r_col] & bit(ent_sqs[0])) && (safe_col[r_col] & bit(s2)))
                                            verify_blocked_O(s1, bit(ent_sqs[0]) | bit(s2));
                                        if (s2 != s && (safe_col[r_col] & bit(ent_sqs[0])) && (safe_col[r_col] & bit(s1)))
                                            verify_blocked_O(s2, bit(ent_sqs[0]) | bit(s1));
                                    }
                                }
                            }
                        }
                    };

                    test_case(0ULL, 2);
                    for (int j1 = 0; j1 < E; j1++) {
                        if (j1 == i1 || j1 == i2) continue;
                        if (!(safe_col[r_col] & bit(ext_sqs[j1]))) continue;
                        test_case(bit(ext_sqs[j1]), 1);
                    }
                    for (int j1 = 0; j1 < E; j1++) {
                        if (j1 == i1 || j1 == i2) continue;
                        if (!(safe_col[r_col] & bit(ext_sqs[j1]))) continue;
                        for (int j2 = j1 + 1; j2 < E; j2++) {
                            if (j2 == i1 || j2 == i2) continue;
                            if (!(safe_col[r_col] & bit(ext_sqs[j2]))) continue;
                            test_case(bit(ext_sqs[j1]) | bit(ext_sqs[j2]), 0);
                        }
                    }
                }
            }
        }
    }
    cout << "  tot_corner_locks=" << tot_corner_locks << " tested_with_s=" << tested_with_s << "\n";
    cout << "  bad_2ply_not_reached=" << bad_2ply_not_reached << " max_actual_retract=" << max_actual_retract << "\n";
    cout << "  opp_white_ke1_toggle_gt12=" << bad_turn_opp_needs_13_or_unr
         << " opp_white_2ply_check_escape_entry_into_cornerlock=" << bad_ke1_blocked_or_checked_when_opp_white << "\n";
    return 0;
}
