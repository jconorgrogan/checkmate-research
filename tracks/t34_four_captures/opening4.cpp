// Layer 1 Exhaustive Opening DAG Verifier for the Four-Captures Theorem!
// Verifies BOTH White defending (from standard starting position) AND Black defending
// (all 20 mirrored White first moves -> 20 Black first moves, White to move).
//
// Target 5-move fortress: Nh3, Nc3, d3, Be3, Rg1 (with reactive g2-g3 if Black B/Q on h4 at 32 men).
// Guarantees:
//   1. Exact lossless 40-byte ExactKey DAG memoization (zero hash collisions).
//   2. Explicit gray-stack DFS cycle check (proves the opening policy graph is strictly ACYCLIC).
//   3. Strict assertion: White NEVER double-pushes a pawn (en passant is impossible).
//   4. Zero White checkmates at >= 29 men.
//   5. Every non-draw leaf (men in {29, 30, 31, 32}) is abstracted SOUNDLY into an AbsState
//      (exact men, exact white pieces, sound must_black on {a1,b1,h1}, sound coarsened forbid_black
//      on the 27 tracked squares) AND verified on EVERY concrete leaf!
//   6. Exports all distinct abstract handoff states to handoffs4.txt AND one concrete witness FEN
//      + move line per handoff state to handoffs4_witnesses.txt!
#include <iostream>
#include <fstream>
#include <sstream>
#include <vector>
#include <array>
#include <string>
#include <unordered_set>
#include <unordered_map>
#include <map>
#include <set>
#include <chrono>
#include <cassert>
#include <omp.h>
#include "chess_core.hpp"

using namespace chess4;

constexpr U64 mk(const char* s) {
    U64 m = 0;
    while (*s) {
        if (*s == ' ') { ++s; continue; }
        int f = s[0] - 'a', r = s[1] - '1';
        m |= 1ULL << ((r << 3) | f);
        s += 2;
    }
    return m;
}

static const int
    SA1 = parse_sq("a1"), SB1 = parse_sq("b1"), SC1 = parse_sq("c1"), SD1 = parse_sq("d1"),
    SE1 = parse_sq("e1"), SF1 = parse_sq("f1"), SG1 = parse_sq("g1"), SH1 = parse_sq("h1"),
    SA2 = parse_sq("a2"), SB2 = parse_sq("b2"), SC2 = parse_sq("c2"), SD2 = parse_sq("d2"),
    SE2 = parse_sq("e2"), SF2 = parse_sq("f2"), SG2 = parse_sq("g2"), SH2 = parse_sq("h2"),
    SA3 = parse_sq("a3"), SB3 = parse_sq("b3"), SC3 = parse_sq("c3"), SD3 = parse_sq("d3"),
    SE3 = parse_sq("e3"), SF3 = parse_sq("f3"), SG3 = parse_sq("g3"), SH3 = parse_sq("h3"),
    SC4 = parse_sq("c4"), SE4 = parse_sq("e4"), SH4 = parse_sq("h4");

// 27 tracked squares matching verify4_abstract.cpp
static const int REL_SQ[27] = {
    0,1,2,3,4,5,6,7, 8,9,10,11,12,13,14,15, 16,17,18,19,20,21,22,23,
    SC4, SE4, SH4
};
static const U64 KEEP_ALL_MASK = mk("a1 b1 c1 d1 e1 f1 g1 h1 a2 b2 c2 d2 e2 f2 g2 h2 e3 g3");
static const U64 KEEP_N_MASK   = mk("b3 c4 e4 f3 d3");

static const uint8_t BIT_P = 1<<0, BIT_N = 1<<1, BIT_B = 1<<2, BIT_R = 1<<3, BIT_Q = 1<<4, BIT_K = 1<<5;
static const uint8_t ALL_PT = 0x3F;
static const uint8_t NO_N   = ALL_PT & ~BIT_N;
static const uint8_t DIAG_SL = BIT_B | BIT_Q;
static const char PT_CHR[6] = {'P','N','B','R','Q','K'};

