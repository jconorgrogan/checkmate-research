#include "planner_fast.h"
#include <omp.h>
using namespace std;
using namespace ce;
using namespace pl;

// Exact 3-ply retrograde check (identical to solve_census.cpp)
struct RetroPos {
    int t = 1, n0 = 0, ep = -1;
    int h[18], s[18];
    inline U occ() const { U o = 0; for (int j = 0; j < n0; j++) o |= bit(s[j]); return o; }
    inline bool chk(int side) const {
        U o = occ();
        for (int j = 0; j < n0; j++)
            if (pcol(h[j]) != side && (T.att[h[j]][s[j]] & bit(s[side])) && !(T.lineTo[s[j]][s[side]] & o)) return true;
        return false;
    }
    inline bool origins_ok() const {
        U wp = 0, bp = 0;
        for (int j = 2; j < n0; j++) { if (h[j] == WP) wp |= bit(s[j]); else if (h[j] == BP) bp |= bit(s[j]); }
        return origins_ok_mask(wp, 0) && origins_ok_mask(bp, 1);
    }
    template <bool FirstPly, class Visitor>
    bool reverse(Visitor visit) const {
        U o = occ(); int mover = 1 - t;
        if (ep != -1) {
            int j = ep; RetroPos f = *this; f.s[j] += mover ? 16 : -16; f.ep = -1; f.t = mover;
            return !f.chk(t) && f.origins_ok() && visit(f);
        }
        int tag = 0;
        for (int i = 2; i < n0; i++)
            if (pcol(h[i]) == mover && (T.att[h[i]][s[i]] & bit(s[t])) && !(T.lineTo[s[i]][s[t]] & o)) tag |= (1 << i);
        U opp_pawns = 0;
        if constexpr (FirstPly) for (int i = 2; i < n0; i++) if (h[i] == BP) opp_pawns |= bit(s[i]);
        for (int j = 0; j < n0; j++) if (pcol(h[j]) == mover) {
            U good = ~o;
            for (unsigned bits = tag & ~(1 << j); bits; bits &= bits - 1)
                good &= T.lineTo[s[__builtin_ctz(bits)]][s[t]];
            if (!good && !(ptyp(h[j]) == 1 && s[j] / 8 == (mover ? 2 : 5))) continue;
            int end = s[j], piece = h[j];
            for (int pm = 0; pm <= (ptyp(piece) != 6 && ptyp(piece) != 1 && end / 8 == (mover ? 0 : 7)); pm++) {
                int z = pm ? make_piece(mover, 1) : piece;
                int back = mover ? 8 : -8;
                U from = T.att[z][end];
                if (ptyp(z) == 1) {
                    from = T.att[make_piece(t, 1)][end] | bit(end + back);
                    if (end / 8 == (mover ? 4 : 3)) from |= bit(end + 2 * back);
                    from &= PAWNS_MASK;
                }
                from &= ~o;
                if (!(ptyp(piece) == 1 && end / 8 == (mover ? 2 : 5))) from &= good;
                while (from) {
                    int a = pop_lsb(from); if (T.lineTo[end][a] & o) continue;
                    if constexpr (FirstPly) {
                        if (z == WP && end - a == 16) {
                            int fl = end & 7;
                            U adj = (fl > 0 ? bit(end - 1) : 0) | (fl < 7 ? bit(end + 1) : 0);
                            if (opp_pawns & adj) continue;
                        }
                    }
                    RetroPos f = *this; f.t = mover; f.s[j] = a; f.h[j] = z;
                    if (ptyp(z) != 1 || a % 8 == end % 8) {
                        if (!f.chk(t) && f.origins_ok() && visit(f)) return true;
                        if (ptyp(z) == 1) continue;
                    }
                    f.s[n0] = end; f.n0 = n0 + 1;
                    static const int takes[5] = { 2, 4, 3, 5, 1 };
                    for (int take : takes) {
                        if (take == 1 && !(bit(end) & PAWNS_MASK)) continue;
                        f.h[n0] = make_piece(t, take);
                        if (f.chk(t)) break;
                        if (f.origins_ok() && visit(f)) return true;
                    }
                    if (ptyp(z) == 1 && end / 8 == (mover ? 2 : 5) && !(o & (bit(end + back) | bit(end - back)))) {
                        f.s[n0] = end + back; f.h[n0] = make_piece(t, 1); f.ep = n0;
                        if (!f.chk(t) && f.origins_ok() && visit(f)) return true;
                    }
                }
            }
        }
        return false;
    }
    template <bool FirstPly = false>
    bool chain(int len) const {
        if (len == 0) return true;
        return reverse<FirstPly>([&](const RetroPos &g) { return g.chain<false>(len - 1); });
    }
};

