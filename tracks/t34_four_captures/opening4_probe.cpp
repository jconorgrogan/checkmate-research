// Refined C++20 Exact-Key DAG Opening Explorer for Four-Captures Theorem:
// Target 32-man fortress: h4, Nh3, Nc3, d3, Be3, Rc1 (6 moves!).
#include <iostream>
#include <vector>
#include <string>
#include <unordered_set>
#include <unordered_map>
#include <map>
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

static const U64 M_CRIT_EMPTY = mk("a1 b1 c1 d1 e1 f1 g1 h1 c2 d2 e2 f2 g2 h2 g3");
static const U64 M_G3 = mk("g3");
static const U64 M_KN_FORB = mk("b3 c4 e4");
static const U64 M_R1_CRIT = mk("b1 c1 d1 e1 f1 g1 d2 h2 g2 f2 e2 c2");

static const Move M_H2H4 = Move::from_uci("h2h4");
static const Move M_G1H3 = Move::from_uci("g1h3");
static const Move M_B1C3 = Move::from_uci("b1c3");
static const Move M_D2D3 = Move::from_uci("d2d3");
static const Move M_C1E3 = Move::from_uci("c1e3");
static const Move M_A1C1 = Move::from_uci("a1c1");
static const Move M_A2B3 = Move::from_uci("a2b3");
static const Move M_D3C4 = Move::from_uci("d3c4");
static const Move M_D3E4 = Move::from_uci("d3e4");
static const Move M_F2G3 = Move::from_uci("f2g3");

static const Move OPENING_RECAPS[] = {
    Move::from_uci("g1h3"), Move::from_uci("b1c3"), Move::from_uci("c1e3"),
    Move::from_uci("h1h4"), Move::from_uci("h1h3"), Move::from_uci("h1h2"),
    Move::from_uci("h1f1"), Move::from_uci("h1g1"),
    Move::from_uci("b2c3"), Move::from_uci("c2d3"), Move::from_uci("e2d3"),
    Move::from_uci("g2h3"), Move::from_uci("f1h3"), Move::from_uci("f1g2"),
    Move::from_uci("f1e2"), Move::from_uci("h3f2"), Move::from_uci("e3f2"),
    Move::from_uci("e3d2"), Move::from_uci("f2e3"), Move::from_uci("f2g3"),
    Move::from_uci("c1b2"), Move::from_uci("a1a2"), Move::from_uci("a1b1"),
    Move::from_uci("a1c1"), Move::from_uci("c1b1"), Move::from_uci("c1d1"),
    Move::from_uci("d1d2"), Move::from_uci("d1d3"), Move::from_uci("d1c2"),
    Move::from_uci("d1e2"), Move::from_uci("d1c1"), Move::from_uci("d1b1"),
    Move::from_uci("g2f3"), Move::from_uci("e2f3"),
    Move::from_uci("e1f2"), Move::from_uci("e1d1"), Move::from_uci("e1d2"), Move::from_uci("e1f1")
};

static const Move SHELL_ORDER[] = { M_H2H4, M_G1H3, M_B1C3, M_D2D3, M_C1E3, M_A1C1 };