static const Move M_G1H3 = Move::from_uci("g1h3");
static const Move M_B1C3 = Move::from_uci("b1c3");
static const Move M_D2D3 = Move::from_uci("d2d3");
static const Move M_C1E3 = Move::from_uci("c1e3");
static const Move M_H1G1 = Move::from_uci("h1g1");
static const Move M_G2G3 = Move::from_uci("g2g3");
static const Move M_A2B3 = Move::from_uci("a2b3");
static const Move M_D3C4 = Move::from_uci("d3c4");
static const Move M_D3E4 = Move::from_uci("d3e4");
static const Move M_H2G3 = Move::from_uci("h2g3");
static const Move M_F2G3 = Move::from_uci("f2g3");
static const Move M_F1G2 = Move::from_uci("f1g2");

// Preferred recaptures during opening (ordered carefully to keep fortress shape clean!)
static const Move OPENING_RECAPS[] = {
    // Recapture onto core fortress squares first
    Move::from_uci("g1h3"), Move::from_uci("b1c3"), Move::from_uci("c1e3"),
    Move::from_uci("b2c3"), // prefer bxc3 over dxc3 so d2-d3 + Be3 remain intact!
    Move::from_uci("c2d3"), Move::from_uci("d1d3"), Move::from_uci("e2d3"),
    Move::from_uci("h1h3"), Move::from_uci("g2h3"), Move::from_uci("f1h3"),
    Move::from_uci("f2e3"), Move::from_uci("d2e3"), Move::from_uci("d1e3"),
    Move::from_uci("g1h1"), Move::from_uci("h1g1"), Move::from_uci("h3g1"), Move::from_uci("h1h2"),
    Move::from_uci("f1g2"), Move::from_uci("g1g2"), Move::from_uci("h1f1"), Move::from_uci("g1f1"),
    Move::from_uci("h3f2"), Move::from_uci("e3f2"),
    Move::from_uci("f1e2"), Move::from_uci("d1e2"), Move::from_uci("c1d2"), Move::from_uci("d1d2"), Move::from_uci("e3d2"),
    Move::from_uci("d1c2"), Move::from_uci("d1c1"), Move::from_uci("a1b1"), Move::from_uci("a1a2"),
    Move::from_uci("a1c1"), Move::from_uci("b1a1"), Move::from_uci("b1b2"),
    Move::from_uci("d1b1"), Move::from_uci("d1a1"), Move::from_uci("d2c3"),
    Move::from_uci("h2g3"), Move::from_uci("f2g3"),
    Move::from_uci("g2f3"), Move::from_uci("e2f3"), Move::from_uci("d1f3"),
    Move::from_uci("e1f2"), Move::from_uci("e1d1"), Move::from_uci("e1d2"), Move::from_uci("e1f1"),
    Move::from_uci("e1e2"),
};

static const Move SHELL_ORDER[] = { M_G1H3, M_D2D3, M_C1E3, M_B1C3, M_H1G1 };

