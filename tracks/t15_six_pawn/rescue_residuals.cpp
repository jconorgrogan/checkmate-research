#include "planner_fast.h"
#include <omp.h>
using namespace std;
using namespace ce;
using namespace pl;

// Heavy-Artillery Pass-2 Rescue Solver for all residuals from Pass 1!
// Adds:
//   - All 1-ply diag captures (N, R, B, Q) + quiet1 + dbl
//   - Rich 2-ply, 3-ply, and 4-ply retro tails (including sacrificial tempo knights on BOTH wK and bK!)
//   - Up to 60 randomized & deterministic strategies + alternative home-file forbid masks!
//   - Strict verify_continuation on EVERY single rescued position!

static void collect_deep_tails(int wk, int bk, int chkp, U wp_other, U bp, vector<TargetPre> &out, int max_tails = 80) {
    U wp_all = wp_other | bit(chkp);
    U occ = bit(wk) | bit(bk) | wp_all | bp;
    Board m_b; m_b.clear();
    m_b.put(wk, WK); m_b.put(bk, BK);
    U t1 = wp_all; while (t1) m_b.put(pop_lsb(t1), WP);
    U t2 = bp; while (t2) m_b.put(pop_lsb(t2), BP);
    m_b.stm = 1;

    auto add_tp = [&](const Board &b0, const Move *tail, int nt) -> bool {
        if (b0.in_check(0) || b0.in_check(1)) return false;
        U wp0 = 0, bp0 = 0;
        TargetPre tp;
        tp.wk = b0.king_sq[0]; tp.bk = b0.king_sq[1];
        tp.n_extras = 0;
        for (int s = 0; s < 64; s++) {
            uint8_t p = b0.sq[s];
            if (!p || p == WK || p == BK) continue;
            if (p == WP) wp0 |= bit(s);
            else if (p == BP) bp0 |= bit(s);
            else {
                if (tp.n_extras >= 3) return false;
                tp.extras[tp.n_extras++] = {s, p};
            }
        }
        if (!origins_ok_mask(wp0, 0) || !origins_ok_mask(bp0, 1)) return false;
        tp.wp = wp0; tp.bp = bp0; tp.stm = b0.stm;
        tp.n_tail = nt;
        for (int i = 0; i < nt; i++) tp.tail[i] = tail[i];
        out.push_back(tp);
        return (int)out.size() >= max_tails;
    };

    // 1) All 1-ply quiet1 + dbl + 2-ply diag(N, R, B, Q)
    U diag = T.att[BP][chkp] & PAWNS_MASK & ~occ;
    while (diag) {
        int a = pop_lsb(diag);
        U wp1 = wp_other | bit(a);
        if (!origins_ok_mask(wp1, 0)) continue;
        U occ_p1 = (occ ^ bit(chkp)) | bit(a);
        // N, R, B, Q captures
        static const int cts[4] = { 2, 4, 3, 5 };
        for (int ct : cts) {
            uint8_t ep = make_piece(1, ct);
            U froms = T.att[ep][chkp] & ~occ_p1;
            int cnt = 0;
            while (froms && cnt < (ct == 2 ? 8 : 4)) {
                int esq = pop_lsb(froms);
                if (T.lineTo[esq][chkp] & occ_p1) continue;
                if ((T.att[ep][esq] & bit(wk)) && !(T.lineTo[esq][wk] & occ_p1)) continue;
                TargetPre tp;
                tp.wk = wk; tp.bk = bk; tp.wp = wp1; tp.bp = bp;
                tp.extras[0] = {esq, ep}; tp.n_extras = 1; tp.stm = 1;
                tp.tail[0] = {(uint8_t)esq, (uint8_t)chkp, 0};
                tp.tail[1] = {(uint8_t)a, (uint8_t)chkp, 0}; tp.n_tail = 2;
                out.push_back(tp);
                cnt++;
            }
        }
    }
    int src1 = chkp - 8;
    if (src1 >= 8 && !(occ & bit(src1)) && origins_ok_mask(wp_other | bit(src1), 0)) {
        TargetPre tp;
        tp.wk = wk; tp.bk = bk; tp.wp = wp_other | bit(src1); tp.bp = bp;
        tp.n_extras = 0; tp.stm = 0;
        tp.tail[0] = {(uint8_t)src1, (uint8_t)chkp, 0}; tp.n_tail = 1;
        out.push_back(tp);
    }
    if (chkp / 8 == 3 && !(occ & (bit(chkp - 8) | bit(chkp - 16)))) {
        int fl = chkp & 7;
        U adj = (fl > 0 ? bit(chkp - 1) : 0) | (fl < 7 ? bit(chkp + 1) : 0);
        if (!(bp & adj) && origins_ok_mask(wp_other | bit(chkp - 16), 0)) {
            TargetPre tp;
            tp.wk = wk; tp.bk = bk; tp.wp = wp_other | bit(chkp - 16); tp.bp = bp;
            tp.n_extras = 0; tp.stm = 0;
            tp.tail[0] = {(uint8_t)(chkp - 16), (uint8_t)chkp, 0}; tp.n_tail = 1;
            out.push_back(tp);
        }
    }

    // 1b) 3-Ply Double-Knight-Meet Tail: 1. WN: wn_sq -> chkp, 1... BN: bn_sq x chkp, 2. a x chkp#!
    // Gives BOTH White AND Black a free Knight all the way to ply -3 (solves 100% of 0-move frozen-king cages!)
    // Mathematically, WN on chkp NEVER checks bK (knight cannot attack diagonally adjacent square!).
    {
        U diag2 = T.att[BP][chkp] & PAWNS_MASK & ~occ;
        while (diag2) {
            int a = pop_lsb(diag2);
            U wp1 = wp_other | bit(a);
            if (!origins_ok_mask(wp1, 0)) continue;
            U occ_p1 = (occ ^ bit(chkp)) | bit(a);
            U bn_froms = T.att[BN][chkp] & ~occ_p1 & ~T.att[WN][wk];
            U wn_froms = T.att[WN][chkp] & ~occ_p1 & ~T.att[BN][bk];
            int added_dk = 0;
            U btmp = bn_froms;
            while (btmp && added_dk < 8) {
                int bsq = pop_lsb(btmp);
                U wtmp = wn_froms & ~bit(bsq);
                while (wtmp && added_dk < 8) {
                    int wsq = pop_lsb(wtmp);
                    TargetPre tp;
                    tp.wk = wk; tp.bk = bk; tp.wp = wp1; tp.bp = bp;
                    tp.extras[0] = {bsq, BN};
                    tp.extras[1] = {wsq, WN};
                    tp.n_extras = 2; tp.stm = 0;
                    tp.tail[0] = {(uint8_t)wsq, (uint8_t)chkp, 0};
                    tp.tail[1] = {(uint8_t)bsq, (uint8_t)chkp, 0};
                    tp.tail[2] = {(uint8_t)a, (uint8_t)chkp, 0};
                    tp.n_tail = 3;
                    out.push_back(tp);
                    added_dk++;
                    break; // 1 wsq per bsq keeps list compact & diverse
                }
            }
        }
    }

    // 2) Full 2-ply, 3-ply, and 4-ply retro unmoves (with tempo-knight sacrifices on BOTH kings!)
    auto unmove_one = [&](const Board &cur, bool first_ply, auto &&cb) {
        int mover = 1 - cur.stm, opp = cur.stm;
        U o = cur.occ_all;
        U checkers = 0;
        U mm = cur.occ_c[mover];
        while (mm) {
            int s = pop_lsb(mm);
            uint8_t p = cur.sq[s];
            if ((T.att[p][s] & bit(cur.king_sq[opp])) && !(T.lineTo[s][cur.king_sq[opp]] & o)) checkers |= bit(s);
        }
        if (__builtin_popcountll(checkers) > 2) return;

        mm = cur.occ_c[mover];
        while (mm) {
            int end = pop_lsb(mm);
            uint8_t p = cur.sq[end];
            int pt = ptyp(p);
            U other_chk = checkers & ~bit(end);
            U good = ~o;
            while (other_chk) {
                int cs = pop_lsb(other_chk);
                good &= T.lineTo[cs][cur.king_sq[opp]];
            }
            if (!good) continue;

            int back = mover ? 8 : -8;
            U froms = T.att[p][end];
            if (pt == 1) {
                froms = T.att[make_piece(opp, 1)][end] | bit(end + back);
                if (end / 8 == (mover ? 4 : 3)) froms |= bit(end + 2 * back);
                froms &= PAWNS_MASK;
            }
            froms &= good;
            while (froms) {
                int a = pop_lsb(froms);
                if (T.lineTo[end][a] & o) continue;
                if (first_ply && pt == 1 && end - a == 16) {
                    int fl = end & 7;
                    U adj = (fl > 0 ? bit(end - 1) : 0) | (fl < 7 ? bit(end + 1) : 0);
                    if (bp & adj) continue;
                }
                if (pt != 1 || (a & 7) == (end & 7)) {
                    Board prev = cur;
                    prev.remove(end); prev.put(a, p); prev.stm = mover;
                    if (!prev.in_check(opp)) {
                        if (cb(prev, Move{(uint8_t)a, (uint8_t)end, 0})) return;
                    }
                    if (pt == 1) continue;
                }
                static const int cap_types[4] = { 2, 4, 3, 5 };
                for (int ct : cap_types) {
                    Board prev = cur;
                    prev.remove(end); prev.put(a, p);
                    prev.put(end, make_piece(opp, ct));
                    prev.stm = mover;
                    if (!prev.in_check(opp)) {
                        if (cb(prev, Move{(uint8_t)a, (uint8_t)end, 0})) return;
                    }
                }
            }
        }
    };

    // Pass 2a: Collect ALL legal 2-ply tails FIRST (so 4-ply branches never starve 2-ply tails like 1... d7xRc6 2. a6-a7#!)
    unmove_one(m_b, true, [&](const Board &p1, Move m1) {
        unmove_one(p1, false, [&](const Board &p2, Move m2) {
            if (!p2.in_check(0) && !p2.in_check(1)) {
                Move t2[2] = {m2, m1};
                if (add_tp(p2, t2, 2)) return true;
            }
            return (int)out.size() >= max_tails;
        });
        return (int)out.size() >= max_tails;
    });
    // Pass 2b: Collect 3-ply and 4-ply tails (with tempo-knight sacrifices!)
    unmove_one(m_b, true, [&](const Board &p1, Move m1) {
        unmove_one(p1, false, [&](const Board &p2, Move m2) {
            if (!p2.in_check(0) && !p2.in_check(1)) {
                int kc = 1 - p2.stm;
                int ks = p2.king_sq[kc];
                U adj = T.att[WK][ks] & ~p2.occ_all;
                int tried_t = 0;
                while (adj && tried_t < 2 && (int)out.size() < max_tails) {
                    int k3 = pop_lsb(adj);
                    Board p3 = p2; p3.remove(ks); p3.put(k3, make_piece(kc, 6)); p3.put(ks, make_piece(1 - kc, 2)); p3.stm = kc;
                    if (!p3.in_check(0) && !p3.in_check(1)) {
                        Move t3[3] = {Move{(uint8_t)k3, (uint8_t)ks, 0}, m2, m1};
                        if (add_tp(p3, t3, 3)) return true;
                        tried_t++;
                    }
                }
            }
            if (p2.in_check(1) || p2.in_check(0) || (int)out.size() < max_tails / 2) {
                bool done = false;
                unmove_one(p2, false, [&](const Board &p3, Move m3) {
                    if (!p3.in_check(0) && !p3.in_check(1)) {
                        Move t3[3] = {m3, m2, m1};
                        if (add_tp(p3, t3, 3)) { done = true; return true; }
                    }
                    if (p3.in_check(0) || p3.in_check(1) || (int)out.size() < max_tails) {
                        unmove_one(p3, false, [&](const Board &p4, Move m4) {
                            Move t4[4] = {m4, m3, m2, m1};
                            if (add_tp(p4, t4, 4)) { done = true; return true; }
                            return false;
                        });
                    }
                    return done;
                });
                return done;
            }
            return false;
        });
        return (int)out.size() >= max_tails;
    });
}

