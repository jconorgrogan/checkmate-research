// Deep retrograde & capture-supply diagnostic on all 5,781,558 survivors of 6v0
#include <bits/stdc++.h>
#include <omp.h>
using namespace std;
using u64 = uint64_t;

static u64 KING_ATT[64], WPAWN_ATT[64], BPAWN_ATT[64], KNIGHT_ATT[64];
static inline int file_of(int s) { return s & 7; }
static inline int rank_of(int s) { return s >> 3; }
static inline int make_sq(int f, int r) { return (r << 3) | f; }
static inline u64 bit(int s) { return 1ULL << s; }

void init_tables() {
    for (int s = 0; s < 64; s++) {
        int f = file_of(s), r = rank_of(s);
        u64 ka = 0, na = 0, wpa = 0, bpa = 0;
        for (int df = -1; df <= 1; df++)
            for (int dr = -1; dr <= 1; dr++)
                if ((df || dr) && f + df >= 0 && f + df < 8 && r + dr >= 0 && r + dr < 8)
                    ka |= bit(make_sq(f + df, r + dr));
        KING_ATT[s] = ka;
        const int kn[8][2] = {{1,2},{2,1},{-1,2},{-2,1},{1,-2},{2,-1},{-1,-2},{-2,-1}};
        for (auto &d : kn)
            if (f + d[0] >= 0 && f + d[0] < 8 && r + d[1] >= 0 && r + d[1] < 8)
                na |= bit(make_sq(f + d[0], r + d[1]));
        KNIGHT_ATT[s] = na;
        if (r + 1 < 8) {
            if (f > 0) wpa |= bit(make_sq(f - 1, r + 1));
            if (f < 7) wpa |= bit(make_sq(f + 1, r + 1));
        }
        if (r - 1 >= 0) {
            if (f > 0) bpa |= bit(make_sq(f - 1, r - 1));
            if (f < 7) bpa |= bit(make_sq(f + 1, r - 1));
        }
        WPAWN_ATT[s] = wpa;
        BPAWN_ATT[s] = bpa;
    }
}

// Returns min captures needed to assign distinct home files to wp (or 99 if infeasible!)
static inline int min_white_pawn_captures(u64 wp) {
    int f_arr[8], d_arr[8], n = 0;
    u64 tmp = wp;
    while (tmp) {
        int s = __builtin_ctzll(tmp); tmp &= tmp - 1;
        f_arr[n] = file_of(s); d_arr[n] = rank_of(s) - 1; n++;
    }
    int dp[256];
    fill(dp, dp + 256, 99);
    dp[0] = 0;
    for (int i = 0; i < n; i++) {
        int ndp[256]; fill(ndp, ndp + 256, 99);
        int lo = max(0, f_arr[i] - d_arr[i]), hi = min(7, f_arr[i] + d_arr[i]);
        for (int m = 0; m < 256; m++) {
            if (dp[m] >= 99) continue;
            for (int f = lo; f <= hi; f++) {
                if (!(m & (1 << f))) {
                    int c = dp[m] + abs(f_arr[i] - f);
                    if (c < ndp[m | (1 << f)]) ndp[m | (1 << f)] = c;
                }
            }
        }
        memcpy(dp, ndp, sizeof(dp));
    }
    int best = 99;
    for (int m = 0; m < 256; m++) best = min(best, dp[m]);
    return best;
}

static inline u64 slider_att(int s, u64 occ, bool diag, bool ortho) {
    u64 res = 0;
    int f = file_of(s), r = rank_of(s);
    const int dd[4][2] = {{1,1},{1,-1},{-1,1},{-1,-1}};
    const int do_[4][2] = {{1,0},{-1,0},{0,1},{0,-1}};
    if (diag) for (auto &d : dd) {
        int ff = f + d[0], rr = r + d[1];
        while (ff >= 0 && ff < 8 && rr >= 0 && rr < 8) {
            int ns = make_sq(ff, rr); res |= bit(ns);
            if (occ & bit(ns)) break; ff += d[0]; rr += d[1];
        }
    }
    if (ortho) for (auto &d : do_) {
        int ff = f + d[0], rr = r + d[1];
        while (ff >= 0 && ff < 8 && rr >= 0 && rr < 8) {
            int ns = make_sq(ff, rr); res |= bit(ns);
            if (occ & bit(ns)) break; ff += d[0]; rr += d[1];
        }
    }
    return res;
}

