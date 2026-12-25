// SA-62 Check: With ALL true base traps excluded (t==1, kb==0, v_in_O in {{b6},{g6},{b6,g6}}):
//  1. Is `unr_kopp1(t==opp_col)` STILL 0 across all 64 configs?
//  2. Do ALL 53,416 corner-locks (both a7/h7 AND a2/h2, including kn on s AND excluding R->s landing on
//     t==1, kb==0, kw==1, v={b6}/{g6}!) still retract cleanly with ZERO failures and max_d <= 12?
#ifdef NDEBUG
#error Assertions must stay enabled!
#endif
#include <bits/stdc++.h>
using namespace std;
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

    struct Tbl {
        int N; int ix[64]; int n_u[3], pid[36][36];
        vector<uint8_t> dist_c2[2], dist_p1[2];
    } tbl[4][16];

    long long unr_kopp1_opp = 0;
    for (int wi = 0; wi < 4; wi++) {
        int s = wings[wi], r_col = (s < 32) ? 1 : 0, opp_col = 1 - r_col;
        for (int cfg = 0; cfg < 16; cfg++) {
            int pm = cfg & 7, ke1_sq = (cfg & 8) ? 3 : 4;
            B pushed_bb = 0; int n_ep = 0;
            for (int j = 0; j < 4; j++) { if (ALL_EP[j] == s) continue; if ((pm >> n_ep) & 1) pushed_bb |= bit(ALL_PUSH[j]); n_ep++; }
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
                B trap_v2 = bit(idx_b6) | bit(idx_g6);
                for (int t:{0,1}) for(int u=0;u<NU;u++) if(!(pmask[kb][u]&(bit(0)|~ok[0])))
                    for(int v=0;v<NV;v++) if(!(pmask[kw][v]&(bit(0)|pmask[kb][u]|~ok[1]))) {
                        if (kw==2 && pmask[kw][v]==trap_v2) continue;
                        if (t==1 && kb==0 && kw==1 && (pmask[kw][v]==bit(idx_b6) || pmask[kw][v]==bit(idx_g6))) continue;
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
                if (!pure_pigeonhole && ((opp_col == 0 ? kb : kw) == 1)) {
                    for (int ri=1; ri<N; ri++) for (int u=0; u<NU; u++) if (!(pmask[kb][u]&(bit(ri)|~ok[0])))
                        for (int v=0; v<NV; v++) if (!(pmask[kw][v]&(bit(ri)|pmask[kb][u]|~ok[1])))
                            if (dist[enc(opp_col, ri, u, v)] == 255) unr_kopp1_opp++;
                }
                return dist;
            };
            tbl[wi][cfg].dist_c2[0] = run_bfs(opp_col == 0 ? 1 : 0, opp_col == 1 ? 1 : 0, false);
            tbl[wi][cfg].dist_c2[1] = run_bfs(1, 1, false);
            tbl[wi][cfg].dist_p1[0] = run_bfs(2, 1, true);
            tbl[wi][cfg].dist_p1[1] = run_bfs(1, 2, true);
        }
    }

    auto lookup_exact = [&](int wi, int cfg, int r_col, int t_fwd, int r_sq, B b_in_O, B w_in_O) -> int {
        int s = wings[wi];
        if (r_sq == s) {
            if (t_fwd == 1 && b_in_O == 0 && (w_in_O == (bit(41)|bit(46)) || w_in_O == bit(41) || w_in_O == bit(46))) return 255;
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
        size_t key = ((size_t)(t_fwd * T.N + ri) * T.n_u[kb] + u) * T.n_u[kw] + v;
        if (kb + kw == 3) return T.dist_p1[kb == 2 ? 0 : 1][key];
        int opp_col = 1 - r_col, k_own = (r_col == 0) ? kb : kw;
        return T.dist_c2[k_own][key];
    };

    long long tot_tested = 0, tot_fail = 0;
    int max_d = 0;
    for (int wi = 0; wi < 4; wi++) {
        int s = wings[wi], sw = widx[wi], r_col = (s < 32) ? 1 : 0, opp_col = 1 - r_col;
        for (int ke1 : {4, 3}) {
            B safe_col[2] = {~jump[ke1], ~jump[60]};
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
                        vector<int> ent_sqs; for (B z = entries; z; ) ent_sqs.push_back(pop(z));
                        auto verify = [&](int r_sq, B kn_bb) {
                            tot_tested++;
                            int best = 999; B occ_in = bit(r_sq) | kn_bb;
                            if (entries & bit(r_sq)) {
                                B rdst = rook_slide(r_sq, kn_bb, O_bb);
                                while (rdst) {
                                    int nr = pop(rdst);
                                    if (nr == s) {
                                        // Base state reached with turn = r_col (because r_col moves s -> r_sq in forward!)
                                        B b_in = (r_col == 0) ? kn_bb : 0ULL;
                                        B w_in = (r_col == 1) ? kn_bb : 0ULL;
                                        int d0 = lookup_exact(wi, cfg, r_col, r_col, s, b_in, w_in);
                                        if (d0 < 255) best = min(best, d0 + 1);
                                    } else {
                                        B b_in = (r_col == 0) ? kn_bb : bit(r_sq);
                                        B w_in = (r_col == 1) ? kn_bb : bit(r_sq);
                                        int d2 = lookup_exact(wi, cfg, r_col, opp_col, nr, b_in, w_in);
                                        if (d2 < 255) best = min(best, d2 + 2);
                                    }
                                }
                            }
                            B kn_on_ent = kn_bb & entries;
                            while (kn_on_ent) {
                                int ksq = pop(kn_on_ent);
                                B kdst = jump[ksq] & O_bb & safe_col[r_col] & ~occ_in;
                                while (kdst) {
                                    int nk = pop(kdst);
                                    B nkn = (kn_bb ^ bit(ksq)) | bit(nk);
                                    B b_in = (r_col == 0) ? nkn : bit(ksq);
                                    B w_in = (r_col == 1) ? nkn : bit(ksq);
                                    int d2 = lookup_exact(wi, cfg, r_col, opp_col, r_sq, b_in, w_in);
                                    if (d2 < 255) best = min(best, d2 + 2);
                                }
                            }
                            if (best >= 999) tot_fail++; else max_d = max(max_d, best);
                        };
                        if (k_in_own == 0) verify(ent_sqs[0], 0ULL);
                        else if (k_in_own == 1) {
                            if (n_ent == 2) {
                                if (safe_col[r_col] & bit(ent_sqs[1])) verify(ent_sqs[0], bit(ent_sqs[1]));
                                if (safe_col[r_col] & bit(ent_sqs[0])) verify(ent_sqs[1], bit(ent_sqs[0]));
                            } else {
                                for (int sq : o_all_sqs) {
                                    if (sq == ent_sqs[0]) continue;
                                    if (safe_col[r_col] & bit(sq)) verify(ent_sqs[0], bit(sq));
                                    if (sq != s && (safe_col[r_col] & bit(ent_sqs[0]))) verify(sq, bit(ent_sqs[0]));
                                }
                            }
                        } else {
                            if (n_ent == 3) {
                                for (int ri = 0; ri < 3; ri++) {
                                    int k1 = ent_sqs[(ri+1)%3], k2 = ent_sqs[(ri+2)%3];
                                    if ((safe_col[r_col]&bit(k1))&&(safe_col[r_col]&bit(k2))) verify(ent_sqs[ri], bit(k1)|bit(k2));
                                }
                            } else if (n_ent == 2) {
                                for (int sq : o_all_sqs) {
                                    if (entries & bit(sq)) continue;
                                    if (sq != s && (safe_col[r_col]&bit(ent_sqs[0]))&&(safe_col[r_col]&bit(ent_sqs[1]))) verify(sq, bit(ent_sqs[0])|bit(ent_sqs[1]));
                                    if ((safe_col[r_col]&bit(ent_sqs[1]))&&(safe_col[r_col]&bit(sq))) verify(ent_sqs[0], bit(ent_sqs[1])|bit(sq));
                                    if ((safe_col[r_col]&bit(ent_sqs[0]))&&(safe_col[r_col]&bit(sq))) verify(ent_sqs[1], bit(ent_sqs[0])|bit(sq));
                                }
                            } else {
                                int M = (int)o_all_sqs.size();
                                for (int a = 0; a < M; a++) {
                                    int s1 = o_all_sqs[a]; if (s1 == ent_sqs[0]) continue;
                                    for (int b = a + 1; b < M; b++) {
                                        int s2 = o_all_sqs[b]; if (s2 == ent_sqs[0]) continue;
                                        if ((safe_col[r_col]&bit(s1))&&(safe_col[r_col]&bit(s2))) verify(ent_sqs[0], bit(s1)|bit(s2));
                                        if (s1 != s && (safe_col[r_col]&bit(ent_sqs[0]))&&(safe_col[r_col]&bit(s2))) verify(s1, bit(ent_sqs[0])|bit(s2));
                                        if (s2 != s && (safe_col[r_col]&bit(ent_sqs[0]))&&(safe_col[r_col]&bit(s1))) verify(s2, bit(ent_sqs[0])|bit(s1));
                                    }
                                }
                            }
                        }
                    };
                    test_case(0ULL, 2);
                    for (int j1 = 0; j1 < E; j1++) { if (j1==i1||j1==i2||!(safe_col[r_col]&bit(ext_sqs[j1]))) continue; test_case(bit(ext_sqs[j1]), 1); }
                    for (int j1 = 0; j1 < E; j1++) {
                        if (j1==i1||j1==i2||!(safe_col[r_col]&bit(ext_sqs[j1]))) continue;
                        for (int j2 = j1+1; j2 < E; j2++) { if (j2==i1||j2==i2||!(safe_col[r_col]&bit(ext_sqs[j2]))) continue; test_case(bit(ext_sqs[j1])|bit(ext_sqs[j2]), 0); }
                    }
                }
            }
        }
    }
    cout << "MODE 1 FULL CORNER-LOCK CHECK (ALL 4 WINGS, ALL TRUE TRAPS EXCLUDED, INCL kn ON s):\n";
    cout << "  unr_kopp1_opp=" << unr_kopp1_opp << " tot_tested=" << tot_tested << " tot_fail=" << tot_fail << " max_d=" << max_d << "\n";
    return 0;
}