Move choose_opening4(Board& b, int ply, bool& ok_out) {
    Move legal[256];
    int nl = b.gen_legal(legal);
    if (nl == 0) { ok_out = false; return Move(); }
    auto is_leg = [&](Move m) {
        for (int i = 0; i < nl; ++i) if (legal[i] == m) return true;
        return false;
    };
    int caps = 32 - b.men();
    // At 3 captures (29 men), ANY legal capture is capture 4 -> immediate draw!
    if (caps >= 3) {
        for (int i = 0; i < nl; ++i) {
            if (b.is_capture(legal[i])) { ok_out = true; return legal[i]; }
        }
    }
    bool chk = b.in_check(WHITE);
    for (Move m : OPENING_RECAPS) {
        if ((b.occ[BLACK] >> m.to()) & 1ULL) {
            if ((m == Move::from_uci("g2f3") || m == Move::from_uci("e2f3")) && !chk) continue;
            // Don't move a2->b3 or d3->c4 unless knight (handled below); OPENING_RECAPS only has critical squares
            if (is_leg(m)) { ok_out = true; return m; }
        }
    }
    // Clear Black knights on b3, c4, e4
    U64 bkn = b.bb[6 + KNIGHT];
    if ((bkn & sq_bb(parse_sq("b3"))) && is_leg(M_A2B3)) { ok_out = true; return M_A2B3; }
    if ((bkn & sq_bb(parse_sq("c4"))) && is_leg(M_D3C4)) { ok_out = true; return M_D3C4; }
    if ((bkn & sq_bb(parse_sq("e4"))) && is_leg(M_D3E4)) { ok_out = true; return M_D3E4; }

    // If King moved to f2 in opening, return to e1 if possible (just like Three-Captures)
    int wk = b.king_sq(WHITE);
    if (wk == parse_sq("f2")) {
        for (Move m : {M_G1H3, Move::from_uci("f2e1"), M_B1C3}) {
            if (is_leg(m)) { ok_out = true; return m; }
        }
    }

    if (chk) {
        for (Move m : {M_B1C3, Move::from_uci("c1d2"), Move::from_uci("e3d2"), M_C1E3, M_G1H3,
                       Move::from_uci("h3f2"), Move::from_uci("g2g3"), Move::from_uci("d1d2"),
                       Move::from_uci("f1e2"), Move::from_uci("c2c3")}) {
            if (is_leg(m)) { ok_out = true; return m; }
        }
        for (int i = 0; i < nl; ++i) if (b.is_capture(legal[i])) { ok_out = true; return legal[i]; }
        for (int i = 0; i < nl; ++i) if (b.sq_piece[legal[i].from()] != KING) { ok_out = true; return legal[i]; }
        ok_out = true;
        return legal[0];
    }

    // Build the 6-move fortress: h4, Nh3, Nc3, d3, Be3, Rc1
    for (Move m : SHELL_ORDER) {
        if (is_leg(m)) { ok_out = true; return m; }
    }
    // If Nc3 was lost and b2 gone, seal a5-e1 with Be3-d2 or Bc1-d2
    if (!(b.occ[WHITE] & sq_bb(parse_sq("c3")))) {
        for (Move m : {Move::from_uci("e3d2"), Move::from_uci("c1d2")}) {
            if (is_leg(m)) { ok_out = true; return m; }
        }
    }
    // If f2 was opened (e.g. f2xg3 or f2xe3), still finish shell or wait
    for (Move m : {Move::from_uci("h1g1"), Move::from_uci("g1h1"), Move::from_uci("a1b1"),
                   Move::from_uci("b1a1"), Move::from_uci("d1d2")}) {
        if (is_leg(m)) { ok_out = true; return m; }
    }
    ok_out = false;
    return Move();
}