static inline bool is_dead_wall_rank7(int wk, U bp) {
    if ((wk >> 3) < 6) return false;
    U bp7 = bp & 0x00FF000000000000ULL;
    U r6_att = ((bp7 & ~0x0101010101010101ULL) >> 9) | ((bp7 & ~0x8080808080808080ULL) >> 7);
    return (r6_att & 0x0000FF0000000000ULL) == 0x0000FF0000000000ULL;
}

// Pure-integer exact check: could ANY strategy (0..27) on `tp` have reached need_B == 15 - b_cnt or need_W == 15 - w_cnt
// in the OLD (pre-guard) solve_via_target?
static bool old_tp_could_hit_15(const TargetPre &tp, bool check_rescue_disj) {
    int w_sqs[8], w_hf[8], w_cnt = 0;
    int b_sqs[8], b_hf[8], b_cnt = 0;
    int cW0 = assign_home_files(tp.wp, 0, w_sqs, w_hf, w_cnt);
    int cB0 = assign_home_files(tp.bp, 1, b_sqs, b_hf, b_cnt);
    if (cW0 >= 99 || cB0 >= 99) return false;

    int exW = 0, exB = 0;
    for (int i = 0; i < tp.n_extras; i++) {
        if (pcol(tp.extras[i].piece)) exB++; else exW++;
    }
    if (cW0 + exB >= 15 - b_cnt || cB0 + exW >= 15 - w_cnt) return true;

    unsigned pass_files = 0, all_w_files = 0, all_b_files = 0;
    for (int i = 0; i < w_cnt; i++) all_w_files |= (1u << w_hf[i]) | (1u << (w_sqs[i] & 7));
    for (int j = 0; j < b_cnt; j++) all_b_files |= (1u << b_hf[j]) | (1u << (b_sqs[j] & 7));
    for (int i = 0; i < w_cnt; i++)
        for (int j = 0; j < b_cnt; j++)
            if (w_hf[i] == b_hf[j] && (w_sqs[i] >> 3) >= (b_sqs[j] >> 3))
                pass_files |= (1u << w_hf[i]);

    // Check pass_files & rescue disjoint file assignments
    if (pass_files || check_rescue_disj) {
        int tmp[8];
        if (exB >= 1) {
            int cWd = assign_home_files(tp.wp, 0, w_sqs, tmp, w_cnt, all_b_files);
            if (cWd < 99 && cWd <= 14 - b_cnt && cWd + exB >= 15 - b_cnt) return true;
            if (pass_files) {
                int cW2 = assign_home_files(tp.wp, 0, w_sqs, tmp, w_cnt, pass_files);
                if (cW2 < 99 && cW2 <= 14 - b_cnt && cW2 + exB >= 15 - b_cnt) return true;
            }
        }
        if (exW >= 1) {
            int cBd = assign_home_files(tp.bp, 1, b_sqs, tmp, b_cnt, all_w_files);
            if (cBd < 99 && cBd <= 14 - w_cnt && cBd + exW >= 15 - w_cnt) return true;
            if (pass_files) {
                int cB2 = assign_home_files(tp.bp, 1, b_sqs, tmp, b_cnt, pass_files);
                if (cB2 < 99 && cB2 <= 14 - w_cnt && cB2 + exW >= 15 - w_cnt) return true;
            }
        }
    }
    // Check detour_w / detour_b
    if (pass_files) {
        int dw = 0, db = 0;
        for (int i = 0; i < w_cnt; i++)
            for (int j = 0; j < b_cnt; j++)
                if (w_hf[i] == b_hf[j] && (w_sqs[i] & 7) == w_hf[i] && (b_sqs[j] & 7) == b_hf[j] && (w_sqs[i] >> 3) > (b_sqs[j] >> 3)) {
                    if ((w_sqs[i] >> 3) - 1 >= 2) dw += 2;
                    if (6 - (b_sqs[j] >> 3) >= 2) db += 2;
                }
        if (cW0 + exB + dw >= 15 - b_cnt || cB0 + exW + db >= 15 - w_cnt) return true;
    }
    return false;
}

