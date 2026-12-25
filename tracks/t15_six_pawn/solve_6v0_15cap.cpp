#include "planner_fast.h"
using namespace std;
using namespace ce;
using namespace pl;

// Parse UCI string into Move
static Move parse_uci(const string &u) {
    int f1 = u[0] - 'a', r1 = u[1] - '1';
    int f2 = u[2] - 'a', r2 = u[3] - '1';
    uint8_t pr = 0;
    if (u.size() == 5) {
        char c = u[4];
        if (c == 'n') pr = 2; else if (c == 'b') pr = 3; else if (c == 'r') pr = 4; else if (c == 'q') pr = 5;
    }
    return {(uint8_t)(r1 * 8 + f1), (uint8_t)(r2 * 8 + f2), pr};
}

static inline U piece_mask(const Board &b, uint8_t p) {
    U m = 0;
    for (int s = 0; s < 64; s++) if (b.sq[s] == p) m |= bit(s);
    return m;
}

// Run Driver from a custom start board `base` (all 15 Black pieces alive, 6 White pawns on rank 2, 0 White officers)
// to reach any of the 4 extreme 15-capture 6v0 checkmates!
static bool solve_from_b15(
    const Board &base, const vector<Move> &prefix,
    int mate_wk, int mate_bk, U mate_wp, int a_sq, int chkp_sq,
    vector<Move> &out_full, int &out_mq
) {
    // TargetPre: 2-ply diagonal Knight capture `1... BN->chkp 2. a x chkp#`
    U wp_pre = (mate_wp ^ bit(chkp_sq)) | bit(a_sq);
    U occ = bit(mate_wk) | bit(mate_bk) | mate_wp;
    U n_froms = T.att[BN][chkp_sq] & ~occ & ~bit(a_sq) & ~T.att[WN][mate_wk];

    int w_sqs[8], w_hf[8], w_cnt = 0;
    int cW = assign_home_files(wp_pre, 0, w_sqs, w_hf, w_cnt);
    if (cW != 14) { cerr << "Unexpected cW=" << cW << "\n"; return false; }

    // Try each Knight landing source `nsq` and multiple strategies
    while (n_froms) {
        int nsq = pop_lsb(n_froms);
        TargetPre tp;
        tp.wk = mate_wk; tp.bk = mate_bk; tp.wp = wp_pre; tp.bp = 0;
        tp.extras[0] = {nsq, BN}; tp.n_extras = 1; tp.stm = 1;
        tp.tail[0] = {(uint8_t)nsq, (uint8_t)chkp_sq, 0};
        tp.tail[1] = {(uint8_t)a_sq, (uint8_t)chkp_sq, 0};
        tp.n_tail = 2;

        // Find Black Knight in `base` to reserve as extras[0]
        int res_init[3] = {-1, -1, -1};
        for (int s = 0; s < 64; s++) if (base.sq[s] == BN) { res_init[0] = s; break; }
        if (res_init[0] < 0) return false;

        U doomed_b = piece_mask(base, BP); // all 8 Black pawns are doomed fodder!

        for (int strat = 0; strat < 40; strat++) {
            Driver drv;
            drv.init(base, res_init, 1, 0ULL, doomed_b);
            drv.max_moves = 500;

            struct PawnState { int col, cur, tgt; };
            PawnState pawns[8];
            for (int i = 0; i < w_cnt; i++) pawns[i] = {0, 8 + w_hf[i], w_sqs[i]};

            mt19937 rng(0x9876543u + (uint32_t)strat * 2654435761u);
            bool move_bk_early = (strat & 1);
            bool move_wk_early = (strat & 2);

            bool ok = true;
            for (int iter = 0; iter < 80 && ok; iter++) {
                if (move_bk_early && drv.b.king_sq[1] != tp.bk) {
                    if (drv.b.sq[tp.bk] && ptyp(drv.b.sq[tp.bk]) != 1) drv.clear_blocker(tp.bk, 0, bit(tp.bk));
                    if (!drv.b.sq[tp.bk] && !drv.b.attacked_by(tp.bk, 0))
                        drv.route_piece(drv.b.king_sq[1], tp.bk, 0, 0, false, false);
                }
                if (move_wk_early && iter >= (int)((strat / 2) % 6) && drv.b.king_sq[0] != tp.wk) {
                    if (!drv.b.sq[tp.wk] && !drv.b.attacked_by(tp.wk, 1))
                        drv.route_piece(drv.b.king_sq[0], tp.wk, 0, 0, false, false);
                }

                // Collect unfinished pawns (defer pushing the rank-7 pawn onto rank 7 until bK is inside its corner if move_bk_early!)
                int unfinished = 0;
                int best_idx = -1, best_sc = -1e9;
                for (int i = 0; i < w_cnt; i++) {
                    if (pawns[i].cur == pawns[i].tgt) continue;
                    unfinished++;
                    int cf = pawns[i].cur & 7, cr = pawns[i].cur >> 3;
                    int tf = pawns[i].tgt & 7, tr = pawns[i].tgt >> 3;
                    int df = abs(tf - cf), dr = tr - cr;
                    int sc = (dr == df ? 1000 : 0) + tr * 50 + (int)(rng() % 80);
                    if (move_bk_early && drv.b.king_sq[1] != tp.bk && cr == 5 && tr == 6) sc -= 2000;
                    if (sc > best_sc) { best_sc = sc; best_idx = i; }
                }
                if (unfinished == 0) break;

                auto &ps = pawns[best_idx];
                int cf = ps.cur & 7, cr = ps.cur >> 3;
                int tf = ps.tgt & 7, tr = ps.tgt >> 3;
                int df = tf - cf;
                int nf = cf;
                if (df != 0) {
                    bool must_cap = (abs(df) == tr - cr);
                    if (must_cap || (rng() % 3 != 0)) nf = cf + (df > 0 ? 1 : -1);
                }
                int nxt = (cr + 1) * 8 + nf;
                U keep_pawns = 0;
                for (int i = 0; i < w_cnt; i++) keep_pawns |= bit(pawns[i].cur);
                U lock_p = keep_pawns & ~bit(ps.cur);
                if (drv.b.king_sq[1] == tp.bk && move_bk_early) lock_p |= bit(tp.bk);
                if (drv.b.king_sq[0] == tp.wk && move_wk_early) lock_p |= bit(tp.wk);

                if (nf == cf) {
                    if (!drv.pawn_step(ps.cur, nxt, 0, lock_p)) {
                        // Try diagonal instead if df != 0
                        if (df != 0) {
                            nf = cf + (df > 0 ? 1 : -1);
                            nxt = (cr + 1) * 8 + nf;
                            if (!drv.pawn_step(ps.cur, nxt, 0, lock_p)) { ok = false; break; }
                        } else { ok = false; break; }
                    }
                } else {
                    if (!drv.pawn_step(ps.cur, nxt, 0, lock_p)) {
                        if (abs(df) < tr - cr) {
                            nxt = (cr + 1) * 8 + cf;
                            if (!drv.pawn_step(ps.cur, nxt, 0, lock_p)) { ok = false; break; }
                        } else { ok = false; break; }
                    }
                }
                ps.cur = nxt;
            }
            if (!ok) continue;
            // Verify exact pawns and ONLY reserved Knight left!
            if (piece_mask(drv.b, WP) != tp.wp || piece_mask(drv.b, BP) != 0) continue;
            int rem_b = __builtin_popcountll(drv.b.occ_c[1]);
            if (rem_b != 2) continue; // BK + reserved BN only!

            if (!synchronize_final_pieces(drv, tp, true)) continue;
            for (int k = 0; k < tp.n_tail; k++) {
                if (!drv.play(tp.tail[k])) { ok = false; break; }
            }
            if (!ok) continue;

            // Concatenate prefix + continuation and verify 100% from standard starting position!
            vector<Move> full = prefix;
            for (int k = 0; k < drv.n_moves; k++) full.push_back(drv.moves[k]);

            Board chk; chk.set_start();
            SmallSeen seen; seen.clear(); seen.add(chk.key());
            int mq = 0;
            bool valid = true;
            for (size_t k = 0; k < full.size(); k++) {
                int pcr = chk.cr;
                if (!chk.try_move(full[k], true)) { valid = false; break; }
                if (chk.halfmove == 0 || chk.cr != pcr) seen.clear();
                if (chk.halfmove > mq) mq = chk.halfmove;
                bool is_last = (k + 1 == full.size());
                if (!is_last && chk.halfmove >= 150) { valid = false; break; }
                if (!is_last && seen.add(chk.key()) >= 5) { valid = false; break; }
            }
            if (!valid) continue;
            if (chk.king_sq[0] != mate_wk || chk.king_sq[1] != mate_bk || piece_mask(chk, WP) != mate_wp || piece_mask(chk, BP) != 0) continue;
            if (chk.occ_all != (bit(mate_wk) | bit(mate_bk) | mate_wp)) continue;
            if (!chk.is_checkmate()) continue;

            out_full = std::move(full);
            out_mq = mq;
            return true;
        }
    }
    return false;
}

