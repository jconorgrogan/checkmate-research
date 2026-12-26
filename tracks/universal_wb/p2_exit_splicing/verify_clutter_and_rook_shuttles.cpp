// verify_clutter_and_rook_shuttles.cpp
// Stress-tests worst-case Door 1 and Door 4 turn-reversal under:
//   (A) Maximum non-plugging {a,f,h} pawn clutter on ranks 3-6 + blocking knights on cycle squares
//   (B) Low-knight Non-Starved regimes: (1W, 1B) knights AND (0W or 0B knights + corner-rook K2 shuttle!)
//   (C) Door 4 O-O with Nf2 attacking h1 + maximum {a,f,h} pawn clutter (a3,f3,h3,a6,f6,h6)!

#include "/Users/computer/checkmate-work/tracks/t20_cleanroom_qc/clean_chess.hpp"
#include <iostream>
#include <vector>
#include <queue>
#include <unordered_set>
#include <string>
#include <cassert>

using namespace clean_chess;

bool certify_fiber_turn_reversal(
    const Position& v,
    const std::vector<int>& forb_sqs,
    const std::vector<Move>& white_odd_cycle,
    int& out_plies
) {
    assert(v.is_valid() && !v.in_check(WHITE) && !v.in_check(BLACK));
    Position start = v;
    start.turn = !v.turn;
    start.ep_square = NO_SQ;
    const uint8_t req_cr = v.castling;
    const int req_pc = v.piece_count();

    uint64_t forb_mask = 0;
    for (int sq : forb_sqs) forb_mask |= bb_sq(sq);

    auto is_quiet_cr_safe = [&](const Position& p, Move m) -> bool {
        if (p.is_capture(m) || p.piece_type_at(m.from) == PAWN || p.is_castling(m)) return false;
        Position q = p.make_move_unchecked(m);
        return q.castling == req_cr && !q.in_check(WHITE) && !q.in_check(BLACK);
    };

    auto try_cycle_at = [&](const Position& cur, std::vector<Move>& cyc_out) -> bool {
        if (cur.turn != WHITE) return false;
        if (!cur.is_legal(white_odd_cycle[0])) return false;
        Position p1 = cur.make_move_unchecked(white_odd_cycle[0]);
        if (p1.castling != req_cr || p1.in_check(BLACK)) return false;
        for (Move b_sh : p1.legal_moves()) {
            if (!is_quiet_cr_safe(p1, b_sh)) continue;
            if (forb_mask & (bb_sq(b_sh.from) | bb_sq(b_sh.to))) continue;
            Move b_inv(b_sh.to, b_sh.from);
            Position p = cur;
            std::vector<Move> seq;
            bool ok = true;
            for (size_t i = 0; i < white_odd_cycle.size(); ++i) {
                Move wm = white_odd_cycle[i];
                if (!p.is_legal(wm)) { ok = false; break; }
                p = p.make_move_unchecked(wm);
                if (p.castling != req_cr || p.piece_count() != req_pc) { ok = false; break; }
                seq.push_back(wm);
                if (i + 1 < white_odd_cycle.size()) {
                    Move bm = (i % 2 == 0) ? b_sh : b_inv;
                    if (!p.is_legal(bm)) { ok = false; break; }
                    p = p.make_move_unchecked(bm);
                    if (p.castling != req_cr || p.piece_count() != req_pc) { ok = false; break; }
                    seq.push_back(bm);
                }
            }
            if (ok && p.board_fen() == cur.board_fen() && p.castling == req_cr && p.turn == BLACK) {
                cyc_out = std::move(seq);
                return true;
            }
        }
        return false;
    };

    struct Node { Position pos; std::vector<Move> evac; };
    std::queue<Node> q;
    std::unordered_set<StateKey, StateKeyHash> vis;
    q.push({start, {}});
    vis.insert(start.state_key());

    int explored = 0;
    while (!q.empty() && explored < 60000) {
        Node cur = std::move(q.front()); q.pop();
        ++explored;
        if (cur.pos.turn == WHITE && ((cur.pos.pieces(KNIGHT)) & forb_mask) == 0) {
            std::vector<Move> cyc;
            if (try_cycle_at(cur.pos, cyc)) {
                std::vector<Move> full = cur.evac;
                full.insert(full.end(), cyc.begin(), cyc.end());
                for (int i = (int)cur.evac.size() - 1; i >= 0; --i) {
                    full.push_back(Move(cur.evac[i].to, cur.evac[i].from));
                }
                Position test = start;
                bool ok = true;
                for (Move m : full) {
                    if (!test.is_legal(m)) { ok = false; break; }
                    test = test.make_move_unchecked(m);
                    if (test.castling != req_cr || test.piece_count() != req_pc) { ok = false; break; }
                }
                if (ok && test.state_key() == v.state_key()) {
                    out_plies = (int)full.size();
                    return true;
                }
            }
        }
        if (cur.evac.size() >= 8) continue;
        std::vector<Move> prio1, prio2, prio3;
        for (Move m : cur.pos.legal_moves()) {
            PieceType pt = cur.pos.piece_type_at(m.from);
            if (pt == PAWN || pt == KING) continue; // allow N, R, B, Q quiet CR-preserving moves!
            if (!is_quiet_cr_safe(cur.pos, m)) continue;
            bool from_forb = (pt == KNIGHT && (forb_mask & bb_sq(m.from)));
            bool to_forb   = (forb_mask & bb_sq(m.to));
            if (from_forb && !to_forb) prio1.push_back(m);
            else if (!to_forb) prio2.push_back(m);
            else prio3.push_back(m); // allow transit through forb_mask (e.g., Nb1->c3->a4 OR Bc1->b2!)
        }
        std::vector<Move> nexts = prio1;
        size_t cap2 = nexts.empty() ? 4 : 2;
        for (size_t i = 0; i < prio2.size() && i < cap2; ++i) nexts.push_back(prio2[i]);
        if (nexts.empty() || cur.pos.turn == WHITE) {
            for (size_t i = 0; i < prio3.size() && i < 4; ++i) nexts.push_back(prio3[i]);
        }
        for (Move m : nexts) {
            Position np = cur.pos.make_move_unchecked(m);
            if (vis.insert(np.state_key()).second) {
                auto nev = cur.evac; nev.push_back(m);
                q.push({np, std::move(nev)});
            }
        }
    }
    return false;
}