// Check if board M could hit need == 15 - cnt in Pass 1 (solve_mate_fast / solve_mate_full)
static bool board_could_hit_15(int wk, int bk, int chkp, U wp_other, U bp, bool is_rescue) {
    U wp_all = wp_other | bit(chkp);
    int w_cnt = __builtin_popcountll(wp_all), b_cnt = __builtin_popcountll(bp);
    // Exact mathematical upper bound: sum(r_w - 1) >= cW + detour_w, sum(6 - r_b) >= cB + detour_b, ex <= 2!
    int max_rw = 0, max_rb = 0;
    { U t = wp_all; while (t) max_rw += (pop_lsb(t) >> 3) - 1; }
    { U t = bp; while (t) max_rb += 6 - (pop_lsb(t) >> 3); }
    if (max_rw < 13 - b_cnt && max_rb < 13 - w_cnt) return false;

    U occ = bit(wk) | bit(bk) | wp_all | bp;
    // Check q1
    int src1 = chkp - 8;
    if (src1 >= 8 && !(occ & bit(src1)) && origins_ok_mask(wp_other | bit(src1), 0)) {
        TargetPre tp; tp.wk = wk; tp.bk = bk; tp.wp = wp_other | bit(src1); tp.bp = bp; tp.n_extras = 0; tp.stm = 0;
        if (old_tp_could_hit_15(tp, is_rescue)) return true;
    }
    // Check dbl
    if (chkp / 8 == 3 && !(occ & (bit(chkp - 8) | bit(chkp - 16))) && origins_ok_mask(wp_other | bit(chkp - 16), 0)) {
        TargetPre tp; tp.wk = wk; tp.bk = bk; tp.wp = wp_other | bit(chkp - 16); tp.bp = bp; tp.n_extras = 0; tp.stm = 0;
        if (old_tp_could_hit_15(tp, is_rescue)) return true;
    }
    // Check diag captures (exB = 1)
    U diag = T.att[BP][chkp] & PAWNS_MASK & ~occ;
    while (diag) {
        int a = pop_lsb(diag);
        U wp1 = wp_other | bit(a);
        if (!origins_ok_mask(wp1, 0)) continue;
        TargetPre tp; tp.wk = wk; tp.bk = bk; tp.wp = wp1; tp.bp = bp; tp.n_extras = 1; tp.extras[0] = {0, BN}; tp.stm = 1;
        if (old_tp_could_hit_15(tp, is_rescue)) return true;
    }
    // Check retro tails (2-ply / 3-ply)
    vector<TargetPre> cands;
    collect_retro_tails(wk, bk, chkp, wp_other, bp, cands, 24);
    for (auto &tp : cands) if (old_tp_could_hit_15(tp, is_rescue)) return true;
    return false;
}

