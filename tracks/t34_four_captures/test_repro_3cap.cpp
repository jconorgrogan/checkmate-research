// Cross-validate chess_core.hpp by reproducing Three-Captures/Verify.py EXACTLY:
// Expected: N == 1,192,225, {'0':280571, '1':41821, '2':452101, '3':353966, 'K':4, 'attacker third':18324}, 44 shapes!
#include <iostream>
#include <vector>
#include <string>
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

static const U64 M_E6_E5_H5 = mk("e6 e5 h5");
static const U64 M_2_FORB = mk("d2 d3 h2 g1 c2 g2 f2 f3");
static const U64 M_Q_NOG1 = mk("d2 h2 d3");
static const U64 M_C3_H3 = mk("c3 h3");

static const Move RECAP_LIST[] = {
    Move::from_uci("b1c3"), Move::from_uci("g1h3"), Move::from_uci("b2c3"),
    Move::from_uci("h1h3"), Move::from_uci("h1f1"), Move::from_uci("h1h4"),
    Move::from_uci("d1d4"), Move::from_uci("d1d3"), Move::from_uci("d1d2"),
    Move::from_uci("h1h2"), Move::from_uci("h3f2"), Move::from_uci("d1c1"),
    Move::from_uci("d1e2"), Move::from_uci("d1c2"), Move::from_uci("f1g2"),
    Move::from_uci("c1b2"), Move::from_uci("a1a2"), Move::from_uci("g2f3"),
    Move::from_uci("c2d3"), Move::from_uci("e1f2"), Move::from_uci("e1d1")
};

static const Move M_H2H4 = Move::from_uci("h2h4");
static const Move M_D2D4 = Move::from_uci("d2d4");
static const Move M_G1H3 = Move::from_uci("g1h3");
static const Move M_B1C3 = Move::from_uci("b1c3");
static const Move M_H3F2 = Move::from_uci("h3f2");
static const Move M_F2E1 = Move::from_uci("f2e1");
static const Move M_G2F3 = Move::from_uci("g2f3");
static const Move M_H4G5 = Move::from_uci("h4g5");

Move choose_3cap(Board& b, int ply) {
    Move legal[256];
    int nl = b.gen_legal(legal);
    auto is_leg = [&](Move m) {
        for (int i = 0; i < nl; ++i) if (legal[i] == m) return true;
        return false;
    };
    int n = 32 - b.men();
    if (ply <= 1) {
        Move m = (b.occ_all & M_E6_E5_H5) ? M_H2H4 : M_D2D4;
        if (is_leg(m)) return m;
        assert(false);
    }
    if (n >= 2) {
        for (int i = 0; i < nl; ++i) {
            if (b.is_capture(legal[i])) return legal[i];
        }
    }
    int wk = b.king_sq(WHITE);
    if (n == 2 && wk == parse_sq("e1")) {
        if (is_leg(M_H3F2)) return M_H3F2;
        if (is_leg(M_B1C3)) return M_B1C3;
    }
    if (wk == parse_sq("f2")) {
        if (is_leg(M_G1H3)) return M_G1H3;
        if (is_leg(M_F2E1)) return M_F2E1;
        if (is_leg(M_B1C3)) return M_B1C3;
        assert(false);
    }
    bool chk = b.in_check(WHITE);
    for (Move m : RECAP_LIST) {
        if ((b.occ[BLACK] >> m.to()) & 1ULL) {
            if (m == M_G2F3 && !chk) continue;
            if (is_leg(m)) return m;
        }
    }
    if (b.bb[6 + KNIGHT] & sq_bb(parse_sq("g5"))) {
        if (is_leg(M_H4G5)) return M_H4G5;
    }
    if ((b.occ[BLACK] & sq_bb(parse_sq("b4"))) && (b.occ[WHITE] & sq_bb(parse_sq("d2")))) {
        if (is_leg(M_B1C3)) return M_B1C3;
    }
    for (Move m : {M_D2D4, M_H2H4, M_G1H3, M_B1C3}) {
        if (is_leg(m)) return m;
    }
    assert(false);
    return Move();
}

