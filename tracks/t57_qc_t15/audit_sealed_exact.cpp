#include "/Users/computer/checkmate-work/tracks/t20_cleanroom_qc/clean_chess.hpp"
#include "/Users/computer/checkmate-work/tracks/t15_six_pawn/planner_fast.h"
#include <omp.h>

#include <atomic>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <mutex>
#include <set>
#include <sstream>
#include <string>
#include <unordered_map>
#include <unordered_set>
#include <vector>

namespace cc = clean_chess;

static inline cc::Move to_cc_move(ce::Move m) noexcept {
    cc::PieceType pr = cc::NONE;
    if (m.promo == 2) pr = cc::KNIGHT;
    else if (m.promo == 3) pr = cc::BISHOP;
    else if (m.promo == 4) pr = cc::ROOK;
    else if (m.promo == 5) pr = cc::QUEEN;
    return cc::Move(m.from, m.to, pr);
}

static cc::Position ce_to_cc(const ce::Board& cb) {
    cc::Position p = cc::Position::empty();
    for (int s = 0; s < 64; ++s) {
        uint8_t pc = cb.sq[s];
        if (!pc) continue;
        cc::Color c = ce::pcol(pc) ? cc::BLACK : cc::WHITE;
        cc::PieceType pt = static_cast<cc::PieceType>(ce::ptyp(pc));
        p.put_piece(s, c, pt);
    }
    p.turn = cb.stm ? cc::BLACK : cc::WHITE;
    uint8_t cr = cc::CR_NONE;
    if (cb.cr & 2) cr |= cc::CR_WK;
    if (cb.cr & 1) cr |= cc::CR_WQ;
    if (cb.cr & 8) cr |= cc::CR_BK;
    if (cb.cr & 4) cr |= cc::CR_BQ;
    p.castling = cr;
    p.ep_square = static_cast<int8_t>(cb.ep < 0 ? cc::NO_SQ : cb.ep);
    p.halfmove_clock = static_cast<uint16_t>(cb.halfmove);
    return p;
}

static bool verify_cont_clean(
    const pl::BaseSpec& bs,
    const std::vector<ce::Move>& moves,
    int target_wk, int target_bk, ce::U target_wp, ce::U target_bp,
    uint16_t& out_max_hm
) {
    cc::Position base_p = ce_to_cc(pl::make_base_board(bs));
    cc::Game g(base_p);
    for (size_t i = 0; i < moves.size(); ++i) {
        cc::Move m = to_cc_move(moves[i]);
        if (!g.pos.is_legal(m)) return false;
        g.push(m);
        if (i + 1 < moves.size()) {
            if (g.is_automatic_game_over()) return false;
        } else {
            if (!g.pos.is_checkmate() || g.pos.turn != cc::BLACK) return false;
        }
    }
    if (g.pos.king_square(cc::WHITE) != target_wk || g.pos.king_square(cc::BLACK) != target_bk) return false;
    if (g.pos.pieces(cc::WHITE, cc::PAWN) != target_wp || g.pos.pieces(cc::BLACK, cc::PAWN) != target_bp) return false;
    if (g.pos.occ_all != (cc::bb_sq(target_wk) | cc::bb_sq(target_bk) | target_wp | target_bp)) return false;
    out_max_hm = g.max_clock_seen;
    return true;
}