static bool resolve_with_valid_base(int wk, int bk, int chkp, U wp_other, U bp, BaseSpec &bs, int &mq, int &mp) {
    if (solve_mate_fast(wk, bk, chkp, wp_other, bp, bs, mq, mp, nullptr)) return is_valid_base(bs);
    if (solve_mate_full(wk, bk, chkp, wp_other, bp, bs, mq, mp, nullptr, 14, 24)) return is_valid_base(bs);
    // Heavy fallback with allow_bfs = true on all cands!
    U wp_all = wp_other | bit(chkp);
    U occ = bit(wk) | bit(bk) | wp_all | bp;
    vector<TargetPre> cands;
    int src1 = chkp - 8;
    if (src1 >= 8 && !(occ & bit(src1)) && origins_ok_mask(wp_other | bit(src1), 0)) {
        TargetPre tp; tp.wk = wk; tp.bk = bk; tp.wp = wp_other | bit(src1); tp.bp = bp; tp.n_extras = 0; tp.stm = 0;
        tp.tail[0] = {(uint8_t)src1, (uint8_t)chkp, 0}; tp.n_tail = 1;
        cands.push_back(tp);
    }
    U diag = T.att[BP][chkp] & PAWNS_MASK & ~occ;
    while (diag) {
        int a = pop_lsb(diag);
        U wp1 = wp_other | bit(a);
        if (!origins_ok_mask(wp1, 0)) continue;
        U n_froms = T.att[BN][chkp] & ~occ & ~bit(a) & ~T.att[WN][wk];
        while (n_froms) {
            int nsq = pop_lsb(n_froms);
            TargetPre tp; tp.wk = wk; tp.bk = bk; tp.wp = wp1; tp.bp = bp;
            tp.extras[0] = {nsq, BN}; tp.n_extras = 1; tp.stm = 1;
            tp.tail[0] = {(uint8_t)nsq, (uint8_t)chkp, 0}; tp.tail[1] = {(uint8_t)a, (uint8_t)chkp, 0}; tp.n_tail = 2;
            cands.push_back(tp);
        }
    }
    collect_retro_tails(wk, bk, chkp, wp_other, bp, cands, 48);
    // Also add 3-ply Double-Knight-Meet tails (`1. WN->chkp, 1... BN x chkp, 2. a x chkp#`) for frozen king cages!
    {
        U diag2 = T.att[BP][chkp] & PAWNS_MASK & ~occ;
        while (diag2) {
            int a = pop_lsb(diag2);
            U wp1 = wp_other | bit(a);
            if (!origins_ok_mask(wp1, 0)) continue;
            U occ1 = (occ ^ bit(chkp)) | bit(a);
            U bn_froms = T.att[BN][chkp] & ~occ1 & ~T.att[WN][wk];
            U wn_froms = T.att[WN][chkp] & ~occ1 & ~T.att[BN][bk];
            int added = 0;
            while (bn_froms && added < 6) {
                int bn_s = pop_lsb(bn_froms);
                U wn_m = wn_froms & ~bit(bn_s);
                while (wn_m && added < 6) {
                    int wn_s = pop_lsb(wn_m);
                    TargetPre tp;
                    tp.wk = wk; tp.bk = bk; tp.wp = wp1; tp.bp = bp;
                    tp.extras[0] = {wn_s, WN}; tp.extras[1] = {bn_s, BN};
                    tp.n_extras = 2; tp.stm = 0;
                    tp.tail[0] = {(uint8_t)wn_s, (uint8_t)chkp, 0};
                    tp.tail[1] = {(uint8_t)bn_s, (uint8_t)chkp, 0};
                    tp.tail[2] = {(uint8_t)a, (uint8_t)chkp, 0};
                    tp.n_tail = 3;
                    cands.push_back(tp);
                    added++;
                }
            }
        }
    }
    for (int st = 0; st < 24; st++) {
        for (auto &tp : cands) {
            if (solve_via_target(tp, wk, bk, wp_all, bp, bs, mq, mp, st, nullptr, true)) {
                if (is_valid_base(bs)) return true;
            }
        }
    }
    return false;
}

struct ReverifyWorker {
    int w_pawns, b_pawns, wk, bk, chkp;
    uint64_t surv = 0, trig = 0, ok = 0, fail = 0;
    unordered_set<uint64_t> bases;
    vector<string> fails;