Move choose_opening4(Board& b, bool& ok_out) {
    Move legal[256];
    int nl = b.gen_legal(legal);
    if (nl == 0) { ok_out = false; return Move(); }
    auto is_leg = [&](Move m) {
        for (int i = 0; i < nl; ++i) if (legal[i] == m) return true;
        return false;
    };

    int men = b.men();
    // At 3 captures (29 men), ANY legal capture is capture 4 -> immediate draw!
    if (men <= 29) {
        for (int i = 0; i < nl; ++i) {
            if (b.is_capture(legal[i])) { ok_out = true; return legal[i]; }
        }
    }

    bool chk = b.in_check(WHITE);
    // 1. Capture Black pieces intruding on our fortress / ranks 1-3 critical squares
    for (Move m : OPENING_RECAPS) {
        if ((b.occ[BLACK] >> m.to()) & 1ULL) {
            // Only take on f3 if in check (e.g. Nf3+/Qf3+) OR if Black parked a free Queen on f3!
            if ((m == Move::from_uci("g2f3") || m == Move::from_uci("e2f3") || m == Move::from_uci("d1f3"))
                && !chk && !(b.bb[6 + QUEEN] & sq_bb(SF3))) continue;
            // Don't take on a1/b1 with Qd1 if Black only put a knight there (keep Qd1 on d1!) unless in check
            if ((m == Move::from_uci("d1a1") || m == Move::from_uci("d1b1")) && !chk) {
                U64 orth = b.bb[6 + ROOK] | b.bb[6 + QUEEN];
                if (!((orth >> m.to()) & 1ULL)) continue;
            }
            if (is_leg(m)) { ok_out = true; return m; }
        }
    }

    // 2. Clear Black knights on b3, c4, e4 (only c4/e4 if left rook is alive), and Black Q/B on e4 threatening h1!
    U64 bkn = b.bb[6 + KNIGHT];
    if ((bkn & sq_bb(SB3)) && is_leg(M_A2B3)) { ok_out = true; return M_A2B3; }
    bool has_lr = (b.bb[ROOK] & mk("a1 b1 c1")) != 0;
    if (has_lr && (bkn & sq_bb(SC4)) && is_leg(M_D3C4)) { ok_out = true; return M_D3C4; }
    if (has_lr && ((bkn | b.bb[6 + QUEEN] | b.bb[6 + BISHOP]) & sq_bb(SE4)) && is_leg(M_D3E4)) { ok_out = true; return M_D3E4; }

    // 3. If Queen stepped to c2/b1/c1/a1/e2 to recapture (or d2 when c3 is occupied or Bc1 still on c1), bring her back to d1!
    // Also if Rg2 recaptured on g2 (or Rh2 on h2), bring Rook back to g1/h1!
    for (Move m : {Move::from_uci("c2d1"), Move::from_uci("b1d1"), Move::from_uci("c1d1"), Move::from_uci("a1d1"), Move::from_uci("e2d1")}) {
        if ((b.bb[QUEEN] & sq_bb(m.from())) && is_leg(m)) { ok_out = true; return m; }
    }
    if ((b.bb[QUEEN] & sq_bb(SD2)) && ((b.bb[BISHOP] & sq_bb(SC1)) || (b.occ[WHITE] & sq_bb(SC3))) && is_leg(Move::from_uci("d2d1"))) {
        ok_out = true; return Move::from_uci("d2d1");
    }
    if ((b.bb[ROOK] & sq_bb(SG2)) && !(b.occ[WHITE] & sq_bb(SG1)) && is_leg(Move::from_uci("g2g1"))) {
        ok_out = true; return Move::from_uci("g2g1");
    }
    if ((b.bb[ROOK] & sq_bb(SH2)) && !(b.occ[WHITE] & sq_bb(SH1)) && is_leg(Move::from_uci("h2h1"))) {
        ok_out = true; return Move::from_uci("h2h1");
    }
    // If Bd2 captured on d2 and e3 is free (and c3, d3 occupied), move Bd2 -> e3 so f2 is double-guarded!
    if ((b.bb[BISHOP] & sq_bb(SD2)) && !(b.occ_all & sq_bb(SE3)) && (b.occ[WHITE] & sq_bb(SC3))
        && (b.occ[WHITE] & sq_bb(SD3)) && is_leg(Move::from_uci("d2e3"))) {
        ok_out = true; return Move::from_uci("d2e3");
    }

    // 4. If King stepped off e1 in early opening, return to e1 if safe!
    int wk = b.king_sq(WHITE);
    if (wk != SE1) {
        Move ret(wk, SE1);
        if (is_leg(ret)) { ok_out = true; return ret; }
    }

    // 5. If in check, resolve cleanly keeping fortress intact (only use Be3-d2 if g2 guards f3; else Qd1-d2!)
    if (chk) {
        bool g2_guards_f3 = ((b.bb[PAWN] | b.bb[BISHOP]) & sq_bb(SG2)) != 0;
        U64 a1_heavy = b.bb[6 + QUEEN] | b.bb[6 + ROOK];
        bool a1_attacked = (men >= 30) && (((bishop_attacks(SA1, b.occ_all) & b.bb[6 + QUEEN]) | (rook_attacks(SA1, b.occ_all) & a1_heavy)) != 0);
        bool e_file_pinner = (rook_attacks(SE1, b.occ_all & ~(sq_bb(SE2) | sq_bb(SE3))) & a1_heavy) != 0;
        if (is_leg(M_B1C3)) { ok_out = true; return M_B1C3; }
        if ((g2_guards_f3 || a1_attacked || !e_file_pinner) && is_leg(Move::from_uci("e3d2"))) { ok_out = true; return Move::from_uci("e3d2"); }
        if (is_leg(Move::from_uci("c1d2"))) { ok_out = true; return Move::from_uci("c1d2"); }
        if (is_leg(Move::from_uci("d1d2"))) { ok_out = true; return Move::from_uci("d1d2"); }
        for (Move m : {M_C1E3, M_G2G3, Move::from_uci("h3f2"),
                       Move::from_uci("f1e2"), M_F1G2, Move::from_uci("c2c3")}) {
            if (is_leg(m)) { ok_out = true; return m; }
        }
        for (int i = 0; i < nl; ++i) if (b.is_capture(legal[i])) { ok_out = true; return legal[i]; }
        for (int i = 0; i < nl; ++i) {
            if (b.sq_piece[legal[i].from()] == PAWN && std::abs(sq_rank(legal[i].to()) - sq_rank(legal[i].from())) == 2) continue;
            if (b.sq_piece[legal[i].from()] != KING) { ok_out = true; return legal[i]; }
        }
        for (int i = 0; i < nl; ++i) {
            if (b.sq_piece[legal[i].from()] == PAWN && std::abs(sq_rank(legal[i].to()) - sq_rank(legal[i].from())) == 2) continue;
            ok_out = true; return legal[i];
        }
        ok_out = true;
        return legal[0];
    }

    // 5b. If Black has Q/B on h4 pinning f2 while attacking e3 (with Bc1 or Be3), kick h4 / unpin f2 with g2-g3 first
    // (but if pushing g2-g3 would uncover an attack on Rh1, save Rh1->g1 FIRST!)
    if (((b.bb[6 + BISHOP] | b.bb[6 + QUEEN]) & sq_bb(SH4)) && (b.bb[PAWN] & sq_bb(SG2))
        && ((b.bb[BISHOP] & sq_bb(SC1)) || (b.bb[BISHOP] & sq_bb(SE3))) && b.is_attacked_by(SE3, BLACK)) {
        if ((b.bb[ROOK] & sq_bb(SH1)) && (bishop_attacks(SH1, b.occ_all & ~sq_bb(SG2)) & (b.bb[6 + QUEEN] | b.bb[6 + BISHOP])) && is_leg(M_H1G1)) {
            ok_out = true; return M_H1G1;
        }
        if (is_leg(M_G2G3)) { ok_out = true; return M_G2G3; }
    }

    // 5c. If Rh1 is still on h1 and attacked by Black (e.g. Qd5/Bh1 after g2-g3),
    // OR X-rayed through g2 while e3 is already attacked (so Rh1 must move before Qh4 pins f2!), save Rh1 -> g1!
    if ((b.bb[ROOK] & sq_bb(SH1)) && is_leg(M_H1G1)) {
        if (b.is_attacked_by(SH1, BLACK)) { ok_out = true; return M_H1G1; }
        if ((b.bb[BISHOP] & sq_bb(SE3))
            && (b.is_attacked_by(SE3, BLACK) || (((b.bb[6 + BISHOP] | b.bb[6 + QUEEN]) & sq_bb(SH4)) != 0))
            && (bishop_attacks(SH1, b.occ_all & ~sq_bb(SG2)) & (b.bb[6 + QUEEN] | b.bb[6 + BISHOP]))
            && !(b.bb[6 + QUEEN] & mk("a5 b4"))) {
            ok_out = true; return M_H1G1;
        }
    }

    // 6. Build the 5-move fortress: Nh3, d3, Be3, Nc3, Rg1!
    for (Move m : SHELL_ORDER) {
        if (is_leg(m)) { ok_out = true; return m; }
    }
    // 6b. At men <= 31, if g2 is empty (e.g. after g2-g3 or g2xh3 or g2xf3) and Rg1 is on g1, fianchetto Bf1-g2!
    if (men <= 31 && !(b.occ[WHITE] & sq_bb(SG2)) && (b.bb[PAWN] & sq_bb(SH2)) && (b.bb[BISHOP] & sq_bb(SF1))
        && (b.bb[ROOK] & sq_bb(SG1)) && is_leg(M_F1G2)) {
        ok_out = true; return M_F1G2;
    }
    // Fallbacks if a shell square was already filled by another White piece during a recapture:
    if ((b.bb[KNIGHT] & sq_bb(SG1)) && (b.occ[WHITE] & sq_bb(SH3)) && is_leg(Move::from_uci("g1f3"))) {
        ok_out = true; return Move::from_uci("g1f3");
    }
    if ((b.bb[BISHOP] & sq_bb(SC1)) && (b.occ[WHITE] & sq_bb(SE3)) && is_leg(Move::from_uci("c1d2"))) {
        ok_out = true; return Move::from_uci("c1d2");
    }
    if ((b.bb[KNIGHT] & sq_bb(SB1)) && (b.occ[WHITE] & sq_bb(SC3))) {
        if (is_leg(Move::from_uci("b1d2"))) { ok_out = true; return Move::from_uci("b1d2"); }
        if (is_leg(Move::from_uci("b1a3"))) { ok_out = true; return Move::from_uci("b1a3"); }
    }

    // 7. At men <= 31, if g2 pawn is gone and h2, Rg1, Bf1 present -> play Bf1-g2!
    if (men <= 31 && !(b.occ[WHITE] & sq_bb(SG2)) && (b.bb[PAWN] & sq_bb(SH2)) && (b.bb[BISHOP] & sq_bb(SF1))
        && (b.bb[ROOK] & sq_bb(SG1)) && is_leg(M_F1G2)) {
        ok_out = true; return M_F1G2;
    }

    // 8. If c3 is empty (e.g. Nc3 taken without pawn recapture) and d2 empty -> seal a5-e1 with Be3-d2 or Bc1-d2 or Qd1-d2!
    if (!(b.occ[WHITE] & sq_bb(SC3)) && !(b.occ[WHITE] & sq_bb(SD2))) {
        for (Move m : {Move::from_uci("e3d2"), Move::from_uci("c1d2"), Move::from_uci("d1d2")}) {
            if (is_leg(m)) { ok_out = true; return m; }
        }
    }

    // 9. At 32 men, if Black has B/Q on h4 and g2 pawn home -> reactive g2-g3!
    if (men == 32 && ((b.bb[6 + BISHOP] | b.bb[6 + QUEEN]) & sq_bb(SH4))
        && (b.bb[PAWN] & sq_bb(SG2)) && is_leg(M_G2G3)) {
        ok_out = true; return M_G2G3;
    }

    // 10. Fallback quiet progress (never double-push a pawn!)
    for (Move m : {Move::from_uci("a1b1"), Move::from_uci("b1a1"), Move::from_uci("d1d2"),
                   Move::from_uci("d2d1"), Move::from_uci("f1g2"), Move::from_uci("g2h1"),
                   Move::from_uci("h1g2"), Move::from_uci("e3d2"), Move::from_uci("d2e3")}) {
        if (is_leg(m)) { ok_out = true; return m; }
    }
    for (int i = 0; i < nl; ++i) {
        if (b.sq_piece[legal[i].from()] == PAWN && std::abs(sq_rank(legal[i].to()) - sq_rank(legal[i].from())) == 2) continue;
        ok_out = true; return legal[i];
    }
    ok_out = false;
    return Move();
}