int main() {
    // Prefix L: 1. g4 e5 ... -> wK on g3, WP on a2..f2, ALL 15 Black pieces alive, stm=0, hm=0!
    vector<string> pre_L_s = {
        "g2g4", "e7e5",
        "h2h4", "d8h4",
        "h1h3", "h4g4",
        "h3g3", "g4g3",
        "g1f3", "g3f3",
        "f1h3", "f3h3",
        "b1c3", "h3h4",
        "c3b1", "h4h5",
        "e1f1", "h5h4",
        "f1g2", "h4h5",
        "g2g3", "h5h1",
        "g3g4", "h1d1",
        "g4h3", "d1c1",
        "h3g3", "c1b1",
        "g3h3", "b1a1"
    };
    // Prefix R: 1. a4 e5 ... -> wK on a4, WP on c2..h2, ALL 15 Black pieces alive, stm=0, hm=0!
    vector<string> pre_R_s = {
        "a2a4", "e7e5",
        "b2b4", "d8h4",
        "c1a3", "h4b4",
        "b1c3", "b4a4",
        "c3b1", "a4a3",
        "a1a2", "a3a2",
        "b1c3", "a2a1",
        "c3b1", "a1b1",
        "d1a1", "b1a1",
        "e1d1", "a1a4",
        "d1c1", "a4a3",
        "c1b1", "a3a4",
        "b1b2", "a4a3",
        "b2a3", "a3a4",
        "a3a4", "a4a4" // placeholder, let's fix!
    };
    // Fix Prefix R cleanly: wK walks e1->d1->c1->b2->a3 while q sits on b4, then q eats f1, g1, h1!
    pre_R_s = {
        "a2a4", "e7e5",
        "b2b4", "d8h4",
        "c1a3", "h4b4",
        "b1c3", "b4a4",
        "c3b1", "a4a3",
        "a1a2", "a3a2",
        "b1c3", "a2a1",
        "c3b1", "a1b1",
        "g1f3", "b1b4",
        "d1b1", "b4a4",
        "b1b3", "a4b3",
        "f3g1", "b3a4",
        "e1d1", "a4b4",
        "d1c1", "b4c4",
        "c1b2", "c4d4",
        "b2b3", "d4e4",
        "b3c3", "e4a4",
        "c3d3", "a4a1",
        "d3e3", "a1f1",
        "g1h3", "f1a1",
        "h1b1", "a1b1",
        "h3f4", "b1a1",
        "e3d3", "a1a4",
        "d3c3", "a4f4"
    };

    auto apply_prefix = [](const vector<string> &us, Board &b, vector<Move> &mvs) -> bool {
        b.set_start(); mvs.clear();
        for (auto &u : us) {
            Move m = parse_uci(u);
            if (!b.try_move(m, true)) { cerr << "Prefix illegal move: " << u << " on " << b.fen() << "\n"; return false; }
            mvs.push_back(m);
        }
        // Check Black-first 4-ply twin on move 0!
        Move m0 = mvs[0];
        int f = m0.from & 7;
        Board bf; bf.set_start(); bf.stm = 1;
        Move twin[4] = {{62,45,0}, {(uint8_t)(8+f),(uint8_t)(16+f),0}, {45,62,0}, {(uint8_t)(16+f),(uint8_t)(24+f),0}};
        Board w1; w1.set_start(); w1.try_move(m0, true);
        for (int k = 0; k < 4; k++) if (!bf.try_move(twin[k], true)) return false;
        if (memcmp(bf.sq, w1.sq, 64) != 0 || bf.stm != w1.stm || bf.cr != w1.cr) return false;
        return true;
    };

    Board bL, bR; vector<Move> mvL, mvR;
    if (!apply_prefix(pre_L_s, bL, mvL)) return 1;
    if (!apply_prefix(pre_R_s, bR, mvR)) return 1;
    cout << "B15_L: " << bL.fen() << " (plies=" << mvL.size() << ")\n";
    cout << "B15_R: " << bR.fen() << " (plies=" << mvR.size() << ")\n";

    // The 4 L-half 6v0 15-capture extreme stacks (and their exact R-half mirrors!)
    struct Case { string name; bool is_R; int wk, bk, a_sq, chkp; vector<int> wp; };
    auto sq = [](const char *s) { return (s[1] - '1') * 8 + (s[0] - 'a'); };
    auto mir = [](int s) { return (s & ~7) | (7 - (s & 7)); };

    vector<vector<int>> l_pawns = {
        {sq("a2"), sq("a3"), sq("a4"), sq("b6"), sq("a7"), sq("b7")},
        {sq("a2"), sq("a3"), sq("a5"), sq("b6"), sq("a7"), sq("b7")},
        {sq("a2"), sq("a4"), sq("a5"), sq("b6"), sq("a7"), sq("b7")},
        {sq("a3"), sq("a4"), sq("a5"), sq("b6"), sq("a7"), sq("b7")},
    };

    ofstream outf("games_6v0_15cap.txt");
    int ok_cnt = 0;
    for (int side = 0; side < 2; side++) {
        for (int ci = 0; ci < 4; ci++) {
            int wk = side ? mir(sq("c6")) : sq("c6");
            int bk = side ? mir(sq("a8")) : sq("a8");
            int a_s = side ? mir(sq("a6")) : sq("a6");
            int chkp = side ? mir(sq("b7")) : sq("b7");
            U wp = 0;
            for (int p : l_pawns[ci]) wp |= bit(side ? mir(p) : p);
            Board tgt; tgt.clear(); tgt.put(wk, WK); tgt.put(bk, BK);
            { U t = wp; while (t) tgt.put(pop_lsb(t), WP); }
            tgt.stm = 1;

            vector<Move> full; int mq = 0;
            bool ok = solve_from_b15(side ? bR : bL, side ? mvR : mvL, wk, bk, wp, a_s, chkp, full, mq);
            cout << (side ? "R" : "L") << ci << " " << tgt.fen() << " -> " << (ok ? "SOLVED!" : "FAILED!")
                 << " plies=" << full.size() << " mq=" << mq << "\n";
            if (!ok) return 1;
            ok_cnt++;
            outf << tgt.fen() << " |";
            for (auto &m : full) outf << " " << m.uci();
            outf << "\n";
        }
    }
    cout << "ALL " << ok_cnt << "/8 extreme 15-capture 6v0 checkmates SOLVED & VERIFIED from standard start!\n";
    return 0;
}