    inline void eval_board(U wp_other, U bp) {
        U wp_all = wp_other | bit(chkp);
        if (!origins_ok_mask(wp_all, 0) || !origins_ok_mask(bp, 1)) return;
        // Exact 100%-sound necessary upper bound: max_reach_W >= 13 - b_pawns || max_reach_B >= 13 - w_pawns
        int max_rw = 0, max_rb = 0;
        { U t = wp_all; while (t) max_rw += (pop_lsb(t) >> 3) - 1; }
        { U t = bp; while (t) max_rb += 6 - (pop_lsb(t) >> 3); }
        if (max_rw < 13 - b_pawns && max_rb < 13 - w_pawns) return;
        if (is_dead_wall_rank7(wk, bp)) return;

        RetroPos rp; rp.t = 1; rp.ep = -1;
        rp.h[0] = WK; rp.s[0] = wk; rp.h[1] = BK; rp.s[1] = bk; rp.h[2] = WP; rp.s[2] = chkp;
        int idx = 3;
        U tmp = wp_other; while (tmp) { rp.h[idx] = WP; rp.s[idx] = pop_lsb(tmp); idx++; }
        tmp = bp; while (tmp) { rp.h[idx] = BP; rp.s[idx] = pop_lsb(tmp); idx++; }
        rp.n0 = idx;
        if (!rp.chain<true>(3)) return;
        surv++;

        if (!board_could_hit_15(wk, bk, chkp, wp_other, bp, false)) return;
        trig++;
        BaseSpec bs; int mq = 0, mp = 0;
        if (resolve_with_valid_base(wk, bk, chkp, wp_other, bp, bs, mq, mp)) {
            ok++;
            bases.insert(bs.code());
        } else {
            fail++;
            if (fails.size() < 20) {
                Board bd; bd.clear(); bd.put(wk, WK); bd.put(bk, BK);
                U tw = wp_all; while (tw) bd.put(pop_lsb(tw), WP);
                U tb = bp; while (tb) bd.put(pop_lsb(tb), BP);
                bd.stm = 1;
                fails.push_back(bd.fen());
            }
        }
    }

    void place_b(int remB, U availB, U wp_other, U bp) {
        if (remB == 0) { eval_board(wp_other, bp); return; }
        int cnt = __builtin_popcountll(availB); if (cnt < remB) return;
        U m = availB; while (cnt >= remB) { int sq = pop_lsb(m); cnt--; place_b(remB - 1, m, wp_other, bp | bit(sq)); }
    }
    void place_w(int remW, int remB, U availW, U availB, U wp_other, U bp) {
        if (remW == 0) { place_b(remB, availB & ~wp_other, wp_other, bp); return; }
        int cnt = __builtin_popcountll(availW); if (cnt < remW) return;
        U m = availW; while (cnt >= remW) { int sq = pop_lsb(m); cnt--; place_w(remW - 1, remB, m, availB, wp_other | bit(sq), bp); }
    }
    void cover_esc(U esc, int remW, int remB, U banW, U banB, U wp_other, U bp) {
        if (esc == 0) {
            place_w(remW, remB, PAWNS_MASK & ~banW & ~wp_other & ~bp, PAWNS_MASK & ~banB & ~wp_other & ~bp, wp_other, bp);
            return;
        }
        if (__builtin_popcountll(esc) > 2 * remW + remB) return;
        int best_e = -1, best_opts = 99; U tmp = esc;
        while (tmp) {
            int e = pop_lsb(tmp); int opts = 0;
            if (remW > 0) opts += __builtin_popcountll(T.att[BP][e] & PAWNS_MASK & ~banW);
            if (remB > 0 && ((PAWNS_MASK & ~banB) & bit(e))) opts++;
            if (opts == 0) return;
            if (opts < best_opts) { best_opts = opts; best_e = e; if (opts == 1) break; }
        }
        int e = best_e; U curBanW = banW, curBanB = banB;
        if (remW > 0) {
            U wopts = T.att[BP][e] & PAWNS_MASK & ~curBanW;
            while (wopts) { int sq = pop_lsb(wopts); U bsq = bit(sq); cover_esc(esc & ~T.att[WP][sq], remW - 1, remB, curBanW | bsq, curBanB | bsq, wp_other | bsq, bp); curBanW |= bsq; }
        }
        if (remB > 0 && ((PAWNS_MASK & ~curBanB) & bit(e))) { U be = bit(e); cover_esc(esc & ~be, remW, remB - 1, curBanW | be, curBanB | be, wp_other, bp | be); }
    }
};