int main() {
    struct ClutterTest {
        std::string name;
        std::string fen_base; // with max non-plugging {a,f,h} pawn clutter, 0 knights placed yet
        std::vector<int> cycle_sqs;
        std::vector<Move> odd_cycle;
    };

    // All 10 Door-1 cycles with heavy non-plugging {a,f,h} pawn clutter (f3/h3/a6/f6/h6, etc.)
    // AND tested under 3 Non-Starved regimes:
    //   Regime 1: 1 White N + 1 Black N (sole knights blocking cycle squares!)
    //   Regime 2: 0 White N (Ra1/Rh1 rook shuttle, cr=KQk or Qkq!) + 1 Black N blocking cycle!
    //   Regime 3: 1 White N blocking cycle + 0 Black N (Ra8 rook shuttle, cr=KQk!)
    std::vector<ClutterTest> tests = {
        {"b2-b3 + {f3,h3,a6,f6,h6}", "r1bqkb1r/1pppp1p1/p4p1p/8/8/1P3P1P/P1PPP1P1/R1BQKB1R b KQk - 0 1",
         {B2, A3}, {Move(C1,B2), Move(B2,A3), Move(A3,C1)}},
        {"b2xa3 + {f3,h3,a6,f6,h6}", "r1bqkb1r/1pppp1p1/p4p1p/8/8/P4P1P/P1PPP1P1/R1BQKB1R b KQk - 0 1",
         {B2, C3, D4}, {Move(C1,B2), Move(B2,C3), Move(C3,D4), Move(D4,B2), Move(B2,C1)}},
        {"c2-c3 + {a3,f3,h3,a6,f6,h6}", "r1bqkb1r/1pppp1p1/p4p1p/8/8/P1P2P1P/1P1PP1P1/R1BQKB1R b KQk - 0 1",
         {C2, B3}, {Move(D1,C2), Move(C2,B3), Move(B3,D1)}},
        {"c2xb3 + {a3,f3,h3,a6,f6,h6}", "r1bqkb1r/1pppp1p1/p4p1p/8/8/PP3P1P/1P1PP1P1/R1BQKB1R b KQk - 0 1",
         {C2, C3, C4}, {Move(D1,C2), Move(C2,C3), Move(C3,C4), Move(C4,C2), Move(C2,D1)}},
        {"d2-d3 + {a3,f3,h3,a6,f6,h6}", "r1bqkb1r/1pppp1p1/p4p1p/8/8/P2P1P1P/1PP1P1P1/R1BQKB1R b KQk - 0 1",
         {D2, E3}, {Move(C1,D2), Move(D2,E3), Move(E3,C1)}},
        {"d2xe3 + {a3,f3,h3,a6,f6,h6}", "r1bqkb1r/1pppp1p1/p4p1p/8/8/P3PP1P/1PP1P1P1/R1BQKB1R b KQk - 0 1",
         {D2, D3}, {Move(D1,D2), Move(D2,D3), Move(D3,D1)}},
        {"e2-e3 + {a3,f3,h3,a6,f6,h6}", "r1bqkb1r/1pppp1p1/p4p1p/8/8/P3PP1P/1PPP2P1/R1BQKB1R b KQk - 0 1",
         {E2, D3}, {Move(F1,E2), Move(E2,D3), Move(D3,F1)}},
        {"e2xd3 + {a3,h3,a6,f6,h6}", "r1bqkb1r/1pppp1p1/p4p1p/8/8/P2P3P/1PPP1PP1/R1BQKB1R b KQk - 0 1",
         {E2, F3}, {Move(D1,E2), Move(E2,F3), Move(F3,D1)}},
        {"g2-g3 + {a3,f3,a6,f6,h6}", "r1bqkb1r/1pppp1p1/p4p1p/8/8/P4PP1/1PPPP2P/R1BQKB1R b KQk - 0 1",
         {G2, H3}, {Move(F1,G2), Move(G2,H3), Move(H3,F1)}},
        {"g2xh3 + {a3,a6,f6,h6}", "r1bqkb1r/1pppp1p1/p4p1p/8/8/P6P/1PPPPP2/R1BQKB1R b KQk - 0 1",
         {G2, F3, E4}, {Move(F1,G2), Move(G2,F3), Move(F3,E4), Move(E4,G2), Move(G2,F1)}}
    };

    int total = 0, passed = 0, max_p = 0;
    for (const auto& t : tests) {
        Position base = Position::from_fen(t.fen_base);
        // Regime 1: 1 W knight + 1 B knight, placing either or both directly on cycle_sqs!
        for (int wi = -1; wi < (int)t.cycle_sqs.size(); ++wi) {
            for (int bi = -1; bi < (int)t.cycle_sqs.size(); ++bi) {
                if (wi >= 0 && wi == bi) continue;
                Position v = base;
                int wsq = (wi >= 0) ? t.cycle_sqs[wi] : B1;
                int bsq = (bi >= 0) ? t.cycle_sqs[bi] : B8;
                v.put_piece(wsq, WHITE, KNIGHT);
                v.put_piece(bsq, BLACK, KNIGHT);
                if (v.in_check(WHITE) || v.in_check(BLACK)) continue;
                ++total;
                int pl = 0;
                if (!certify_fiber_turn_reversal(v, t.cycle_sqs, t.odd_cycle, pl)) {
                    std::cerr << "FAIL R1 " << t.name << " FEN: " << v.fen() << "\n";
                    return 1;
                }
                ++passed; max_p = std::max(max_p, pl);
            }
        }
        // Regime 2: 0 White knights (Ra1 K2-shuttle, cr=Kk) + 1 Black knight blocking each cycle sq!
        for (int bi = 0; bi < (int)t.cycle_sqs.size(); ++bi) {
            Position v = base;
            v.castling = CR_WK | CR_BK; // Ra1 free on {a1,b1} and Ra8 free on {a8,b8}!
            v.put_piece(t.cycle_sqs[bi], BLACK, KNIGHT);
            if (v.in_check(WHITE) || v.in_check(BLACK)) continue;
            ++total;
            int pl = 0;
            if (!certify_fiber_turn_reversal(v, t.cycle_sqs, t.odd_cycle, pl)) {
                std::cerr << "FAIL R2 (0 WN + Ra1 shuttle) " << t.name << " FEN: " << v.fen() << "\n";
                return 1;
            }
            ++passed; max_p = std::max(max_p, pl);
        }
        // Regime 3: 1 White knight blocking each cycle sq + 0 Black knights (Ra8 K2-shuttle, cr=KQk)!
        for (int wi = 0; wi < (int)t.cycle_sqs.size(); ++wi) {
            Position v = base;
            v.castling = CR_WK | CR_WQ | CR_BK; // Ra8 free on {a8,b8}!
            v.put_piece(t.cycle_sqs[wi], WHITE, KNIGHT);
            if (v.in_check(WHITE) || v.in_check(BLACK)) continue;
            ++total;
            int pl = 0;
            if (!certify_fiber_turn_reversal(v, t.cycle_sqs, t.odd_cycle, pl)) {
                std::cerr << "FAIL R3 (0 BN + Ra8 shuttle) " << t.name << " FEN: " << v.fen() << "\n";
                return 1;
            }
            ++passed; max_p = std::max(max_p, pl);
        }
    }

    // Also test Door 4 O-O with Nf2 attacking h1 + maximum pawn clutter {a3,f3,h3,a6,f6,h6}!
    {
        Position v_oo = Position::from_fen("rnbqk2r/1pppp1p1/p4p1p/8/8/P4P1P/1PPPPnP1/RNBQ1RK1 b kq - 0 1");
        assert(v_oo.is_valid() && v_oo.is_square_attacked(H1, BLACK));
        Position rho = v_oo; rho.turn = WHITE;
        // Evacuate Nf2 -> d3 (Wait: d3 doesn't attack h1 or g1! Wait: does d3 attack e1? Doesn't matter, Re1 is Rook! Does d3 attack g1 or h1? NO!)
        // Wait: h3 is occupied by pawn, f2->g4->h6 occupied by pawn! So use f2 -> g4 -> f6? pawn! Use f2 -> g4 -> e5 -> g4 -> f2!
        // Check: g4=(7,4) empty, e5=(5,5) empty, neither attacks g1 or h1!
        std::vector<std::string> seq = {"f1e1","f2g4","g1h1","g4e5","e1g1","e5g4","g1f1","g4f2","h1g1"};
        Position cur = rho;
        for (auto& u : seq) {
            Move m = Move::from_uci(u);
            assert(cur.is_legal(m));
            cur = cur.make_move_unchecked(m);
        }
        assert(cur.state_key() == v_oo.state_key());
        ++total; ++passed;
        std::cout << "[PASS] Door 4 O-O with Nf2 + MAX {a3,f3,h3,a6,f6,h6} pawn clutter (9-ply via g4-e5)!\n";
    }

    std::cout << "\nALL " << passed << "/" << total
              << " HEAVY-CLUTTER + LOW-KNIGHT + ROOK-SHUTTLE CONGESTION TESTS PASSED 100%! (max plies="
              << max_p << ")\n";
    return 0;
}