int handoff_cat(Board& b) {
    int caps = 32 - b.men();
    if (caps >= 4) return 4;
    if (b.has_legal_ep()) return 0;
    int wk = b.king_sq(WHITE);
    // At 3 captures (29 men), hand off early as soon as critical squares are clear & core shield intact!
    if (caps == 3) {
        if (wk == parse_sq("e1") && !(b.occ[BLACK] & M_R1_CRIT)
            && (b.occ[WHITE] & sq_bb(parse_sq("e2")))
            && (b.occ[WHITE] & sq_bb(parse_sq("f2")))
            && (b.occ[WHITE] & sq_bb(parse_sq("c2")))
            && ((b.occ[WHITE] & sq_bb(parse_sq("c3"))) || (b.occ[WHITE] & sq_bb(parse_sq("d2"))))) {
            return 3;
        }
        if (wk == parse_sq("d1") && !(b.occ[BLACK] & mk("a1 b1 c1 d1 e1 f1 g1 h1 d2 d3 c3 a5 b4"))) {
            return 3;
        }
    }
    if (wk != parse_sq("e1")) return 0;
    // Notice: a2 and b2 are ALLOWED to have Black pieces (since Rc1 & Nc3 & c2 shield Ke1)!
    // Also a1 and h1 only exclude non-knights (or require clear if white rook absent).
    if (b.occ[BLACK] & (M_R1_CRIT | M_G3)) return 0;
    if (b.occ[BLACK] & mk("a1 h1") & ~b.bb[6 + KNIGHT]) return 0;
    if (b.bb[6 + KNIGHT] & M_KN_FORB) return 0;

    bool has_h4_or_gone = (b.bb[PAWN] & sq_bb(parse_sq("h4"))) || !(b.bb[PAWN] & sq_bb(parse_sq("h2")));
    bool has_nh3_or_gone = (b.bb[KNIGHT] & sq_bb(parse_sq("h3"))) || !(b.bb[KNIGHT] & sq_bb(parse_sq("g1")));
    bool has_nc3_or_gone = (b.bb[KNIGHT] & sq_bb(parse_sq("c3"))) || !(b.bb[KNIGHT] & sq_bb(parse_sq("b1")));
    bool has_d3_or_gone = (b.bb[PAWN] & sq_bb(parse_sq("d3"))) || !(b.bb[PAWN] & sq_bb(parse_sq("d2")));
    bool has_be3_or_gone = (b.bb[BISHOP] & sq_bb(parse_sq("e3"))) || !(b.bb[BISHOP] & sq_bb(parse_sq("c1")));
    bool has_rc1_or_gone = (b.bb[ROOK] & sq_bb(parse_sq("c1"))) || !(b.bb[ROOK] & sq_bb(parse_sq("a1")));
    if (has_h4_or_gone && has_nh3_or_gone && has_nc3_or_gone && has_d3_or_gone && has_be3_or_gone && has_rc1_or_gone) {
        return caps == 0 ? 10 : caps;
    }
    return 0;
}

int main() {
    auto t0 = std::chrono::steady_clock::now();
    Board b;
    std::unordered_set<ExactKey, ExactKeyHash> seen_keys;
    seen_keys.reserve(1 << 20);
    std::map<int, uint64_t> tally;
    std::map<std::pair<int, std::string>, uint64_t> shapes;
    uint64_t unique_nodes = 0, dup_hits = 0, failures = 0;

    auto dfs = [&](auto& self, int ply) -> void {
        if (b.men() <= 28) { tally[99]++; return; }
        if (ply > 18) {
            if (failures < 10) std::cout << "DEPTH_FAIL ply=" << ply << " men=" << b.men() << " fen=" << b.fen() << "\n";
            failures++;
            return;
        }
        ExactKey k = b.exact_key();
        if (!seen_keys.insert(k).second) { dup_hits++; return; }
        unique_nodes++;
        bool ok = false;
        Move m = choose_opening4(b, ply, ok);
        if (!ok) {
            if (failures < 10) std::cout << "NO_MOVE ply=" << ply << " men=" << b.men() << " fen=" << b.fen() << "\n";
            failures++;
            return;
        }
        Undo u;
        b.push(m, u);
        int cat = handoff_cat(b);
        if (cat) {
            tally[cat]++;
            if (cat != 4) shapes[{cat, b.white_desc()}]++;
        } else {
            Move reps[256];
            int nr = b.gen_legal(reps);
            if (nr == 0) { tally[98]++; }
            else {
                Undo u2;
                for (int i = 0; i < nr; ++i) {
                    b.push(reps[i], u2);
                    self(self, ply + 2);
                    b.pop(reps[i], u2);
                }
            }
        }
        b.pop(m, u);
    };

    dfs(dfs, 0);
    auto t1 = std::chrono::steady_clock::now();
    std::cout << "White-first opening4 probe in " << std::chrono::duration<double>(t1 - t0).count() << "s:\n";
    std::cout << "  unique_nodes=" << unique_nodes << " dup_hits=" << dup_hits << " failures=" << failures << "\n";
    for (auto& [k, v] : tally) std::cout << "  cat " << k << ": " << v << "\n";
    std::cout << "  distinct handoff shapes: " << shapes.size() << "\n";
    for (auto& [k, v] : shapes) {
        if (k.first == 10 || k.first == 1) std::cout << "    [" << k.first << "] " << v << " : " << k.second << "\n";
    }
    return 0;
}
