#include "planner.h"
#include <omp.h>
using namespace std;
using namespace ce;
using namespace pl;

// Include minimal exact 3-ply retractor to enumerate the exact 4P (or 5P) survivors!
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

struct SolverWorker {
    int wk, bk, chkp;
    uint64_t surv = 0, solved = 0, failed = 0;
    int max_quiet = 0;
    vector<string> fail_fens;

    inline void eval_board(U wp_other, U bp) {
        U wp_all = wp_other | bit(chkp);
        if (!origins_ok_mask(wp_all, 0) || !origins_ok_mask(bp, 1)) return;
        RetroPos rp; rp.t = 1; rp.ep = -1;
        rp.h[0] = WK; rp.s[0] = wk; rp.h[1] = BK; rp.s[1] = bk; rp.h[2] = WP; rp.s[2] = chkp;
        int idx = 3;
        U tmp = wp_other; while (tmp) { rp.h[idx] = WP; rp.s[idx] = pop_lsb(tmp); idx++; }
        tmp = bp; while (tmp) { rp.h[idx] = BP; rp.s[idx] = pop_lsb(tmp); idx++; }
        rp.n0 = idx;
        if (!rp.chain<true>(3)) return;
        surv++;

        BaseSpec bs;
        vector<Move> moves;
        int mq = 0;
        if (solve_mate(wk, bk, chkp, wp_other, bp, bs, moves, mq)) {
            solved++;
            if (mq > max_quiet) max_quiet = mq;
        } else {
            failed++;
            if (fail_fens.size() < 20) {
                Board bd; bd.clear();
                bd.put(wk, WK); bd.put(bk, BK);
                U t1 = wp_all; while (t1) bd.put(pop_lsb(t1), WP);
                U t2 = bp; while (t2) bd.put(pop_lsb(t2), BP);
                bd.stm = 1;
                fail_fens.push_back(bd.fen());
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

int main(int argc, char **argv) {
    int n = (argc > 1) ? atoi(argv[1]) : 4;
    cout << "Testing constructive solver + strict verifier on 2K + " << n << "P (threads=" << omp_get_max_threads() << ")\n";
    uint64_t g_surv = 0, g_sol = 0, g_fail = 0;
    int g_mq = 0;
    double t0 = omp_get_wtime();

    for (int w = 1; w <= n; w++) {
        int b = n - w;
        vector<array<int, 3>> tasks;
        for (int bk = 16; bk < 64; bk++) {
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
        double ts = omp_get_wtime();
        uint64_t surv = 0, sol = 0, fail = 0;
        int mq = 0;
        vector<string> fails;
        #pragma omp parallel
        {
            uint64_t ls = 0, lso = 0, lf = 0; int lmq = 0;
            vector<string> lff;
            #pragma omp for schedule(dynamic, 16)
            for (size_t i = 0; i < tasks.size(); i++) {
                SolverWorker sw; sw.wk = tasks[i][0]; sw.bk = tasks[i][1]; sw.chkp = tasks[i][2];
                U occ0 = bit(sw.wk) | bit(sw.bk) | bit(sw.chkp);
                U banW = occ0 | ~PAWNS_MASK | T.att[BP][sw.bk];
                U banB = occ0 | ~PAWNS_MASK | T.att[WP][sw.wk] | T.att[WP][sw.chkp];
                U esc = T.att[WK][sw.bk] & ~T.att[WK][sw.wk];
                sw.cover_esc(esc, w - 1, b, banW, banB, 0, 0);
                ls += sw.surv; lso += sw.solved; lf += sw.failed;
                if (sw.max_quiet > lmq) lmq = sw.max_quiet;
                for (auto &f : sw.fail_fens) if (lff.size() < 15) lff.push_back(f);
            }
            #pragma omp critical
            {
                surv += ls; sol += lso; fail += lf;
                if (lmq > mq) mq = lmq;
                for (auto &f : lff) if (fails.size() < 15) fails.push_back(f);
            }
        }
        double te = omp_get_wtime();
        cout << w << "v" << b << ": surv=" << surv * 2 << " solved=" << sol * 2
             << " failed=" << fail * 2 << " (" << fixed << setprecision(3) << (100.0 * sol / max<uint64_t>(1, surv))
             << "%) max_quiet=" << mq << " (" << setprecision(2) << (te - ts) << "s)\n";
        for (auto &f : fails) cout << "  FAIL: " << f << "\n";
        cout << flush;
        g_surv += surv; g_sol += sol; g_fail += fail;
        if (mq > g_mq) g_mq = mq;
    }
    double t1 = omp_get_wtime();
    cout << "TOTAL " << n << "P: surv=" << g_surv * 2 << " solved=" << g_sol * 2
         << " failed=" << g_fail * 2 << " (" << fixed << setprecision(4) << (100.0 * g_sol / max<uint64_t>(1, g_surv))
         << "%) max_quiet=" << g_mq << " (" << setprecision(2) << (t1 - t0) << "s)\n";
    return 0;
}