// Pure-Markov handoff predicate (depends ONLY on board b, ZERO ply dependence -> ExactKey DAG is 100% exact!)
bool ready_for_handoff(Board& b) {
    int men = b.men();
    if (men <= 28) return true;
    if (b.has_legal_ep()) return false;
    if (b.in_check(WHITE)) return false;

    // Wait until all 5 shell pieces have left their start squares (or were captured / permanently blocked by White)
    bool g1_done = !(b.bb[KNIGHT] & sq_bb(SG1));
    bool b1_done = !(b.bb[KNIGHT] & sq_bb(SB1));
    bool d2_done = !(b.bb[PAWN]   & sq_bb(SD2)) || (b.occ[WHITE] & sq_bb(SD3));
    bool c1_done = !(b.bb[BISHOP] & sq_bb(SC1)) || ((b.occ[WHITE] & sq_bb(SD2)) && !(b.bb[QUEEN] & sq_bb(SD2)));
    bool h1_done = !(b.bb[ROOK]   & sq_bb(SH1)) || (b.occ[WHITE] & sq_bb(SG1));
    if (!g1_done || !b1_done || !d2_done || !c1_done || !h1_done) return false;

    // Return temporarily displaced pieces to home fortress squares if destination is empty
    if ((b.bb[QUEEN] & mk("a1 b1 c1 c2 e2")) && !(b.occ_all & sq_bb(SD1))) return false;
    if ((b.bb[QUEEN] & sq_bb(SD2)) && (b.occ[WHITE] & sq_bb(SC3)) && !(b.occ_all & sq_bb(SD1))) return false;
    if ((b.bb[ROOK] & sq_bb(SG2)) && !(b.occ_all & sq_bb(SG1))) return false;
    if ((b.bb[BISHOP] & sq_bb(SD2)) && !(b.occ_all & sq_bb(SE3)) && (b.occ[WHITE] & sq_bb(SC3))
        && (b.occ[WHITE] & sq_bb(SD3))) return false;
    if (b.king_sq(WHITE) != SE1 && !(b.occ_all & sq_bb(SE1))) return false;
    // At men <= 31, if g2 is empty and Bf1 can hop to g2, let Bf1-g2 happen before handoff
    if (men <= 31 && !(b.occ[WHITE] & sq_bb(SG2)) && (b.bb[PAWN] & sq_bb(SH2)) && (b.bb[BISHOP] & sq_bb(SF1))
        && (b.bb[ROOK] & sq_bb(SG1)) && !(b.occ[BLACK] & sq_bb(SG2))) return false;
    // If c3 and d2 are both empty and g2 guards f3 and Be3 can seal d2, seal d2 before handoff
    if (!(b.occ[WHITE] & sq_bb(SC3)) && !(b.occ_all & sq_bb(SD2)) && (b.bb[BISHOP] & sq_bb(SE3))
        && ((b.bb[PAWN] | b.bb[BISHOP]) & sq_bb(SG2))) return false;
    // At 32 men, if Black has B/Q on h4 and g2 pawn home, react g2-g3 before handing off
    if (men == 32 && ((b.bb[6 + BISHOP] | b.bb[6 + QUEEN]) & sq_bb(SH4)) && (b.bb[PAWN] & sq_bb(SG2))) return false;
    // Clear Black intruders on g3 or knights on b3/c4/e4 if capturable (each capture strictly lowers men!)
    if ((b.occ[BLACK] & sq_bb(SG3)) && ((b.bb[PAWN] & mk("f2 h2")) != 0)) return false;
    U64 bkn = b.bb[6 + KNIGHT];
    if ((bkn & sq_bb(SB3)) && (b.bb[PAWN] & sq_bb(SA2))) return false;
    bool has_lr = (b.bb[ROOK] & mk("a1 b1 c1")) != 0;
    if (has_lr && (bkn & mk("c4 e4")) && (b.bb[PAWN] & sq_bb(SD3))) return false;

    return true;
}