static inline u64 piece_att(int pt, int s, u64 occ, bool w) {
    if (pt == 1) return w ? WPAWN_ATT[s] : BPAWN_ATT[s];
    if (pt == 2) return KNIGHT_ATT[s];
    if (pt == 3) return slider_att(s, occ, true, false);
    if (pt == 4) return slider_att(s, occ, false, true);
    if (pt == 5) return slider_att(s, occ, true, true);
    return KING_ATT[s];
}

struct MiniBoard {
    uint8_t wk, bk;
    u64 wp;
    struct Extra { uint8_t sq, ptype; bool white; };
    Extra ex[6];
    int nex;
    int black_nonkings_on_board() const {
        int c = 0;
        for (int i = 0; i < nex; i++) if (!ex[i].white) c++;
        return c;
    }
    u64 occupied() const {
        u64 o = wp | bit(wk) | bit(bk);
        for (int i = 0; i < nex; i++) o |= bit(ex[i].sq);
        return o;
    }
    bool attacked_by(int sq, bool by_w) const {
        u64 occ = occupied();
        if (by_w) {
            if (KING_ATT[sq] & bit(wk)) return true;
            if (BPAWN_ATT[sq] & wp) return true;
        } else {
            if (KING_ATT[sq] & bit(bk)) return true;
        }
        for (int i = 0; i < nex; i++)
            if (ex[i].white == by_w && (piece_att(ex[i].ptype, ex[i].sq, occ, by_w) & bit(sq))) return true;
        return false;
    }
};