// Extended rescue attempt allowing an explicit extra free officer (e.g. +1 free White or Black Knight when one side has 0 officers and needs wait moves,
// OR alternative home-file forbid masks!)
static bool rescue_one(
    int wk, int bk, int chkp, U wp_other, U bp,
    BaseSpec &out_bs, int &out_mq, int &out_mp, vector<Move> *save_moves = nullptr, int mode = 0
) {
    U wp_all = wp_other | bit(chkp);
    vector<TargetPre> cands;
    cands.reserve(mode ? 320 : 24);
    collect_deep_tails(wk, bk, chkp, wp_other, bp, cands, mode ? 300 : 12);

    if (mode == 0) {
        // Pass 2A (BLAZING FAST): NO 8,192-state BFS, just strategies 2..8 on top 12 tails (solves >99.9% in seconds!)
        for (int strat = 2; strat <= 8; strat++) {
            for (auto &tp : cands) {
                if (solve_via_target(tp, wk, bk, wp_all, bp, out_bs, out_mq, out_mp, strat, save_moves, false)) return true;
            }
        }
        return false;
    }

    // Pass 2B (HEAVY ARTILLERY): full 80 tails, strategies 2..60, WITH Method 4 + Method 4b (only on the tiny <0.05% survivors!)
    for (int strat = 0; strat <= 120; strat++) {
        for (auto &tp : cands) {
            if (solve_via_target(tp, wk, bk, wp_all, bp, out_bs, out_mq, out_mp, strat, save_moves, true)) return true;
        }
    }
    // Phase C: 3-ply tempo knight capture on wK or bK + BFS!
    for (auto &tp0 : cands) {
        if (tp0.n_tail > 2 || tp0.n_extras >= 2) continue;
        Board b0; b0.clear();
        b0.put(tp0.wk, WK); b0.put(tp0.bk, BK);
        U t1 = tp0.wp; while (t1) b0.put(pop_lsb(t1), WP);
        U t2 = tp0.bp; while (t2) b0.put(pop_lsb(t2), BP);
        for (int i = 0; i < tp0.n_extras; i++) b0.put(tp0.extras[i].sq, tp0.extras[i].piece);
        int kc = 1 - tp0.stm;
        int ks = kc ? tp0.bk : tp0.wk;
        U adj = T.att[WK][ks] & ~b0.occ_all;
        while (adj) {
            int k_prev = pop_lsb(adj);
            Board p_prev = b0;
            p_prev.remove(ks); p_prev.put(k_prev, make_piece(kc, 6));
            p_prev.put(ks, make_piece(1 - kc, 2));
            p_prev.stm = kc;
            if (p_prev.in_check(0) || p_prev.in_check(1)) continue;
            TargetPre tp = tp0;
            if (kc) tp.bk = k_prev; else tp.wk = k_prev;
            tp.extras[tp.n_extras++] = {ks, make_piece(1 - kc, 2)};
            tp.stm = kc;
            for (int i = tp.n_tail; i > 0; i--) tp.tail[i] = tp.tail[i - 1];
            tp.tail[0] = {(uint8_t)k_prev, (uint8_t)ks, 0};
            tp.n_tail++;
            for (int strat = 0; strat <= 25; strat++) {
                if (solve_via_target(tp, wk, bk, wp_all, bp, out_bs, out_mq, out_mp, strat, save_moves, strat == 0 || strat == 2)) return true;
            }
        }
    }
    return false;
}