static void scan_split(int w_pawns, int b_pawns, unordered_set<uint64_t> &new_bases,
                       uint64_t &tot_surv, uint64_t &tot_trig, uint64_t &tot_ok, uint64_t &tot_fail,
                       vector<string> &fail_fens) {
    vector<array<int, 3>> tasks;
    for (int bk = 63; bk >= 16; bk--) {
        U chk_sqs = T.att[BP][bk] & PAWNS_MASK;
        while (chk_sqs) {
            int chkp = pop_lsb(chk_sqs);
            for (int wk = 0; wk < 64; wk++) {
                if ((wk & 7) >= 4) continue;
                if (wk == bk || wk == chkp || (T.att[WK][bk] & bit(wk))) continue;
                tasks.push_back({wk, bk, chkp});
            }
        }
    }
    uint64_t l_surv = 0, l_trig = 0, l_ok = 0, l_fail = 0;

    #pragma omp parallel reduction(+:l_surv,l_trig,l_ok,l_fail)
    {
        unordered_set<uint64_t> loc_bases;
        vector<string> loc_fails;
        #pragma omp for schedule(dynamic, 1)
        for (size_t ti = 0; ti < tasks.size(); ti++) {
            ReverifyWorker wrk;
            wrk.w_pawns = w_pawns; wrk.b_pawns = b_pawns;
            wrk.wk = tasks[ti][0]; wrk.bk = tasks[ti][1]; wrk.chkp = tasks[ti][2];
            U occ0 = bit(wrk.wk) | bit(wrk.bk) | bit(wrk.chkp);
            U banW = occ0 | ~PAWNS_MASK | T.att[BP][wrk.bk];
            U banB = occ0 | ~PAWNS_MASK | T.att[WP][wrk.wk] | T.att[WP][wrk.chkp];
            U esc = T.att[WK][wrk.bk] & ~T.att[WK][wrk.wk];
            wrk.cover_esc(esc, w_pawns - 1, b_pawns, banW, banB, 0, 0);
            l_surv += wrk.surv; l_trig += wrk.trig; l_ok += wrk.ok; l_fail += wrk.fail;
            for (uint64_t c : wrk.bases) loc_bases.insert(c);
            for (auto &f : wrk.fails) if (loc_fails.size() < 20) loc_fails.push_back(f);
        }
        #pragma omp critical
        {
            for (uint64_t c : loc_bases) new_bases.insert(c);
            for (auto &f : loc_fails) if (fail_fens.size() < 20) fail_fens.push_back(f);
        }
    }
    tot_surv += l_surv; tot_trig += l_trig; tot_ok += l_ok; tot_fail += l_fail;
    cout << "  Split " << w_pawns << "v" << b_pawns
         << ": max_reach_surv=" << l_surv * 2 << " triggered_15=" << l_trig * 2
         << " reverified_ok=" << l_ok * 2 << " fail=" << l_fail * 2 << "\n" << flush;
}

