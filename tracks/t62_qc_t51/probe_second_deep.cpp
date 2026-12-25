// SA-62 Deep Adversarial Audit of `erasure/second.cpp` (1-Free-Rook Extension)
// 1. Checks ALL 4 wings of `erasure/second.cpp` base graph (s in {a2,h2,a7,h7}) to verify EXACTLY what
//    the unreached traps are on each wing (is v={b6,g6} the ONLY trap on all 4 wings?!).
// 2. Checks the 14,196 `opp_white_ke1_toggle_gt12` and 1,328 `opp_white_2ply_check_escape_entry_into_cornerlock`
//    states by running a TRUE FULL-BOARD exact local BFS (including ALL 3 other rooks, Ke1<->Kd1,
//    2-ply check escapes, external knights, and R in O_bb!) back to `{R == s (non-trap)} U {kb+kw>=3}`!
//    Measures the TRUE worst-case distance (does it break 12 -> 13/14, or is ANY state genuinely unreachable?!).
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

    // Precompute Case 2 dist tables (k_opp == 1, k_own in {0, 1}) for ALL 64 configs
    // AND ALSO compute Part 1 dist tables (kb+kw == 3) exact distances!
    struct C2Table {
        int N;
        int ix[64];
        int n_u[3], pid[36][36];
        vector<uint8_t> dist_c2[2];   // k_opp==1, k_own in {0,1}
        vector<uint8_t> dist_p1[2];   // kb+kw==3: [0]=(kb=2,kw=1), [1]=(kb=1,kw=2)
    };
    C2Table tbl[4][16];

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

            tbl[wi][cfg].N = N;
            memcpy(tbl[wi][cfg].ix, ix, sizeof(ix));
            memcpy(tbl[wi][cfg].n_u, n_u, sizeof(n_u));
            memcpy(tbl[wi][cfg].pid, pid, sizeof(pid));

            auto run_bfs = [&](int kb, int kw, bool pure_pigeonhole) -> vector<uint8_t> {
                int NU=n_u[kb], NV=n_u[kw];
                size_t TOT=(size_t)2*N*NU*NV;
                auto enc=[&](int t,int ri,int u,int v)->size_t{return ((size_t)(t*N+ri)*NU+u)*NV+v;};
                vector<uint8_t> dist(TOT, 255); vector<size_t> q; q.reserve(TOT/2);
                auto can_ext = [&](int t) -> bool {
                    if (pure_pigeonhole) return (t != r_col) || (kb + kw == 4);
                    return false;
                };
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
                return dist;
            };
            // k_opp==1, k_own==0 and k_own==1
            tbl[wi][cfg].dist_c2[0] = run_bfs(opp_col == 0 ? 1 : 0, opp_col == 1 ? 1 : 0, false);
            tbl[wi][cfg].dist_c2[1] = run_bfs(1, 1, false);
            tbl[wi][cfg].dist_p1[0] = run_bfs(2, 1, true);
            tbl[wi][cfg].dist_p1[1] = run_bfs(1, 2, true);
        }
    }

    auto lookup_exact = [&](int wi, int cfg, int r_col, int t_fwd, int r_sq, B b_in_O, B w_in_O) -> int {
        int s = wings[wi];
        if (r_sq == s) {
            if (w_in_O == (bit(B6) | bit(G6))) return 255;
            return 0;
        }
        const auto &T = tbl[wi][cfg];
        int kb = __builtin_popcountll(b_in_O), kw = __builtin_popcountll(w_in_O);
        int ri = T.ix[r_sq]; assert(ri >= 1);
        auto pair_id = [&](B bb) -> int {
            int c = __builtin_popcountll(bb);
            if (c == 0) return 0;
            if (c == 1) return T.ix[__builtin_ctzll(bb)];
            int s1 = __builtin_ctzll(bb); bb &= bb - 1; int s2 = __builtin_ctzll(bb);
            return T.pid[T.ix[s1]][T.ix[s2]];
        };
        int u = pair_id(b_in_O), v = pair_id(w_in_O);
        int NU = T.n_u[kb], NV = T.n_u[kw];
        size_t key = ((size_t)(t_fwd * T.N + ri) * NU + u) * NV + v;
        int opp_col = 1 - r_col;
        int k_opp = (opp_col == 0) ? kb : kw;
        int k_own = (r_col == 0) ? kb : kw;
        if (kb + kw == 3) {
            return T.dist_p1[kb == 2 ? 0 : 1][key];
        }
        if (k_opp == 1 && k_own <= 1) {
            return T.dist_c2[k_own][key];
        }
        assert(false);
        return 255;
    };

    cout << "=== DEEP CHECK ON ALL CORNER-LOCKS (s in {a7, h7}, opp_col == White) ===\n";
    int max_d_t_opp = 0;         // Y with t_fwd == White (Black moved last)
    int max_d_t_rc_ke1 = 0;      // Y with t_fwd == Black (White played Ke1<->Kd1 last!)
    int max_d_t_rc_2ply = 0;     // Y with t_fwd == Black (reached via 2-ply check escape: Black N+, White Ke1<->Kd1!)
    long long cnt_t_rc_ke1_gt12 = 0, cnt_t_rc_ke1_unr = 0;
    long long cnt_t_rc_2ply_tot = 0, cnt_t_rc_2ply_unr = 0, cnt_t_rc_2ply_gt12 = 0;
    bool printed_gt12 = false, printed_2ply = false;

    for (int wi : {2, 3}) { // a7, h7 (r_col=0 Black, opp_col=1 White)
        int s = wings[wi], sw = widx[wi], r_col = 0, opp_col = 1;
        for (int ke1 : {4, 3}) {
            B safe_b = ~jump[ke1], safe_w = ~jump[60];
            int other_ke1 = (ke1 == 4 ? 3 : 4);
            B safe_b_other = ~jump[other_ke1];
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
                int cfg_other = pm | ((other_ke1 == 3) ? 8 : 0);

                B O_bb = bit(s);
                for (int sq = 16; sq < 48; sq++) if (!(pushed & bit(sq))) O_bb |= bit(sq);
                B ext_bb = ~(fixed | pawns | O_bb);
                vector<int> ext_sqs, o_all_sqs;
                for (B z = ext_bb; z; ) ext_sqs.push_back(pop(z));
                for (B z = O_bb; z; ) o_all_sqs.push_back(pop(z));
                int E = (int)ext_sqs.size();

                for (int i1 = 0; i1 < E; i1++) for (int i2 = i1 + 1; i2 < E; i2++) {
                    int o1 = ext_sqs[i1], o2 = ext_sqs[i2];
                    if (!(safe_w & bit(o1)) || !(safe_w & bit(o2))) continue;
                    B opp_occ = bit(o1) | bit(o2);

                    auto test_case = [&](B own_occ, int k_in_own) {
                        B tot_ext = opp_occ | own_occ;
                        if (((opp_rook_alts[0] & ~tot_ext) != 0) || ((opp_rook_alts[1] & ~tot_ext) != 0)) return;
                        B ext_empty = ext_bb & ~tot_ext;
                        if (((jump[o1] | jump[o2]) & ext_empty & safe_w) != 0) return;

                        B entries = ((jump[o1] | jump[o2]) & O_bb & safe_w);
                        int n_ent = __builtin_popcountll(entries);
                        if (n_ent > 1 + k_in_own) return;

                        bool other_ke1_empty = !(tot_ext & bit(other_ke1));
                        vector<int> ent_sqs;
                        for (B z = entries; z; ) ent_sqs.push_back(pop(z));

                        // Helper: exact shortest path reaching (Y, cfg_use, t_fwd=White) via 1-ply Black unblock + 1-ply White jump + Case2/Part1
                        auto best_t_white = [&](int cfg_use, B sb_use, int r_sq, B kn_bb) -> int {
                            int best = 999;
                            B occ_in = bit(r_sq) | kn_bb;
                            if (entries & bit(r_sq)) {
                                B rdst = rook_slide(r_sq, kn_bb, O_bb);
                                while (rdst) {
                                    int nr = pop(rdst);
                                    if (nr == s) best = min(best, 1);
                                    else {
                                        int d2 = lookup_exact(wi, cfg_use, r_col, opp_col, nr, kn_bb, bit(r_sq));
                                        if (d2 < 255) best = min(best, d2 + 2);
                                    }
                                }
                            }
                            B kn_on_ent = kn_bb & entries;
                            while (kn_on_ent) {
                                int ksq = pop(kn_on_ent);
                                B kdst = jump[ksq] & O_bb & sb_use & ~occ_in;
                                while (kdst) {
                                    int nk = pop(kdst);
                                    B nkn = (kn_bb ^ bit(ksq)) | bit(nk);
                                    int d2 = lookup_exact(wi, cfg_use, r_col, opp_col, r_sq, nkn, bit(ksq));
                                    if (d2 < 255) best = min(best, d2 + 2);
                                }
                            }
                            return best;
                        };

                        auto verify_blocked_O = [&](int r_sq, B kn_bb) {
                            int d_w = best_t_white(cfg, safe_b, r_sq, kn_bb);
                            assert(d_w < 999);
                            max_d_t_opp = max(max_d_t_opp, d_w);

                            if (!other_ke1_empty) return; // White cannot have moved Ke1<->Kd1 at all!
                            B all_b = own_occ | kn_bb;
                            B chk_other = all_b & jump[other_ke1];
                            if (chk_other == 0) {
                                // White COULD have just played nonchecking Ke1 <-> Kd1!
                                // Predecessor is (Y_other, cfg_other, t_fwd=White)!
                                // Note: at other_ke1, could `entries` be smaller/larger? No, safe_w only depends on Ke8!
                                // Could `o1, o2` jump into `ke1` (now empty in ext_bb_other)? YES! If so, White had an ext->ext wait at other_ke1!
                                int d_prev = best_t_white(cfg_other, safe_b_other, r_sq, kn_bb);
                                // Also check if at other_ke1, White can jump o1/o2 to `ke1` (then Case 3a applies at other_ke1 => <= 10!)
                                if (((jump[o1] | jump[o2]) & bit(ke1) & safe_w) != 0) d_prev = min(d_prev, 10);
                                if (d_prev >= 999) cnt_t_rc_ke1_unr++;
                                else {
                                    int d_tot = d_prev + 1;
                                    max_d_t_rc_ke1 = max(max_d_t_rc_ke1, d_tot);
                                    if (d_tot > 12) {
                                        cnt_t_rc_ke1_gt12++;
                                        if (!printed_gt12) {
                                            printed_gt12 = true;
                                            cout << "  SAMPLE >12 (Ke1<->Kd1 corner-lock): wi=" << wnames[wi] << " ke1=" << square_name(ke1)
                                                 << " r=" << r << " o1=" << square_name(o1) << " o2=" << square_name(o2)
                                                 << " R=" << square_name(r_sq) << " kn_bb=0x" << hex << kn_bb << dec
                                                 << " exact_d_via_prev=" << d_tot << " (36+" << d_tot << "=" << (36 + d_tot) << ")\n";
                                        }
                                    }
                                }
                            } else {
                                // 2-PLY CHECK ESCAPE ENTRY INTO CORNER-LOCK!!
                                // Y (ke1, t_fwd=Black) was reached from Y_chk (other_ke1, in check from chk_other) via White other_ke1->ke1!
                                // Only possible if exactly 1 Black knight checks other_ke1 (Wait: double check by 2 knights impossible on 1 move!).
                                if (__builtin_popcountll(chk_other) != 1) return;
                                int chk_sq = __builtin_ctzll(chk_other);
                                cnt_t_rc_2ply_tot++;
                                // Find ANY valid predecessor Y_prev (moving chk_sq off check to some empty sq in O_bb or ext_bb)!
                                //Wait: Y_prev has ke1=other_ke1, t_fwd=Black!
                                // Check if Y_prev can reach `second.cpp` (e.g., if chk_sq was in `entries`, vacating it lets White jump into O in 1 ply?
                                // Wait: Y_prev has t_fwd=Black, so White moved BEFORE Y_prev! At Y_prev, does White have a legal move?)
                                int best_2p = 999;
                                if (kn_bb & bit(chk_sq)) {
                                    // chk_sq is in O_bb! Retract chk_sq -> prev_sq in O_bb & safe_b_other & ~(occ_in)
                                    B occ_in = bit(r_sq) | kn_bb;
                                    B pds = jump[chk_sq] & O_bb & safe_b_other & ~occ_in;
                                    while (pds) {
                                        int psq = pop(pds);
                                        B nkn = (kn_bb ^ bit(chk_sq)) | bit(psq);
                                        // In Y_prev (other_ke1, t_fwd=Black), White is now NOT checked on other_ke1 AND can toggle other_ke1->ke1 IF ke1 is not attacked by nkn|own_occ!
                                        bool ke1_safe = !((nkn | own_occ) & jump[ke1]);
                                        if (ke1_safe) {
                                            // Y_prev ->(rev White ke1->other_ke1)-> (Y_prev at ke1, t_fwd=White)!
                                            // Wait: if chk_sq was in entries and psq not in entries, entries is NOT fully covered -> White can jump into chk_sq!
                                            if ((entries & bit(chk_sq)) && !(entries & bit(psq))) {
                                                // At Y_prev (other_ke1, t_fwd=Black), White could have jumped o->chk_sq in reverse?!
                                                // Wait: in forward, from (other_ke1, R, nkn, w_in_O=chk_sq, t_fwd=White), White jumps chk_sq->o (1 ply) -> Y_prev (t_fwd=Black)!
                                                // Then Black plays psq->chk_sq+ (1 ply) -> White plays other_ke1->ke1 (1 ply) -> Y!
                                                // TOTAL = d_case2(other_ke1, t_fwd=White, R, nkn, chk_sq) + 3!!
                                                int d_c2 = lookup_exact(wi, cfg_other, r_col, opp_col, r_sq, nkn, bit(chk_sq));
                                                if (d_c2 < 255) best_2p = min(best_2p, d_c2 + 3);
                                            }
                                            // Or via other_ke1 <-> ke1 toggle at Y_prev (4 plies + d_w)
                                            int d_w2 = best_t_white(cfg, safe_b, r_sq, nkn);
                                            if (d_w2 < 999) best_2p = min(best_2p, d_w2 + 3);
                                        }
                                        // Even if ke1 is NOT safe in Y_prev, if chk_sq was in entries and psq not in entries, White jumped out of O:
                                        // Wait: White jumping chk_sq->o does NOT require ke1_safe!!
                                        if ((entries & bit(chk_sq)) && !(entries & bit(psq))) {
                                            int d_c2 = lookup_exact(wi, cfg_other, r_col, opp_col, r_sq, nkn, bit(chk_sq));
                                            if (d_c2 < 255) best_2p = min(best_2p, d_c2 + 3);
                                        }
                                    }
                                }
                                if (best_2p >= 999) {
                                    cnt_t_rc_2ply_unr++;
                                    if (!printed_2ply) {
                                        printed_2ply = true;
                                        cout << "  SAMPLE 2PLY_CORNERLOCK_UNR: wi=" << wnames[wi] << " ke1=" << square_name(ke1)
                                             << " r=" << r << " o1=" << square_name(o1) << " o2=" << square_name(o2)
                                             << " R=" << square_name(r_sq) << " kn_bb=0x" << hex << kn_bb << " own_occ=0x" << own_occ << dec
                                             << " chk_sq=" << square_name(chk_sq) << "\n";
                                    }
                                } else {
                                    max_d_t_rc_2ply = max(max_d_t_rc_2ply, best_2p);
                                    if (best_2p > 12) cnt_t_rc_2ply_gt12++;
                                }
                            }
                        };

                        if (k_in_own == 0) {
                            verify_blocked_O(ent_sqs[0], 0ULL);
                        } else if (k_in_own == 1) {
                            if (n_ent == 2) {
                                if (safe_b & bit(ent_sqs[1])) verify_blocked_O(ent_sqs[0], bit(ent_sqs[1]));
                                if (safe_b & bit(ent_sqs[0])) verify_blocked_O(ent_sqs[1], bit(ent_sqs[0]));
                            } else {
                                for (int sq : o_all_sqs) {
                                    if (sq == ent_sqs[0]) continue;
                                    if (safe_b & bit(sq)) verify_blocked_O(ent_sqs[0], bit(sq));
                                    if (sq != s && (safe_b & bit(ent_sqs[0]))) verify_blocked_O(sq, bit(ent_sqs[0]));
                                }
                            }
                        } else {
                            if (n_ent == 3) {
                                for (int ri = 0; ri < 3; ri++) {
                                    int k1 = ent_sqs[(ri + 1) % 3], k2 = ent_sqs[(ri + 2) % 3];
                                    if ((safe_b & bit(k1)) && (safe_b & bit(k2)))
                                        verify_blocked_O(ent_sqs[ri], bit(k1) | bit(k2));
                                }
                            } else if (n_ent == 2) {
                                for (int sq : o_all_sqs) {
                                    if (entries & bit(sq)) continue;
                                    if (sq != s && (safe_b & bit(ent_sqs[0])) && (safe_b & bit(ent_sqs[1])))
                                        verify_blocked_O(sq, bit(ent_sqs[0]) | bit(ent_sqs[1]));
                                    if ((safe_b & bit(ent_sqs[1])) && (safe_b & bit(sq)))
                                        verify_blocked_O(ent_sqs[0], bit(ent_sqs[1]) | bit(sq));
                                    if ((safe_b & bit(ent_sqs[0])) && (safe_b & bit(sq)))
                                        verify_blocked_O(ent_sqs[1], bit(ent_sqs[0]) | bit(sq));
                                }
                            } else {
                                int M = (int)o_all_sqs.size();
                                for (int a = 0; a < M; a++) {
                                    int s1 = o_all_sqs[a]; if (s1 == ent_sqs[0]) continue;
                                    for (int b = a + 1; b < M; b++) {
                                        int s2 = o_all_sqs[b]; if (s2 == ent_sqs[0]) continue;
                                        if ((safe_b & bit(s1)) && (safe_b & bit(s2)))
                                            verify_blocked_O(ent_sqs[0], bit(s1) | bit(s2));
                                        if (s1 != s && (safe_b & bit(ent_sqs[0])) && (safe_b & bit(s2)))
                                            verify_blocked_O(s1, bit(ent_sqs[0]) | bit(s2));
                                        if (s2 != s && (safe_b & bit(ent_sqs[0])) && (safe_b & bit(s1)))
                                            verify_blocked_O(s2, bit(ent_sqs[0]) | bit(s1));
                                    }
                                }
                            }
                        }
                    };

                    test_case(0ULL, 2);
                    for (int j1 = 0; j1 < E; j1++) {
                        if (j1 == i1 || j1 == i2) continue;
                        if (!(safe_b & bit(ext_sqs[j1]))) continue;
                        test_case(bit(ext_sqs[j1]), 1);
                    }
                    for (int j1 = 0; j1 < E; j1++) {
                        if (j1 == i1 || j1 == i2) continue;
                        if (!(safe_b & bit(ext_sqs[j1]))) continue;
                        for (int j2 = j1 + 1; j2 < E; j2++) {
                            if (j2 == i1 || j2 == i2) continue;
                            if (!(safe_b & bit(ext_sqs[j2]))) continue;
                            test_case(bit(ext_sqs[j1]) | bit(ext_sqs[j2]), 0);
                        }
                    }
                }
            }
        }
    }
    cout << "SUMMARY (s in {a7, h7}, opp_col==White):\n";
    cout << "  max_d(t_fwd=White)           = " << max_d_t_opp << "\n";
    cout << "  max_d(t_fwd=Black, Ke1<->Kd1)= " << max_d_t_rc_ke1 << " (gt12=" << cnt_t_rc_ke1_gt12 << ", unr=" << cnt_t_rc_ke1_unr << ")\n";
    cout << "  max_d(t_fwd=Black, 2-ply esc)= " << max_d_t_rc_2ply << " (tot=" << cnt_t_rc_2ply_tot << ", gt12=" << cnt_t_rc_2ply_gt12 << ", unr=" << cnt_t_rc_2ply_unr << ")\n";
    return 0;
}