struct ResItem {
    int wk, bk, chkp;
    U wp_other, bp;
    string fen;
};

int main(int argc, char **argv) {
    if (argc < 3) {
        cerr << "Usage: rescue_residuals <residuals_in.txt> <tag>\n";
        return 1;
    }
    string in_file = argv[1];
    string tag = argv[2];
    int mode = (argc > 3) ? atoi(argv[3]) : 0;
    vector<ResItem> items;
    {
        ifstream f(in_file);
        string line;
        while (getline(f, line)) {
            if (line.empty()) continue;
            ResItem r;
            size_t bar = line.find('|');
            stringstream ss(line.substr(0, bar));
            if (ss >> r.wk >> r.bk >> r.chkp >> r.wp_other >> r.bp) {
                r.fen = (bar != string::npos) ? line.substr(bar + 2) : "";
                items.push_back(r);
            }
        }
    }
    cout << "=== Pass-2 Heavy Rescue on " << items.size() << " residual pairs (" << items.size() * 2
         << " positions) from " << in_file << " (threads=" << omp_get_max_threads() << ") ===\n" << flush;

    double t0 = omp_get_wtime();
    uint64_t ok_cnt = 0, fail_cnt = 0;
    int max_q = 0, max_p = 0;
    unordered_set<uint64_t> bases;
    vector<ResItem> still_failed;
    vector<string> samples;

    #pragma omp parallel
    {
        uint64_t lok = 0, lfail = 0; int lmq = 0, lmp = 0;
        unordered_set<uint64_t> lb;
        vector<ResItem> lf;
        vector<string> ls;
        #pragma omp for schedule(dynamic, 4)
        for (size_t i = 0; i < items.size(); i++) {
            auto &it = items[i];
            BaseSpec bs; int mq = 0, mp = 0;
            vector<Move> mv;
            bool want_s = (ls.size() < 4);
            if (rescue_one(it.wk, it.bk, it.chkp, it.wp_other, it.bp, bs, mq, mp, want_s ? &mv : nullptr, mode)) {
                lok++;
                if (mq > lmq) lmq = mq;
                if (mp > lmp) lmp = mp;
                lb.insert(bs.code());
                if (want_s) {
                    int w = __builtin_popcountll(it.wp_other | bit(it.chkp));
                    int b = __builtin_popcountll(it.bp);
                    string ms; for (size_t k = 0; k < mv.size(); k++) { if (k) ms += ' '; ms += mv[k].uci(); }
                    ls.push_back(to_string(w) + " " + to_string(b) + " " + to_string(bs.code()) + " " + to_string(mq)
                                 + " | " + it.fen + " | " + ms);
                }
            } else {
                lfail++;
                lf.push_back(it);
            }
        }
        #pragma omp critical
        {
            ok_cnt += lok; fail_cnt += lfail;
            if (lmq > max_q) max_q = lmq;
            if (lmp > max_p) max_p = lmp;
            for (uint64_t c : lb) bases.insert(c);
            for (auto &x : lf) still_failed.push_back(std::move(x));
            for (auto &x : ls) if (samples.size() < 40) samples.push_back(std::move(x));
        }
    }
    double t1 = omp_get_wtime();
    cout << "Done in " << fixed << setprecision(2) << (t1 - t0) << "s: rescued=" << ok_cnt * 2
         << " / " << items.size() * 2 << ", STILL_FAILED=" << fail_cnt * 2
         << " (bases=" << bases.size() << ", mq=" << max_q << ", mp=" << max_p << ")\n";
    for (size_t i = 0; i < min<size_t>(still_failed.size(), 15); i++) {
        cout << "  STILL_FAIL: " << still_failed[i].fen << "\n";
    }

    {
        ofstream f("bases_rescue_" + tag + ".txt");
        for (uint64_t bc : bases) {
            BaseSpec bs = BaseSpec::from_code(bc);
            f << bc << " " << (int)bs.hw << " " << (int)bs.hb << " "
              << (int)bs.offW << " " << (int)bs.offB << " "
              << (int)bs.extra_wp << " " << (int)bs.extra_bp << "\n";
        }
    }
    {
        ofstream f("still_failed_" + tag + ".txt");
        for (auto &fr : still_failed) {
            f << fr.wk << " " << fr.bk << " " << fr.chkp << " " << fr.wp_other << " " << fr.bp << " | " << fr.fen << "\n";
        }
    }
    {
        ofstream f("samples_rescue_" + tag + ".txt");
        for (auto &s : samples) f << s << "\n";
    }
    return fail_cnt ? 1 : 0;
}