int main() {
    double t0 = omp_get_wtime();
    cout << "=== Re-verifying ALL 2K+6P boards that could have touched any of the 58 all8p BaseSpecs ===\n";
    cout << "Threads=" << omp_get_max_threads() << "\n" << flush;

    unordered_set<uint64_t> new_bases;
    uint64_t tot_surv = 0, tot_trig = 0, tot_ok = 0, tot_fail = 0;
    vector<string> fail_fens;

    // Part 1: Re-scan only splits with remaining fails (`3v3`, `4v2`; `1v5/2v4/5v1` already 0 fails; `6v0` has exactly the 4 15-cap stacks!)
    for (auto [w, b] : vector<pair<int,int>>{{3,3},{4,2}}) {
        scan_split(w, b, new_bases, tot_surv, tot_trig, tot_ok, tot_fail, fail_fens);
    }

    // Part 2: Re-scan residuals with remaining fails (`3v3`, `4v2`, `5v1`; `1v5/2v4/6v0` already 0 fails!)
    cout << "\n--- Scanning residuals (3v3, 4v2, 5v1) for rescue-stage 15-budget hits ---\n" << flush;
    uint64_t res_tot = 0, res_trig = 0, res_ok = 0, res_fail = 0;
    for (string sp : {"3v3", "4v2", "5v1"}) {
        string fn = "residuals_6p_" + sp + ".txt";
        ifstream f(fn);
        if (!f) continue;
        struct Rec { int wk, bk, chkp; U wp_o, bp; string fen; };
        vector<Rec> recs;
        int wk, bk, chkp; U wp_o, bp; string rest;
        while (f >> wk >> bk >> chkp >> wp_o >> bp) {
            getline(f, rest);
            recs.push_back({wk, bk, chkp, wp_o, bp, rest});
        }
        uint64_t r_trig = 0, r_ok = 0, r_fail = 0;
        #pragma omp parallel reduction(+:r_trig,r_ok,r_fail)
        {
            unordered_set<uint64_t> loc_bases;
            vector<string> loc_fails;
            #pragma omp for schedule(dynamic, 256)
            for (size_t i = 0; i < recs.size(); i++) {
                auto &r = recs[i];
                if (is_dead_wall_rank7(r.wk, r.bp)) continue;
                if (!board_could_hit_15(r.wk, r.bk, r.chkp, r.wp_o, r.bp, true)) continue;
                r_trig++;
                BaseSpec bs; int mq = 0, mp = 0;
                if (resolve_with_valid_base(r.wk, r.bk, r.chkp, r.wp_o, r.bp, bs, mq, mp)) {
                    r_ok++;
                    loc_bases.insert(bs.code());
                } else {
                    r_fail++;
                    if (loc_fails.size() < 20) loc_fails.push_back("RES(" + sp + ") " + r.fen);
                }
            }
            #pragma omp critical
            {
                for (uint64_t c : loc_bases) new_bases.insert(c);
                for (auto &s : loc_fails) if (fail_fens.size() < 30) fail_fens.push_back(s);
            }
        }
        res_tot += recs.size(); res_trig += r_trig; res_ok += r_ok; res_fail += r_fail;
        cout << "  Residuals " << sp << ": total=" << recs.size() << " triggered_15=" << r_trig
             << " reverified_ok=" << r_ok << " fail=" << r_fail << "\n" << flush;
    }

    ofstream bf("bases_6p_reverified.txt");
    for (uint64_t c : new_bases) {
        BaseSpec bs = BaseSpec::from_code(c);
        bf << c << " " << (int)bs.hw << " " << (int)bs.hb << " " << (int)bs.offW << " " << (int)bs.offB
           << " " << (int)bs.extra_wp << " " << (int)bs.extra_bp << "\n";
    }
    double t1 = omp_get_wtime();
    cout << "\nDONE in " << fixed << setprecision(2) << (t1 - t0) << "s!\n";
    cout << "Pass-1 scan: max_reach_surv=" << tot_surv << " triggered=" << tot_trig
         << " ok=" << tot_ok << " fail=" << tot_fail << "\n";
    cout << "Residual scan: total=" << res_tot << " triggered=" << res_trig
         << " ok=" << res_ok << " fail=" << res_fail << "\n";
    cout << "Valid reverified BaseSpecs written to bases_6p_reverified.txt: " << new_bases.size() << "\n";
    for (auto &s : fail_fens) cout << "  FAIL: " << s << "\n";
    return (tot_fail + res_fail) ? 1 : 0;
}
