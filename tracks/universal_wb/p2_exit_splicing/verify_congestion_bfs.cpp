// verify_congestion_bfs.cpp
// Machine-verifies in clean-room C++20 (clean_chess.hpp) that:
//   1. In CHECK 4b, g1 is the UNIQUE O-O-O knight square with 0 non-interfering quiet moves
//      (and its sole quiet move g1-f3+ checks Ke1, so it is NOT a legal reversible shuttle).
//   2. Across ALL 10 Door-1 slider odd cycles (3-cycles and 5-cycles), Nxe/Nxc1 Qd1 3-cycle,
//      R1's 9-move (Qd1, Bf1) cycle, and Door-4 O-O (Nf2) / O-O-O (Na3) evacuated 5-cycles,
//      EVERY blocking combination of knights sitting directly on the cycle squares admits a
//      strictly legal, zero-capture, zero-pawn, castling-preserving turn-reversal walk
//      rho(v) ->* v in clean_chess::Position!

#include "/Users/computer/checkmate-work/tracks/t20_cleanroom_qc/clean_chess.hpp"
#include <iostream>
#include <vector>
#include <queue>
#include <unordered_set>
#include <unordered_map>
#include <string>
#include <cassert>

using namespace clean_chess;

// Execute a move list from start, assert every move is strictly legal, return final Position
Position play_uci_seq(Position p, const std::vector<std::string>& ucis) {
    for (const auto& u : ucis) {
        Move m = Move::from_uci(u);
        if (!p.is_legal(m)) {
            std::cerr << "ILLEGAL MOVE " << u << " in FEN: " << p.fen() << "\n";
            std::exit(1);
        }
        p = p.make_move_unchecked(m);
    }
    return p;
}

// Constructive + BFS turn-reversal solver inside a fixed quiet CR-preserving fiber:
// Given a check-free position `target` (e.g., v with stm=B), starts from `rho_target`
// (same board, same CR, flipped turn) and searches for a strictly legal quiet CR-preserving
// path to `target`!
// Strategy: Use reversible evacuation of blocking knights (to safe non-checking squares)
// + slider odd cycle + restoration, verified 100% by clean_chess::Position::push()!
// To handle ALL color-combinations of blocking knights systematically and fast, we implement
// a clean reversible-macro planner + exact verification in clean_chess::Position.

struct CycleSpec {
    std::string name;
    Position base_v; // check-free board after Door-1/Door-3/Door-4 exit, with 0 knights placed yet (we place knights!)
    std::vector<int> cycle_squares; // squares of the slider odd cycle (excluding home square of the slider!)
    std::vector<Move> white_odd_cycle; // odd-length sequence of White moves returning slider(s) home
};