// Check retraction with STRICT origin + exact Black-capture-budget enforcement at EVERY ply!
// Notice: at any earlier board state `prev`, the number of missing Black pieces is `15 - prev.black_nonkings_on_board()`.
// Wait: every White pawn on `prev.wp` needs at least `min_white_pawn_captures(prev.wp)` captures of Black pieces
// that are ALREADY MISSING in `prev`! So `min_white_pawn_captures(prev.wp) + prev.black_nonkings_on_board() <= 15` MUST HOLD AT EVERY PLY!!
// ALSO: if a White pawn promoted earlier (never happens in 0-extra White pieces), we don't restrict that;
// Wait: could White have had MORE than 8 pawns? No, `popcount(prev.wp) <= 8` always (here <= 6 or 7 if unpromoting a restored White piece!).
bool can_retract_strict(const MiniBoard &b, bool mover_white, int depth, int forced_ep_sq, bool enforce_budget) {
    if (depth == 0) return true;
    u64 occ = b.occupied();
    int opp_king = mover_white ? b.bk : b.wk;
    int my_king = mover_white ? b.wk : b.bk;

    auto try_prev = [&](const MiniBoard &prev, int next_ep = -1) -> bool {
        if (prev.attacked_by(opp_king, mover_white)) return false;
        if (KING_ATT[prev.wk] & bit(prev.bk)) return false;
        if (enforce_budget) {
            int mc = min_white_pawn_captures(prev.wp);
            if (mc + prev.black_nonkings_on_board() > 15) return false;
        }
        return can_retract_strict(prev, !mover_white, depth - 1, next_ep, enforce_budget);
    };

    if (forced_ep_sq >= 0) {
        int f = file_of(forced_ep_sq), r = rank_of(forced_ep_sq);
        int dir = mover_white ? 1 : -1;
        int mid = make_sq(f, r - dir), orig = make_sq(f, r - 2 * dir);
        if (occ & (bit(mid) | bit(orig))) return false;
        if (!mover_white) {
            for (int i = 0; i < b.nex; i++) {
                if (!b.ex[i].white && b.ex[i].ptype == 1 && b.ex[i].sq == forced_ep_sq) {
                    MiniBoard prev = b; prev.ex[i].sq = orig;
                    return try_prev(prev);
                }
            }
        }
        return false;
    }

    // 1. King retraction
    {
        u64 nbrs = KING_ATT[my_king] & ~occ & ~KING_ATT[opp_king];
        while (nbrs) {
            int orig = __builtin_ctzll(nbrs); nbrs &= nbrs - 1;
            MiniBoard prev = b;
            if (mover_white) prev.wk = orig; else prev.bk = orig;
            if (try_prev(prev)) return true;
            if (b.nex < 6) {
                int vmax = (depth == 1) ? 2 : 5, vmin = (depth == 1) ? 2 : 1;
                for (int vt = vmin; vt <= vmax; vt++) {
                    if (vt == 1 && (rank_of(my_king) == 0 || rank_of(my_king) == 7)) continue;
                    MiniBoard p2 = prev;
                    p2.ex[p2.nex++] = {(uint8_t)my_king, (uint8_t)vt, !mover_white};
                    if (try_prev(p2)) return true;
                }
            }
        }
    }

    // 2. White pawn retraction
    if (mover_white) {
        u64 tmp = b.wp;
        while (tmp) {
            int s = __builtin_ctzll(tmp); tmp &= tmp - 1;
            int f = file_of(s), r = rank_of(s);
            u64 wp_wo = b.wp ^ bit(s);
            if (r >= 2) {
                int orig = make_sq(f, r - 1);
                if (!(occ & bit(orig))) {
                    MiniBoard prev = b; prev.wp = wp_wo | bit(orig);
                    if (try_prev(prev)) return true;
                    if (r == 3 && !(occ & bit(make_sq(f, 1)))) {
                        MiniBoard p2 = b; p2.wp = wp_wo | bit(make_sq(f, 1));
                        if (try_prev(p2)) return true;
                    }
                }
                if (b.nex < 6) {
                    for (int df : {-1, 1}) {
                        int nf = f + df; if (nf < 0 || nf >= 8) continue;
                        int origc = make_sq(nf, r - 1); if (occ & bit(origc)) continue;
                        int vmax = (depth == 1) ? 2 : 5, vmin = (depth == 1) ? 2 : 1;
                        for (int vt = vmin; vt <= vmax; vt++) {
                            MiniBoard prev = b; prev.wp = wp_wo | bit(origc);
                            prev.ex[prev.nex++] = {(uint8_t)s, (uint8_t)vt, false};
                            if (try_prev(prev)) return true;
                        }
                        if (r == 5 && !(occ & bit(make_sq(f, 4)))) {
                            MiniBoard prev = b; prev.wp = wp_wo | bit(origc);
                            prev.ex[prev.nex++] = {(uint8_t)make_sq(f, 4), 1, false};
                            if (try_prev(prev, make_sq(f, 4))) return true;
                        }
                    }
                }
            }
        }
    }

    // 3. Extra piece retraction
    for (int i = 0; i < b.nex; i++) {
        if (b.ex[i].white != mover_white) continue;
        int s = b.ex[i].sq, pt = b.ex[i].ptype, f = file_of(s), r = rank_of(s);
        if (pt == 1) {
            int dir = mover_white ? 1 : -1, pr = r - dir;
            if (pr >= 1 && pr <= 6) {
                int orig = make_sq(f, pr);
                if (!(occ & bit(orig))) {
                    MiniBoard prev = b; prev.ex[i].sq = orig;
                    if (try_prev(prev)) return true;
                    if ((!mover_white && r == 4) || (mover_white && r == 3)) {
                        int orig2 = make_sq(f, r - 2 * dir);
                        if (!(occ & bit(orig2))) {
                            MiniBoard p2 = b; p2.ex[i].sq = orig2;
                            if (try_prev(p2)) return true;
                        }
                    }
                }
                if (b.nex < 6) {
                    for (int df : {-1, 1}) {
                        int nf = f + df; if (nf < 0 || nf >= 8) continue;
                        int origc = make_sq(nf, pr); if (occ & bit(origc)) continue;
                        int vmax = (depth == 1) ? 2 : 5, vmin = (depth == 1) ? 2 : 1;
                        for (int vt = vmin; vt <= vmax; vt++) {
                            MiniBoard prev = b; prev.ex[i].sq = origc;
                            prev.ex[prev.nex++] = {(uint8_t)s, (uint8_t)vt, !mover_white};
                            if (try_prev(prev)) return true;
                        }
                    }
                }
            }
        } else {
            u64 origs = piece_att(pt, s, occ, mover_white) & ~occ;
            while (origs) {
                int orig = __builtin_ctzll(origs); origs &= origs - 1;
                MiniBoard prev = b; prev.ex[i].sq = orig;
                if (try_prev(prev)) return true;
                if (b.nex < 6) {
                    int vmax = (depth == 1) ? 2 : 5, vmin = (depth == 1) ? 2 : 1;
                    for (int vt = vmin; vt <= vmax; vt++) {
                        if (vt == 1 && (rank_of(s) == 0 || rank_of(s) == 7)) continue;
                        MiniBoard p2 = prev;
                        p2.ex[p2.nex++] = {(uint8_t)s, (uint8_t)vt, !mover_white};
                        if (try_prev(p2)) return true;
                    }
                }
            }
            int prom_r = mover_white ? 7 : 0;
            if (r == prom_r) {
                int pr = mover_white ? 6 : 1;
                int orig = make_sq(f, pr);
                if (!(occ & bit(orig))) {
                    MiniBoard prev = b;
                    if (mover_white) { prev.ex[i] = prev.ex[--prev.nex]; prev.wp |= bit(orig); }
                    else { prev.ex[i].sq = orig; prev.ex[i].ptype = 1; }
                    if (try_prev(prev)) return true;
                }
                if (b.nex < 6) {
                    for (int df : {-1, 1}) {
                        int nf = f + df; if (nf < 0 || nf >= 8) continue;
                        int origc = make_sq(nf, pr); if (occ & bit(origc)) continue;
                        int vmax = (depth == 1) ? 2 : 5, vmin = (depth == 1) ? 2 : 1;
                        for (int vt = vmin; vt <= vmax; vt++) {
                            if (vt == 1) continue;
                            MiniBoard prev = b;
                            if (mover_white) { prev.ex[i] = {(uint8_t)s, (uint8_t)vt, false}; prev.wp |= bit(origc); }
                            else { prev.ex[i].sq = origc; prev.ex[i].ptype = 1; prev.ex[prev.nex++] = {(uint8_t)s, (uint8_t)vt, true}; }
                            if (try_prev(prev)) return true;
                        }
                    }
                }
            }
        }
    }
    return false;
}