// Convert concrete handoff board (Black to move) into sound canonical AbsState seed line
// matching verify4_abstract.cpp format:  men | white_desc | must_spec | forb_spec
std::string export_abs_seed(Board& b) {
    assert(b.turn == BLACK);
    assert(!b.has_legal_ep());
    assert(!b.in_check(WHITE));

    int men = b.men();
    std::ostringstream os;
    os << men << " |";
    for (int sq = 0; sq < 64; ++sq) {
        int p = b.sq_piece[sq];
        if (p < 6) os << " " << sq_name(sq) << PT_CHR[p];
    }
    os << " |";
    // must_black: track concrete Black pieces on {a1, b1, h1} (and c2 knight if K on d1/d2)
    int wk = b.king_sq(WHITE);
    for (int sq : {SA1, SB1, SH1}) {
        int p = b.sq_piece[sq];
        if (p >= 6 && p < 12) {
            os << " " << sq_name(sq) << PT_CHR[p - 6];
        }
    }
    if ((wk == SD1 || wk == SD2) && b.sq_piece[SC2] == 6 + KNIGHT) {
        os << " c2N";
    }
    os << " |";
    // Sound coarsened forbid_black on the 27 rel squares!
    for (int i = 0; i < 27; ++i) {
        int sq = REL_SQ[i];
        int p = b.sq_piece[sq];
        if (p < 6) continue; // White piece
        uint8_t fv = (p == EMPTY) ? ALL_PT : uint8_t(ALL_PT & ~(1 << (p - 6)));
        uint8_t out_f = 0;
        if ((KEEP_ALL_MASK >> sq) & 1ULL) {
            if (fv == ALL_PT) out_f = ALL_PT;
            else if ((fv & NO_N) == NO_N) out_f = NO_N;
            else if (sq == SG3 && (fv & BIT_N)) out_f = BIT_N;
        } else if (sq == SH4 && ((fv & DIAG_SL) == DIAG_SL)) {
            out_f = DIAG_SL;
        } else if (((KEEP_N_MASK >> sq) & 1ULL) && (fv & BIT_N)) {
            out_f = BIT_N;
        }
        // Assert soundness on this concrete board!
        if (p >= 6 && p < 12) {
            assert((out_f & (1 << (p - 6))) == 0);
        }
        if (out_f == ALL_PT) {
            os << " " << sq_name(sq) << "ALL";
        } else if (out_f != 0) {
            os << " " << sq_name(sq);
            for (int pt = 0; pt < 6; ++pt) if (out_f & (1 << pt)) os << PT_CHR[pt];
        }
    }
    return os.str();
}