// Exact 3-ply retro check
struct RetroPos {
    int t = 1, n0 = 0, ep = -1;
    int h[18], s[18];
    inline ce::U occ() const { ce::U o = 0; for (int j = 0; j < n0; j++) o |= ce::bit(s[j]); return o; }
    inline bool chk(int side) const {
        ce::U o = occ();
        for (int j = 0; j < n0; j++)
            if (ce::pcol(h[j]) != side && (ce::T.att[h[j]][s[j]] & ce::bit(s[side])) && !(ce::T.lineTo[s[j]][s[side]] & o)) return true;
        return false;
    }
    inline bool origins_ok() const {
        ce::U wp = 0, bp = 0;
        for (int j = 2; j < n0; j++) { if (h[j] == ce::WP) wp |= ce::bit(s[j]); else if (h[j] == ce::BP) bp |= ce::bit(s[j]); }
        return pl::origins_ok_mask(wp, 0) && pl::origins_ok_mask(bp, 1);
    }
    template <bool FirstPly, class Visitor>
    bool reverse(Visitor visit) const {
        ce::U o = occ(); int mover = 1 - t;
        if (ep != -1) {
            int j = ep; RetroPos f = *this; f.s[j] += mover ? 16 : -16; f.ep = -1; f.t = mover;
            return !f.chk(t) && f.origins_ok() && visit(f);
        }
        int tag = 0;
        for (int i = 2; i < n0; i++)
            if (ce::pcol(h[i]) == mover && (ce::T.att[h[i]][s[i]] & ce::bit(s[t])) && !(ce::T.lineTo[s[i]][s[t]] & o)) tag |= (1 << i);
        ce::U opp_pawns = 0;
        if constexpr (FirstPly) for (int i = 2; i < n0; i++) if (h[i] == ce::BP) opp_pawns |= ce::bit(s[i]);
        for (int j = 0; j < n0; j++) if (ce::pcol(h[j]) == mover) {
            ce::U good = ~o;
            for (unsigned bits = tag & ~(1 << j); bits; bits &= bits - 1)
                good &= ce::T.lineTo[s[__builtin_ctz(bits)]][s[t]];
            if (!good && !(ce::ptyp(h[j]) == 1 && s[j] / 8 == (mover ? 2 : 5))) continue;
            int end = s[j], piece = h[j];
            for (int pm = 0; pm <= (ce::ptyp(piece) != 6 && ce::ptyp(piece) != 1 && end / 8 == (mover ? 0 : 7)); pm++) {
                int z = pm ? ce::make_piece(mover, 1) : piece;
                int back = mover ? 8 : -8;
                ce::U from = ce::T.att[z][end];
                if (ce::ptyp(z) == 1) {
                    from = ce::T.att[ce::make_piece(t, 1)][end] | ce::bit(end + back);
                    if (end / 8 == (mover ? 4 : 3)) from |= ce::bit(end + 2 * back);
                    from &= pl::PAWNS_MASK;
                }
                from &= ~o;
                if (!(ce::ptyp(piece) == 1 && end / 8 == (mover ? 2 : 5))) from &= good;
                while (from) {
                    int a = ce::pop_lsb(from); if (ce::T.lineTo[end][a] & o) continue;
                    if constexpr (FirstPly) {
                        if (z == ce::WP && end - a == 16) {
                            int fl = end & 7;
                            ce::U adj = (fl > 0 ? ce::bit(end - 1) : 0) | (fl < 7 ? ce::bit(end + 1) : 0);
                            if (opp_pawns & adj) continue;
                        }
                    }
                    RetroPos f = *this; f.t = mover; f.s[j] = a; f.h[j] = z;
                    if (ce::ptyp(z) != 1 || a % 8 == end % 8) {
                        if (!f.chk(t) && f.origins_ok() && visit(f)) return true;
                        if (ce::ptyp(z) == 1) continue;
                    }
                    f.s[n0] = end; f.n0 = n0 + 1;
                    static const int takes[5] = { 2, 4, 3, 5, 1 };
                    for (int take : takes) {
                        if (take == 1 && !(ce::bit(end) & pl::PAWNS_MASK)) continue;
                        f.h[n0] = ce::make_piece(t, take);
                        if (f.chk(t)) break;
                        if (f.origins_ok() && visit(f)) return true;
                    }
                    if (ce::ptyp(z) == 1 && end / 8 == (mover ? 2 : 5) && !(o & (ce::bit(end + back) | ce::bit(end - back)))) {
                        f.s[n0] = end + back; f.h[n0] = ce::make_piece(t, 1); f.ep = n0;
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

static inline bool is_dead_wall_rank7(int wk, ce::U bp) {
    if ((wk >> 3) < 6) return false;
    ce::U bp7 = bp & 0x00FF000000000000ULL;
    ce::U r6_att = ((bp7 & ~0x0101010101010101ULL) >> 9) | ((bp7 & ~0x8080808080808080ULL) >> 7);
    return (r6_att & 0x0000FF0000000000ULL) == 0x0000FF0000000000ULL;
}

// Exact copy of rescue_residuals.cpp's collect_deep_tails (so we miss ZERO 3-ply/4-ply rescue tails!)
static void collect_deep_tails(int wk, int bk, int chkp, ce::U wp_other, ce::U bp, std::vector<pl::TargetPre> &out, int max_tails = 120) {
    using namespace ce;
    using namespace pl;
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

    U diag = T.att[BP][chkp] & PAWNS_MASK & ~occ;
    while (diag) {
        int a = pop_lsb(diag);
        U wp1 = wp_other | bit(a);
        if (!origins_ok_mask(wp1, 0)) continue;
        U occ_p1 = (occ ^ bit(chkp)) | bit(a);
        static const int cts[4] = { 2, 4, 3, 5 };
        for (int ct : cts) {
            uint8_t ep = make_piece(1, ct);
            U froms = T.att[ep][chkp] & ~occ_p1;
            int cnt = 0;
            while (froms && cnt < (ct == 2 ? 8 : 4)) {
                int esq = pop_lsb(froms);
                if (T.lineTo[esq][chkp] & occ_p1) continue;
                if ((T.att[ep][esq] & bit(wk)) && !(T.lineTo[esq][wk] & occ_p1)) continue;
                TargetPre tp; tp.wk = wk; tp.bk = bk; tp.wp = wp1; tp.bp = bp;
                tp.extras[0] = {esq, ep}; tp.n_extras = 1; tp.stm = 1;
                tp.tail[0] = {(uint8_t)esq, (uint8_t)chkp, 0};
                tp.tail[1] = {(uint8_t)a, (uint8_t)chkp, 0}; tp.n_tail = 2;
                out.push_back(tp); cnt++;
            }
        }
    }
    int src1 = chkp - 8;
    if (src1 >= 8 && !(occ & bit(src1)) && origins_ok_mask(wp_other | bit(src1), 0)) {
        TargetPre tp; tp.wk = wk; tp.bk = bk; tp.wp = wp_other | bit(src1); tp.bp = bp; tp.n_extras = 0; tp.stm = 0;
        tp.tail[0] = {(uint8_t)src1, (uint8_t)chkp, 0}; tp.n_tail = 1;
        out.push_back(tp);
    }
    if (chkp / 8 == 3 && !(occ & (bit(chkp - 8) | bit(chkp - 16)))) {
        int fl = chkp & 7;
        U adj = (fl > 0 ? bit(chkp - 1) : 0) | (fl < 7 ? bit(chkp + 1) : 0);
        if (!(bp & adj) && origins_ok_mask(wp_other | bit(chkp - 16), 0)) {
            TargetPre tp; tp.wk = wk; tp.bk = bk; tp.wp = wp_other | bit(chkp - 16); tp.bp = bp; tp.n_extras = 0; tp.stm = 0;
            tp.tail[0] = {(uint8_t)(chkp - 16), (uint8_t)chkp, 0}; tp.n_tail = 1;
            out.push_back(tp);
        }
    }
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
                    TargetPre tp; tp.wk = wk; tp.bk = bk; tp.wp = wp1; tp.bp = bp;
                    tp.extras[0] = {bsq, BN}; tp.extras[1] = {wsq, WN}; tp.n_extras = 2; tp.stm = 0;
                    tp.tail[0] = {(uint8_t)wsq, (uint8_t)chkp, 0};
                    tp.tail[1] = {(uint8_t)bsq, (uint8_t)chkp, 0};
                    tp.tail[2] = {(uint8_t)a, (uint8_t)chkp, 0}; tp.n_tail = 3;
                    out.push_back(tp); added_dk++; break;
                }
            }
        }
    }
    auto unmove_one = [&](const Board &cur, bool first_ply, auto &&cb) {
        int mover = 1 - cur.stm, opp = cur.stm;
        U o = cur.occ_all;
        U checkers = 0;
        U mm = cur.occ_c[mover];
        while (mm) {
            int s = pop_lsb(mm); uint8_t p = cur.sq[s];
            if ((T.att[p][s] & bit(cur.king_sq[opp])) && !(T.lineTo[s][cur.king_sq[opp]] & o)) checkers |= bit(s);
        }
        if (__builtin_popcountll(checkers) > 2) return;
        mm = cur.occ_c[mover];
        while (mm) {
            int end = pop_lsb(mm); uint8_t p = cur.sq[end]; int pt = ptyp(p);
            U other_chk = checkers & ~bit(end); U good = ~o;
            while (other_chk) good &= T.lineTo[pop_lsb(other_chk)][cur.king_sq[opp]];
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
                    Board prev = cur; prev.remove(end); prev.put(a, p); prev.stm = mover;
                    if (!prev.in_check(opp) && cb(prev, Move{(uint8_t)a, (uint8_t)end, 0})) return;
                    if (pt == 1) continue;
                }
                static const int cap_types[4] = { 2, 4, 3, 5 };
                for (int ct : cap_types) {
                    Board prev = cur; prev.remove(end); prev.put(a, p);
                    prev.put(end, make_piece(opp, ct)); prev.stm = mover;
                    if (!prev.in_check(opp) && cb(prev, Move{(uint8_t)a, (uint8_t)end, 0})) return;
                }
            }
        }
    };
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
    unmove_one(m_b, true, [&](const Board &p1, Move m1) {
        unmove_one(p1, false, [&](const Board &p2, Move m2) {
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

// Exact sound check: could OLD (pre-is_valid_base) solve_via_target on `tp` have emitted need_B >= 15 - b_cnt OR need_W >= 15 - w_cnt?
static bool old_tp_could_hit_15_sound(const pl::TargetPre &tp, bool allow_disj) {
    int w_sqs[8], w_hf[8], w_cnt = 0;
    int b_sqs[8], b_hf[8], b_cnt = 0;
    int cW0 = pl::assign_home_files(tp.wp, 0, w_sqs, w_hf, w_cnt);
    int cB0 = pl::assign_home_files(tp.bp, 1, b_sqs, b_hf, b_cnt);
    if (cW0 >= 99 || cB0 >= 99) return false;
    int exW = 0, exB = 0;
    for (int i = 0; i < tp.n_extras; i++) {
        if (ce::pcol(tp.extras[i].piece)) exB++; else exW++;
    }
    if (cW0 + exB >= 15 - b_cnt || cB0 + exW >= 15 - w_cnt) return true;

    unsigned pass_files = 0, all_w_files = 0, all_b_files = 0;
    for (int i = 0; i < w_cnt; i++) all_w_files |= (1u << w_hf[i]) | (1u << (w_sqs[i] & 7));
    for (int j = 0; j < b_cnt; j++) all_b_files |= (1u << b_hf[j]) | (1u << (b_sqs[j] & 7));
    for (int i = 0; i < w_cnt; i++)
        for (int j = 0; j < b_cnt; j++)
            if (w_hf[i] == b_hf[j] && (w_sqs[i] >> 3) >= (b_sqs[j] >> 3))
                pass_files |= (1u << w_hf[i]);

    // In old planner_fast.h (before 15->14 cap), cW_disj / cB_disj / cW2 / cB2 were accepted up to `15 - opp_cnt`!
    // Check BOTH `<= 15 - opp_cnt` (pre-cap!) AND `c + ex >= 15 - opp_cnt`!
    if (pass_files || allow_disj) {
        int tmp[8];
        int cWd = pl::assign_home_files(tp.wp, 0, w_sqs, tmp, w_cnt, all_b_files);
        if (cWd < 99 && cWd <= 15 - b_cnt && cWd + exB >= 15 - b_cnt) return true;
        int cBd = pl::assign_home_files(tp.bp, 1, b_sqs, tmp, b_cnt, all_w_files);
        if (cBd < 99 && cBd <= 15 - w_cnt && cBd + exW >= 15 - w_cnt) return true;
        if (pass_files) {
            int cW2 = pl::assign_home_files(tp.wp, 0, w_sqs, tmp, w_cnt, pass_files);
            if (cW2 < 99 && cW2 <= 15 - b_cnt && cW2 + exB >= 15 - b_cnt) return true;
            int cB2 = pl::assign_home_files(tp.bp, 1, b_sqs, tmp, b_cnt, pass_files);
            if (cB2 < 99 && cB2 <= 15 - w_cnt && cB2 + exW >= 15 - w_cnt) return true;
        }
    }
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

static bool board_could_hit_15_full(int wk, int bk, int chkp, ce::U wp_o, ce::U bp, bool is_rescue) {
    ce::U wp_all = wp_o | ce::bit(chkp);
    int w_cnt = __builtin_popcountll(wp_all), b_cnt = __builtin_popcountll(bp);
    int max_rw = 0, max_rb = 0;
    { ce::U t = wp_all; while (t) max_rw += (ce::pop_lsb(t) >> 3) - 1; }
    { ce::U t = bp;     while (t) max_rb += 6 - (ce::pop_lsb(t) >> 3); }
    if (max_rw < 13 - b_cnt && max_rb < 13 - w_cnt) return false;

    ce::U occ = ce::bit(wk) | ce::bit(bk) | wp_all | bp;
    int src1 = chkp - 8;
    if (src1 >= 8 && !(occ & ce::bit(src1)) && pl::origins_ok_mask(wp_o | ce::bit(src1), 0)) {
        pl::TargetPre tp; tp.wk = wk; tp.bk = bk; tp.wp = wp_o | ce::bit(src1); tp.bp = bp; tp.n_extras = 0; tp.stm = 0;
        if (old_tp_could_hit_15_sound(tp, true)) return true;
    }
    if (chkp / 8 == 3 && !(occ & (ce::bit(chkp - 8) | ce::bit(chkp - 16))) && pl::origins_ok_mask(wp_o | ce::bit(chkp - 16), 0)) {
        pl::TargetPre tp; tp.wk = wk; tp.bk = bk; tp.wp = wp_o | ce::bit(chkp - 16); tp.bp = bp; tp.n_extras = 0; tp.stm = 0;
        if (old_tp_could_hit_15_sound(tp, true)) return true;
    }
    ce::U diag = ce::T.att[ce::BP][chkp] & pl::PAWNS_MASK & ~occ;
    while (diag) {
        int a = ce::pop_lsb(diag);
        ce::U wp1 = wp_o | ce::bit(a);
        if (!pl::origins_ok_mask(wp1, 0)) continue;
        pl::TargetPre tp; tp.wk = wk; tp.bk = bk; tp.wp = wp1; tp.bp = bp; tp.n_extras = 1; tp.extras[0] = {0, ce::BN}; tp.stm = 1;
        if (old_tp_could_hit_15_sound(tp, true)) return true;
        if (is_rescue) {
            // Double-Knight-Meet has exW=1, exB=1!
            tp.n_extras = 2; tp.extras[1] = {0, ce::WN};
            if (old_tp_could_hit_15_sound(tp, true)) return true;
        }
    }
    std::vector<pl::TargetPre> cands;
    if (is_rescue) collect_deep_tails(wk, bk, chkp, wp_o, bp, cands, 120);
    else pl::collect_retro_tails(wk, bk, chkp, wp_o, bp, cands, 24);
    for (const auto& tp : cands) {
        if (old_tp_could_hit_15_sound(tp, true)) return true;
        // Phase C tempo knight on rescue adds +1 extra (either W or B) when n_tail <= 2 && n_extras < 2
        if (is_rescue && tp.n_tail <= 2 && tp.n_extras < 2) {
            pl::TargetPre tp2 = tp;
            tp2.extras[tp2.n_extras++] = {0, ce::make_piece(tp.stm, 2)};
            if (old_tp_could_hit_15_sound(tp2, true)) return true;
        }
    }
    return false;
}

static bool resolve_prefer_book(
    int wk, int bk, int chkp, ce::U wp_o, ce::U bp,
    const std::unordered_set<uint64_t>& valid_book,
    pl::BaseSpec& out_bs, std::vector<ce::Move>& out_mv, bool& in_book
) {
    int mq = 0, mp = 0;
    ce::U wp_all = wp_o | ce::bit(chkp);
    pl::BaseSpec fb_bs; std::vector<ce::Move> fb_mv; bool has_fb = false;
    auto accept = [&](const pl::BaseSpec& bs, const std::vector<ce::Move>& mv) -> bool {
        if (!pl::is_valid_base(bs)) return false;
        if (valid_book.count(bs.code())) { out_bs = bs; out_mv = mv; in_book = true; return true; }
        if (!has_fb) { fb_bs = bs; fb_mv = mv; has_fb = true; }
        return false;
    };
    { pl::BaseSpec bs; std::vector<ce::Move> mv; if (pl::solve_mate_fast(wk, bk, chkp, wp_o, bp, bs, mq, mp, &mv) && accept(bs, mv)) return true; }
    { pl::BaseSpec bs; std::vector<ce::Move> mv; if (pl::solve_mate_full(wk, bk, chkp, wp_o, bp, bs, mq, mp, &mv, 14, 24) && accept(bs, mv)) return true; }

    std::vector<pl::TargetPre> cands;
    collect_deep_tails(wk, bk, chkp, wp_o, bp, cands, 120);
    for (int st = 0; st < 40; ++st) {
        for (auto& tp : cands) {
            pl::BaseSpec bs; std::vector<ce::Move> mv;
            if (pl::solve_via_target(tp, wk, bk, wp_all, bp, bs, mq, mp, st, &mv, true) && accept(bs, mv)) return true;
        }
    }
    if (has_fb) { out_bs = fb_bs; out_mv = std::move(fb_mv); in_book = false; return true; }
    return false;
}

int main() {
    omp_set_num_threads(4);
    const std::string t15_dir = "/Users/computer/checkmate-work/tracks/t15_six_pawn";
    std::cout << "=== SA-57 Complete ALL-6-SPLITS (Pass 1 + Pass 2 Deep-Tails) Sealed/all8p Re-Audit ===\n" << std::flush;

    std::unordered_set<uint64_t> valid_book;
    {
        std::ifstream f(t15_dir + "/bases_6p_all_valid.txt");
        uint64_t c; int a1, a2, a3, a4, a5, a6;
        while (f >> c >> a1 >> a2 >> a3 >> a4 >> a5 >> a6) valid_book.insert(c);
    }

    auto sq = [](const char* s) { return (s[1] - '1') * 8 + (s[0] - 'a'); };
    std::unordered_set<ce::U> known_15cap_wp;
    known_15cap_wp.insert(ce::bit(sq("a2"))|ce::bit(sq("a3"))|ce::bit(sq("a4"))|ce::bit(sq("b6"))|ce::bit(sq("a7"))|ce::bit(sq("b7")));
    known_15cap_wp.insert(ce::bit(sq("a2"))|ce::bit(sq("a3"))|ce::bit(sq("a5"))|ce::bit(sq("b6"))|ce::bit(sq("a7"))|ce::bit(sq("b7")));
    known_15cap_wp.insert(ce::bit(sq("a2"))|ce::bit(sq("a4"))|ce::bit(sq("a5"))|ce::bit(sq("b6"))|ce::bit(sq("a7"))|ce::bit(sq("b7")));
    known_15cap_wp.insert(ce::bit(sq("a3"))|ce::bit(sq("a4"))|ce::bit(sq("a5"))|ce::bit(sq("b6"))|ce::bit(sq("a7"))|ce::bit(sq("b7")));

    std::mutex mtx;
    std::vector<std::string> fail_msgs, newb_msgs;
    std::unordered_set<uint64_t> missing_valid_bases;

    // PART 1: ALL 6 SPLITS Pass-1 scan (plugging the 1v5/2v4/5v1/6v0 omission in reverify_sealed.cpp!)
    std::cout << "\n[PART 1] Pass-1 ALL 6 SPLITS (1v5..6v0) exact 15-budget trigger scan + clean_chess.hpp replay:\n" << std::flush;
    uint64_t p1_trig = 0, p1_inb = 0, p1_new = 0, p1_fail = 0, p1_ccf = 0, p1_15 = 0;
    for (int w = 1; w <= 6; ++w) {
        int b = 6 - w;
        std::vector<std::array<int, 3>> tasks;
        for (int bk = 63; bk >= 16; --bk) {
            ce::U cs = ce::T.att[ce::BP][bk] & pl::PAWNS_MASK;
            while (cs) {
                int chkp = ce::pop_lsb(cs);
                for (int wk = 0; wk < 64; ++wk) {
                    if ((wk & 7) >= 4) continue;
                    if (wk == bk || wk == chkp || (ce::T.att[ce::WK][bk] & ce::bit(wk))) continue;
                    tasks.push_back({wk, bk, chkp});
                }
            }
        }
        double ts = omp_get_wtime();
        uint64_t st = 0, sib = 0, snb = 0, sf = 0, scc = 0, s15 = 0;
        #pragma omp parallel reduction(+:st,sib,snb,sf,scc,s15)
        {
            std::unordered_set<uint64_t> lnb;
            std::vector<std::string> lf, ln;
            #pragma omp for schedule(dynamic, 4)
            for (size_t ti = 0; ti < tasks.size(); ++ti) {
                int wk = tasks[ti][0], bk = tasks[ti][1], chkp = tasks[ti][2];
                ce::U occ0 = ce::bit(wk) | ce::bit(bk) | ce::bit(chkp);
                ce::U banW = occ0 | ~pl::PAWNS_MASK | ce::T.att[ce::BP][bk];
                ce::U banB = occ0 | ~pl::PAWNS_MASK | ce::T.att[ce::WP][wk] | ce::T.att[ce::WP][chkp];
                ce::U esc = ce::T.att[ce::WK][bk] & ~ce::T.att[ce::WK][wk];

                auto eval_b = [&](ce::U wp_o, ce::U bp) {
                    ce::U wp_all = wp_o | ce::bit(chkp);
                    int max_rw = 0, max_rb = 0;
                    { ce::U t = wp_all; while (t) max_rw += (ce::pop_lsb(t) >> 3) - 1; }
                    { ce::U t = bp;     while (t) max_rb += 6 - (ce::pop_lsb(t) >> 3); }
                    if (max_rw < 13 - b && max_rb < 13 - w) return;
                    if (!pl::origins_ok_mask(wp_all, 0) || !pl::origins_ok_mask(bp, 1)) return;
                    if (is_dead_wall_rank7(wk, bp)) return;

                    RetroPos rp; rp.t = 1; rp.ep = -1;
                    rp.h[0] = ce::WK; rp.s[0] = wk; rp.h[1] = ce::BK; rp.s[1] = bk; rp.h[2] = ce::WP; rp.s[2] = chkp;
                    int idx = 3;
                    ce::U tmp = wp_o; while (tmp) { rp.h[idx] = ce::WP; rp.s[idx] = ce::pop_lsb(tmp); ++idx; }
                    tmp = bp; while (tmp) { rp.h[idx] = ce::BP; rp.s[idx] = ce::pop_lsb(tmp); ++idx; }
                    rp.n0 = idx;
                    if (!rp.chain<true>(3)) return;

                    if (!board_could_hit_15_full(wk, bk, chkp, wp_o, bp, false)) return;
                    if (w == 6 && wk == sq("c6") && bk == sq("a8") && chkp == sq("b7") && known_15cap_wp.count(wp_all)) {
                        ++s15; return;
                    }
                    ++st;
                    pl::BaseSpec bs; std::vector<ce::Move> mv; bool in_b = false;
                    if (resolve_prefer_book(wk, bk, chkp, wp_o, bp, valid_book, bs, mv, in_b)) {
                        uint16_t hm = 0;
                        if (!verify_cont_clean(bs, mv, wk, bk, wp_all, bp, hm)) {
                            ++scc;
                            if (lf.size() < 10) lf.push_back("P1_CC_FAIL " + std::to_string(w) + "v" + std::to_string(b));
                        } else if (in_b) {
                            ++sib;
                        } else {
                            ++snb; lnb.insert(bs.code());
                            if (ln.size() < 10) {
                                ce::Board bd; bd.clear(); bd.put(wk, ce::WK); bd.put(bk, ce::BK);
                                ce::U t1 = wp_all; while (t1) bd.put(ce::pop_lsb(t1), ce::WP);
                                ce::U t2 = bp; while (t2) bd.put(ce::pop_lsb(t2), ce::BP);
                                bd.stm = 1;
                                ln.push_back("P1_NEWBASE(" + std::to_string(w) + "v" + std::to_string(b) + ",code=" + std::to_string(bs.code()) + ") " + bd.fen());
                            }
                        }
                    } else {
                        ++sf;
                        if (lf.size() < 10) {
                            ce::Board bd; bd.clear(); bd.put(wk, ce::WK); bd.put(bk, ce::BK);
                            ce::U t1 = wp_all; while (t1) bd.put(ce::pop_lsb(t1), ce::WP);
                            ce::U t2 = bp; while (t2) bd.put(ce::pop_lsb(t2), ce::BP);
                            bd.stm = 1;
                            lf.push_back("P1_UNSOLVED(" + std::to_string(w) + "v" + std::to_string(b) + ") " + bd.fen());
                        }
                    }
                };
                auto place_b = [&](auto&& selfB, int remB, ce::U avB, ce::U wp_o, ce::U bp) -> void {
                    if (remB == 0) { eval_b(wp_o, bp); return; }
                    int cnt = __builtin_popcountll(avB); if (cnt < remB) return;
                    ce::U m = avB; while (cnt >= remB) { int s = ce::pop_lsb(m); --cnt; selfB(selfB, remB - 1, m, wp_o, bp | ce::bit(s)); }
                };
                auto place_w = [&](auto&& selfW, int remW, int remB, ce::U avW, ce::U avB, ce::U wp_o, ce::U bp) -> void {
                    if (remW == 0) { place_b(place_b, remB, avB & ~wp_o, wp_o, bp); return; }
                    int cnt = __builtin_popcountll(avW); if (cnt < remW) return;
                    ce::U m = avW; while (cnt >= remW) { int s = ce::pop_lsb(m); --cnt; selfW(selfW, remW - 1, remB, m, avB, wp_o | ce::bit(s), bp); }
                };
                auto cover = [&](auto&& selfC, ce::U rem_esc, int remW, int remB, ce::U bW, ce::U bB, ce::U wp_o, ce::U bp) -> void {
                    if (rem_esc == 0) {
                        place_w(place_w, remW, remB, pl::PAWNS_MASK & ~bW & ~wp_o & ~bp, pl::PAWNS_MASK & ~bB & ~wp_o & ~bp, wp_o, bp);
                        return;
                    }
                    if (__builtin_popcountll(rem_esc) > 2 * remW + remB) return;
                    int e = __builtin_ctzll(rem_esc);
                    ce::U cBW = bW, cBB = bB;
                    if (remW > 0) {
                        ce::U wo = ce::T.att[ce::BP][e] & pl::PAWNS_MASK & ~cBW;
                        while (wo) { int s = ce::pop_lsb(wo); ce::U bs = ce::bit(s); selfC(selfC, rem_esc & ~ce::T.att[ce::WP][s], remW - 1, remB, cBW | bs, cBB | bs, wp_o | bs, bp); cBW |= bs; }
                    }
                    if (remB > 0 && ((pl::PAWNS_MASK & ~cBB) & ce::bit(e))) {
                        ce::U be = ce::bit(e); selfC(selfC, rem_esc & ~be, remW, remB - 1, cBW | be, cBB | be, wp_o, bp | be);
                    }
                };
                cover(cover, esc, w - 1, b, banW, banB, 0, 0);
            }
            #pragma omp critical
            {
                for (uint64_t c : lnb) missing_valid_bases.insert(c);
                for (auto& s : lf) if (fail_msgs.size() < 40) fail_msgs.push_back(s);
                for (auto& s : ln) if (newb_msgs.size() < 20) newb_msgs.push_back(s);
            }
        }
        std::cout << "  P1 " << w << "v" << b << " (L-half): trig=" << st << " ok_in_book=" << sib
                  << " ok_new_valid=" << snb << " unsolved=" << sf << " cc_fail=" << scc
                  << " 15cap=" << s15 << " (" << std::fixed << std::setprecision(2) << (omp_get_wtime() - ts) << "s)\n" << std::flush;
        p1_trig += st; p1_inb += sib; p1_new += snb; p1_fail += sf; p1_ccf += scc; p1_15 += s15;
    }

    // PART 2: ALL 6 RESIDUAL FILES (`residuals_6p_1v5..6v0.txt`) with FULL collect_deep_tails(120) + Phase C!
    std::cout << "\n[PART 2] Pass-2 Residuals ALL 6 SPLITS (with full 4-ply deep tails + Phase C) + clean_chess.hpp replay:\n" << std::flush;
    uint64_t r_trig = 0, r_inb = 0, r_new = 0, r_fail = 0, r_ccf = 0;
    for (std::string sp : {"1v5", "2v4", "3v3", "4v2", "5v1", "6v0"}) {
        std::ifstream f(t15_dir + "/residuals_6p_" + sp + ".txt");
        struct Rec { int wk, bk, chkp; ce::U wp_o, bp; std::string fen; };
        std::vector<Rec> recs;
        int wk, bk, chkp; ce::U wp_o, bp; std::string rest;
        while (f >> wk >> bk >> chkp >> wp_o >> bp) {
            std::getline(f, rest);
            recs.push_back({wk, bk, chkp, wp_o, bp, rest});
        }
        double ts = omp_get_wtime();
        uint64_t st = 0, sib = 0, snb = 0, sf = 0, scc = 0;
        #pragma omp parallel reduction(+:st,sib,snb,sf,scc)
        {
            std::unordered_set<uint64_t> lnb;
            std::vector<std::string> lf, ln;
            #pragma omp for schedule(dynamic, 64)
            for (size_t i = 0; i < recs.size(); ++i) {
                const auto& r = recs[i];
                if (is_dead_wall_rank7(r.wk, r.bp)) continue;
                if (!board_could_hit_15_full(r.wk, r.bk, r.chkp, r.wp_o, r.bp, true)) continue;
                ++st;
                ce::U wp_all = r.wp_o | ce::bit(r.chkp);
                pl::BaseSpec bs; std::vector<ce::Move> mv; bool in_b = false;
                if (resolve_prefer_book(r.wk, r.bk, r.chkp, r.wp_o, r.bp, valid_book, bs, mv, in_b)) {
                    uint16_t hm = 0;
                    if (!verify_cont_clean(bs, mv, r.wk, r.bk, wp_all, r.bp, hm)) {
                        ++scc;
                        if (lf.size() < 10) lf.push_back("RES_CC_FAIL(" + sp + ") " + r.fen);
                    } else if (in_b) {
                        ++sib;
                    } else {
                        ++snb; lnb.insert(bs.code());
                        if (ln.size() < 10) ln.push_back("RES_NEWBASE(" + sp + ",code=" + std::to_string(bs.code()) + ") " + r.fen);
                    }
                } else {
                    ++sf;
                    if (lf.size() < 10) lf.push_back("RES_UNSOLVED(" + sp + ") " + r.fen);
                }
            }
            #pragma omp critical
            {
                for (uint64_t c : lnb) missing_valid_bases.insert(c);
                for (auto& s : lf) if (fail_msgs.size() < 40) fail_msgs.push_back(s);
                for (auto& s : ln) if (newb_msgs.size() < 20) newb_msgs.push_back(s);
            }
        }
        std::cout << "  RES " << sp << " (total=" << recs.size() << "): trig=" << st << " ok_in_book=" << sib
                  << " ok_new_valid=" << snb << " unsolved=" << sf << " cc_fail=" << scc
                  << " (" << std::fixed << std::setprecision(2) << (omp_get_wtime() - ts) << "s)\n" << std::flush;
        r_trig += st; r_inb += sib; r_new += snb; r_fail += sf; r_ccf += scc;
    }

    std::cout << "\nSUMMARY P1: trig=" << p1_trig << " in_book=" << p1_inb << " new_valid=" << p1_new
              << " unsolved=" << p1_fail << " cc_fail=" << p1_ccf << " 15cap=" << p1_15 << "\n";
    std::cout << "SUMMARY RES: trig=" << r_trig << " in_book=" << r_inb << " new_valid=" << r_new
              << " unsolved=" << r_fail << " cc_fail=" << r_ccf << "\n";
    std::cout << "Unique valid bases NOT in bases_6p_all_valid.txt: " << missing_valid_bases.size() << "\n";
    for (const auto& s : fail_msgs) std::cout << "  [FAIL] " << s << "\n";
    for (const auto& s : newb_msgs) std::cout << "  [NEW_BASE] " << s << "\n";
    return (p1_fail == 0 && p1_ccf == 0 && r_fail == 0 && r_ccf == 0) ? 0 : 1;
}