int main() {
    init_tables();
    struct Task { int bk, chk, wk; };
    vector<Task> tasks;
    for (int bk = 0; bk < 64; bk++) {
        if (file_of(bk) >= 4) continue;
        int br = rank_of(bk), bf = file_of(bk);
        if (br < 2) continue;
        for (int df : {-1, 1}) {
            int cf = bf + df, cr = br - 1;
            if (cf < 0 || cf >= 8 || cr < 1 || cr > 6) continue;
            int chk = make_sq(cf, cr);
            for (int wk = 0; wk < 64; wk++) {
                if (wk == bk || wk == chk || (KING_ATT[bk] & bit(wk))) continue;
                tasks.push_back({bk, chk, wk});
            }
        }
    }

    long long surv3 = 0, fail_strict3 = 0, fail_strict4 = 0, cap15_cnt = 0;
    vector<string> examples;

    #pragma omp parallel for schedule(dynamic, 16) reduction(+:surv3,fail_strict3,fail_strict4,cap15_cnt)
    for (int ti = 0; ti < (int)tasks.size(); ti++) {
        int bk = tasks[ti].bk, chk = tasks[ti].chk, wk = tasks[ti].wk;
        u64 allowed = 0x00FFFFFFFFFFFF00ULL & ~(bit(wk) | bit(bk) | bit(chk) | BPAWN_ATT[bk]);
        u64 escapes = KING_ATT[bk] & ~KING_ATT[wk] & ~WPAWN_ATT[chk];

        auto dfs = [&](auto &&self, u64 placed, int rem, u64 uncov, u64 avail, int min_sq) -> void {
            if (uncov == 0) {
                if (rem == 0) {
                    u64 wp = placed | bit(chk);
                    int mc_mate = min_white_pawn_captures(wp);
                    if (mc_mate >= 99) return;
                    u64 occ = wp | bit(wk) | bit(bk);
                    int fc = file_of(chk), rc = rank_of(chk);
                    u64 wp_wo = wp ^ bit(chk);

                    // Build ply-1 predecessors
                    struct Pred { MiniBoard mb; int ep; int mc; };
                    vector<Pred> preds;
                    if (rc >= 2) {
                        int orig = make_sq(fc, rc - 1);
                        if (!(occ & bit(orig))) {
                            u64 nwp = wp_wo | bit(orig);
                            preds.push_back({{(uint8_t)wk, (uint8_t)bk, nwp, {}, 0}, -1, min_white_pawn_captures(nwp)});
                            if (rc == 3 && !(occ & bit(make_sq(fc, 1)))) {
                                u64 nwp2 = wp_wo | bit(make_sq(fc, 1));
                                preds.push_back({{(uint8_t)wk, (uint8_t)bk, nwp2, {}, 0}, -1, min_white_pawn_captures(nwp2)});
                            }
                        }
                        for (int df : {-1, 1}) {
                            int nf = fc + df; if (nf < 0 || nf >= 8) continue;
                            int origc = make_sq(nf, rc - 1); if (occ & bit(origc)) continue;
                            u64 nwp = wp_wo | bit(origc);
                            int mc = min_white_pawn_captures(nwp);
                            for (int vt = 1; vt <= 5; vt++) {
                                preds.push_back({{(uint8_t)wk, (uint8_t)bk, nwp, {{(uint8_t)chk, (uint8_t)vt, false}}, 1}, -1, mc});
                            }
                            if (rc == 5 && !(occ & bit(make_sq(fc, 4)))) {
                                preds.push_back({{(uint8_t)wk, (uint8_t)bk, nwp, {{(uint8_t)make_sq(fc, 4), 1, false}}, 1}, make_sq(fc, 4), mc});
                            }
                        }
                    }
                    if (preds.empty()) return;
                    bool any_orig = false, any_r3 = false;
                    for (auto &pr : preds) {
                        if (pr.mc < 99) any_orig = true;
                        if (!any_r3 && can_retract_strict(pr.mb, false, 2, pr.ep, false)) any_r3 = true;
                    }
                    if (!any_orig || !any_r3) return;
                    surv3 += 2;
                    if (mc_mate == 15) cap15_cnt += 2;

                    // Now test STRICT budget + origins at EVERY step of 3-ply and 4-ply retraction!
                    bool ok_s3 = false, ok_s4 = false;
                    for (auto &pr : preds) {
                        if (pr.mc + pr.mb.black_nonkings_on_board() > 15) continue;
                        if (!ok_s3 && can_retract_strict(pr.mb, false, 2, pr.ep, true)) ok_s3 = true;
                        if (!ok_s4 && can_retract_strict(pr.mb, false, 3, pr.ep, true)) { ok_s4 = true; ok_s3 = true; break; }
                    }
                    if (!ok_s3) {
                        fail_strict3 += 2;
                        #pragma omp critical
                        if (examples.size() < 10) {
                            char buf[128];
                            snprintf(buf, sizeof(buf), "wk=%d bk=%d chk=%d wp=%016llx mc=%d", wk, bk, chk, (unsigned long long)wp, mc_mate);
                            examples.push_back(buf);
                        }
                    }
                    if (!ok_s4) fail_strict4 += 2;
                    return;
                }
                u64 pool = (min_sq >= 64) ? 0ULL : (avail & (~0ULL << min_sq));
                if (__builtin_popcountll(pool) < rem) return;
                while (pool) {
                    int s = __builtin_ctzll(pool); pool &= pool - 1;
                    self(self, placed | bit(s), rem - 1, 0, avail, s + 1);
                }
                return;
            }
            if (rem == 0 || __builtin_popcountll(uncov) > 2 * rem) return;
            int e = __builtin_ctzll(uncov);
            u64 opts = BPAWN_ATT[e] & avail, nav = avail;
            while (opts) {
                int s = __builtin_ctzll(opts); opts &= opts - 1;
                nav &= ~bit(s);
                self(self, placed | bit(s), rem - 1, uncov & ~WPAWN_ATT[s], nav, 0);
            }
        };
        dfs(dfs, 0ULL, 5, escapes, allowed, 0);
    }

    printf("6v0 survivors (existing UB) : %lld\n", surv3);
    printf("  with min_caps == 15       : %lld\n", cap15_cnt);
    printf("  NEW FAIL strict-budget 3  : %lld\n", fail_strict3);
    printf("  NEW FAIL strict-budget 4  : %lld\n", fail_strict4);
    for (auto &ex : examples) printf("  EXAMPLE: %s\n", ex.c_str());
    return 0;
}