struct BranchResult {
    std::string label;
    uint64_t unique_nodes = 0;
    uint64_t dup_hits = 0;
    uint64_t cap4_leaves = 0;
    uint64_t black_nomove = 0;
    uint64_t handoff_leaves = 0;
    uint64_t failures = 0;
    int max_ply = 0;
    std::map<std::string, uint64_t> seed_counts;
    std::map<std::string, std::pair<std::string, std::string>> seed_witness; // seed -> (fen, line)
    std::vector<std::string> fail_logs;
};

BranchResult verify_branch(const std::string& label, const Move* init_bmove) {
    BranchResult res;
    res.label = label;
    Board b;
    std::string init_line;
    if (init_bmove) {
        // Flip side to BLACK to apply Black's mirrored opening move from symmetric startpos!
        b.turn = BLACK;
        Undo u0;
        b.push(*init_bmove, u0);
        init_line = "B:" + init_bmove->uci();
        assert(b.turn == WHITE);
    }

    std::unordered_set<ExactKey, ExactKeyHash> seen;
    seen.reserve(1 << 18);
    std::unordered_set<ExactKey, ExactKeyHash> on_stack;
    on_stack.reserve(64);
    std::vector<std::string> path;
    if (!init_line.empty()) path.push_back(init_line);

    auto fmt_path = [&]() {
        std::string s;
        for (size_t i = 0; i < path.size(); ++i) {
            if (i) s += " ";
            s += path[i];
        }
        return s;
    };

    auto dfs = [&](auto& self, int ply) -> void {
        if (ply > res.max_ply) res.max_ply = ply;
        if (b.men() <= 28) { res.cap4_leaves++; return; }
        if (ply > 26) {
            res.failures++;
            if (res.fail_logs.size() < 5)
                res.fail_logs.push_back("DEPTH_FAIL ply=" + std::to_string(ply) + " men=" + std::to_string(b.men()) + " line=" + fmt_path() + " fen=" + b.fen());
            return;
        }
        ExactKey k = b.exact_key();
        // EXPLICIT CYCLE CHECK!
        if (on_stack.count(k)) {
            res.failures++;
            if (res.fail_logs.size() < 5)
                res.fail_logs.push_back("CYCLE_FAIL line=" + fmt_path() + " fen=" + b.fen());
            return;
        }
        if (!seen.insert(k).second) { res.dup_hits++; return; }
        res.unique_nodes++;

        bool ok = false;
        Move wm = choose_opening4(b, ok);
        if (!ok) {
            res.failures++;
            if (res.fail_logs.size() < 5)
                res.fail_logs.push_back("WHITE_MATED_OR_STALEMATED men=" + std::to_string(b.men()) + " line=" + fmt_path() + " fen=" + b.fen());
            return;
        }
        // Assert White NEVER double-pushes a pawn!
        if (b.sq_piece[wm.from()] == PAWN) {
            assert(std::abs(sq_rank(wm.to()) - sq_rank(wm.from())) == 1);
        }

        on_stack.insert(k);
        Undo uw;
        b.push(wm, uw);
        path.push_back("W:" + wm.uci());

        if (b.men() <= 28) {
            res.cap4_leaves++;
        } else if (ready_for_handoff(b)) {
            res.handoff_leaves++;
            std::string seed = export_abs_seed(b);
            auto it = res.seed_counts.find(seed);
            if (it == res.seed_counts.end()) {
                res.seed_counts[seed] = 1;
                res.seed_witness[seed] = {b.fen(), fmt_path()};
            } else {
                it->second++;
            }
        } else {
            Move bm[256];
            int nb = b.gen_legal(bm);
            if (nb == 0) {
                res.black_nomove++;
            } else {
                Undo ub;
                for (int i = 0; i < nb; ++i) {
                    b.push(bm[i], ub);
                    path.push_back("B:" + bm[i].uci());
                    self(self, ply + 2);
                    path.pop_back();
                    b.pop(bm[i], ub);
                }
            }
        }

        path.pop_back();
        b.pop(wm, uw);
        on_stack.erase(k);
    };

    dfs(dfs, 0);
    return res;
}

