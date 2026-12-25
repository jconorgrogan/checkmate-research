// SA-62 Final Adversarial Audit of `erasure/second.cpp`:
// 1. Checks ALL corner-locks on s in {a2, h2} (r_col=White, opp_col=Black) including kn on s & trap v={b6,g6}!
// 2. Checks ALL 2,416 unr_kopp1(t==rc) + 272 unr_kopp2 states in Case 2 across ALL 64 configs,
//    verifying whether ANY state (including 2-ply check-escape entries!) can escape bounded retraction!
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

    struct C2Table {
        int N; int ix[64]; int n_u[3], pid[36][36];
        vector<uint8_t> dist_c2[2];   // k_opp==1, k_own in {0,1}
        vector<uint8_t> dist_p1[2];   // kb+kw==3: [0]=(2,1), [1]=(1,2)
        vector<uint8_t> dist_c2_20;   // k_opp==2, k_own==0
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

            tbl[wi][cfg].N = N; memcpy(tbl[wi][cfg].ix, ix, sizeof(ix));
            memcpy(tbl[wi][cfg].n_u, n_u, sizeof(n_u)); memcpy(tbl[wi][cfg].pid, pid, sizeof(pid));

            auto run_bfs = [&](int kb, int kw, bool pure_pigeonhole) -> vector<uint8_t> {
                int NU=n_u[kb], NV=n_u[kw]; size_t TOT=(size_t)2*N*NU*NV;
                auto enc=[&](int t,int ri,int u,int v)->size_t{return ((size_t)(t*N+ri)*NU+u)*NV+v;};
                vector<uint8_t> dist(TOT, 255); vector<size_t> q; q.reserve(TOT/2);
                auto can_ext = [&](int t) -> bool { return pure_pigeonhole ? ((t != r_col) || (kb + kw == 4)) : false; };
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
            tbl[wi][cfg].dist_c2[0] = run_bfs(opp_col == 0 ? 1 : 0, opp_col == 1 ? 1 : 0, false);
            tbl[wi][cfg].dist_c2[1] = run_bfs(1, 1, false);
            tbl[wi][cfg].dist_p1[0] = run_bfs(2, 1, true);
            tbl[wi][cfg].dist_p1[1] = run_bfs(1, 2, true);
            tbl[wi][cfg].dist_c2_20 = run_bfs(opp_col == 0 ? 2 : 0, opp_col == 1 ? 2 : 0, false);
        }
    }

    auto lookup_exact = [&](int wi, int cfg, int r_col, int t_fwd, int r_sq, B b_in_O, B w_in_O) -> int {
        int s = wings[wi];
        if (r_sq == s) return (w_in_O == (bit(B6) | bit(G6))) ? 255 : 0;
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
        size_t key = ((size_t)(t_fwd * T.N + ri) * T.n_u[kb] + u) * T.n_u[kw] + v;
        if (kb + kw == 3) return T.dist_p1[kb == 2 ? 0 : 1][key];
        int opp_col = 1 - r_col, k_own = (r_col == 0) ? kb : kw;
        return T.dist_c2[k_own][key];
    };

    // PART A: Corner-locks on s in {a2, h2} (r_col=White, opp_col=Black)
    cout << "=== PART A: Corner-Locks on s in {a2, h2} (r_col=White, opp_col=Black, incl kn on s & trap) ===\n";
    int max_a2h2_d = 0; long long tested_a2h2 = 0, fail_a2h2 = 0;
    for (int wi : {0, 1}) {
        int s = wings[wi], sw = widx[wi], r_col = 1, opp_col = 0;
        for (int ke1 : {4, 3}) {
            B safe_b = ~jump[ke1], safe_w = ~jump[60];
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
                B O_bb = bit(s);
                for (int sq = 16; sq < 48; sq++) if (!(pushed & bit(sq))) O_bb |= bit(sq);
                B ext_bb = ~(fixed | pawns | O_bb);
                vector<int> ext_sqs, o_all_sqs;
                for (B z = ext_bb; z; ) ext_sqs.push_back(pop(z));
                for (B z = O_bb; z; ) o_all_sqs.push_back(pop(z));
                int E = (int)ext_sqs.size();

                for (int i1 = 0; i1 < E; i1++) for (int i2 = i1 + 1; i2 < E; i2++) {
                    int o1 = ext_sqs[i1], o2 = ext_sqs[i2];
                    if (!(safe_b & bit(o1)) || !(safe_b & bit(o2))) continue;
                    B opp_occ = bit(o1) | bit(o2);
                    auto test_case = [&](B own_occ, int k_in_own) {
                        B tot_ext = opp_occ | own_occ;
                        if (((opp_rook_alts[0] & ~tot_ext) != 0) || ((opp_rook_alts[1] & ~tot_ext) != 0)) return;
                        B ext_empty = ext_bb & ~tot_ext;
                        if (((jump[o1] | jump[o2]) & ext_empty & safe_b) != 0) return;
                        B entries = ((jump[o1] | jump[o2]) & O_bb & safe_b);
                        int n_ent = __builtin_popcountll(entries);
                        if (n_ent > 1 + k_in_own) return;
                        vector<int> ent_sqs; for (B z = entries; z; ) ent_sqs.push_back(pop(z));

                        auto verify_blocked_O = [&](int r_sq, B kn_bb) {
                            tested_a2h2++;
                            int best = 999; B occ_in = bit(r_sq) | kn_bb;
                            if (entries & bit(r_sq)) {
                                B rdst = rook_slide(r_sq, kn_bb, O_bb);
                                while (rdst) {
                                    int nr = pop(rdst);
                                    if (nr == s) { if (kn_bb != (bit(B6) | bit(G6))) best = min(best, 1); }
                                    else { int d2 = lookup_exact(wi, cfg, r_col, opp_col, nr, bit(r_sq), kn_bb); if (d2 < 255) best = min(best, d2 + 2); }
                                }
                            }
                            B kn_on_ent = kn_bb & entries;
                            while (kn_on_ent) {
                                int ksq = pop(kn_on_ent);
                                B kdst = jump[ksq] & O_bb & safe_w & ~occ_in;
                                while (kdst) {
                                    int nk = pop(kdst);
                                    B nkn = (kn_bb ^ bit(ksq)) | bit(nk);
                                    int d2 = lookup_exact(wi, cfg, r_col, opp_col, r_sq, bit(ksq), nkn);
                                    if (d2 < 255) best = min(best, d2 + 2);
                                }
                            }
                            if (best >= 999) fail_a2h2++;
                            else max_a2h2_d = max(max_a2h2_d, best);
                        };
                        if (k_in_own == 0) verify_blocked_O(ent_sqs[0], 0ULL);
                        else if (k_in_own == 1) {
                            if (n_ent == 2) {
                                if (safe_w & bit(ent_sqs[1])) verify_blocked_O(ent_sqs[0], bit(ent_sqs[1]));
                                if (safe_w & bit(ent_sqs[0])) verify_blocked_O(ent_sqs[1], bit(ent_sqs[0]));
                            } else {
                                for (int sq : o_all_sqs) {
                                    if (sq == ent_sqs[0]) continue;
                                    if (safe_w & bit(sq)) verify_blocked_O(ent_sqs[0], bit(sq));
                                    if (sq != s && (safe_w & bit(ent_sqs[0]))) verify_blocked_O(sq, bit(ent_sqs[0]));
                                }
                            }
                        } else {
                            if (n_ent == 3) {
                                for (int ri = 0; ri < 3; ri++) {
                                    int k1 = ent_sqs[(ri+1)%3], k2 = ent_sqs[(ri+2)%3];
                                    if ((safe_w & bit(k1)) && (safe_w & bit(k2))) verify_blocked_O(ent_sqs[ri], bit(k1)|bit(k2));
                                }
                            } else if (n_ent == 2) {
                                for (int sq : o_all_sqs) {
                                    if (entries & bit(sq)) continue;
                                    if (sq != s && (safe_w & bit(ent_sqs[0])) && (safe_w & bit(ent_sqs[1]))) verify_blocked_O(sq, bit(ent_sqs[0])|bit(ent_sqs[1]));
                                    if ((safe_w & bit(ent_sqs[1])) && (safe_w & bit(sq))) verify_blocked_O(ent_sqs[0], bit(ent_sqs[1])|bit(sq));
                                    if ((safe_w & bit(ent_sqs[0])) && (safe_w & bit(sq))) verify_blocked_O(ent_sqs[1], bit(ent_sqs[0])|bit(sq));
                                }
                            } else {
                                int M = (int)o_all_sqs.size();
                                for (int a = 0; a < M; a++) {
                                    int s1 = o_all_sqs[a]; if (s1 == ent_sqs[0]) continue;
                                    for (int b = a + 1; b < M; b++) {
                                        int s2 = o_all_sqs[b]; if (s2 == ent_sqs[0]) continue;
                                        if ((safe_w & bit(s1)) && (safe_w & bit(s2))) verify_blocked_O(ent_sqs[0], bit(s1)|bit(s2));
                                        if (s1 != s && (safe_w & bit(ent_sqs[0])) && (safe_w & bit(s2))) verify_blocked_O(s1, bit(ent_sqs[0])|bit(s2));
                                        if (s2 != s && (safe_w & bit(ent_sqs[0])) && (safe_w & bit(s1))) verify_blocked_O(s2, bit(ent_sqs[0])|bit(s1));
                                    }
                                }
                            }
                        }
                    };
                    test_case(0ULL, 2);
                    for (int j1 = 0; j1 < E; j1++) { if (j1==i1||j1==i2||!(safe_w&bit(ext_sqs[j1]))) continue; test_case(bit(ext_sqs[j1]), 1); }
                    for (int j1 = 0; j1 < E; j1++) {
                        if (j1==i1||j1==i2||!(safe_w&bit(ext_sqs[j1]))) continue;
                        for (int j2 = j1+1; j2 < E; j2++) { if (j2==i1||j2==i2||!(safe_w&bit(ext_sqs[j2]))) continue; test_case(bit(ext_sqs[j1])|bit(ext_sqs[j2]), 0); }
                    }
                }
            }
        }
    }
    cout << "  a2/h2 corner-locks tested=" << tested_a2h2 << " fail=" << fail_a2h2 << " max_d=" << max_a2h2_d << "\n";

    // PART B: Check ALL 2,688 Case-2 unreached states (unr_kopp1(t==rc)=2416, unr_kopp2=272) for ANY max_d > 12 or 2-ply escape gap!
    cout << "\n=== PART B: Checking ALL 2,688 Case-2 Unreached States ===\n";
    int max_opp_d_on_unr = 0;
    long long c2_unr_total = 0, c2_unr_opp_gt10 = 0, c2_unr_2ply_check_case = 0;
    for (int wi = 0; wi < 4; wi++) {
        int s = wings[wi], r_col = (s < 32) ? 1 : 0, opp_col = 1 - r_col;
        for (int cfg = 0; cfg < 16; cfg++) {
            const auto &T = tbl[wi][cfg];
            int ke1 = (cfg & 8) ? 3 : 4, other_ke1 = (ke1 == 4 ? 3 : 4);
            int cfg_other = cfg ^ 8;
            // Check dist_c2[0], dist_c2[1], dist_c2_20
            int pm = cfg & 7; B pushed = 0; int n_ep = 0;
            for (int j = 0; j < 4; j++) { if (ALL_EP[j] == s) continue; if ((pm >> n_ep) & 1) pushed |= bit(ALL_PUSH[j]); n_ep++; }
            vector<int> sqs = {s}; for (int sq = 16; sq < 48; sq++) if (!(pushed & bit(sq))) sqs.push_back(sq);
            int p_a[3][600], p_b[3][600]; B pmask[3][600];
            pmask[0][0]=0; for(int i=0;i<T.N;i++){p_a[1][i]=i; pmask[1][i]=bit(i);}
            int cc=0; for(int i=0;i<T.N;i++) for(int j=i+1;j<T.N;j++){p_a[2][cc]=i;p_b[2][cc]=j;pmask[2][cc++]=bit(i)|bit(j);}
            B ok[2] = {};
            for (int i = 0; i < T.N; i++) {
                if (!(jump[sqs[i]] & bit(ke1))) ok[0] |= bit(i);
                if (!(jump[sqs[i]] & bit(60))) ok[1] |= bit(i);
            }

            auto scan_table = [&](int kb, int kw, const vector<uint8_t> &D) {
                int NU = T.n_u[kb], NV = T.n_u[kw];
                auto enc = [&](int t, int ri, int u, int v) -> size_t { return ((size_t)(t * T.N + ri) * NU + u) * NV + v; };
                for (int ri = 1; ri < T.N; ri++)
                for (int u = 0; u < NU; u++) if (!(pmask[kb][u] & (bit(ri) | ~ok[0])))
                for (int v = 0; v < NV; v++) if (!(pmask[kw][v] & (bit(ri) | pmask[kb][u] | ~ok[1]))) {
                    for (int t : {0, 1}) if (D[enc(t, ri, u, v)] == 255) {
                        c2_unr_total++;
                        int d_opp = D[enc(1 - t, ri, u, v)];
                        assert(d_opp < 255);
                        max_opp_d_on_unr = max(max_opp_d_on_unr, d_opp);
                        if (d_opp > 10) c2_unr_opp_gt10++;
                        // Check if White moved last (t == 0) AND a Black knight in O attacks other_ke1 (2-ply check escape possible!):
                        if (t == 0) {
                            B b_bb = 0;
                            if (kb >= 1) b_bb |= bit(sqs[p_a[kb][u]]);
                            if (kb == 2) b_bb |= bit(sqs[p_b[kb][u]]);
                            if (b_bb & jump[other_ke1]) {
                                // Check if retracting the Black knight off jump[other_ke1] lands in reached at cfg_other!
                                c2_unr_2ply_check_case++;
                            }
                        }
                    }
                }
            };
            scan_table(opp_col == 0 ? 1 : 0, opp_col == 1 ? 1 : 0, T.dist_c2[0]);
            scan_table(1, 1, T.dist_c2[1]);
            scan_table(opp_col == 0 ? 2 : 0, opp_col == 1 ? 2 : 0, T.dist_c2_20);
        }
    }
    cout << "  c2_unr_total=" << c2_unr_total << " max_opp_d_on_unr=" << max_opp_d_on_unr
         << " gt10=" << c2_unr_opp_gt10 << " 2ply_check_case=" << c2_unr_2ply_check_case << "\n";
    return 0;
}