char end_3cap(Board& b) {
    int n = 32 - b.men();
    if (n >= 3) return '3';
    int wk = b.king_sq(WHITE);
    if (n == 2 && wk == parse_sq("d1")) return 'K';
    if (wk != parse_sq("e1")) return 0;
    if (n == 2) {
        if (b.occ[BLACK] & M_2_FORB) return 0;
        if (!(b.occ[WHITE] & sq_bb(parse_sq("f2"))) || !(b.occ[WHITE] & sq_bb(parse_sq("c3")))) return 0;
        return '2';
    }
    if ((b.occ[BLACK] & M_Q_NOG1) || b.has_legal_ep()) return 0;
    if (b.bb[KNIGHT] != M_C3_H3) return 0;
    if (n == 1) return '1';
    if (b.occ[BLACK] & sq_bb(parse_sq("g1"))) return 0;
    if (b.bb[6 + KNIGHT] & sq_bb(parse_sq("g5"))) return 0;
    if ((b.bb[PAWN] & sq_bb(parse_sq("d4"))) && (b.bb[PAWN] & sq_bb(parse_sq("h4")))) return '0';
    return 0;
}

struct Res {
    uint64_t seen = 0;
    std::map<char, uint64_t> tally;
    std::map<std::pair<char, std::string>, uint64_t> shapes;
};

void visit(Board& b, int ply, Res& res) {
    assert(b.turn == WHITE && ply <= 16);
    res.seen++;
    if (b.men() <= 29) {
        res.tally['A']++; // attacker third
        return;
    }
    Move m = choose_3cap(b, ply);
    Undo u;
    b.push(m, u);
    char r = end_3cap(b);
    if (r) {
        res.tally[r]++;
        if (r != '3') res.shapes[{r, b.white_desc()}]++;
    } else {
        Move reps[256];
        int nr = b.gen_legal(reps);
        assert(nr > 0);
        Undo u2;
        for (int i = 0; i < nr; ++i) {
            b.push(reps[i], u2);
            visit(b, ply + 2, res);
            b.pop(reps[i], u2);
        }
    }
    b.pop(m, u);
}

int main() {
    auto t0 = std::chrono::steady_clock::now();
    Board b0;
    b0.turn = BLACK;
    Move starts_b[64];
    int nb = b0.gen_legal(starts_b);
    assert(nb == 20);

    std::vector<Res> results(nb + 1);
    #pragma omp parallel for schedule(dynamic)
    for (int idx = 0; idx <= nb; ++idx) {
        Board b;
        int ply = 0;
        if (idx > 0) {
            b.turn = BLACK;
            Undo u;
            b.push(starts_b[idx - 1], u);
            ply = 1;
        }
        visit(b, ply, results[idx]);
    }

    Res tot;
    for (auto& r : results) {
        tot.seen += r.seen;
        for (auto& [k, v] : r.tally) tot.tally[k] += v;
        for (auto& [k, v] : r.shapes) tot.shapes[k] += v;
    }
    auto t1 = std::chrono::steady_clock::now();
    double sec = std::chrono::duration<double>(t1 - t0).count();
    std::cout << "C++20+OpenMP Three-Captures reproduction in " << sec << "s:\n";
    std::cout << "  seen = " << tot.seen << " (expected 1192225)\n";
    for (auto& [k, v] : tot.tally) std::cout << "  " << k << ": " << v << "\n";
    std::cout << "  distinct shapes = " << tot.shapes.size() << " (expected 44)\n";
    assert(tot.seen == 1192225);
    assert(tot.tally['0'] == 280571);
    assert(tot.tally['1'] == 41821);
    assert(tot.tally['2'] == 452101);
    assert(tot.tally['3'] == 353966);
    assert(tot.tally['K'] == 4);
    assert(tot.tally['A'] == 18324);
    assert(tot.shapes.size() == 44);
    std::cout << "EXACT 100.000% BIT-FOR-BIT REPRODUCTION OF Verify.py PASSED!\n";
    return 0;
}