int main(int argc, char** argv) {
    bool white_only = (argc > 1 && std::string(argv[1]) == "--white-only");
    auto t0 = std::chrono::steady_clock::now();

    // Build list of tasks: 1 White-first + 20 Black-first (mirrored White first moves)
    struct Task { std::string label; bool has_bm; Move bm; };
    std::vector<Task> tasks;
    tasks.push_back({"WHITE_DEFENDING (-)", false, Move()});
    if (!white_only) {
        Board b0;
        b0.turn = BLACK;
        Move bm0[256];
        int n0 = b0.gen_legal(bm0);
        assert(n0 == 20);
        for (int i = 0; i < n0; ++i) {
            tasks.push_back({"BLACK_DEFENDING (mirrored " + bm0[i].uci() + ")", true, bm0[i]});
        }
    }

    std::vector<BranchResult> results(tasks.size());
    omp_set_num_threads(4); // Keep modest (4 threads) while sibling agents run in parallel
    #pragma omp parallel for schedule(dynamic, 1)
    for (int i = 0; i < (int)tasks.size(); ++i) {
        results[i] = verify_branch(tasks[i].label, tasks[i].has_bm ? &tasks[i].bm : nullptr);
        #pragma omp critical
        {
            const auto& r = results[i];
            std::cout << "  [" << (i + 1) << "/" << tasks.size() << "] " << r.label
                      << " | nodes=" << r.unique_nodes << " dups=" << r.dup_hits
                      << " cap4=" << r.cap4_leaves << " handoff=" << r.handoff_leaves
                      << " seeds=" << r.seed_counts.size() << " maxply=" << r.max_ply
                      << " FAIL=" << r.failures << "\n" << std::flush;
            for (const auto& fl : r.fail_logs) std::cout << "    !! " << fl << "\n";
        }
    }

    // Aggregate across all branches
    uint64_t tot_nodes = 0, tot_dups = 0, tot_cap4 = 0, tot_bnm = 0, tot_ho = 0, tot_fail = 0;
    int max_ply = 0;
    std::map<std::string, uint64_t> all_seeds;
    std::map<std::string, std::pair<std::string, std::string>> all_witness;
    for (const auto& r : results) {
        tot_nodes += r.unique_nodes;
        tot_dups += r.dup_hits;
        tot_cap4 += r.cap4_leaves;
        tot_bnm += r.black_nomove;
        tot_ho += r.handoff_leaves;
        tot_fail += r.failures;
        if (r.max_ply > max_ply) max_ply = r.max_ply;
        for (const auto& [k, c] : r.seed_counts) {
            all_seeds[k] += c;
            if (!all_witness.count(k)) all_witness[k] = r.seed_witness.at(k);
        }
    }

    std::string out_dir = "/Users/computer/checkmate-work/tracks/t34_four_captures";
    std::string sf = white_only ? (out_dir + "/handoffs4_white.txt") : (out_dir + "/handoffs4.txt");
    std::string wf = white_only ? (out_dir + "/handoffs4_white_witnesses.txt") : (out_dir + "/handoffs4_witnesses.txt");
    {
        std::ofstream fout(sf), wout(wf);
        fout << "# Layer-1 Sound Abstract Handoff Seeds (" << all_seeds.size() << " distinct)\n";
        wout << "# Concrete Witness FENs & Lines for Layer-1 Handoff Seeds\n";
        int idx = 0;
        for (const auto& [seed, cnt] : all_seeds) {
            idx++;
            fout << seed << "\n";
            const auto& [fen, line] = all_witness[seed];
            wout << idx << "\t" << cnt << "\t" << fen << "\t" << line << "\t" << seed << "\n";
        }
    }

    double dt = std::chrono::duration<double>(std::chrono::steady_clock::now() - t0).count();
    std::cout << "\n=== LAYER 1 SUMMARY (" << (white_only ? "WHITE-ONLY" : "BOTH COLORS 1+20") << ") | t=" << dt << "s ===\n";
    std::cout << "Total unique nodes: " << tot_nodes << " | dup hits: " << tot_dups
              << " | max_ply: " << max_ply << "\n";
    std::cout << "Cap4 leaves: " << tot_cap4 << " | Black no-move: " << tot_bnm
              << " | Handoff leaves: " << tot_ho << "\n";
    std::cout << "Distinct abstract handoff seeds: " << all_seeds.size() << " | FAILURES: " << tot_fail << "\n";
    std::cout << "Exported: " << sf << " & " << wf << "\n";
    return tot_fail == 0 ? 0 : 1;
}