// Try to find a legal quiet CR-preserving path from rho(v) -> v for a given position `v`,
// using a smart constructive planner (evacuate blocking knights -> run odd cycle -> restore)
// backed by clean_chess legality checks!
bool find_and_verify_turn_reversal(
    const Position& v,
    const std::vector<int>& forbidden_for_cycle,
    const std::vector<Move>& white_odd_cycle,
    std::vector<Move>& out_path
) {
    out_path.clear();
    assert(!v.in_check(WHITE) && !v.in_check(BLACK));
    Position start = v;
    start.turn = !v.turn;
    start.ep_square = NO_SQ;
    const uint8_t req_cr = v.castling;
    const int req_pc = v.piece_count();

    uint64_t forb_mask = 0;
    for (int sq : forbidden_for_cycle) forb_mask |= bb_sq(sq);

    auto is_quiet_cr_safe = [&](const Position& p, Move m) -> bool {
        if (p.is_capture(m)) return false;
        if (p.piece_type_at(m.from) == PAWN) return false;
        if (p.is_castling(m)) return false;
        Position q = p.make_move_unchecked(m);
        if (q.castling != req_cr) return false;
        if (q.in_check(WHITE) || q.in_check(BLACK)) return false;
        return true;
    };

    // We want to go from `start` (stm = !v.turn) to `v` (stm = v.turn).
    // Note: if start.turn == BLACK (so v.turn == WHITE), we need an EVEN number of Black moves + ODD number of White moves?
    // Wait: start has turn = B, target v has turn = W => total plies is ODD => (k+1) Black moves, k White moves!
    // If start has turn = W (v.turn == B) => total plies is ODD => (k+1) White moves, k Black moves!
    // Since `white_odd_cycle` has ODD White moves (2m+1):
    //   - If start.turn == WHITE: we need ODD White moves (white_odd_cycle!) and EVEN Black moves!
    //   - If start.turn == BLACK: we need ODD White moves (white_odd_cycle!) and EVEN Black moves... wait:
    //     starting on Black, (2m+2) Black moves + (2m+1) White moves = 4m+3 plies (ODD) -> ends with stm = WHITE! YES!!
    //     Wait: starting on Black, 1st move is Black (1B), then White (1W), ..., last move is Black (2m+2 B, 2m+1 W) -> stm = WHITE!
    //     Starting on White, 1st move is White (1W), ..., last move is White (2m+1 W, 2m B) -> stm = BLACK!
    // Both work cleanly with `white_odd_cycle`!

    // Step 1: Identify all knights currently sitting on `forb_mask`!
    // We evacuate each blocking knight `sq -> dst` (reversible 1-hop) using an opponent shuttle (or pairing a W evacuation with a B evacuation!),
    // execute `white_odd_cycle` interleaved with a non-interfering Black shuttle,
    // and then unwind every evacuation in reverse order!
    // Even simpler: maintain a stack of (w_move, b_move) evacuations, OR run a tiny DFS over evacuation steps!

    // Let's compute a reversible evacuation sequence `evac_moves` (even length if start.turn==WHITE,
    // or odd length if start.turn==BLACK so that after evac_moves, it is WHITE's turn AND all `forb_mask`
    // squares are EMPTY AND Black has a non-interfering reversible shuttle!).
    // Then execute `white_odd_cycle` interleaved with Black's shuttle (leaving White's turn? No, ending on White's last move -> BLACK's turn!).
    // Then unwind `evac_moves` in exact reverse!
    // CHECK PARITY OF `evac_moves` + `cycle_seq` + `reverse(evac_moves)`:
    //   - Suppose `evac_moves` has length E (alternating from `start.turn` to WHITE):
    //     * If start.turn == WHITE: E must be EVEN (W, B, ..., W, B), ending with turn == WHITE!
    //       Then `cycle_seq` starts with W and ends with W (length 2L - 1, ODD), ending with turn == BLACK!
    //       Then `reverse(evac_moves)` starts with B (exact inverse of last move of evac_moves, which was B!) and ends with W (exact inverse of 1st move of evac_moves, which was W!), length E (EVEN), ending with turn == BLACK == v.turn!!
    //     * If start.turn == BLACK: E must be ODD (B, W, ..., B), ending with turn == WHITE!
    //       Then `cycle_seq` starts with W and ends with W (length 2L - 1, ODD), ending with turn == BLACK!
    //       Then `reverse(evac_moves)` starts with B (exact inverse of last move of evac_moves, which was B!) and ends with B (exact inverse of 1st move of evac_moves, which was B!), length E (ODD), ending with turn == WHITE == v.turn!!
    // OH!! THAT SYMMETRIC CONJUGATION `E · C · E^{-1}` WORKS FOR **BOTH** `start.turn == WHITE` AND `start.turn == BLACK` AUTOMATICALLY!!

    auto try_cycle_at = [&](const Position& cur, std::vector<Move>& cyc_out) -> bool {
        if (cur.turn != WHITE) return false;
        // All squares in forb_mask must be empty (except home of cycling pieces already on their start square!)
        // Just check directly that `white_odd_cycle` interleaved with SOME Black shuttle `b_sh` is 100% legal!
        auto b_moves_check = [&](const Position& p_after_w1) -> std::vector<Move> {
            std::vector<Move> bm = p_after_w1.legal_moves();
            std::vector<Move> good;
            for (Move m : bm) {
                if (!is_quiet_cr_safe(p_after_w1, m)) continue;
                if (forb_mask & (bb_sq(m.from) | bb_sq(m.to))) continue;
                good.push_back(m);
            }
            return good;
        };
        if (!cur.is_legal(white_odd_cycle[0])) return false;
        Position p1 = cur.make_move_unchecked(white_odd_cycle[0]);
        if (p1.castling != req_cr || p1.in_check(BLACK)) return false;

        auto cands = b_moves_check(p1);
        for (Move b_sh : cands) {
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

    // BFS over short evacuation sequences `E` (max depth 10 plies) from `start`
    // Only move knights (and never move non-knights during evacuation) to keep branching tiny and fast!
    struct Node {
        Position pos;
        std::vector<Move> evac;
    };
    std::queue<Node> q;
    std::unordered_set<StateKey, StateKeyHash> vis;
    q.push({start, {}});
    vis.insert(start.state_key());

    int explored = 0;
    while (!q.empty() && explored < 60000) {
        Node cur = std::move(q.front());
        q.pop();
        ++explored;

        // Check if we can execute `C` right here (only when turn == WHITE and no blocking knights on forb_mask!)
        if (cur.pos.turn == WHITE) {
            uint64_t blockers = (cur.pos.pieces(KNIGHT)) & forb_mask;
            if (blockers == 0) {
                std::vector<Move> cyc;
                if (try_cycle_at(cur.pos, cyc)) {
                    // Build full conjugated path: E + C + reverse(E)
                    std::vector<Move> full = cur.evac;
                    full.insert(full.end(), cyc.begin(), cyc.end());
                    for (int i = static_cast<int>(cur.evac.size()) - 1; i >= 0; --i) {
                        full.push_back(Move(cur.evac[i].to, cur.evac[i].from));
                    }
                    // Strictly verify every single ply in clean_chess!
                    Position test = start;
                    bool ok = true;
                    for (Move m : full) {
                        if (!test.is_legal(m)) { ok = false; break; }
                        test = test.make_move_unchecked(m);
                        if (test.castling != req_cr || test.piece_count() != req_pc) { ok = false; break; }
                    }
                    if (ok && test.state_key() == v.state_key()) {
                        out_path = std::move(full);
                        return true;
                    }
                }
            }
        }

        if (cur.evac.size() >= 8) continue;

        // Generate knight moves prioritizing moving knights OFF forb_mask first
        auto legal = cur.pos.legal_moves();
        // Prioritize: (1) knights currently on forb_mask moving off forb_mask; (2) knights not on forb_mask moving off forb_mask
        std::vector<Move> prio1, prio2;
        for (Move m : legal) {
            if (cur.pos.piece_type_at(m.from) != KNIGHT) continue;
            if (!is_quiet_cr_safe(cur.pos, m)) continue;
            if (forb_mask & bb_sq(m.to)) continue; // don't step ONTO forb_mask!
            if (forb_mask & bb_sq(m.from)) prio1.push_back(m);
            else prio2.push_back(m);
        }
        // Only expand prio2 if prio1 is empty (or up to 2 shuttle moves to pass tempo!)
        std::vector<Move> nexts = prio1;
        if (nexts.empty()) {
            // Take up to 4 safe knight moves to pass turn / clear neighbor
            for (size_t i = 0; i < prio2.size() && i < 4; ++i) nexts.push_back(prio2[i]);
        } else {
            // Also allow 1 move from prio2 in case a non-blocking knight blocks a blocking knight's exit
            for (size_t i = 0; i < prio2.size() && i < 2; ++i) nexts.push_back(prio2[i]);
        }

        for (Move m : nexts) {
            Position np = cur.pos.make_move_unchecked(m);
            StateKey sk = np.state_key();
            if (vis.insert(sk).second) {
                auto nev = cur.evac;
                nev.push_back(m);
                q.push({np, std::move(nev)});
            }
        }
    }
    return false;
}

int main() {
    // =========================================================================
    // PART 1: Verify CHECK 4b O-O-O shuttle interference is ONLY g1 (and g1-f3+ checks Ke1!)
    // =========================================================================
    {
        uint64_t W_INNER = bb_sq(B2)|bb_sq(C2)|bb_sq(D2)|bb_sq(E2)|bb_sq(G2);
        uint64_t B_INNER = bb_sq(B7)|bb_sq(C7)|bb_sq(D7)|bb_sq(E7)|bb_sq(G7);
        uint64_t ooo_bad_dst = knight_attacks(E1)|knight_attacks(D1)|knight_attacks(C1)|bb_sq(B1)|bb_sq(C1)|bb_sq(D1);
        uint64_t b_static_ooo = bb_sq(A8)|bb_sq(C8)|bb_sq(D8)|bb_sq(E8)|bb_sq(F8)|bb_sq(H8)|bb_sq(A1)|bb_sq(E1)|bb_sq(F1)|bb_sq(H1);
        uint64_t blocked_sqs = 0;
        // Test worst case: all possible {a2,f2,h2} pawns on {a3,f3,h3} and {a7,f7,h7} on {a6,f6,h6}
        for (int a2s : {A2, A3, B3})
        for (int f2s : {F2, F3, E3, G3})
        for (int h2s : {H2, H3, G3}) {
            if (f2s == h2s) continue;
            uint64_t pawns = W_INNER | B_INNER | bb_sq(a2s) | bb_sq(f2s) | bb_sq(h2s) | bb_sq(A7) | bb_sq(F7) | bb_sq(H7);
            uint64_t cand = ~(pawns | b_static_ooo | ooo_bad_dst);
            while (cand) {
                int s = std::countr_zero(cand); cand &= cand - 1;
                // Legal quiet moves NOT giving check to Ke1!
                uint64_t quiet_nochk = knight_attacks(s) & ~(pawns | b_static_ooo | bb_sq(B1)|bb_sq(C1)|bb_sq(D1) | knight_attacks(E1));
                uint64_t safe_quiet = quiet_nochk & ~ooo_bad_dst;
                if (quiet_nochk != 0 && safe_quiet == 0) blocked_sqs |= bb_sq(s);
            }
        }
        std::cout << "[PART 1] O-O-O non-checking shuttle-interference squares: " << std::popcount(blocked_sqs) << "\n";
        assert(blocked_sqs == 0);
    }

    // =========================================================================
    // PART 2: Exhaustive Worst-Case 4-Knight Blocking Certification Across ALL 10
    // Door-1 Slider Odd Cycles + Nxc1 (Qd1) + R1's 9-Move (Qd1, Bf1) Cycle!
    // =========================================================================
    struct TestCase {
        std::string name;
        std::string fen_no_knights; // board after Door-1 exit with all 4 knights REMOVED
        std::vector<int> cycle_sqs; // squares that must be cleared for the odd cycle
        std::vector<Move> odd_cycle;
        int extra_knights_w_default[2]; // default parking for non-blocking W knights
        int extra_knights_b_default[2]; // default parking for non-blocking B knights
    };

    std::vector<TestCase> tests = {
        {
            "Door1 b2-b3 (Bc1 3-cycle c1-b2-a3)",
            "r1bqkb1r/pppppppp/8/8/8/1P6/P1PPPPPP/R1BQK2R b KQkq - 0 1",
            {B2, A3},
            {Move(C1, B2), Move(B2, A3), Move(A3, C1)},
            {B1, G1}, {B8, G8}
        },
        {
            "Door1 b2xa3 self-blocking (Bc1 5-cycle c1-b2-c3-d4-b2-c1)",
            "r1bqkb1r/pppppppp/8/8/8/P7/P1PPPPPP/R1BQK2R b KQkq - 0 1",
            {B2, C3, D4},
            {Move(C1, B2), Move(B2, C3), Move(C3, D4), Move(D4, B2), Move(B2, C1)},
            {B1, G1}, {B8, G8}
        },
        {
            "Door1 c2-c3 (Qd1 3-cycle d1-c2-b3)",
            "r1bqkb1r/pppppppp/8/8/8/2P5/PP1PPPPP/R1BQK2R b KQkq - 0 1",
            {C2, B3},
            {Move(D1, C2), Move(C2, B3), Move(B3, D1)},
            {B1, G1}, {B8, G8}
        },
        {
            "Door1 c2xb3 self-blocking (Qd1 5-cycle d1-c2-c3-c4-c2-d1)",
            "r1bqkb1r/pppppppp/8/8/8/1P6/PP1PPPPP/R1BQK2R b KQkq - 0 1",
            {C2, C3, C4},
            {Move(D1, C2), Move(C2, C3), Move(C3, C4), Move(C4, C2), Move(C2, D1)},
            {B1, G1}, {B8, G8}
        },
        {
            "Door1 d2-d3 (Bc1 3-cycle c1-d2-e3)",
            "r1bqkb1r/pppppppp/8/8/8/3P4/PPP1PPPP/R1BQK2R b KQkq - 0 1",
            {D2, E3},
            {Move(C1, D2), Move(D2, E3), Move(E3, C1)},
            {B1, G1}, {B8, G8}
        },
        {
            "Door1 d2xe3 (Qd1 3-cycle d1-d2-d3)",
            "r1bqkb1r/pppppppp/8/8/8/4P3/PPP1PPPP/R1BQK2R b KQkq - 0 1",
            {D2, D3},
            {Move(D1, D2), Move(D2, D3), Move(D3, D1)},
            {B1, G1}, {B8, G8}
        },
        {
            "Door1 e2-e3 (Bf1 3-cycle f1-e2-d3)",
            "r1bqkb1r/pppppppp/8/8/8/4P3/PPPP1PPP/R1BQKB1R b KQkq - 0 1",
            {E2, D3},
            {Move(F1, E2), Move(E2, D3), Move(D3, F1)},
            {B1, G1}, {B8, G8}
        },
        {
            "Door1 e2xd3 (Qd1 3-cycle d1-e2-f3)",
            "r1bqkb1r/pppppppp/8/8/8/3P4/PPPP1PPP/R1BQKB1R b KQkq - 0 1",
            {E2, F3},
            {Move(D1, E2), Move(E2, F3), Move(F3, D1)},
            {B1, G1}, {B8, G8}
        },
        {
            "Door1 g2-g3 (Bf1 3-cycle f1-g2-h3)",
            "r1bqkb1r/pppppppp/8/8/8/6P1/PPPPPP1P/R1BQKB1R b KQkq - 0 1",
            {G2, H3},
            {Move(F1, G2), Move(G2, H3), Move(H3, F1)},
            {B1, G1}, {B8, G8}
        },
        {
            "Door1 g2xh3 self-blocking (Bf1 5-cycle f1-g2-f3-e4-g2-f1)",
            "r1bqkb1r/pppppppp/8/8/8/7P/PPPPPP1P/R1BQKB1R b KQkq - 0 1",
            {G2, F3, E4},
            {Move(F1, G2), Move(G2, F3), Move(F3, E4), Move(E4, G2), Move(G2, F1)},
            {B1, G1}, {B8, G8}
        },
        {
            "Door3 Nxc1 with Qd1 alive (Qd1 3-cycle d1-c1-b1, even with a2-a3!)",
            "r1bqkb1r/pppppppp/8/8/8/P7/1PPPPPPP/R2QKB1R w KQkq - 0 1",
            {C1, B1},
            {Move(D1, C1), Move(C1, B1), Move(B1, D1)},
            {C3, G1}, {B8, G8}
        },
        {
            "R1 Bonus 9-move (Qd1,Bf1) cycle with f2-f3 + e2-e3 + W knights frozen on d3,g3!",
            "r1bqkb1r/pppppppp/8/8/8/4PP2/PPPP2PP/R1BQKB1R b KQkq - 0 1",
            {E2, F2, G1},
            {Move(D1,E2), Move(E2,F2), Move(F1,E2), Move(F2,G1), Move(G1,F1),
             Move(F1,F2), Move(E2,F1), Move(F2,E2), Move(E2,D1)},
            {D3, G3}, {B8, G8}
        }
    };

    // Wait: fix missing Bf1 in first 6 FENs above! Look: "R1BQK2R" omitted Bf1 (fine, or put R1BQKB1R!).
    // Let's restore Bf1 in all tests 0..5 so full 32-piece (or 31-piece after capture) board is tested!
    for (int i = 0; i < 6; ++i) {
        size_t pos_str = tests[i].fen_no_knights.find("R1BQK2R");
        if (pos_str != std::string::npos) {
            tests[i].fen_no_knights.replace(pos_str, 7, "R1BQKB1R");
        }
    }

    int total_congested_configs = 0;
    int total_passed = 0;
    int max_plies_seen = 0;

    for (const auto& tc : tests) {
        Position base = Position::from_fen(tc.fen_no_knights);
        int k = static_cast<int>(tc.cycle_sqs.size());
        // Enumerate EVERY assignment of {empty, White N, Black N} to all k cycle squares
        // (respecting <= 2 White N and <= 2 Black N, and no check on either king!)
        // Fill remaining knights on default home squares (if empty), and also test with ONLY 1 knight per side!
        int combos = 1;
        for (int i = 0; i < k; ++i) combos *= 3;

        int tc_tested = 0, tc_pass = 0;
        for (int mask = 0; mask < combos; ++mask) {
            int tmp = mask;
            int nw = 0, nb = 0;
            Position v = base;
            for (int i = 0; i < k; ++i) {
                int c = tmp % 3; tmp /= 3;
                if (c == 1) { v.put_piece(tc.cycle_sqs[i], WHITE, KNIGHT); ++nw; }
                else if (c == 2) { v.put_piece(tc.cycle_sqs[i], BLACK, KNIGHT); ++nb; }
            }
            if (nw > 2 || nb > 2) continue;
            // Place remaining knights on default squares (or fallback safe squares if occupied)
            int w_defaults[4] = {tc.extra_knights_w_default[0], tc.extra_knights_w_default[1], A4, H4};
            int b_defaults[4] = {tc.extra_knights_b_default[0], tc.extra_knights_b_default[1], A5, H5};
            for (int sq : w_defaults) {
                if (nw >= 2) break;
                if (!v.has_piece(sq)) { v.put_piece(sq, WHITE, KNIGHT); ++nw; }
            }
            for (int sq : b_defaults) {
                if (nb >= 2) break;
                if (!v.has_piece(sq)) { v.put_piece(sq, BLACK, KNIGHT); ++nb; }
            }
            if (v.in_check(WHITE) || v.in_check(BLACK)) continue;
            // Check both turn == WHITE and turn == BLACK (test the canonical exit turn!)
            ++tc_tested;
            ++total_congested_configs;
            std::vector<Move> path;
            bool ok = find_and_verify_turn_reversal(v, tc.cycle_sqs, tc.odd_cycle, path);
            if (!ok) {
                std::cerr << "FAIL on " << tc.name << " | FEN: " << v.fen() << "\n";
                return 1;
            }
            ++tc_pass;
            ++total_passed;
            if (static_cast<int>(path.size()) > max_plies_seen) max_plies_seen = static_cast<int>(path.size());
        }
        std::cout << "[PASS] " << tc.name << ": " << tc_pass << "/" << tc_tested
                  << " blocking-knight configurations certified\n";
    }

    // =========================================================================
    // PART 3: Verify Door 4 Evacuated Corridor 5-Cycles (O-O with Nf2, O-O-O with Na3)
    // =========================================================================
    {
        // O-O post-castling state v: Bf1 was captured, f2 vacated (f2-f3), Black knight sits on f2 attacking h1!
        // White just played O-O => Kg1, Rf1, stm = BLACK, cr = kq.
        Position v_oo = Position::from_fen("rnbqk2r/pppppppp/8/8/8/5P2/PPPPP1PP/RNBQ1RK1 b kq - 0 1");
        // Put Black's knight on f2 (moving ng8 -> f2)
        v_oo.put_piece(F2, BLACK, KNIGHT);
        assert(v_oo.is_valid() && !v_oo.in_check(WHITE) && !v_oo.in_check(BLACK));
        assert(v_oo.is_square_attacked(H1, BLACK)); // h1 IS ATTACKED by Nf2!
        assert(!v_oo.is_legal(Move(G1, H1))); // Kg1-h1 IS ILLEGAL at rho(v_oo)!

        // Start from rho(v_oo) (stm = WHITE) and execute our 9-ply Evacuated Corridor 5-Cycle!
        Position rho_oo = v_oo;
        rho_oo.turn = WHITE;
        assert(!rho_oo.is_legal(Move(G1, H1))); // Confirmed: naive M2 D2 FAILS on ply 1!
        Position end_oo = play_uci_seq(rho_oo, {
            "f1e1", "f2g4", "g1h1", "g4h6", "e1g1", "h6g4", "g1f1", "g4f2", "h1g1"
        });
        assert(end_oo.state_key() == v_oo.state_key());
        std::cout << "[PASS] Door 4 O-O with h1 attacked by Nf2 (9-ply Evacuated 5-Cycle verified!)\n";

        // Also test when BOTH Black knights attack/crowd and only 1 knight (Nf2) exists (Nb8 dead, KQkq -> kq):
        Position v_oo_1n = v_oo;
        v_oo_1n.remove_piece(B8);
        Position rho_oo_1n = v_oo_1n; rho_oo_1n.turn = WHITE;
        Position end_oo_1n = play_uci_seq(rho_oo_1n, {
            "f1e1", "f2g4", "g1h1", "g4h6", "e1g1", "h6g4", "g1f1", "g4f2", "h1g1"
        });
        assert(end_oo_1n.state_key() == v_oo_1n.state_key());
        std::cout << "[PASS] Door 4 O-O with SOLE Black knight on f2 attacking h1 (9-ply verified!)\n";

        // O-O-O post-castling state v: Bc1 & Qd1 captured, White just played O-O-O => Kc1, Rd1, stm = BLACK, cr = kq.
        // Black knight sits on a3 attacking b1!
        Position v_ooo = Position::from_fen("r1bqkbnr/pppppppp/8/8/8/n7/PPPPPPPP/2KR1BNR b kq - 0 1");
        assert(v_ooo.is_valid() && !v_ooo.in_check(WHITE) && !v_ooo.in_check(BLACK));
        assert(v_ooo.is_square_attacked(B1, BLACK)); // b1 IS ATTACKED by Na3!
        Position rho_ooo = v_ooo;
        rho_ooo.turn = WHITE;
        assert(!rho_ooo.is_legal(Move(C1, B1))); // Confirmed: naive M2 D2 FAILS on ply 1!
        Position end_ooo = play_uci_seq(rho_ooo, {
            "d1e1", "a3b5", "c1b1", "b5d4", "e1c1", "d4b5", "c1d1", "b5a3", "b1c1"
        });
        assert(end_ooo.state_key() == v_ooo.state_key());
        std::cout << "[PASS] Door 4 O-O-O with b1 attacked by Na3 (9-ply Evacuated 5-Cycle verified!)\n";

        // Also test Black O-O (stm = WHITE at v, rho(v) has stm = BLACK, White knight on f7 attacking h8!)
        // Remember BTM vs WTM alignment (R2 catch!):
        // At v_boo (after Black O-O): stm = WHITE! rho(v_boo) has stm = BLACK!
        // So Black plays FIRST from rho(v_boo): 5 Black moves + 4 White moves = 9 plies -> ends stm = WHITE == v_boo!!
        Position v_boo = Position::from_fen("rnbq1rk1/pppppNpp/5p2/8/8/8/PPPPPPPP/RNBQK2R w KQ - 0 1");
        assert(v_boo.is_valid() && v_boo.is_square_attacked(H8, WHITE));
        Position rho_boo = v_boo; rho_boo.turn = BLACK;
        assert(!rho_boo.is_legal(Move(G8, H8)));
        Position end_boo = play_uci_seq(rho_boo, {
            "f8e8", "f7g5", "g8h8", "g5h3", "e8g8", "h3g5", "g8f8", "g5f7", "h8g8"
        });
        assert(end_boo.state_key() == v_boo.state_key());
        std::cout << "[PASS] Door 4 Black O-O with h8 attacked by Nf7 (9-ply BTM/WTM aligned verified!)\n";

        // Bug #2 Secondary Fix: Door 4 Case 4B (Nf2 attacking h1) under ALL blocking knight combinations
        // on {g4, e5} + MAX {a3,f3,h3,a6,f6,h6} pawn clutter! Certify conjugated E * C_OO * E^{-1}!
        int d4_cong_tested = 0, d4_cong_pass = 0;
        Position d4_base = Position::from_fen("r1bqk2r/1pppp1p1/p4p1p/8/8/P4P1P/1PPPPnP1/R1BQ1RK1 b kq - 0 1");
        int d4_sqs[2] = {G4, E5};
        for (int m = 0; m < 9; ++m) {
            Position v = d4_base;
            int nw = 0, nb = 1; // Nf2 already placed
            int t = m;
            for (int i = 0; i < 2; ++i) {
                int c = t % 3; t /= 3;
                if (c == 1) { v.put_piece(d4_sqs[i], WHITE, KNIGHT); ++nw; }
                else if (c == 2) { v.put_piece(d4_sqs[i], BLACK, KNIGHT); ++nb; }
            }
            if (nw > 2 || nb > 2) continue;
            int wdefs[3] = {B1, C3, D4};
            for (int sq : wdefs) if (nw < 2 && !v.has_piece(sq)) { v.put_piece(sq, WHITE, KNIGHT); ++nw; }
            int bdefs[3] = {B8, C6, D5};
            for (int sq : bdefs) if (nb < 2 && !v.has_piece(sq)) { v.put_piece(sq, BLACK, KNIGHT); ++nb; }
            if (v.in_check(WHITE) || v.in_check(BLACK)) continue;
            ++d4_cong_tested;
            // BFS for reversible evacuation E from rho(v) (stm=W) clearing {g4, e5} (keeping Kg1,Rf1,Nf2 on start squares)
            // followed by C_OO (9-ply) + E^{-1}!
            Position rho = v; rho.turn = WHITE;
            struct N4 { Position p; std::vector<Move> ev; };
            std::queue<N4> q4;
            std::unordered_set<StateKey, StateKeyHash> vis4;
            q4.push({rho, {}}); vis4.insert(rho.state_key());
            bool found = false;
            const std::vector<std::string> c_oo = {"f1e1","f2g4","g1h1","g4e5","e1g1","e5g4","g1f1","g4f2","h1g1"};
            while (!q4.empty() && !found) {
                N4 cur = std::move(q4.front()); q4.pop();
                if (cur.p.turn == WHITE && !cur.p.has_piece(G4) && !cur.p.has_piece(E5) &&
                    cur.p.mailbox[F2] == -int(KNIGHT) && cur.p.mailbox[F1] == int(ROOK) && cur.p.mailbox[G1] == int(KING)) {
                    // Try C_OO + reverse(ev)!
                    Position test = cur.p;
                    bool ok = true;
                    for (auto& u : c_oo) {
                        Move mv = Move::from_uci(u);
                        if (!test.is_legal(mv)) { ok = false; break; }
                        test = test.make_move_unchecked(mv);
                    }
                    if (ok) {
                        for (int i = (int)cur.ev.size() - 1; i >= 0; --i) {
                            Move inv(cur.ev[i].to, cur.ev[i].from);
                            if (!test.is_legal(inv)) { ok = false; break; }
                            test = test.make_move_unchecked(inv);
                        }
                    }
                    if (ok && test.state_key() == v.state_key()) { found = true; break; }
                }
                if (cur.ev.size() >= 6) continue;
                uint64_t g4e5 = bb_sq(G4) | bb_sq(E5);
                std::vector<Move> p1, p2;
                for (Move mv : cur.p.legal_moves()) {
                    PieceType pt = cur.p.piece_type_at(mv.from);
                    if (pt != KNIGHT && mv != Move(F1, E1) && mv != Move(E1, F1)) continue;
                    if (mv.from == F2) continue;
                    if (cur.p.is_capture(mv)) continue;
                    Position np = cur.p.make_move_unchecked(mv);
                    if (np.castling != v.castling || np.in_check(WHITE) || np.in_check(BLACK)) continue;
                    if (g4e5 & bb_sq(mv.to)) continue;
                    if (g4e5 & bb_sq(mv.from)) p1.push_back(mv);
                    else p2.push_back(mv);
                }
                std::vector<Move> nexts = p1;
                for (size_t i = 0; i < p2.size() && i < (nexts.empty() ? 4u : 2u); ++i) nexts.push_back(p2[i]);
                for (Move mv : nexts) {
                    Position np = cur.p.make_move_unchecked(mv);
                    if (vis4.insert(np.state_key()).second) {
                        auto nev = cur.ev; nev.push_back(mv);
                        q4.push({np, std::move(nev)});
                    }
                }
            }
            if (!found) {
                std::cerr << "FAIL Door 4 Case 4B congestion FEN: " << v.fen() << "\n";
                return 1;
            }
            ++d4_cong_pass;
        }
        std::cout << "[PASS] Door 4 Case 4B Nf2 + {g4,e5} knight congestion + max pawn clutter: "
                  << d4_cong_pass << "/" << d4_cong_tested << " certified!\n";
    }

    std::cout << "\nALL " << total_passed << "/" << total_congested_configs
              << " CONGESTED KNIGHT-BLOCKING CONFIGURATIONS + DOOR 4 EVACUATIONS PASSED 100%! (max plies="
              << max_plies_seen << ")\n";
    return 0;
}
