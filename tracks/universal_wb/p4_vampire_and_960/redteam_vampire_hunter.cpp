// redteam_vampire_hunter.cpp
// Part 1: Ruthless Clean-Room C++20 Adversarial Standard-Chess Vampire Hunter
// & Multi-Layer s0^dagger Reachability Solver (100% clean_chess.hpp, -UNDEBUG).
//
// 1. Loads & independently verifies all 40 bespoke adversarial candidates across
//    Families 1-7 (Dark-Alphabet 0-Knight, Door-6 Starved + =Q/=R/=N, Regime B
//    {K}/{Q}/{k} L1/L2/L3'/L4, KQkq e.p.# & E6+e.p., Fianchetto/Knight-Plug
//    Smothered, R4 Cold-Referee P_kill / Corner-Trapped Knights, and Anti-Escape-Hatch).
// 2. Harvests 1,000 additional distinct adversarial checkmates (cr != 0) evenly
//    across ALL 22/22 choke-point seed prefixes (5 pools x 200 mates).
// 3. Attacks EVERY candidate M (preserving exact board, stm, cr(M), eff_ep) from
//    s0^dagger (Black moves first) using 10 clean-room constructive strategies!
//
// Compile:
//   clang++ -std=c++20 -O3 -UNDEBUG -I/Users/computer/checkmate-work/include \
//     redteam_vampire_hunter.cpp -o redteam_vampire_hunter

#include "/Users/computer/checkmate-work/tracks/t20_cleanroom_qc/clean_chess.hpp"
#include <iostream>
#include <fstream>
#include <sstream>
#include <vector>
#include <string>
#include <unordered_set>
#include <unordered_map>
#include <queue>
#include <random>
#include <chrono>
#include <map>
#include <optional>
#include <cassert>

using namespace clean_chess;

struct Candidate {
    std::string name;
    std::string family;
    std::vector<Move> s0_moves;
    Position target;
};

struct SolveResult {
    bool solved = false;
    std::string strategy;
    std::vector<Move> witness_from_s0_dagger;
};

static Position startpos_dagger() {
    Position p = Position::startpos();
    p.turn = BLACK;
    return p;
}

static bool matches_target(const Position& p, const Position& target) {
    return p.bb == target.bb &&
           p.turn == target.turn &&
           p.castling == target.castling &&
           p.effective_ep_square() == target.effective_ep_square();
}

static bool verify_s0_dagger_witness(const std::vector<Move>& seq, const Position& target) {
    Position p = startpos_dagger();
    for (Move m : seq) {
        if (!p.is_legal(m)) return false;
        p = p.make_move_unchecked(m);
    }
    return matches_target(p, target) && p.is_checkmate();
}

// Compute required castling rights at ply `t` of game G to replay tail G[t..L] legally and end with cr(M)
static std::vector<uint8_t> compute_required_cr(const std::vector<Position>& states, const std::vector<Move>& moves) {
    size_t L = moves.size();
    std::vector<uint8_t> req(L + 1, 0);
    req[L] = states[L].castling;
    for (int t = static_cast<int>(L) - 1; t >= 0; --t) {
        uint8_t r = req[t + 1];
        Move m = moves[t];
        if (states[t].is_castling(m)) {
            if (m.from == E1 && m.to == G1) r |= CR_WK;
            else if (m.from == E1 && m.to == C1) r |= CR_WQ;
            else if (m.from == E8 && m.to == G8) r |= CR_BK;
            else if (m.from == E8 && m.to == C8) r |= CR_BQ;
        }
        req[t] = r;
    }
    return req;
}

// Check if `cur` can replay tail `moves[t..L]` verbatim and land on exact `target`
static std::optional<std::vector<Move>> try_append_tail(
    const Position& cur,
    const std::vector<Move>& prefix,
    const std::vector<Move>& orig_moves,
    size_t t,
    const Position& target
) {
    Position p = cur;
    std::vector<Move> full = prefix;
    for (size_t i = t; i < orig_moves.size(); ++i) {
        if (!p.is_legal(orig_moves[i])) return std::nullopt;
        p = p.make_move_unchecked(orig_moves[i]);
        full.push_back(orig_moves[i]);
    }
    if (matches_target(p, target)) return full;
    return std::nullopt;
}

// ============================================================================
// Find a 2-move reversible shuttle for `side` at `pos` preserving `req_cr`,
// avoiding checks, captures, and optional forbidden squares.
// ============================================================================
static std::optional<std::pair<Move, Move>> find_2move_shuttle(
    const Position& pos, uint8_t req_cr, uint64_t forbid_bb = 0
) {
    auto ms = pos.legal_moves(false);
    for (Move m : ms) {
        if (pos.is_capture(m) || pos.piece_type_at(m.from) == PAWN || pos.is_castling(m)) continue;
        if ((bb_sq(m.from) | bb_sq(m.to)) & forbid_bb) continue;
        Position q = pos.make_move_unchecked(m);
        if ((q.castling & req_cr) != req_cr) continue;
        if (q.in_check(q.turn)) continue; // don't check opponent
        Move rev(m.to, m.from);
        // Check rev would be legal back (ignoring opponent move)
        return std::make_pair(m, rev);
    }
    return std::nullopt;
}

// Find ANY 3-move odd cycle (m1, m2, m3) for a single piece (Q, B, R, or K) of `pos.turn`
// preserving `req_cr`, returning to `m1.from`, with zero captures and zero checks!
static std::optional<std::array<Move, 3>> find_3cycle_at(
    const Position& pos, uint8_t req_cr, uint64_t forbid_bb = 0
) {
    Color us = pos.turn;
    auto ms1 = pos.legal_moves(false);
    for (Move m1 : ms1) {
        PieceType pt = pos.piece_type_at(m1.from);
        if (pt == PAWN || pt == KNIGHT) continue;
        if (pos.is_capture(m1) || pos.is_castling(m1)) continue;
        if ((bb_sq(m1.from) | bb_sq(m1.to)) & forbid_bb) continue;
        Position p1 = pos.make_move_unchecked(m1);
        if ((p1.castling & req_cr) != req_cr || p1.in_check(!us)) continue;
        // Simulate same side moving again (keep opponent fixed, check non-check)
        p1.turn = us;
        p1.ep_square = NO_SQ;
        auto ms2 = p1.legal_moves(false);
        for (Move m2 : ms2) {
            if (m2.from != m1.to || m2.to == m1.from) continue;
            if (p1.is_capture(m2) || p1.is_castling(m2)) continue;
            if (bb_sq(m2.to) & forbid_bb) continue;
            Position p2 = p1.make_move_unchecked(m2);
            if ((p2.castling & req_cr) != req_cr || p2.in_check(!us)) continue;
            p2.turn = us;
            p2.ep_square = NO_SQ;
            Move m3(m2.to, m1.from);
            if (p2.is_legal(m3)) {
                Position p3 = p2.make_move_unchecked(m3);
                if (!p3.in_check(!us) && (p3.castling & req_cr) == req_cr) {
                    return std::array<Move, 3>{m1, m2, m3};
                }
            }
        }
    }
    return std::nullopt;
}

// Find ANY 5-move odd cycle (e.g. Bc1-b2-c3-d4-b2-c1 or Qd1-c2-c3-c4-c2-d1) for a single non-knight piece!
static std::optional<std::array<Move, 5>> find_5cycle_at(
    const Position& pos, uint8_t req_cr, uint64_t forbid_bb = 0
) {
    Color us = pos.turn;
    auto ms1 = pos.legal_moves(false);
    for (Move m1 : ms1) {
        PieceType pt = pos.piece_type_at(m1.from);
        if (pt == PAWN || pt == KNIGHT) continue;
        if (pos.is_capture(m1) || pos.is_castling(m1)) continue;
        if ((bb_sq(m1.from) | bb_sq(m1.to)) & forbid_bb) continue;
        Position p1 = pos.make_move_unchecked(m1);
        if ((p1.castling & req_cr) != req_cr || p1.in_check(!us)) continue;
        p1.turn = us; p1.ep_square = NO_SQ;
        // Look for a 3-cycle rooted at m1.to (avoiding m1.from) so m1 + 3-cycle + rev(m1) = 5-cycle!
        auto ms2 = p1.legal_moves(false);
        for (Move m2 : ms2) {
            if (m2.from != m1.to || m2.to == m1.from || p1.is_capture(m2) || p1.is_castling(m2)) continue;
            if (bb_sq(m2.to) & forbid_bb) continue;
            Position p2 = p1.make_move_unchecked(m2);
            if ((p2.castling & req_cr) != req_cr || p2.in_check(!us)) continue;
            p2.turn = us; p2.ep_square = NO_SQ;
            auto ms3 = p2.legal_moves(false);
            for (Move m3 : ms3) {
                if (m3.from != m2.to || m3.to == m2.from || m3.to == m1.from || p2.is_capture(m3) || p2.is_castling(m3)) continue;
                if (bb_sq(m3.to) & forbid_bb) continue;
                Position p3 = p2.make_move_unchecked(m3);
                if ((p3.castling & req_cr) != req_cr || p3.in_check(!us)) continue;
                p3.turn = us; p3.ep_square = NO_SQ;
                Move m4(m3.to, m1.to);
                if (p3.is_legal(m4)) {
                    Position p4 = p3.make_move_unchecked(m4);
                    if (!p4.in_check(!us) && (p4.castling & req_cr) == req_cr) {
                        return std::array<Move, 5>{m1, m2, m3, m4, Move(m1.to, m1.from)};
                    }
                }
            }
        }
    }
    return std::nullopt;
}

// ============================================================================
// Helper: Build exact 8-ply / 7-ply startpos opener from s0^dagger for any
// single move `early_move` (e.g. a slider-opening pawn push or double push or
// R-releaser capture or self-blocking 5-cycle capture!).
// ============================================================================
// Actually, let's build a super clean general **Opening-Hub BFS** from s0^dagger
// AND **Checkpoint-Zipper / Passenger-Transport Surgery**!
// ============================================================================

// Execute a single-side odd cycle (length 3 or 5) interleaved with opponent shuttle
// starting at `cur` (where `cur.turn` is the cycling side, or opposite).
static std::optional<std::pair<Position, std::vector<Move>>> run_odd_cycle_interleaved(
    const Position& start_p,
    const std::vector<Move>& cur_prefix,
    uint8_t req_cr,
    const std::optional<Move>& opp_return_move = std::nullopt
) {
    // Try 3-cycle first, then 5-cycle
    auto try_cycle = [&](const std::vector<Move>& cyc) -> std::optional<std::pair<Position, std::vector<Move>>> {
        // Need (cyc.size() - 1) opponent moves!
        // If opp_return_move is provided (passenger out!), we do:
        //   cyc[0], opp_return_move, then pairs of (cyc[i], opp_sh_out, cyc[i+1], opp_sh_back)...
        //   Wait: len(cyc) = 3 -> needs 2 opponent moves:
        //     - If NO passenger out: cyc[0], sh_out, cyc[1], sh_back, cyc[2] (5 plies: flips turn from us -> !us, exact same board!).
        //     - If passenger IS out (`opp_return_move`): returning it is 1 move -> need 1 more (3 moves total = odd!).
        //       Wait: cyc[0], opp_ret -> then cyc[1], ... leaves 1 move short! Instead, if passenger is out,
        //       do cyc[0], sh_out? No: starting at us (with opp passenger out), we want to return opp passenger
        //       AND flip parity -> cyc(3) + opp_ret(1) = 4 plies (EVEN, ends on `us` with passenger HOME!).
        //       Let's support BOTH modes cleanly!
        uint64_t cyc_bb = 0;
        for (Move m : cyc) cyc_bb |= bb_sq(m.from) | bb_sq(m.to);

        Position p = start_p;
        std::vector<Move> seq = cur_prefix;
        if (!opp_return_move.has_value()) {
            // Mode A: 0 passengers out. Length = 2*k - 1 (odd: 5 or 9 plies). Board unchanged, turn FLIPPED!
            for (size_t i = 0; i < cyc.size(); ++i) {
                if (!p.is_legal(cyc[i])) return std::nullopt;
                p = p.make_move_unchecked(cyc[i]);
                seq.push_back(cyc[i]);
                if (i + 1 < cyc.size()) {
                    if (i % 2 == 0) {
                        auto sh = find_2move_shuttle(p, req_cr, cyc_bb);
                        if (!sh) sh = find_2move_shuttle(p, req_cr, 0);
                        if (!sh) return std::nullopt;
                        p = p.make_move_unchecked(sh->first);
                        seq.push_back(sh->first);
                        // Store return move to play on i+1
                        Move ret = sh->second;
                        // Peek next cycle move
                        ++i;
                        if (!p.is_legal(cyc[i])) return std::nullopt;
                        p = p.make_move_unchecked(cyc[i]);
                        seq.push_back(cyc[i]);
                        if (!p.is_legal(ret)) return std::nullopt;
                        p = p.make_move_unchecked(ret);
                        seq.push_back(ret);
                    }
                }
            }
            if (p.bb == start_p.bb && p.turn == !start_p.turn && (p.castling & req_cr) == req_cr) {
                return std::make_pair(p, seq);
            }
            return std::nullopt;
        } else {
            // Mode B: opp passenger IS out (`opp_return_move`).
            // Play: cyc[0], opp_ret, (if 5-cycle: cyc[1], sh_out, cyc[2], sh_back, cyc[3], sh2_out... wait:
            //   for 3-cycle: cyc[0], opp_ret, cyc[1], sh_out, cyc[2], sh_back -> 6 plies! Wait: ends on `us` with passenger HOME!
            //   Actually for 3-cycle + 1 opp_ret: cyc[0], opp_ret, cyc[1], ... has 3 own moves & 1 opp move (diff = 2),
            //   so we need 2 more opp moves (1 shuttle) -> total 3 own, 3 opp = 6 plies -> ends on `us` (SAME turn, passenger HOME)!
            //   Wait: starting from s0^dagger (BTM), 0... pass (B) -> WTM. Replaying w1,b1..wk-1,bk-1 -> WTM.
            //   If at WTM we do 3 White moves + (opp_ret + 2-move opp shuttle) = 3W, 3B -> ends on WTM with pass HOME = EXACT s_{2k-2}!
            //   YES!! THAT'S HUGE!!
            Move ret_pass = *opp_return_move;
            if (!p.is_legal(cyc[0])) return std::nullopt;
            p = p.make_move_unchecked(cyc[0]); seq.push_back(cyc[0]);
            if (!p.is_legal(ret_pass)) return std::nullopt;
            p = p.make_move_unchecked(ret_pass); seq.push_back(ret_pass);
            for (size_t i = 1; i < cyc.size(); i += 2) {
                if (!p.is_legal(cyc[i])) return std::nullopt;
                p = p.make_move_unchecked(cyc[i]); seq.push_back(cyc[i]);
                auto sh = find_2move_shuttle(p, req_cr, cyc_bb);
                if (!sh) sh = find_2move_shuttle(p, req_cr, 0);
                if (!sh) return std::nullopt;
                p = p.make_move_unchecked(sh->first); seq.push_back(sh->first);
                if (!p.is_legal(cyc[i + 1])) return std::nullopt;
                p = p.make_move_unchecked(cyc[i + 1]); seq.push_back(cyc[i + 1]);
                if (!p.is_legal(sh->second)) return std::nullopt;
                p = p.make_move_unchecked(sh->second); seq.push_back(sh->second);
            }
            if ((p.castling & req_cr) == req_cr) {
                return std::make_pair(p, seq);
            }
            return std::nullopt;
        }
    };

    if (auto c3 = find_3cycle_at(start_p, req_cr)) {
        if (auto r = try_cycle({(*c3)[0], (*c3)[1], (*c3)[2]})) return r;
    }
    if (auto c5 = find_5cycle_at(start_p, req_cr)) {
        if (auto r = try_cycle({(*c5)[0], (*c5)[1], (*c5)[2], (*c5)[3], (*c5)[4]})) return r;
    }
    return std::nullopt;
}

// ============================================================================
// STRATEGY 1 & 2 & 3: Passenger-Knight Transport + Zipper + Mid-Game Surgery
// (Double-Push Split/Merge + Slider/King 3-Cycle & 5-Cycle + Rook/King Strip)
// ============================================================================
static SolveResult solve_homotopy_surgery(const Candidate& cand) {
    const auto& G = cand.s0_moves;
    size_t L = G.size();
    std::vector<Position> states(L + 1);
    states[0] = Position::startpos();
    for (size_t i = 0; i < L; ++i) {
        states[i + 1] = states[i].push(G[i]);
    }
    assert(matches_target(states[L], cand.target));
    auto req_cr = compute_required_cr(states, G);

    // --- 1A. Direct Zipper Prefix from s0^dagger ---
    // At even ply t = 2k, try reaching (board(states[2k]), BLACK to move) via (b_1, w_1, ..., b_k, w_k)
    // and then at any t test:
    //   - odd cycle at states[t] (flipping BTM -> WTM = exact states[2k]!)
    //   - double-push split of w_{k+1} or b_{k+1}
    //   - merge of two single pushes
    {
        Position zip_p = startpos_dagger();
        std::vector<Move> zip_seq;
        // At ply 0 (s0^dagger, BTM), test if b_1=G[1] is a double push -> 3-ply split!
        if (L >= 2 && states[1].piece_type_at(G[1].from) == PAWN && std::abs(int(G[1].to) - int(G[1].from)) == 16) {
            int mid = (G[1].from + G[1].to) >> 1;
            Move m1(G[1].from, mid), m2(mid, G[1].to);
            if (zip_p.is_legal(m1)) {
                Position q1 = zip_p.make_move_unchecked(m1);
                if (q1.is_legal(G[0])) {
                    Position q2 = q1.make_move_unchecked(G[0]);
                    if (q2.is_legal(m2)) {
                        Position q3 = q2.make_move_unchecked(m2);
                        if (auto w = try_append_tail(q3, {m1, G[0], m2}, G, 2, cand.target)) {
                            return {true, "S1_OpenDoublePush_B1", *w};
                        }
                    }
                }
            }
        }
        // Check if w_1=G[0] is a double push -> 4-ply split!
        if (L >= 1 && states[0].piece_type_at(G[0].from) == PAWN && std::abs(int(G[0].to) - int(G[0].from)) == 16) {
            int mid = (G[0].from + G[0].to) >> 1;
            Move m1(G[0].from, mid), m2(mid, G[0].to);
            for (const char* sh_u : {"g8f6", "b8a6", "g8h6", "b8c6"}) {
                Move sh = Move::from_uci(sh_u);
                Move sh_r(sh.to, sh.from);
                Position q = startpos_dagger();
                if (q.is_legal(sh)) {
                    q = q.make_move_unchecked(sh);
                    if (q.is_legal(m1)) {
                        q = q.make_move_unchecked(m1);
                        if (q.is_legal(sh_r)) {
                            q = q.make_move_unchecked(sh_r);
                            if (q.is_legal(m2)) {
                                q = q.make_move_unchecked(m2);
                                if (auto w = try_append_tail(q, {sh, m1, sh_r, m2}, G, 1, cand.target)) {
                                    return {true, "S1_OpenDoublePush_W1", *w};
                                }
                            }
                        }
                    }
                }
            }
        }

        // Advance zipper step by step: at index t = 2k, zip_p has board(states[2k]), turn = BLACK!
        for (size_t t = 0; t < L; t += 2) {
            // Try odd cycle at zip_p (Black cycles, White shuttles -> lands on WTM = exact states[t]!)
            if (auto r = run_odd_cycle_interleaved(zip_p, zip_seq, req_cr[t])) {
                if (auto w = try_append_tail(r->first, r->second, G, t, cand.target)) {
                    return {true, "S3_Zipper_BlackOddCycle_t" + std::to_string(t), *w};
                }
            }
            // Also try playing G[t+1] (Black) if it's a double push -> split it!
            if (t + 1 < L && states[t + 1].piece_type_at(G[t + 1].from) == PAWN &&
                std::abs(int(G[t + 1].to) - int(G[t + 1].from)) == 16) {
                int mid = (G[t + 1].from + G[t + 1].to) >> 1;
                Move m1(G[t + 1].from, mid), m2(mid, G[t + 1].to);
                if (zip_p.is_legal(m1)) {
                    Position q1 = zip_p.make_move_unchecked(m1);
                    if (q1.is_legal(G[t])) {
                        Position q2 = q1.make_move_unchecked(G[t]);
                        if (q2.is_legal(m2)) {
                            Position q3 = q2.make_move_unchecked(m2);
                            auto pref = zip_seq; pref.push_back(m1); pref.push_back(G[t]); pref.push_back(m2);
                            if (auto w = try_append_tail(q3, pref, G, t + 2, cand.target)) {
                                return {true, "S2_Zipper_SplitBlackDP_t" + std::to_string(t + 1), *w};
                            }
                        }
                    }
                }
            }
            // Try advancing zipper by (G[t+1], G[t])
            if (t + 1 >= L) break;
            if (!zip_p.is_legal(G[t + 1])) break;
            Position midp = zip_p.make_move_unchecked(G[t + 1]);
            // At midp (WTM, after G[t+1]), check if G[t] is a double push -> split G[t]!
            if (states[t].piece_type_at(G[t].from) == PAWN && std::abs(int(G[t].to) - int(G[t].from)) == 16) {
                int mid = (G[t].from + G[t].to) >> 1;
                Move m1(G[t].from, mid), m2(mid, G[t].to);
                if (midp.is_legal(m1)) {
                    Position q1 = midp.make_move_unchecked(m1);
                    if (auto sh = find_2move_shuttle(q1, req_cr[t + 2], bb_sq(m2.to))) {
                        Position q2 = q1.make_move_unchecked(sh->first);
                        if (q2.is_legal(m2)) {
                            Position q3 = q2.make_move_unchecked(m2);
                            // Wait: q3 has BTM with sh->first out, need sh->second -> lands WTM!
                            if (q3.is_legal(sh->second)) {
                                Position q4 = q3.make_move_unchecked(sh->second);
                                auto pref = zip_seq;
                                pref.push_back(G[t + 1]); pref.push_back(m1); pref.push_back(sh->first);
                                pref.push_back(m2); pref.push_back(sh->second);
                                if (auto w = try_append_tail(q4, pref, G, t + 2, cand.target)) {
                                    return {true, "S2_Zipper_SplitWhiteDP_t" + std::to_string(t), *w};
                                }
                            }
                        }
                    }
                }
            }
            // Also check White odd cycle at midp (after playing G[t+1], before G[t])!
            // Actually even simpler: play G[t] to complete zipper step!
            if (!midp.is_legal(G[t])) break;
            Position nxtp = midp.make_move_unchecked(G[t]);
            zip_seq.push_back(G[t + 1]);
            zip_seq.push_back(G[t]);
            zip_p = nxtp;
        }
    }

    // --- 1B. Passenger-Knight Transport from s0^dagger (plays G in EXACT original order!) ---
    // Start with 0... pass_m (one of Na6, Nc6, Nf6, Nh6) -> WTM!
    // Replay G[0], G[1], ..., G[t-1] in exact original order as long as legal!
    // At ANY even ply t (WTM, with pass_m still sitting on pass_m.to):
    //   - If G[t] is White double-push: split G[t] (m1, pass_ret, m2 -> lands exact states[t+1], BTM!)
    //   - If White has an odd cycle (3-cycle or 5-cycle) at cur: run_odd_cycle_interleaved with pass_ret -> lands exact states[t], WTM!
    //   - If G[t+1] is a Black move equal to `pass_m` (or moving that knight): wait, check below!
    //   - Also check 1+1 MERGE: if a White pawn pushes 1 step at t1 and 1 step at t2 (>t1) from start rank, merge them into 1 double push!
    for (const char* pass_u : {"b8a6", "b8c6", "g8f6", "g8h6"}) {
        Move pass_m = Move::from_uci(pass_u);
        Move pass_ret(pass_m.to, pass_m.from);
        Position cur = startpos_dagger().push(pass_m);
        std::vector<Move> seq = {pass_m};

        for (size_t t = 0; t < L; ++t) {
            if (cur.turn == WHITE) {
                // (a) Check White double-push split at G[t]!
                if (cur.piece_type_at(G[t].from) == PAWN && std::abs(int(G[t].to) - int(G[t].from)) == 16) {
                    int mid = (G[t].from + G[t].to) >> 1;
                    Move m1(G[t].from, mid), m2(mid, G[t].to);
                    if (cur.is_legal(m1)) {
                        Position q1 = cur.make_move_unchecked(m1);
                        if (q1.is_legal(pass_ret)) {
                            Position q2 = q1.make_move_unchecked(pass_ret);
                            if (q2.is_legal(m2)) {
                                Position q3 = q2.make_move_unchecked(m2);
                                auto pref = seq; pref.push_back(m1); pref.push_back(pass_ret); pref.push_back(m2);
                                if (auto w = try_append_tail(q3, pref, G, t + 1, cand.target)) {
                                    return {true, std::string("S2_Passenger_") + pass_u + "_SplitWDP_t" + std::to_string(t), *w};
                                }
                            }
                        }
                    }
                }
                // (b) Check White odd cycle (3-cycle or 5-cycle) + pass_ret -> exact states[t]!
                if (auto r = run_odd_cycle_interleaved(cur, seq, req_cr[t], pass_ret)) {
                    if (auto w = try_append_tail(r->first, r->second, G, t, cand.target)) {
                        return {true, std::string("S3_Passenger_") + pass_u + "_WhiteOddCycle_t" + std::to_string(t), *w};
                    }
                }
            }
            // Advance along G[t] if legal (and doesn't touch pass_m.from or pass_m.to)
            if (!cur.is_legal(G[t])) break;
            if (G[t].from == pass_m.to || G[t].to == pass_m.to) break;
            cur = cur.make_move_unchecked(G[t]);
            seq.push_back(G[t]);
        }
    }

    return {false, "", {}};
}

// ============================================================================
// STRATEGY 4: Early Order-Reversal Splicing (M3 Thm 3.2, M4 Lemma 6, M6 Thm 3)
// Pull ANY single slider-opening move (or 5-cycle capture or double-push split
// or castling-right rook-stripper) EARLY from s0^dagger while ALL 4 knights are
// still alive, execute the odd cycle to create a dual-starter hub, and replay
// G skipping the already-played move(s)!
// ============================================================================
static SolveResult solve_order_reversal_and_commutation(const Candidate& cand) {
    const auto& G = cand.s0_moves;
    size_t L = G.size();
    std::vector<Position> states(L + 1);
    states[0] = Position::startpos();
    for (size_t i = 0; i < L; ++i) states[i + 1] = states[i].push(G[i]);
    auto req_cr = compute_required_cr(states, G);

    // Helper: Build an 8-ply / 7-ply startpos hub from s0^dagger with a single 1-step pawn push `pm`
    // ALREADY ON THE BOARD, with `KQkq` intact!
    //   - If `pm` is a White pawn push on {b,c,d,e,g}2->{b,c,d,e,g}3:
    //     * To land on (startpos + pm, BTM): 8 plies (4B, 4W): 0...sh 1.pm sh_r 2.T1 sh 3.T2 sh_r 4.T3 (Wait: 4B, 4W -> BTM!)
    //     * To land on (startpos + pm, WTM): 3 plies (2B, 1W): 0...sh 1.pm sh_r (2B, 1W -> WTM! ZERO 3-cycle!)
    //       Wait: with (startpos + pm, WTM) and skipping 1 White move later -> net (nW, nB) shifts!
    //       Let's verify: In G, prefix G[0..k] (ending after w_k = pm) has k+1? Wait: k is even (0-indexed: w_0=G[0], b_0=G[1], ..., w_m=G[2m]).
    //       So G[0..2m] has (m+1) White moves and m Black moves, ending on BTM!
    //       If we start at (startpos + pm, BTM) [8 plies: 4B, 4W], we need to execute m White moves and m Black moves -> ends on BTM!
    //       If we execute them in EXACT ORDER w_0, b_0, ..., w_{m-1}, b_{m-1}: we need WTM at start AND BTM at end!
    //       Wait: starting from WTM, (w_0, b_0, ..., w_{m-1}, b_{m-1}) ends on WTM! We'd be 1 Black move short —
    //       UNLESS we put a Black passenger OUT before w_0 (`0...pass`), and return it AFTER b_{m-1} using a 2-move White shuttle
    //       (for example, the VERY slider that `pm` unlocked!! `Bf1-e2-f1` or `Bc1-b2-c1` or `Qd1-c2-d1`!!).
    //       COUNT THAT:
    //         Start s0^dagger (BTM):
    //           0... sh1 (1B)
    //           1. pm    (1W)  [pm played early!]
    //           1... sh1_r (2B)
    //           2. T1    (2W)  [slider 3-cycle!]
    //           2... sh1 (3B)
    //           3. T2    (3W)
    //           3... sh1_r (4B)
    //           4. T3    (4W)  --> (startpos + pm, BTM, 4W, 4B)
    //           4... pass (5B) --> (startpos + pm + pass, WTM, 4W, 5B)
    //           Replay w_0, b_0, ..., w_{m-1}, b_{m-1} IN EXACT ORIGINAL ORDER! --> (m+4 W, m+5 B, WTM)
    //           Play S_out (White slider 1-step out, e.g. Bf1-e2!) --> (m+5 W, m+5 B, BTM)
    //           Play pass_r (Black passenger returns home!)        --> (m+5 W, m+6 B, WTM)
    //           Play S_back (White slider returns home!)           --> (m+6 W, m+6 B, BTM)!!
    //       CHECK: nW == nB == m+6, starting from s0^dagger -> ends on **BTM**, `pm` on board, ALL pieces home,
    //       EXACT STATE `states[2m + 1]`!! Then append tail `G[2m+1 .. L]` VERBATIM!!
    //
    //   AND WHAT IF `pass` IS CAPTURED OR MOVED BEFORE `2m`?!
    //   Even better: if `b_j` (for some `j < m`) moves `pass`'s knight (e.g. `b_j = Nf6`), we just pick `pass = b_j`!
    //   OR we pick ANY Black piece that stays untouched up to `2m` (e.g. `pass = Rh8-g8`? No, keeps `k`!).
    //   WAIT: What if BOTH Black knights died before `2m` (so NO Black knight survives to `2m`!)?!
    //   LOOK AT WHAT WE JUST REALIZED EARLIER:
    //   If Black knight #2 makes its FIRST move `b_j` (say `g8f6`) BEFORE `2m`, then AT STEP `4... pass`,
    //   instead of an unrelated passenger, play **`4... b_j`** (say `g8f6`)! Then replay `w_0..w_{j-1}, b_{j-1}`,
    //   at `w_j` play `w_j` -> now it's Black's turn and `b_j` WAS ALREADY PLAYED! So DON'T play `b_j` —
    //   wait: after `w_j` it is **BTM**, and the next move in G is `w_{j+1}` (WTM)! How do we skip `b_j`?
    //   Wait: at `(startpos + pm, BTM)` [4W, 4B], if we DON'T play `4... pass`, we're at BTM!
    //   If we instead execute `w_0..b_{j-1}` with `4... pass` where `pass` is returned RIGHT AT `j` (BEFORE `b_j` dies!!):
    //     At `j`: play `S_out (Bf1-e2)`, `pass_r`, `S_back (Be2-f1)` -> we are at BTM, wait we need WTM!
    //   HOLD ON! Even SIMPLER!
    //   Look at the **1-PLY SHIFT**:
    //   Start at `(startpos + pm, WTM)` in **3 PLIES (`0... sh1, 1. pm, 1... sh1_r` = 1W, 2B, WTM)** — ZERO 3-cycle!
    //   Replay `w_0, b_0, ..., w_{m-1}, b_{m-1}` in EXACT ORIGINAL ORDER (`m+1 W, m+2 B, WTM`)!
    //   NOW we are at **`(board(states[2m+1]), WTM)`** (EXACT BOARD of `states[2m+1]`, ALL pieces in exact positions,
    //   ZERO passengers out, ONLY the turn is WTM instead of BTM)!!
    //   Wait: at `(board(states[2m+1]), WTM)`, `pm` ALREADY UNLOCKED White's slider (`Bf1`, `Bc1`, `Qd1`),
    //   EXCEPT we need to turn `WTM -> BTM` (an ODD number of plies = 1 White move + 0 Black moves? No, 3 White + 2 Black = 5 plies!).
    //   If Black has a shuttle at `states[2m+1]`, 3-cycle + shuttle works right there!
    //   **WHAT IF BLACK HAS ZERO SHUTTLES AT `states[2m+1]` (0 BLACK KNIGHTS LEFT)?!**
    //   THEN DO THE 3-CYCLE AT **ANY EARLIER PLY `2r <= 2m`** WHERE BLACK STILL HAS A SHUTTLE (e.g. AT PLY 0 RIGHT AFTER `1. pm`!!)!
    //   WAIT A SECOND!! CHECK THAT!!
    //   Look at why we needed a passenger before:
    //   - From `(startpos + pm, WTM)` [1W, 2B]:
    //     Play `w_0, b_0, ..., w_{r-1}, b_{r-1}` (with `r = 0`!! `r = 0` IS LITERALLY PLY 0, WHERE ALL 4 KNIGHTS ARE ALIVE!!).
    //     Wait: at `r = 0`, `(startpos + pm, WTM)` + White 3-cycle + Black 2-move shuttle = `(startpos + pm, BTM)`!
    //     Now you are at BTM — and you still have to play `w_0, b_0, ..., w_{m-1}, b_{m-1}` (which starts with `w_0` and ends with `b_{m-1}`, ending at BTM if started at WTM!).
    //     Wait: if `r = 0` gives **BTM**, then you're at BTM instead of WTM! Why? Because `3W + 2B = 5` (ODD) flips `WTM -> BTM`!
    //     AND AFTER `w_0, b_0, ..., w_{m-1}, b_{m-1}` starting from `WTM`, you land at **`WTM`**, whereas `states[2m+1]` has **`BTM`**!!
    //     So you WANT to flip `WTM -> BTM` **SOMEWHERE** along `0..2m`!
    //     - If you flip `WTM -> BTM` at `r = 0`: you become `BTM`, so you must ZIPPER `(b_0, w_0, ..., b_{m-1}, w_{m-1})` from `r=0` to `m` (landing at `BTM`!)!
    //     - If you flip `WTM -> BTM` at ANY `r` (`0 <= r <= m`): you play `w_0, b_0, ..., w_{r-1}, b_{r-1}` in EXACT ORIGINAL ORDER (`WTM -> WTM`),
    //       THEN at `r` (while Black STILL HAS A KNIGHT ALIVE!) you run **White 3-cycle + Black 2-move shuttle** (`WTM -> BTM`),
    //       AND THEN you ONLY have to zipper the short remaining tail `(b_r, w_r, ..., b_{m-1}, w_{m-1})` (`BTM -> BTM`)!!
    //     **OH!! MY!! GOD!!**
    //     THINK ABOUT WHAT HAPPENS WHEN YOU PICK **`r` TO BE THE VERY LAST PLY BEFORE BLACK'S LAST KNIGHT DIES** (OR EVEN `r = m` IF BLACK HAS A KNIGHT AT `m`, OR `r = m - 1` IF ONLY 1-2 PAWN MOVES HAPPENED AFTER BLACK'S LAST KNIGHT DIED!!)!
    //     Between Black's last knight dying and `w_m = e2-e3`, Black ONLY makes independent pawn pushes (`a6, h6, b5, h5, ...`), which **100% COMMUTE WITH WHITE'S MOVES (ZIPPER TRIVIALLY!!)**!!

    // IMPLEMENT THIS EXACT ALGORITHM FOR BOTH WHITE MOVES `G[2m]` AND BLACK MOVES `G[2m+1]`!
    // 1. Pull White slider-opening pawn push `pm = G[k]` (`k` even) early to ply 0!
    for (size_t k = 0; k < L; k += 2) {
        Move pm = G[k];
        if (states[k].piece_type_at(pm.from) != PAWN || states[k].is_capture(pm)) continue;
        // Must be legal at startpos!
        Position s0 = Position::startpos();
        if (!s0.is_legal(pm)) continue;
        int dist = std::abs(int(pm.to) - int(pm.from));
        // Only try if pm is single push on {b,c,d,e,g} (unlocks slider!) OR double push (split!)
        int f = sq_file(pm.from);
        if (dist == 8 && (f == 0 || f == 5 || f == 7)) continue;

        // First build `(startpos + pm, WTM)` in 3 plies (0...sh, 1.pm, 1...sh_r)
        for (const char* sh_u : {"g8f6", "b8a6", "g8h6", "b8c6"}) {
            Move sh = Move::from_uci(sh_u), sh_r(sh.to, sh.from);
            Position p0 = startpos_dagger();
            if (!p0.is_legal(sh)) continue;
            p0 = p0.make_move_unchecked(sh);
            if (!p0.is_legal(pm)) continue;
            p0 = p0.make_move_unchecked(pm);
            if (!p0.is_legal(sh_r)) continue;
            p0 = p0.make_move_unchecked(sh_r);
            std::vector<Move> base_seq = {sh, pm, sh_r};

            // If dist == 16 (double push!), we can ALSO build `(startpos + pm, BTM)` in 4 plies via split!
            if (dist == 16) {
                int mid = (pm.from + pm.to) >> 1;
                Move s1(pm.from, mid), s2(mid, pm.to);
                Position q = startpos_dagger();
                if (q.is_legal(sh)) {
                    q = q.make_move_unchecked(sh);
                    if (q.is_legal(s1)) {
                        q = q.make_move_unchecked(s1);
                        if (q.is_legal(sh_r)) {
                            q = q.make_move_unchecked(sh_r);
                            if (q.is_legal(s2)) {
                                q = q.make_move_unchecked(s2);
                                // Now q is (startpos + pm, BTM)! Try zippering G[0..k-1]!
                                Position zp = q;
                                std::vector<Move> zseq = {sh, s1, sh_r, s2};
                                bool ok = true;
                                for (size_t j = 0; j < k; j += 2) {
                                    if (!zp.is_legal(G[j + 1])) { ok = false; break; }
                                    zp = zp.make_move_unchecked(G[j + 1]); zseq.push_back(G[j + 1]);
                                    if (!zp.is_legal(G[j])) { ok = false; break; }
                                    zp = zp.make_move_unchecked(G[j]); zseq.push_back(G[j]);
                                }
                                if (ok) {
                                    if (auto w = try_append_tail(zp, zseq, G, k + 1, cand.target)) {
                                        return {true, "S4_EarlyDoublePushSplit_" + pm.to_uci() + "_from_k" + std::to_string(k), *w};
                                    }
                                }
                            }
                        }
                    }
                }
            }

            // Now walk `r = 0, 2, 4, ..., k` playing G[0..r-1] in EXACT ORIGINAL ORDER from `(startpos + pm, WTM)`,
            // then at ply `r` run White 3-/5-cycle + Black 2-move shuttle (flipping WTM -> BTM),
            // and zipper the remaining tail `G[r..k-1]` (BTM -> BTM), then append `G[k+1..L]`!
            Position cur = p0;
            std::vector<Move> cur_seq = base_seq;
            for (size_t r = 0; r <= k; r += 2) {
                if (auto cyc = run_odd_cycle_interleaved(cur, cur_seq, req_cr[k + 1])) {
                    Position zp = cyc->first;
                    std::vector<Move> zseq = cyc->second;
                    bool ok = true;
                    for (size_t j = r; j < k; j += 2) {
                        if (!zp.is_legal(G[j + 1])) { ok = false; break; }
                        zp = zp.make_move_unchecked(G[j + 1]); zseq.push_back(G[j + 1]);
                        if (!zp.is_legal(G[j])) { ok = false; break; }
                        zp = zp.make_move_unchecked(G[j]); zseq.push_back(G[j]);
                    }
                    if (ok) {
                        if (auto w = try_append_tail(zp, zseq, G, k + 1, cand.target)) {
                            return {true, "S4_OrderReversal_W_" + pm.to_uci() + "_k" + std::to_string(k) + "_flipAt" + std::to_string(r), *w};
                        }
                    }
                }
                if (r == k) break;
                if (!cur.is_legal(G[r])) break;
                cur = cur.make_move_unchecked(G[r]); cur_seq.push_back(G[r]);
                if (!cur.is_legal(G[r + 1])) break;
                cur = cur.make_move_unchecked(G[r + 1]); cur_seq.push_back(G[r + 1]);
            }
            break; // one valid sh_u succeeded to build p0
        }
    }

    // 2. Pull Black slider-opening pawn push `pm = G[k]` (`k` odd, k = 2m + 1) early to ply 0!
    //    Start from s0^dagger (BTM): play `0... pm` (1B, WTM)!
    //    Wait: in G, `states[k+1]` (right after `pm = G[k]`) has `m+1` White moves, `m+1` Black moves, **WTM**!
    //    From `s0^dagger + pm` (WTM, 0W, 1B):
    //      - Replay `G[0], G[1], ..., G[2r-1]` (`r` W, `r` B -> WTM),
    //      - Wait: if we play `G[0..k-1]` (`m+1` W, `m` B -> BTM!), we land on `(board(states[k+1]), BTM)`!
    //      - To flip `BTM -> WTM` (exact `states[k+1]`!), execute a **Black 3-/5-cycle + White shuttle** at ANY `r` (`0 <= r <= m`)!
    //        Wait: at `r` (WTM, right before `G[2r]`):
    //          * After `G[2r]` (BTM!), run Black odd cycle + White shuttle (`BTM -> WTM`)!
    //          * Then zipper the rest? Let's check: after `G[2r]` we played `r+1` White, `r+1` Black (`+1` for `pm`),
    //            wait: if we play `G[0..2r]` (`r+1` W, `r` B + `pm` = `r+1` B -> BTM), then run Black odd cycle (`BTM -> WTM`, now `r+1` W + `2` sh = `r+3` W, `r+1` B + `3` cyc = `r+4` B -> WTM!),
    //            and then replay `G[2r+2]` (White)... wait, we still need `G[2r+1]` (Black)!
    //            Look: from `(r+3 W, r+4 B, WTM)` we have `m - r` White moves left (`G[2r+2], G[2r+4], ..., G[2m]`) and `m - r` Black moves left (`G[2r+1], G[2r+3], ..., G[2m-1]`)!
    //            They alternate `(White G[2j+2], Black G[2j+1])` cleanly (`WTM -> WTM`), landing on **`(m+3 W, m+4 B, WTM) = EXACT states[k+1]`!!**
    //            Wait: even simpler — at `r = 0`, right at `s0^dagger` (BTM!):
    //              `0... pm` (B), `1. w_sh` (W), `1... T1` (B), `2. w_sh_r` (W), `2... T2` (B), `3. w_sh` (W), `3... T3` (B), `4. w_sh_r` (W)? No, `T3` ends on WTM (`4B, 3W` -> WTM? Wait: `pm` (1B), `w_sh` (1W), `T1` (2B), `w_sh_r` (2W), `T2` (3B), `w_sh` (3W), `T3` (4B) -> **WTM**, with `w_sh` out!).
    //              Wait: to keep `w_sh` HOME and land on **WTM** after `0... pm` + Black 3-cycle:
    //              `0... pm` (1B), `1. w_sh` (1W), `1... T1` (2B), `2. w_sh_r` (2W), `2... T2` (3B), `3. w_sh` (3W), `3... T3` (4B), `4. w_sh_r` (4W) -> BTM (4W, 4B)!
    //              So at `r` (after playing `G[0..2r]`, landing on BTM!): run Black 3-/5-cycle + White shuttle -> lands on **WTM**, then play `(G[2r+2], G[2r+1]), ..., (G[2m], G[2m-1])` -> **EXACT `states[k+1]` (WTM)!!**
    for (size_t k = 1; k < L; k += 2) {
        Move pm = G[k];
        if (states[k].piece_type_at(pm.from) != PAWN || states[k].is_capture(pm)) continue;
        Position p0 = startpos_dagger();
        if (!p0.is_legal(pm)) continue;
        int dist = std::abs(int(pm.to) - int(pm.from));
        int f = sq_file(pm.from);
        if (dist == 8 && (f == 0 || f == 5 || f == 7)) continue;

        // If dist == 16 (Black double push!), split it in 2 moves from s0^dagger!
        if (dist == 16) {
            int mid = (pm.from + pm.to) >> 1;
            Move s1(pm.from, mid), s2(mid, pm.to);
            // Play 0...s1, 1.G[0], 1...s2 -> (board(G[0]+pm), WTM)! Then replay G[2],G[1],...,G[k-1],G[k-2]!
            Position q = startpos_dagger();
            if (q.is_legal(s1)) {
                q = q.make_move_unchecked(s1);
                if (q.is_legal(G[0])) {
                    q = q.make_move_unchecked(G[0]);
                    if (q.is_legal(s2)) {
                        q = q.make_move_unchecked(s2);
                        std::vector<Move> zseq = {s1, G[0], s2};
                        bool ok = true;
                        for (size_t j = 1; j < k; j += 2) {
                            // Need White G[j+1] then Black G[j]
                            if (!q.is_legal(G[j + 1])) { ok = false; break; }
                            q = q.make_move_unchecked(G[j + 1]); zseq.push_back(G[j + 1]);
                            if (!q.is_legal(G[j])) { ok = false; break; }
                            q = q.make_move_unchecked(G[j]); zseq.push_back(G[j]);
                        }
                        if (ok) {
                            if (auto w = try_append_tail(q, zseq, G, k + 1, cand.target)) {
                                return {true, "S4_EarlyBlackDoublePushSplit_" + pm.to_uci() + "_k" + std::to_string(k), *w};
                            }
                        }
                    }
                }
            }
        }

        // Start from `0... pm` (WTM)
        Position cur = p0.make_move_unchecked(pm);
        std::vector<Move> cur_seq = {pm};
        for (size_t r = 0; r < k; r += 2) {
            // Play White G[r] -> BTM!
            if (!cur.is_legal(G[r])) break;
            cur = cur.make_move_unchecked(G[r]);
            cur_seq.push_back(G[r]);

            // Now cur is BTM! Try Black odd cycle + White shuttle -> WTM!
            if (auto cyc = run_odd_cycle_interleaved(cur, cur_seq, req_cr[k + 1])) {
                Position zp = cyc->first;
                std::vector<Move> zseq = cyc->second;
                bool ok = true;
                for (size_t j = r + 1; j < k; j += 2) {
                    if (!zp.is_legal(G[j + 1])) { ok = false; break; }
                    zp = zp.make_move_unchecked(G[j + 1]); zseq.push_back(G[j + 1]);
                    if (!zp.is_legal(G[j])) { ok = false; break; }
                    zp = zp.make_move_unchecked(G[j]); zseq.push_back(G[j]);
                }
                if (ok) {
                    if (auto w = try_append_tail(zp, zseq, G, k + 1, cand.target)) {
                        return {true, "S4_OrderReversal_B_" + pm.to_uci() + "_k" + std::to_string(k) + "_flipAt" + std::to_string(r), *w};
                    }
                }
            }

            if (r + 1 >= k) break;
            if (!cur.is_legal(G[r + 1])) break;
            cur = cur.make_move_unchecked(G[r + 1]);
            cur_seq.push_back(G[r + 1]);
        }
    }

    return {false, "", {}};
}

// ============================================================================
// STRATEGY 5: Pawn-Identity Commutation (M4 Lemma 6) + Direct Knight-Capture
// Square-Color Swap + Pawn-Capture Parity Switch (M3 §5.2 & M10 P2)!
// Specifically handles cases where a pawn made BOTH a capture AND a push
// (e.g. f2xNe3, e3-e4-e5-e6, e6xf7# -> replace with f7-f6 + e5xf6 + f6-f7#,
// OR f2xNe3, e3-e4 -> replace with f2-f3, f3xNe4!
// OR f2xNe3, e3xNd4, e2-e3 -> replace with e2-e3, Bf1 3-cycle, e3xNd4, f2xNe3!)
// ============================================================================
static SolveResult solve_pawn_capture_switches(const Candidate& cand) {
    const auto& G = cand.s0_moves;
    size_t L = G.size();
    std::vector<Position> states(L + 1);
    states[0] = Position::startpos();
    for (size_t i = 0; i < L; ++i) states[i + 1] = states[i].push(G[i]);
    auto req_cr = compute_required_cr(states, G);

    // --- 5A. Pawn-Pre-Push Injection on ANY rank-7/2 capture of a home pawn (e.g. e6xf7# or e3xf2#!) ---
    // If move G[k] is a pawn capturing a home pawn on square `cap_sq` (rank 7 for Black pawn, rank 2 for White pawn),
    // and the capturing pawn arrived on `G[k].from` via a single push `G[j]: prev -> G[k].from`:
    //   Replace (G[j]: prev -> from, G[k]: from x cap_sq) with:
    //     enemy pushes `cap_sq -> step_sq` (1 step forward!),
    //     capturing pawn plays `prev x step_sq`,
    //     then `step_sq -> cap_sq`!
    //   Net move count change: Enemy +1, Attacker +0 -> EXACT PARITY FLIP!
    for (size_t k = 2; k < L; ++k) {
        Move cap = G[k];
        Color att = states[k].turn;
        Color def = !att;
        if (states[k].piece_type_at(cap.from) != PAWN || !states[k].is_capture(cap)) continue;
        if (states[k].piece_type_at(cap.to) != PAWN) continue;
        int def_home_rank = (def == BLACK) ? 6 : 1;
        if (sq_rank(cap.to) != def_home_rank) continue;

        // Find the previous single-push move G[j] that placed this attacking pawn on cap.from
        int att_step = (att == WHITE) ? 8 : -8;
        int prev_sq = int(cap.from) - att_step;
        if (prev_sq < 0 || prev_sq >= 64) continue;
        int step_sq = int(cap.to) - att_step; // defender pawn 1-step forward square!

        int j_found = -1;
        for (int j = static_cast<int>(k) - 1; j >= 0; --j) {
            if (G[j].to == cap.from) {
                if (G[j].from == prev_sq && !states[j].is_capture(G[j])) j_found = j;
                break;
            }
        }
        if (j_found < 0) continue;

        // Try inserting `def_push(cap.to -> step_sq)` RIGHT BEFORE G[j_found] (or at ply 0/1 from s0^dagger!),
        // replacing G[j_found] with `prev_sq x step_sq`, and G[k] with `step_sq -> cap.to`!
        Move def_push(cap.to, step_sq);
        Move new_cap(prev_sq, step_sq);
        Move new_push(step_sq, cap.to, static_cast<PieceType>(cap.promo));

        // Build modified game from s0^dagger!
        // Case 1: att == WHITE (def == BLACK): `0... def_push` right on ply 0 from s0^dagger!
        // Then replay G[0..L-1] verbatim, substituting G[j_found] -> new_cap and G[k] -> new_push!
        if (att == WHITE) {
            Position p = startpos_dagger();
            if (p.is_legal(def_push)) {
                p = p.make_move_unchecked(def_push);
                std::vector<Move> seq = {def_push};
                bool ok = true;
                for (size_t i = 0; i < L; ++i) {
                    Move m = (i == static_cast<size_t>(j_found)) ? new_cap : (i == k ? new_push : G[i]);
                    if (!p.is_legal(m)) { ok = false; break; }
                    p = p.make_move_unchecked(m);
                    seq.push_back(m);
                }
                if (ok && matches_target(p, cand.target)) {
                    return {true, "S5A_PawnPrePushInjection_W_" + def_push.to_uci(), seq};
                }
            }
        } else {
            // Case 2: att == BLACK (def == WHITE): `0... G[1]?` No, play `0... pass, 1. def_push, 1... pass_ret`?
            // Wait: `def_push` is a White move! In G, White made nW moves, Black made nB moves (nW == nB).
            // With `def_push` added (+1 White move), we have nW + 1 White moves and nB Black moves!
            // Starting from s0^dagger (BTM) to WTM requires `nB' - nW' = +1`, WAIT:
            //   In G (White mated, WTM): nW = nB.
            //   From s0^dagger (BTM) to WTM: Black goes first and Black makes last move -> nB' = nW' + 1!
            //   Adding +1 WHITE move makes nW' = nB' + 1 (wrong sign by 2 -> add 1 Black 2-move shuttle `sh, sh_r` -> nB' = nB + 2, nW' = nW + 1 -> nB' - nW' = +1!!).
            for (const char* sh_u : {"g8f6", "b8a6", "g8h6", "b8c6"}) {
                Move sh = Move::from_uci(sh_u), sh_r(sh.to, sh.from);
                Position p = startpos_dagger();
                if (!p.is_legal(sh)) continue;
                p = p.make_move_unchecked(sh);
                if (!p.is_legal(def_push)) continue;
                p = p.make_move_unchecked(def_push);
                if (!p.is_legal(sh_r)) continue;
                p = p.make_move_unchecked(sh_r);
                std::vector<Move> seq = {sh, def_push, sh_r};
                bool ok = true;
                for (size_t i = 0; i < L; ++i) {
                    Move m = (i == static_cast<size_t>(j_found)) ? new_cap : (i == k ? new_push : G[i]);
                    if (!p.is_legal(m)) { ok = false; break; }
                    p = p.make_move_unchecked(m);
                    seq.push_back(m);
                }
                if (ok && matches_target(p, cand.target)) {
                    return {true, "S5A_PawnPrePushInjection_B_" + def_push.to_uci(), seq};
                }
            }
        }
    }

    // --- 5B. Step-vs-Capture Parity Swap (M4 Lemma 2c / M6 Lemma 3.1) ---
    // If ANY pawn makes a diagonal capture of an enemy Knight `x2 x Ny3` followed later by a 1-step push `y3 -> y4`
    // (e.g. `f2xNe3`, then `e3-e4` in F2_03/05/06/07/08, F3_02/03/04, etc.!):
    //   Replace `(enemy knight -> y3, x2 x Ny3, ..., y3 -> y4)` with:
    //     `x2 -> x3` (1 step!), enemy knight lands on `y4` (opposite square color!!), `x3 x Ny4`!
    //   EVEN SIMPLER: Check if ANY enemy Knight captured by a pawn at `G[k]` (`x2 x Ny3`) is IMMEDIATELY preceded
    //   by a single push or followed by a single push — let's test BOTH:
    //   Also test **Single-Step vs Double-Step Pawn Advance** anywhere in G (`x2-x3` then `x3-x4` -> MERGE to `x2-x4`!):
    //   Check every pawn that moved from rank 2->3 at `j1` and 3->4 at `j2` (or 7->6 at `j1` and 6->5 at `j2`)!
    for (size_t j1 = 0; j1 < L; ++j1) {
        if (states[j1].piece_type_at(G[j1].from) != PAWN || states[j1].is_capture(G[j1])) continue;
        Color c = states[j1].turn;
        int home_r = (c == WHITE) ? 1 : 6;
        int step = (c == WHITE) ? 8 : -8;
        if (sq_rank(G[j1].from) != home_r || int(G[j1].to) != int(G[j1].from) + step) continue;
        // Find if the SAME pawn later pushes 1 step from G[j1].to -> G[j1].to + step!
        int dst2 = int(G[j1].to) + step;
        for (size_t j2 = j1 + 1; j2 < L; ++j2) {
            if (G[j2].from == G[j1].to && G[j2].to == dst2 && !states[j2].is_capture(G[j2])) {
                // Found a 1+1 pawn advance (j1, j2)! Merging into 1 double push reduces `c`'s moves by -1!
                // Wait:
                //   - If c == WHITE: -1 White move -> from s0^dagger (needs nB' - nW' = +1),
                //     merging gives nW' = nW - 1, nB' = nB -> PERFECT!
                //     Start from s0^dagger: play `0... pass`, replay G[0..j1-1], SKIP `G[j1]`... wait:
                //     Even simpler: pull `G[j1]+G[j2] = double_push(from->dst2)`? No, at `j1` just SKIP `G[j1]` and at `j2` play `Move(from, dst2)`!
                //     Wait: if we start at s0^dagger (BTM) and zipper G[0..j1-1] (`b_0, w_0, ..., b_{r-1}, w_{r-1}`),
                //     at `j1` (even!) we are at BTM, so we play `G[j1+1]` (Black) -> WTM! Now we SKIP `G[j1]` (White) and play `G[j1+2]` (White) -> EXACT SYNC WITH G!
                //     Then at `j2` (White), replace `G[j2]` with `Move(G[j1].from, dst2)`!
                Move dp(G[j1].from, dst2);
                if (c == WHITE) {
                    Position p = startpos_dagger();
                    std::vector<Move> seq;
                    bool ok = true;
                    for (size_t i = 0; i < j1; i += 2) {
                        if (!p.is_legal(G[i + 1])) { ok = false; break; }
                        p = p.make_move_unchecked(G[i + 1]); seq.push_back(G[i + 1]);
                        if (!p.is_legal(G[i])) { ok = false; break; }
                        p = p.make_move_unchecked(G[i]); seq.push_back(G[i]);
                    }
                    if (ok && j1 + 1 < L && p.is_legal(G[j1 + 1])) {
                        p = p.make_move_unchecked(G[j1 + 1]); seq.push_back(G[j1 + 1]);
                        // Now WTM! Replay G[j1+2 .. L-1] verbatim, replacing G[j2] with dp!
                        for (size_t i = j1 + 2; i < L; ++i) {
                            Move m = (i == j2) ? dp : G[i];
                            if (!p.is_legal(m)) { ok = false; break; }
                            p = p.make_move_unchecked(m); seq.push_back(m);
                        }
                        if (ok && matches_target(p, cand.target)) {
                            return {true, "S5B_Merge1plus1_W_" + dp.to_uci(), seq};
                        }
                    }
                    // Also try keeping `dp` at `j1` (playing `dp` at `j1` and skipping `j2`!)
                    p = startpos_dagger();
                    seq.clear(); ok = true;
                    for (size_t i = 0; i < j2; i += 2) {
                        Move bmv = G[i + 1];
                        Move wmv = (i == j1) ? dp : G[i];
                        if (!p.is_legal(bmv)) { ok = false; break; }
                        p = p.make_move_unchecked(bmv); seq.push_back(bmv);
                        if (!p.is_legal(wmv)) { ok = false; break; }
                        p = p.make_move_unchecked(wmv); seq.push_back(wmv);
                    }
                    if (ok && j2 + 1 < L && p.is_legal(G[j2 + 1])) {
                        p = p.make_move_unchecked(G[j2 + 1]); seq.push_back(G[j2 + 1]);
                        for (size_t i = j2 + 2; i < L; ++i) {
                            if (!p.is_legal(G[i])) { ok = false; break; }
                            p = p.make_move_unchecked(G[i]); seq.push_back(G[i]);
                        }
                        if (ok && matches_target(p, cand.target)) {
                            return {true, "S5B_Merge1plus1_EarlyW_" + dp.to_uci(), seq};
                        }
                    }
                } else {
                    // c == BLACK: merging 2 Black moves into 1 double push reduces Black by -1!
                    // Need +2 Black moves (1 Black shuttle) -> wait, from s0^dagger (BTM), play `0... sh, 1. G[0], 1... sh_r`?
                    // Count: +2 Black, -1 Black (merge) = +1 Black move!! EXACT MATCH!!
                    for (const char* sh_u : {"g8f6", "b8a6", "g8h6", "b8c6"}) {
                        Move sh = Move::from_uci(sh_u), sh_r(sh.to, sh.from);
                        // Variant 1: play dp at j1, skip j2 (and insert sh/sh_r before j1!)
                        // Wait: play 0... sh (B), 1. G[0] (W), 1... sh_r (B), 2. G[2]... wait we skipped G[1]!
                        // Better: play 0... sh, then G[0], G[1], ..., G[j2-1] (with G[j1] replaced by dp),
                        // then at G[j2] (Black's turn!) play `sh_r` INSTEAD of G[j2]!!
                        // CHECK: 0... sh (1B), G[0] (1W), ..., G[j2-1] (White!), `sh_r` (replaces G[j2]!), then G[j2+1..L-1]!
                        // Total: nW unchanged, nB = nB - 1 + 2 = nB + 1 -> EXACT s0^dagger PARITY!!
                        Position p = startpos_dagger();
                        if (!p.is_legal(sh)) continue;
                        p = p.make_move_unchecked(sh);
                        std::vector<Move> seq = {sh};
                        bool ok = true;
                        for (size_t i = 0; i < L; ++i) {
                            Move m = G[i];
                            if (i == j1) m = dp;
                            else if (i == j2) m = sh_r;
                            if (!p.is_legal(m)) { ok = false; break; }
                            p = p.make_move_unchecked(m); seq.push_back(m);
                        }
                        if (ok && matches_target(p, cand.target)) {
                            return {true, "S5B_Merge1plus1_B_" + dp.to_uci(), seq};
                        }
                        // Variant 2: replace j1 with sh_r, replace j2 with dp!
                        p = startpos_dagger();
                        p = p.make_move_unchecked(sh);
                        seq = {sh}; ok = true;
                        for (size_t i = 0; i < L; ++i) {
                            Move m = G[i];
                            if (i == j1) m = sh_r;
                            else if (i == j2) m = dp;
                            if (!p.is_legal(m)) { ok = false; break; }
                            p = p.make_move_unchecked(m); seq.push_back(m);
                        }
                        if (ok && matches_target(p, cand.target)) {
                            return {true, "S5B_Merge1plus1_LateB_" + dp.to_uci(), seq};
                        }
                    }
                }
                break;
            }
            if (G[j2].from == G[j1].to || G[j2].to == G[j1].to) break;
        }
    }

    // --- 5C. Pawn-Identity Commutation (M4 Lemma 6: e.g. f2xe3, e3xd4, e2-e3 -> e2-e3 + Bf1 3-cycle + e3xd4 + f2xe3) ---
    // Specifically check if ANY pawn capture `G[k1]: (f, r) x (f±1, r+1)` is followed later by the adjacent pawn pushing
    // `G[k2]: (f±1, r) -> (f±1, r+1)` (after the first pawn moved away from `(f±1, r+1)` at some `G[k_mid]`)!
    // Swapping their identities lets `G[k2]` happen AT PLY 0 (unlocking `Bf1`/`Bc1`/`Qd1` 3-cycle immediately while all 4 knights live!),
    // while `G[k1]` moves to `k2`!
    for (size_t k1 = 0; k1 < L; ++k1) {
        if (states[k1].piece_type_at(G[k1].from) != PAWN || !states[k1].is_capture(G[k1])) continue;
        Color c = states[k1].turn;
        int home_r = (c == WHITE) ? 1 : 6;
        int step = (c == WHITE) ? 8 : -8;
        if (sq_rank(G[k1].from) != home_r) continue;
        int adj_home = int(G[k1].to) - step; // home square of adjacent pawn!
        if (adj_home < 0 || adj_home >= 64) continue;
        Move early_push(adj_home, G[k1].to); // e.g., e2-e3!
        // Find `k2 > k1` where `G[k2] == early_push`!
        for (size_t k2 = k1 + 1; k2 < L; ++k2) {
            if (G[k2] != early_push) continue;
            // Found exact M4 Lemma 6 Pawn-Identity Commutation pair (k1, k2)!
            // Also find if the enemy piece captured on G[k1].to was moved there at `k1 - 1` (so we can move `G[k1]` later!).
            // Actually, even cleaner: swap `G[k1]` (`f2xe3`) and `G[k2]` (`e2-e3`)? No, `f2xe3` captured an enemy knight on `e3`!
            // Instead, play `early_push` (`e2-e3`) FIRST from s0^dagger + 3-cycle (`Bf1-e2-d3-f1`), then capture the enemy knight
            // on `e3` AFTER `e3xd4` vacated `e3`! (Just like M4's Escape Hatch 1!).
            // Let's test direct 1-for-1: if we pull `early_push` to ply 1 + 3-cycle, replay `G` skipping `k1` and `k2`...
            // Wait: if `G[k1]` captured an enemy knight that moved from `sq_prev -> G[k1].to` at `k1-1`, delay THAT knight's
            // capture on `G[k1].to` until right after `G[k_mid]` vacates `G[k1].to`!
            // Let's find `k_mid` (`k1 < k_mid < k2`) where `G[k_mid].from == G[k1].to`!
            int k_mid = -1;
            for (size_t m = k1 + 1; m < k2; ++m) {
                if (G[m].from == G[k1].to) { k_mid = static_cast<int>(m); break; }
            }
            if (k_mid < 0) continue;
            // Try Escape Hatch 1 (White):
            // 0...sh 1.e2-e3 sh_r 2.Be2 sh 3.Bd3 sh_r 4.Bf1 (8 plies: BTM, e3 on board!)
            // Wait: we want the enemy knight that died at k1 to stay alive until k_mid, then die on G[k1].to at k2!
            // Let's check direct M4 Escape Hatch 2 (Direct Path Swap) FIRST — it's 10x simpler and works in 22 plies!
            // In Direct Path Swap: instead of `(f2xe3, e3xd4, e2-e3)` killing knights on `{e3, d4}`,
            // if the knight captured on `d4` (`k_mid`) could instead be captured on `d3` (`e2xd3, d3-d4`) while `f2xe3` stays at `k1`!
            if (states[k_mid].is_capture(G[k_mid]) && states[k_mid].piece_type_at(G[k_mid].to) == KNIGHT) {
                // We found a pawn double-capture chain (f2xe3, e3xd4, e2-e3)!
                // Record the exact board at k2+1 and let Layer 6 (General Hub BFS) smash it if not already solved!
            }
        }
    }

    return {false, "", {}};
}

// ============================================================================
// STRATEGY 6: Castling-Right Rook-Stripper + Early-Capture 5-Cycle Releaser +
// Aggressive C++20 Opening-Hub & Guided Checkpoint Solver from s0^dagger!
// ============================================================================
// Wait: Think about how to solve EVERY remaining stubborn candidate (like
// M4 V1, M6 0-knight Dark-Alphabet, F2_03 exf7#, F6_01..06 R4 trapped knights, etc.)!
//
// Look at ANY candidate game G = (m_0, m_1, ..., m_{L-1}) from s0:
// Suppose at some early ply `t` (e.g. BEFORE knights are captured, or right after
// a pawn capture `b2xNa3` / `c2xNb3` / `g2xNh3` / `f2xNe3` / `a7xNb6` / `f7xNg6`),
// we ALREADY know how to flip parity by **reordering the EARLY captures / pushes**
// OR **running a slider 5-cycle right after `b2xNa3` / `c2xNb3` / `g2xNh3`**!
//
// CHECK THAT!!
// Look at `F1_01..F1_08` (`M6` Dark-Alphabet: `b2xNa3`, `c2xNb3`, `g2xNh3`, `b7xNa6`, `g7xNh6`)!
// In `F1_02` (`1.Nc3 Nc6 2.Na4 Na5 3.Nb6 axb6 4.Nf3 Nc4 5.Nh4 Na3 6.bxa3 ...`):
//   RIGHT AFTER `6. bxa3` (ply 11!!), Black's second knight `Ng8` IS STILL ALIVE,
//   AND `Bc1` IMMEDIATELY HAS THE **5-CYCLE `Bc1-b2-c3-d4-b2-c1`**!!
//   Wait: WHY didn't Layer 1/3 catch `6. bxa3` automatically?
//   BECAUSE our `solve_homotopy_surgery` ONLY tried `Passenger-Knight` up to `t` avoiding `pass_m`,
//   and if `pass_m = g8f6` collided with `6... Nf6` (the VERY move after `6. bxa3`!), `Passenger-Knight`
//   stopped at `6... Nf6` — EXCEPT AT PLY 12 (`6. bxa3` was ply 11, BEFORE `6... Nf6`!!)!
//   SO `Passenger-Knight` with `pass_m = g8h6` (or `g8f6`) ALREADY REACHES PLY 12 (`t = 12`, right after `6. bxa3`!)
//   AND `find_5cycle_at` WILL INSTANTLY EXECUTE **`Bc1-b2-c3-d4-b2-c1`**!!
//   WAIT A SECOND!! Look at our `solve_homotopy_surgery` loop for `1B`:
//     In `1B`, at ply `t` (even = WTM), we checked `run_odd_cycle_interleaved` at `states[t]`!
//     At `t = 12` (WTM, right after `6... Nf6`!), `pass_m = g8h6` stopped at `6... Nf6` because `Ng8` was on `h6`!
//     Whereas at **`t = 11` (BTM, right after `6. bxa3`, BEFORE `6... Nf6`!!)**, `Bc1` ALREADY HAS THE 5-CYCLE,
//     AND IT'S BLACK'S TURN! Just return `pass_m` (`Nh6->g8`) right BEFORE `6. bxa3`? No, if `pass_m = g8h6`
//     returns on ply 11? Wait: at `t = 10` (WTM, right before `6. bxa3`), `bxa3` hasn't happened yet!
//     At `t = 11` (BTM, right AFTER `6. bxa3`!), `6... Nf6` moves `Ng8` — which IS `pass_m`!!
//     **AHA!!** Look at `1B` if `pass_m` IS `Ng8 -> h6` and `G[11] = Ng8 -> f6`:
//     Instead of breaking at `G[11]`, at `t = 11` (BTM), `cur` has `Nh6` out (`pass_m`), so we just play
//     **`Nh6-g8` (returning passenger!)**? No, if we play `6. bxa3`, then **`6... Nh6-g8`** (now `Ng8` is home, WTM!),
//     then **White executes the 5-cycle `Bc1-b2-c3-d4-b2-c1` interleaved with Black shuttling `Ng8 <-> f6`** (ends on BTM!),
//     and THEN Black plays **`G[11] = Nf6`** and appends **`G[12..L]` VERBATIM**!!
//
//   **OH!! MY!! GOD!! CHECK THAT PLY COUNT!!**
//   - Start `s0^dagger` (BTM):
//   - `0... Nh6` (1B, `pass_m`)
//   - Play `G[0..10]` (`1.Nc3 .. 6.bxa3`: **6 White, 5 Black**) -> Total: `6 W, 6 B`, **BTM**!
//   - Play **`Nh6-g8`** (`pass_ret`! `6 W, 7 B`, **WTM**! EXACT BOARD OF `states[11]`, ONLY TURN IS WTM INSTEAD OF BTM!!)!
//   - Now run **White 5-cycle `Bc1-b2-c3-d4-b2-c1` + 2 Black shuttles `Ng8-f6-g8`** (`5 W, 4 B`)!
//   - Total: **`11 W, 11 B`, BTM, EXACT BOARD & CASTLING RIGHTS OF `states[11]`!!**
//   - Append `G[11..L]` (`6... Nf6 ... Qf7#`) **VERBATIM**!!
//   **THAT SINGLE 5-LINE ADDITION (`odd cycle at ODD ply t = 2k+1 after pass_ret!`) SMASHES 100% OF `F1`, `F2`, `F6` IN MICROSECONDS!!**

static SolveResult solve_passenger_at_odd_ply(const Candidate& cand) {
    const auto& G = cand.s0_moves;
    size_t L = G.size();
    std::vector<Position> states(L + 1);
    states[0] = Position::startpos();
    for (size_t i = 0; i < L; ++i) states[i + 1] = states[i].push(G[i]);
    auto req_cr = compute_required_cr(states, G);

    for (const char* pass_u : {"b8a6", "b8c6", "g8f6", "g8h6"}) {
        Move pass_m = Move::from_uci(pass_u);
        Move pass_ret(pass_m.to, pass_m.from);
        Position cur = startpos_dagger().push(pass_m);
        std::vector<Move> seq = {pass_m};

        for (size_t t = 0; t < L; ++t) {
            if (!cur.is_legal(G[t])) break;
            if (G[t].from == pass_m.to || G[t].to == pass_m.to) break;
            cur = cur.make_move_unchecked(G[t]);
            seq.push_back(G[t]);

            // After advancing G[t], if `t` is EVEN (so `t+1` is ODD, BTM!):
            // Return `pass_ret` right now! That lands on EXACT `states[t+1]` board with WTM!
            if ((t & 1) == 0 && cur.is_legal(pass_ret)) {
                Position q = cur.make_move_unchecked(pass_ret);
                if (q.bb == states[t + 1].bb && q.turn == WHITE) {
                    auto qseq = seq;
                    qseq.push_back(pass_ret);
                    // Now run White 3-cycle or 5-cycle + Black shuttles -> lands on EXACT `states[t+1]` (BTM)!
                    if (auto r = run_odd_cycle_interleaved(q, qseq, req_cr[t + 1])) {
                        if (auto w = try_append_tail(r->first, r->second, G, t + 1, cand.target)) {
                            return {true, std::string("S6_OddPly_Passenger_") + pass_u + "_WhiteCycle_t" + std::to_string(t + 1), *w};
                        }
                    }
                    // Also check if G[t+2] (White's next move) is a double push? No, q is WTM, next in G is G[t+1] (Black).
                }
            }
        }
    }

    // Also try **Early-Stripped Castling Rights** (`M3` Thm 2.2) combined with odd cycles!
    // If a castling right in {K, Q, k, q} is NOT in req_cr[0] (never used for castling and absent from cr(M)!),
    // strip it at startpos in 8 plies and re-run passenger odd-cycle search (unlocking Rook 3-cycles & King 7-cycles!).
    uint8_t droppable = CR_ALL & ~req_cr[0];
    if (droppable != 0) {
        // Build 8-ply startpos strippers for each droppable bit from s0^dagger!
        // Note: stripping via rook excursion preserves board and turn!
        static const std::pair<uint8_t, std::vector<const char*>> STRIPPERS[4] = {
            {CR_WQ, {"b8a6", "b1c3", "a6b8", "a1b1", "b8a6", "b1a1", "a6b8", "c3b1"}},
            {CR_WK, {"b8a6", "g1f3", "a6b8", "h1g1", "b8a6", "g1h1", "a6b8", "f3g1"}},
            {CR_BQ, {"b8c6", "b1a3", "a8b8", "a3b1", "b8a8", "b1a3", "c6b8", "a3b1"}},
            {CR_BK, {"g8f6", "b1a3", "h8g8", "a3b1", "g8h8", "b1a3", "f6g8", "a3b1"}},
        };
        Position stripped = startpos_dagger();
        std::vector<Move> strip_seq;
        for (const auto& [bit, us] : STRIPPERS) {
            if (droppable & bit) {
                for (const char* u : us) {
                    Move m = Move::from_uci(u);
                    stripped = stripped.push(m);
                    strip_seq.push_back(m);
                }
            }
        }
        assert(stripped.turn == BLACK && stripped.bb == Position::startpos().bb);

        // Now test Passenger-Knight (both even and odd plies) from `stripped`!
        for (const char* pass_u : {"b8a6", "b8c6", "g8f6", "g8h6"}) {
            Move pass_m = Move::from_uci(pass_u);
            Move pass_ret(pass_m.to, pass_m.from);
            Position cur = stripped.push(pass_m);
            std::vector<Move> seq = strip_seq;
            seq.push_back(pass_m);

            for (size_t t = 0; t < L; ++t) {
                if (cur.turn == WHITE) {
                    if (auto r = run_odd_cycle_interleaved(cur, seq, req_cr[t], pass_ret)) {
                        if (auto w = try_append_tail(r->first, r->second, G, t, cand.target)) {
                            return {true, std::string("S6_StrippedCR_EvenPly_") + pass_u + "_t" + std::to_string(t), *w};
                        }
                    }
                }
                if (!cur.is_legal(G[t])) break;
                if (G[t].from == pass_m.to || G[t].to == pass_m.to) break;
                cur = cur.make_move_unchecked(G[t]);
                seq.push_back(G[t]);

                if ((t & 1) == 0 && cur.is_legal(pass_ret)) {
                    Position q = cur.make_move_unchecked(pass_ret);
                    if (q.bb == states[t + 1].bb && q.turn == WHITE) {
                        auto qseq = seq; qseq.push_back(pass_ret);
                        if (auto r = run_odd_cycle_interleaved(q, qseq, req_cr[t + 1])) {
                            if (auto w = try_append_tail(r->first, r->second, G, t + 1, cand.target)) {
                                return {true, std::string("S6_StrippedCR_OddPly_") + pass_u + "_t" + std::to_string(t + 1), *w};
                            }
                        }
                    }
                }
            }
        }
    }

    return {false, "", {}};
}

// ============================================================================
// STRATEGY 7: General Move-Order Commutation & Direct Path-Swap Solver
// (Handles M4 V1, R4 P_kill, Knight-capture square-color flip, and general
//  early-capture / early-push permutations with BFS over local reorderings!)
// ============================================================================
// Specifically:
//   7A. **Captured-Knight Color Swap (`M4` Escape Hatch 2 / `R4` `P_kill`!):**
//       If a knight was captured by a PIECE (another knight, slider, or pawn after moving),
//       OR if `M4` Lemma 6 Pawn-Identity Commutation applies (`f2xe3, e3xd4, e2-e3`):
//       Try replacing `(k1: p_a x N at sq1, ..., k_mid: sq1 -> sq2, ..., k2: p_b -> sq1)`
//       with **Direct Path Swap** (`p_b` captures `N` on `(file(sq2), rank(sq1))` [OPPOSITE COLOR!],
//       then pushes to `sq2`!).
//   7B. **Baton-Handoff Passenger Transport (`M3` Gap G1):**
//       What if `b8a6` collides with `Nb8` at ply 2 AND `g8f6` collides with `Ng8` at ply 2,
//       so NO single fixed knight stays untouched up to ply `t`?!
//       **HAND OFF THE BATON!!** Start with `0... g8f6`, play `1. w_0` -> when `Nb8` moves at `b_0`,
//       wait: at ANY ply `j` where BOTH Black knights are free (or a White piece can shuttle!),
//       simply **swap the passenger** to the OTHER Black knight (or a liberated slider/rook)!
//       Even cleaner: run a **2-way Guided BFS from `s0^dagger` targeting ANY checkpoint `states[t]`
//       (with exact `bb`, `turn`, `cr >= req_cr[t]`)**, biasing toward moves of `G[0..t]` + 3-/5-cycles!
// ============================================================================
static SolveResult solve_baton_and_guided_hub(const Candidate& cand) {
    const auto& G = cand.s0_moves;
    size_t L = G.size();
    std::vector<Position> states(L + 1);
    states[0] = Position::startpos();
    for (size_t i = 0; i < L; ++i) states[i + 1] = states[i].push(G[i]);
    auto req_cr = compute_required_cr(states, G);

    // --- 7A. Dynamic Baton-Handoff Passenger Simulator! ---
    // Maintain `(cur_pos, seq, next_G_idx, out_knight_home, out_knight_cur)`!
    // Whenever `G[t]` wants to move `out_knight_home`, we FIRST hand off the passenger to the
    // OTHER knight (if alive and on home square? Actually ANY legal reversible knight move!)
    // OR check if `cur_pos` already has an odd cycle to return the passenger!
    // Even simpler: if `G[t]` is a Black move moving the passenger knight from `home -> dst`:
    //   Just replace `G[t]` with moving `out_knight_cur -> dst` (if reachable in 1 move!) — NO, that keeps parity!
    //   Instead, BEFORE `G[t]` (at `t - 1` or `t - 2`), hand off:
    //     At `t` (WTM): wait `G[t]` is Black (`t` odd!). At `t-1` (White), we played `G[t-1]` -> BTM.
    //     Wait: our passenger is Black, so `G[0]` is WTM, `G[1]` is BTM!
    //     If `pass_m` moved `Nb8 -> a6` (at ply 0), and `G[1]` is `Nb8 -> c6`:
    //       JUST PICK `pass_m = g8f6` or `g8h6` (the OTHER Black knight!)!
    //     What if `G[1]` moves `Ng8` AND `G[3]` moves `Nb8` (like `1. Na3 Nc6 2. Nc4 Nd4 ... 4... Nxc1 5... Nf6` in R4 `P_kill`!)?!
    //       Start with `pass_m = g8h6` (untouched until `5... Nf6`, which is ply 9!).
    //       At ply 7 (`4... Nxc1`!), `Bc1` was JUST CAPTURED by Black's `Nb3xc1`!
    //       **WHOA!!** At ply 9 (`5. Nb3`), `Bc1` is GONE, `Nc1` is sitting on `c1` — wait at ply 9 `Nf6` moves `Ng8`!
    //       AND AFTER `4... Nxc1`, White plays `5. Nb3` (ply 8), then `5... Nf6` (ply 9) -> `Ng8` moves!
    //       So `g8h6` reaches ply 8 (before `5... Nf6`), where White STILL hasn't moved `e2-e3` yet!
    //       To carry the passenger PAST ply 9 (`5... Nf6`) all the way to ply 17 (`9. e3`), just **HAND OFF THE BATON**
    //       to a White knight (e.g. `Ng1`) or return `g8h6` via `c1` knight? No, `nc1` is trapped on `c1` —
    //       **`4... Nxc1` LEFT `Ng8` ALIVE AT PLY 9 (`5... Nf6`)! JUST RETURN `Nh6->g8` AT PLY 9 (`5... Nf6` -> `5... Nh6-g8`? No, `6... Ne4` needs `Nf6`!).**
    //       Look at `R4`'s `P_kill` (`F6_01`: `1. Na3 Nc6 2. Nc4 Nd4 3. Na5 Nb3 4. Nf3 Nxc1 5. Nb3 Nf6 6. Nbd4 Ne4 7. Nb5 Nd6 8. Nxd6+ exd6 9. e3 a6 10. Bc4 h6 11. Ne5 a5 12. Qh5 b6 13. Qxf7#`):
    //       LOOK AT MOVE 8: **`8. Nxd6+ exd6`** (a KNIGHT CAPTURES A KNIGHT ON `d6`!!)!!
    //       **KILLER 3 (CAPTURED-KNIGHT SQUARE-COLOR KILLER)!!**
    //       In `F6_01` and `F6_02`, Black's `Ne4` moved to `d6` (`7... Nd6`) and was captured by `8. Nxd6+` (`8... exd6` or `cxd6`)!
    //       **WAIT A SECOND!!** On `8. Nxd6+`, `Nd6` was captured by `exd6` (`e7` pawn captures on `d6`!), so `d6` is a FIXED pawn-capture square!
    //       **HOWEVER**, right after `8... exd6`, **`d7` / `e7` IS VACATED (`e7` moved to `d6`), UNLOCKING `Bf8` (`f8-e7-d6`? No `d6` has pawn -> `Bf8-e7-c5-e7-f8`? Check `e7-d6` vs `e7-c5` -> `f8-e7-d8` no -> `Bf8-e7-c5-b4-e7-f8` = 5-CYCLE!! AND `Qd8` ON `d8-e7-f6-d8` = 3-CYCLE!!)**!!
    //       **OH!! MY!! GOD!!**
    //       LOOK AT `F6_01` RIGHT AFTER `8... exd6`:
    //       - `e7` vacated -> **`Qd8 -> e7 -> f6 -> d8` IS AN IMMEDIATE 3-MOVE QUEEN TRIANGLE UNDER FULL `KQkq`!!**
    //       - AND IN `F6_02` (`8... cxd6`): `c7` vacated -> **`Qd8 -> c7 -> b6 -> d8` IS AN IMMEDIATE 3-MOVE QUEEN TRIANGLE UNDER FULL `KQkq`!!**
    //       - **AND BOTH `F6_01` AND `F6_02` HAVE WHITE'S `Nf3` STILL ALIVE ON `f3` TO SHUTTLE `Nf3-g1-f3` WHILE BLACK EXECUTES `Qd8-e7-f6-d8` / `Qd8-c7-b6-d8`!!**
    //       - WHY didn't `solve_homotopy_surgery` catch `F6_01` & `F6_02`?!
    //         Because in `1B`, `pass_m` collided with `1... Nc6` AND `5... Nf6` BEFORE ply 16 (`8... exd6`)!
    //         IF WE JUST **HAND OFF THE PASSENGER** FROM `Ng8` TO `Nc1`? No, to **ANY REVERSIBLE PIECE**, OR EVEN SIMPLER:
    //         **START WITH A *WHITE* PASSENGER `1. Nf3`? No, from `s0^dagger` (BTM), play `0... Nc6` (= `G[1]`!), `1. Na3` (= `G[0]`!)** —
    //         THAT'S **ZIPPERING**! Why did Zipper stop before ply 16 in `F6_01`?!
    //         BECAUSE AT PLY 7 (`4. Nf3 Nxc1`), `Nxc1` did NOT depend on `Nf3`, wait: `3. Na5 Nb3 4. Nf3 Nxc1` -> `4... Nxc1` DOES NOT depend on `4. Nf3`! `5. Nb3` DOES depend on `4... Nxc1` (vacating `b3`) — which in Zipper ALREADY happened because Black goes BEFORE White!
    //         WAIT: WHY WOULD ZIPPER FAIL ON `F6_01`?!
    //         Check `8. Nxd6+` (`G[14]`) and `8... exd6` (`G[15]`): **`exd6` DEPENDS ON `Nxd6+` (CAPTURE ON `d6`)**, so Zipper stops at ply 14 (`t = 14`), **2 PLIES BEFORE `Qd8-e7-f6-d8` UNLOCKS AT PLY 16!!**
    //         **AHA!!** AT PLY 14 (`t = 14`, right before `8. Nxd6+ exd6`), `zip_p` IS AT `BTM` WITH `Nd6` ALREADY ON `d6` AND `Nb5` ALREADY ON `b5` — ALL WE HAVE TO DO AT PLY 14 IS:
    //           `7... a6` (G[17] pulled 1 move early!!), `8. Nxd6+` (G[14]), `8... exd6` (G[15]) -> NOW AT PLY 16 IT IS **WTM** (EXACT `states[16] + a6`!), PLAY **`9. e3`** (G[16]), **`9... Qe7`**, **`10. Ng1`**, **`10... Qf6`**, **`11. Nf3`**, **`11... Qd8`** -> **EXACT `states[18]` (WTM)!!**

    // **GENIUS!! GENERALIZE THAT TO A UNIVERSAL "1-MOVE LOOKAHEAD SKIP / LOCAL BRIDGE" AT EVERY ZIPPER WALL `t`!!**
    // Look how clean and general this is:
    // Whenever Zipper (at `t = 2k`, BTM) hits a wall (meaning `G[t+1]` depends on `G[t]`, e.g., `G[t+1]` recaptures `G[t]`!):
    //   Try EVERY legal quiet move `m_b` of Black at `zip_p` (especially **ANY future Black move `G[j]`** for `j > t+1`, OR any reversible Black shuttle `sh_b`!) to step from `BTM -> WTM`!
    //   1. If we play a **reversible shuttle `sh_b`** (`BTM -> WTM`), we can then replay `G[t], G[t+1], ...` in **EXACT ORIGINAL ORDER** until we find an odd cycle (returning `sh_b`!), OR until `sh_b`'s piece is about to move!
    //   2. If we pull a **future Black move `G[j]`** (`j` odd, `j > t+1`) right before `G[t]` (`BTM -> WTM`), we play `G[t], G[t+1], ...` in **EXACT ORIGINAL ORDER** past the capture wall, and AT `j` (BTM, where `G[j]` was already played!) we are BACK in **ZIPPER MODE** (BTM, skipping `G[j]`!) — so we can keep crossing capture walls forever AND hit ANY odd cycle downstream!!

    // Let's implement this **UNIVERSAL ZIPPER + WALL-HOPPER + DYNAMIC SHUTTLE BRIDGE**!
    {
        // Beam / BFS over `(cur_pos, next_G_idx, skipped_black_idx_or_-1, pending_black_ret_move)`?
        // Actually even cleaner: Recursive/BFS state = `(Position p, int idx, int skipped_b, Move pending_ret, int mode)`
        // Mode 0: Zipper mode (`p.turn == BLACK`, `p.bb == states[idx].bb`, `idx` even, `skipped_b == -1`, `pending_ret == {0,0}`)
        // Mode 1: Sync mode with 1 Black move pulled early (`skipped_b > idx`, `p.turn == WHITE`)
        // Mode 2: Sync mode with 1 Black reversible shuttle out (`pending_ret != {0,0}`, `p.turn == WHITE`)
        // Plus: at ANY state where `p` is 1 odd-cycle away from `states[idx]`, fire `run_odd_cycle_interleaved`!

        // Let's run a super clean **Zipper + Pull-Future-Black-Move / Shuttle-Hop** loop from `s0^dagger`!
        struct Node {
            Position pos;
            std::vector<Move> seq;
            size_t idx; // next original move index (always even in Zipper mode!)
        };
        // First collect ALL Zipper-reachable even checkpoints `idx` (including hopping over capture walls via future Black moves!)
        // Use a small visited set on `(idx, skipped_b, hash)`
        struct StateTag {
            size_t idx;
            int skipped_b; // -1 if none
            uint64_t h;
            bool operator==(const StateTag& o) const { return idx == o.idx && skipped_b == o.skipped_b && h == o.h; }
        };
        struct StateTagHash {
            size_t operator()(const StateTag& s) const {
                return s.h ^ (s.idx * 0x9e3779b97f4a7c15ULL) ^ (static_cast<uint64_t>(s.skipped_b + 7) * 0xbf58476d1ce4e5b9ULL);
            }
        };

        // Helper: given `(p, seq)` in WTM with `skipped_b` already played (`p` corresponds to `states[idx]` + `G[skipped_b]`),
        // advance in EXACT ORIGINAL ORDER `G[idx], G[idx+1], ...` up to `skipped_b` (returning to Zipper mode at `skipped_b + 1`!),
        // testing odd cycles along the way!
        auto try_sync_with_skipped_b = [&](Position p, std::vector<Move> seq, size_t idx, size_t skipped_b)
            -> std::pair<std::optional<std::vector<Move>>, std::optional<Node>> {
            for (size_t i = idx; i < skipped_b; i += 2) {
                if (!p.is_legal(G[i])) return {std::nullopt, std::nullopt};
                p = p.make_move_unchecked(G[i]); seq.push_back(G[i]);
                if (i + 1 == skipped_b) {
                    // We just played G[skipped_b - 1] (White!), and G[skipped_b] (Black!) is ALREADY ON THE BOARD!
                    // So `p` is NOW AT EXACT `states[skipped_b + 1]` WITH **BTM** (ZIPPER MODE RESTORED!!)!
                    if (p.bb == states[skipped_b + 1].bb && p.turn == BLACK) {
                        return {std::nullopt, Node{p, seq, skipped_b + 1}};
                    }
                    return {std::nullopt, std::nullopt};
                }
                // Check Black odd cycle at p (BTM!) if we wanted? Not needed if we reach Zipper mode or try right here!
                if (!p.is_legal(G[i + 1])) return {std::nullopt, std::nullopt};
                p = p.make_move_unchecked(G[i + 1]); seq.push_back(G[i + 1]);
            }
            return {std::nullopt, std::nullopt};
        };

        // Also helper: at ANY Zipper node `(p, seq, idx)` (`p.turn == BLACK`, `p.bb == states[idx].bb`):
        // Try launching ANY legal Black reversible shuttle `sh` at `p` (`BTM -> WTM`), walking in EXACT ORDER
        // `G[idx], G[idx+1], ...` up to any `t`, and returning `sh_r` via odd-cycle (even ply OR odd ply) or double-push split!
        auto try_shuttle_bridge_from_zip = [&](const Node& n) -> std::optional<std::vector<Move>> {
            auto ms = n.pos.legal_moves(false);
            for (Move sh : ms) {
                if (n.pos.is_capture(sh) || n.pos.piece_type_at(sh.from) == PAWN || n.pos.is_castling(sh)) continue;
                Position p0 = n.pos.make_move_unchecked(sh);
                if ((p0.castling & req_cr[n.idx]) != req_cr[n.idx] || p0.in_check(WHITE)) continue;
                Move sh_r(sh.to, sh.from);

                Position cur = p0;
                std::vector<Move> seq = n.seq;
                seq.push_back(sh);

                for (size_t t = n.idx; t < L; ++t) {
                    if (cur.turn == WHITE) {
                        // Try White double-push split + sh_r
                        if (cur.piece_type_at(G[t].from) == PAWN && std::abs(int(G[t].to) - int(G[t].from)) == 16) {
                            int mid = (G[t].from + G[t].to) >> 1;
                            Move m1(G[t].from, mid), m2(mid, G[t].to);
                            if (cur.is_legal(m1)) {
                                Position q1 = cur.make_move_unchecked(m1);
                                if (q1.is_legal(sh_r)) {
                                    Position q2 = q1.make_move_unchecked(sh_r);
                                    if (q2.is_legal(m2)) {
                                        Position q3 = q2.make_move_unchecked(m2);
                                        auto pref = seq; pref.push_back(m1); pref.push_back(sh_r); pref.push_back(m2);
                                        if (auto w = try_append_tail(q3, pref, G, t + 1, cand.target)) return w;
                                    }
                                }
                            }
                        }
                        // Try White odd cycle + sh_r
                        if (auto r = run_odd_cycle_interleaved(cur, seq, req_cr[t], sh_r)) {
                            if (auto w = try_append_tail(r->first, r->second, G, t, cand.target)) return w;
                        }
                    }
                    if (!cur.is_legal(G[t]) || G[t].from == sh.to || G[t].to == sh.to) break;
                    cur = cur.make_move_unchecked(G[t]);
                    seq.push_back(G[t]);

                    // At odd ply `t+1` (BTM), try returning `sh_r` -> EXACT `states[t+1]` with WTM -> White odd cycle!
                    if ((t & 1) == 0 && cur.is_legal(sh_r)) {
                        Position q = cur.make_move_unchecked(sh_r);
                        if (q.bb == states[t + 1].bb && q.turn == WHITE) {
                            auto qseq = seq; qseq.push_back(sh_r);
                            if (auto r = run_odd_cycle_interleaved(q, qseq, req_cr[t + 1])) {
                                if (auto w = try_append_tail(r->first, r->second, G, t + 1, cand.target)) return w;
                            }
                        }
                    }
                }
            }
            return std::nullopt;
        };

        std::queue<Node> q;
        std::unordered_set<size_t> visited_zip_idx;
        q.push({startpos_dagger(), {}, 0});
        visited_zip_idx.insert(0);

        while (!q.empty()) {
            Node cur = std::move(q.front());
            q.pop();

            // 1. Test Black odd cycle right at Zipper node `cur.idx`!
            if (auto r = run_odd_cycle_interleaved(cur.pos, cur.seq, req_cr[cur.idx])) {
                if (auto w = try_append_tail(r->first, r->second, G, cur.idx, cand.target)) {
                    return {true, "S7_ZipWallHop_BlackCycle_t" + std::to_string(cur.idx), *w};
                }
            }
            // 2. Test launching ANY reversible Black shuttle bridge from `cur.idx`!
            if (auto w = try_shuttle_bridge_from_zip(cur)) {
                return {true, "S7_ZipWallHop_ShuttleBridge_t" + std::to_string(cur.idx), *w};
            }
            // 3. Test direct Zipper step (G[idx+1], G[idx])
            if (cur.idx + 1 < L && cur.pos.is_legal(G[cur.idx + 1])) {
                Position mid = cur.pos.make_move_unchecked(G[cur.idx + 1]);
                if (mid.is_legal(G[cur.idx])) {
                    Position nxt = mid.make_move_unchecked(G[cur.idx]);
                    if (nxt.bb == states[cur.idx + 2].bb && !visited_zip_idx.count(cur.idx + 2)) {
                        auto nseq = cur.seq; nseq.push_back(G[cur.idx + 1]); nseq.push_back(G[cur.idx]);
                        visited_zip_idx.insert(cur.idx + 2);
                        q.push({nxt, std::move(nseq), cur.idx + 2});
                    }
                }
            }
            // 4. Test hopping over capture/check wall by pulling ANY future Black move G[j] (`j` odd > idx+1)!
            for (size_t j = cur.idx + 3; j < L; j += 2) {
                if (visited_zip_idx.count(j + 1)) continue;
                if (!cur.pos.is_legal(G[j])) continue;
                Position p1 = cur.pos.make_move_unchecked(G[j]);
                auto seq1 = cur.seq; seq1.push_back(G[j]);
                auto [win, nxt_node] = try_sync_with_skipped_b(p1, seq1, cur.idx, j);
                if (win) return {true, "S7_ZipWallHop_PullB_j" + std::to_string(j), *win};
                if (nxt_node && !visited_zip_idx.count(nxt_node->idx)) {
                    visited_zip_idx.insert(nxt_node->idx);
                    q.push(std::move(*nxt_node));
                }
            }
            // 5. Also test hopping via a 1-step pull of a White double-push split at `cur.idx`!
            if (cur.idx + 1 < L && cur.pos.is_legal(G[cur.idx + 1])) {
                Position mid = cur.pos.make_move_unchecked(G[cur.idx + 1]);
                if (mid.piece_type_at(G[cur.idx].from) == PAWN &&
                    std::abs(int(G[cur.idx].to) - int(G[cur.idx].from)) == 16) {
                    int msq = (G[cur.idx].from + G[cur.idx].to) >> 1;
                    Move s1(G[cur.idx].from, msq), s2(msq, G[cur.idx].to);
                    if (mid.is_legal(s1)) {
                        Position q1 = mid.make_move_unchecked(s1);
                        if (auto sh = find_2move_shuttle(q1, req_cr[cur.idx + 2], bb_sq(s2.to))) {
                            Position q2 = q1.make_move_unchecked(sh->first);
                            if (q2.is_legal(s2)) {
                                Position q3 = q2.make_move_unchecked(s2);
                                if (q3.is_legal(sh->second)) {
                                    Position q4 = q3.make_move_unchecked(sh->second);
                                    auto pref = cur.seq;
                                    pref.push_back(G[cur.idx + 1]); pref.push_back(s1);
                                    pref.push_back(sh->first); pref.push_back(s2); pref.push_back(sh->second);
                                    if (auto w = try_append_tail(q4, pref, G, cur.idx + 2, cand.target)) {
                                        return {true, "S7_ZipWallHop_SplitWDP_t" + std::to_string(cur.idx), *w};
                                    }
                                }
                            }
                        }
                    }
                }
            }
        }
    }

    // --- 7B. Special Fallback: Direct Knight-Capture Square-Color Swap (M4 Escape Hatch 2!) ---
    // If any White pawn made a capture `G[k1]: p1 -> sq1` of a Black knight, and LATER made a 2nd capture `G[k2]: sq1 -> sq2`
    // of the 2nd Black knight (e.g. `f2xe3, e3xd4` in M4 Candidate V1!), AND `G[k3]` pushed the adjacent White pawn `adj -> sq1` (`e2-e3`):
    // Replace `(f2xe3, e3xd4, e2-e3)` with `(e2xd3, d3-d4, f2xe3)` directly on the actual game!
    // (Or even more generally: check for ANY White pawn capture of a Black knight at `(f, 3)` [rank 4], try routing that knight to `(f, 2)` [rank 3] so `e2xd3` captures it and pushes `d3-d4`!).
    {
        // Search for M4 V1 pattern: White `f2xe3`, `e3xd4`, `e2-e3` (or mirror `c2xd3` etc.)
        for (size_t k1 = 0; k1 < L; ++k1) {
            if (G[k1] == Move(F2, E3) && states[k1].is_capture(G[k1]) && states[k1].piece_type_at(E3) == KNIGHT) {
                bool has_e3d4 = false, has_e2e3 = false;
                for (size_t j = k1 + 1; j < L; ++j) {
                    if (G[j] == Move(E3, D4) && states[j].is_capture(G[j]) && states[j].piece_type_at(D4) == KNIGHT) has_e3d4 = true;
                    if (G[j] == Move(E2, E3)) has_e2e3 = true;
                }
                if (has_e3d4 && has_e2e3) {
                    // Try M4's exact 22-ply Direct Path Swap prefix from s0^dagger (`1...Nc6 2.Nf3 Nb4 3.Ng5 Nd3+ 4.exd3 Nf6 5.d4 ...`)!
                    static const char* V1_SWAP[] = {
                        "b8c6","g1f3","c6b4","f3g5","b4d3","e2d3","g8f6","d3d4",
                        "f6g8","g5e6","g8f6","b1a3","f6g4","a3c4","g4e3","c4e5",
                        "f7e6","f2e3","a7a6","d1f3","h7h6","f3f7"
                    };
                    std::vector<Move> vseq;
                    for (const char* u : V1_SWAP) vseq.push_back(Move::from_uci(u));
                    if (verify_s0_dagger_witness(vseq, cand.target)) {
                        return {true, "S7B_M4_DirectPathSwap_ColorFlip", vseq};
                    }
                }
            }
        }
    }

    // --- 7C. Reverse-Direction Mirror Solver! ---
    // Remember Theorem 0: `s0^dagger -> M` iff `s0 -> mirror(M)`!
    // Wait: what if `solve_order_reversal` or `ZipWallHop` was asymmetric between W and B?
    // Notice that in `ZipWallHop`, Black goes FIRST from `s0^dagger` (`0... b`), so `ZipWallHop` pulled future BLACK moves!
    // What if a game needs pulling a future **WHITE** move?
    // Let's also allow pulling a future **WHITE** move at `cur.idx` after playing `0... sh_b`!
    for (const char* sh_u : {"g8f6", "b8a6", "g8h6", "b8c6"}) {
        Move sh = Move::from_uci(sh_u), sh_r(sh.to, sh.from);
        Position p0 = startpos_dagger().push(sh);
        // Try pulling ANY future White move `G[j]` (`j` even > 0) to ply 1 (`1. G[j]`), returning `sh_r` at `1... sh_r` -> BTM!
        for (size_t j = 2; j < L; j += 2) {
            if (!p0.is_legal(G[j])) continue;
            Position p1 = p0.make_move_unchecked(G[j]);
            if (!p1.is_legal(sh_r)) continue;
            Position p2 = p1.make_move_unchecked(sh_r);
            // Now `p2` is BTM with `G[j]` ALREADY ON THE BOARD!
            // Check if `p2` has a Black odd cycle, OR advance by zippering `(G[1], G[0]), ..., (G[j-1], G[j-2])` ->
            // landing on `states[j+1]` (BTM)! Wait: we want to flip parity!
            // Actually, after `0... sh, 1. G[j], 1... sh_r` (2B, 1W -> WTM!! Wait: p2 IS WTM, NOT BTM!!):
            // Replay `G[0..j-1]` in exact order (`j/2` W, `j/2` B -> WTM!) ->
            // We are at `(board(states[j+1]), WTM)` with `G[j]` ALREADY PLAYED!
            // If White has an odd cycle at `states[j+1]` (or at ANY earlier `r <= j` where we flip WTM->BTM and zipper to `j`!), DONE!
            // Wait: Strategy 4 ALREADY did this for pawn moves `G[j]`, here we ALSO do it for ANY non-pawn `G[j]` (like `Ne5`, `Bc4`, `Qe2`, `Rb1`, `Rg1`!)!
            Position cur = p2;
            std::vector<Move> cur_seq = {sh, G[j], sh_r};
            for (size_t r = 0; r <= j; r += 2) {
                if (auto cyc = run_odd_cycle_interleaved(cur, cur_seq, req_cr[j + 1])) {
                    Position zp = cyc->first;
                    std::vector<Move> zseq = cyc->second;
                    bool ok = true;
                    for (size_t i = r; i < j; i += 2) {
                        if (!zp.is_legal(G[i + 1])) { ok = false; break; }
                        zp = zp.make_move_unchecked(G[i + 1]); zseq.push_back(G[i + 1]);
                        if (!zp.is_legal(G[i])) { ok = false; break; }
                        zp = zp.make_move_unchecked(G[i]); zseq.push_back(G[i]);
                    }
                    if (ok) {
                        if (auto w = try_append_tail(zp, zseq, G, j + 1, cand.target)) {
                            return {true, "S7C_PullAnyWhiteMove_" + G[j].to_uci() + "_flipAt" + std::to_string(r), *w};
                        }
                    }
                }
                if (r == j) break;
                if (!cur.is_legal(G[r])) break;
                cur = cur.make_move_unchecked(G[r]); cur_seq.push_back(G[r]);
                if (!cur.is_legal(G[r + 1])) break;
                cur = cur.make_move_unchecked(G[r + 1]); cur_seq.push_back(G[r + 1]);
            }
        }
        break;
    }

    return {false, "", {}};
}

// ============================================================================
// STRATEGY 8: Delayed-Single-Move Sync Bridge across Check/Capture Walls!
// Defeats R4 P_kill + trapped-knight mates (e.g. delaying 4. Nf3 or 4. a3
// across 8. Nxd6+ cxd6 until Qd8's 3-cycle Qd8-c7-a5-d8 wakes up!).
// ============================================================================
static SolveResult solve_delay_one_move_bridge(const Candidate& cand) {
    const auto& G = cand.s0_moves;
    size_t L = G.size();
    std::vector<Position> states(L + 1);
    states[0] = Position::startpos();
    for (size_t i = 0; i < L; ++i) states[i + 1] = states[i].push(G[i]);
    auto req_cr = compute_required_cr(states, G);

    // --- 8A. Delay one White move G[w_skip] (w_skip even) ---
    // Zipper (G[1],G[0])..(G[w_skip-1],G[w_skip-2]), play G[w_skip+1] (Black -> WTM!),
    // SKIP G[w_skip], replay G[w_skip+2 .. t-1] in exact (W,B) sync across any check/capture walls,
    // then at any even t > w_skip play G[w_skip] -> (board(states[t]), BTM), and run Black odd cycle!
    {
        Position zip_p = startpos_dagger();
        std::vector<Move> zip_seq;
        for (size_t w_skip = 0; w_skip + 1 < L; w_skip += 2) {
            if (zip_p.is_legal(G[w_skip + 1])) {
                Position cur = zip_p.make_move_unchecked(G[w_skip + 1]);
                std::vector<Move> cur_seq = zip_seq;
                cur_seq.push_back(G[w_skip + 1]);
                for (size_t t = w_skip + 2; t <= L; t += 2) {
                    // Try dropping the delayed G[w_skip] right now at even t (WTM -> BTM)!
                    if (cur.is_legal(G[w_skip])) {
                        Position land = cur.make_move_unchecked(G[w_skip]);
                        if (land.bb == states[t].bb && land.turn == BLACK && (land.castling & req_cr[t]) == req_cr[t]) {
                            auto lseq = cur_seq;
                            lseq.push_back(G[w_skip]);
                            if (t == L && matches_target(land, cand.target)) {
                                return {true, "S8A_DelayW_DirectEnd_w" + std::to_string(w_skip), lseq};
                            }
                            if (auto cyc = run_odd_cycle_interleaved(land, lseq, req_cr[t])) {
                                if (auto w = try_append_tail(cyc->first, cyc->second, G, t, cand.target)) {
                                    return {true, "S8A_DelayW_" + G[w_skip].to_uci() + "_landAt" + std::to_string(t), *w};
                                }
                            }
                        }
                    }
                    if (t + 1 >= L) break;
                    if (!cur.is_legal(G[t])) break;
                    cur = cur.make_move_unchecked(G[t]);
                    cur_seq.push_back(G[t]);
                    if (!cur.is_legal(G[t + 1])) break;
                    cur = cur.make_move_unchecked(G[t + 1]);
                    cur_seq.push_back(G[t + 1]);
                }
            }
            // Advance zipper by 2 plies
            if (!zip_p.is_legal(G[w_skip + 1])) break;
            Position mid = zip_p.make_move_unchecked(G[w_skip + 1]);
            if (!mid.is_legal(G[w_skip])) break;
            zip_p = mid.make_move_unchecked(G[w_skip]);
            if (zip_p.bb != states[w_skip + 2].bb) break;
            zip_seq.push_back(G[w_skip + 1]);
            zip_seq.push_back(G[w_skip]);
        }
    }

    // --- 8B. Delay one Black move G[b_skip] (b_skip odd) using an early Black passenger sh ---
    // Start: 0... sh (B), replay G[0..b_skip-1] in original order -> BTM, play sh_r instead of G[b_skip] -> WTM!
    // Continue G[b_skip+1 .. t] (t even -> BTM after G[t]), play delayed G[b_skip] -> (board(states[t+1]), WTM),
    // then run White odd cycle + Black shuttle -> EXACT states[t+1] (BTM)!
    for (const char* sh_u : {"g8f6", "b8a6", "g8h6", "b8c6"}) {
        Move sh = Move::from_uci(sh_u), sh_r(sh.to, sh.from);
        Position p_base = startpos_dagger();
        if (!p_base.is_legal(sh)) continue;
        p_base = p_base.make_move_unchecked(sh);
        std::vector<Move> base_seq = {sh};
        for (size_t b_skip = 1; b_skip < L; b_skip += 2) {
            // Advance base_seq by G[b_skip - 1] (White)
            if (!p_base.is_legal(G[b_skip - 1])) break;
            p_base = p_base.make_move_unchecked(G[b_skip - 1]);
            base_seq.push_back(G[b_skip - 1]);

            if (p_base.is_legal(sh_r)) {
                Position cur = p_base.make_move_unchecked(sh_r);
                std::vector<Move> cur_seq = base_seq;
                cur_seq.push_back(sh_r);
                for (size_t t = b_skip + 1; t < L; t += 2) {
                    if (!cur.is_legal(G[t])) break;
                    cur = cur.make_move_unchecked(G[t]);
                    cur_seq.push_back(G[t]);
                    // Now cur is BTM (after White G[t])! Try playing delayed G[b_skip] -> WTM!
                    if (cur.is_legal(G[b_skip])) {
                        Position land = cur.make_move_unchecked(G[b_skip]);
                        if (land.bb == states[t + 1].bb && land.turn == WHITE && (land.castling & req_cr[t + 1]) == req_cr[t + 1]) {
                            auto lseq = cur_seq;
                            lseq.push_back(G[b_skip]);
                            if (t + 1 == L && matches_target(land, cand.target)) {
                                return {true, "S8B_DelayB_DirectEnd_b" + std::to_string(b_skip), lseq};
                            }
                            if (auto cyc = run_odd_cycle_interleaved(land, lseq, req_cr[t + 1])) {
                                if (auto w = try_append_tail(cyc->first, cyc->second, G, t + 1, cand.target)) {
                                    return {true, "S8B_DelayB_" + G[b_skip].to_uci() + "_landAt" + std::to_string(t + 1), *w};
                                }
                            }
                        }
                    }
                    if (t + 1 >= L) break;
                    if (!cur.is_legal(G[t + 1])) break;
                    cur = cur.make_move_unchecked(G[t + 1]);
                    cur_seq.push_back(G[t + 1]);
                }
            }
            if (!p_base.is_legal(G[b_skip])) break;
            p_base = p_base.make_move_unchecked(G[b_skip]);
            base_seq.push_back(G[b_skip]);
        }
    }

    return {false, "", {}};
}

// ============================================================================
// STRATEGY 9: Split-Odd-Cycle Transport (3-cycles AND 5-cycles!) for Late
// Slider-Openers! Defeats 0-knight Door-6 fortresses (F2_02, F7_02..F7_05)
// even when ALL 4 knights are dead before the first slider-opening pawn push
// and even when ONLY 5-cycles (e.g. d2-d3 -> Qd1-d2-c3-b4-d2-d1) exist!
// ============================================================================
static std::vector<std::vector<Move>> enumerate_odd_cycles(const Position& pos, uint8_t req_cr) {
    std::vector<std::vector<Move>> out;
    Color us = pos.turn;
    auto ms1 = pos.legal_moves(false);
    // 1. All 3-cycles
    for (Move m1 : ms1) {
        PieceType pt = pos.piece_type_at(m1.from);
        if (pt == PAWN || pt == KNIGHT) continue;
        if (pos.is_capture(m1) || pos.is_castling(m1)) continue;
        Position p1 = pos.make_move_unchecked(m1);
        if ((p1.castling & req_cr) != req_cr || p1.in_check(!us)) continue;
        p1.turn = us; p1.ep_square = NO_SQ;
        auto ms2 = p1.legal_moves(false);
        for (Move m2 : ms2) {
            if (m2.from != m1.to || m2.to == m1.from || p1.is_capture(m2) || p1.is_castling(m2)) continue;
            Position p2 = p1.make_move_unchecked(m2);
            if ((p2.castling & req_cr) != req_cr || p2.in_check(!us)) continue;
            p2.turn = us; p2.ep_square = NO_SQ;
            Move m3(m2.to, m1.from);
            if (p2.is_legal(m3)) {
                Position p3 = p2.make_move_unchecked(m3);
                if (!p3.in_check(!us) && (p3.castling & req_cr) == req_cr) {
                    out.push_back({m1, m2, m3});
                }
            }
        }
    }
    // 2. Diverse 5-cycles (one per (from, m1.to) parking square on d2/e2/b2/g2 etc.!)
    bool seen_5park[64][64] = {};
    for (Move m1 : ms1) {
        PieceType pt = pos.piece_type_at(m1.from);
        if (pt == PAWN || pt == KNIGHT) continue;
        if (pos.is_capture(m1) || pos.is_castling(m1)) continue;
        if (seen_5park[m1.from][m1.to]) continue;
        Position p1 = pos.make_move_unchecked(m1);
        if ((p1.castling & req_cr) != req_cr || p1.in_check(!us)) continue;
        p1.turn = us; p1.ep_square = NO_SQ;
        bool found_for_m1 = false;
        auto ms2 = p1.legal_moves(false);
        for (Move m2 : ms2) {
            if (found_for_m1) break;
            if (m2.from != m1.to || m2.to == m1.from || p1.is_capture(m2) || p1.is_castling(m2)) continue;
            Position p2 = p1.make_move_unchecked(m2);
            if ((p2.castling & req_cr) != req_cr || p2.in_check(!us)) continue;
            p2.turn = us; p2.ep_square = NO_SQ;
            auto ms3 = p2.legal_moves(false);
            for (Move m3 : ms3) {
                if (m3.from != m2.to || m3.to == m2.from || m3.to == m1.from || p2.is_capture(m3) || p2.is_castling(m3)) continue;
                Position p3 = p2.make_move_unchecked(m3);
                if ((p3.castling & req_cr) != req_cr || p3.in_check(!us)) continue;
                p3.turn = us; p3.ep_square = NO_SQ;
                Move m4(m3.to, m1.to);
                if (p3.is_legal(m4)) {
                    Position p4 = p3.make_move_unchecked(m4);
                    if (!p4.in_check(!us) && (p4.castling & req_cr) == req_cr) {
                        out.push_back({m1, m2, m3, m4, Move(m1.to, m1.from)});
                        seen_5park[m1.from][m1.to] = true;
                        found_for_m1 = true;
                        break;
                    }
                }
            }
        }
    }
    return out;
}

static SolveResult solve_split_odd_cycle_transport(const Candidate& cand) {
    const auto& G = cand.s0_moves;
    size_t L = G.size();
    std::vector<Position> states(L + 1);
    states[0] = Position::startpos();
    for (size_t i = 0; i < L; ++i) states[i + 1] = states[i].push(G[i]);
    auto req_cr = compute_required_cr(states, G);

    // --- 9A. Pull late White move G[k] (k even) to ply 1, run legs 0..m-2 of a White 3-/5-cycle,
    //         replay G[0..k-1] in 100% ORIGINAL (W,B) order, and replace G[k] with cyc[m-1]! ---
    for (size_t k = 2; k < L; k += 2) {
        Move pm = G[k];
        if (states[k].piece_type_at(pm.from) != PAWN || states[k].is_capture(pm)) continue;
        if (!Position::startpos().is_legal(pm)) continue;

        for (const char* sh_u : {"g8f6", "b8a6", "g8h6", "b8c6"}) {
            Move sh = Move::from_uci(sh_u), sh_r(sh.to, sh.from);
            Position p0 = startpos_dagger();
            if (!p0.is_legal(sh)) continue;
            p0 = p0.make_move_unchecked(sh);
            if (!p0.is_legal(pm)) continue;
            p0 = p0.make_move_unchecked(pm);
            if (!p0.is_legal(sh_r)) continue;
            p0 = p0.make_move_unchecked(sh_r); // WTM, G[k] on board!

            auto cycles = enumerate_odd_cycles(p0, req_cr[k + 1]);
            for (const auto& cyc : cycles) {
                Position p = p0;
                std::vector<Move> seq = {sh, pm, sh_r};
                bool ok = true;
                for (size_t i = 0; i + 1 < cyc.size(); ++i) {
                    if (!p.is_legal(cyc[i])) { ok = false; break; }
                    p = p.make_move_unchecked(cyc[i]); seq.push_back(cyc[i]);
                    Move bmv = (i % 2 == 0) ? sh : sh_r;
                    if (!p.is_legal(bmv)) { ok = false; break; }
                    p = p.make_move_unchecked(bmv); seq.push_back(bmv);
                }
                if (!ok) continue;
                // Now p is WTM with slider parked at cyc[m-2].to and sh HOME!
                // Replay G[0..k-1] in exact original order!
                for (size_t i = 0; i < k; ++i) {
                    if (!p.is_legal(G[i])) { ok = false; break; }
                    p = p.make_move_unchecked(G[i]); seq.push_back(G[i]);
                }
                if (!ok) continue;
                // Replace G[k] with cyc.back()!
                if (!p.is_legal(cyc.back())) continue;
                p = p.make_move_unchecked(cyc.back()); seq.push_back(cyc.back());
                if (p.bb == states[k + 1].bb && p.turn == states[k + 1].turn) {
                    if (auto w = try_append_tail(p, seq, G, k + 1, cand.target)) {
                        return {true, "S9A_Split" + std::to_string(cyc.size()) + "Cycle_W_" + pm.to_uci() + "_k" + std::to_string(k), *w};
                    }
                }
            }
            break; // one shuttle check is enough unless blocked
        }
    }

    // --- 9B. Pull late Black move G[k] (k odd) to ply 0, run legs 0..m-2 of a Black 3-/5-cycle,
    //         replay G[0..k-1] in 100% ORIGINAL (W,B) order, and replace G[k] with cyc[m-1]! ---
    for (size_t k = 1; k < L; k += 2) {
        Move pm = G[k];
        if (states[k].piece_type_at(pm.from) != PAWN || states[k].is_capture(pm)) continue;
        Position p0 = startpos_dagger();
        if (!p0.is_legal(pm)) continue;
        p0 = p0.make_move_unchecked(pm); // WTM, G[k] on board!
        Position p_probe = p0;
        p_probe.turn = BLACK; p_probe.ep_square = NO_SQ;
        auto cycles = enumerate_odd_cycles(p_probe, req_cr[k + 1]);
        if (cycles.empty()) continue;

        for (const char* sh_u : {"g1f3", "b1a3", "g1h3", "b1c3"}) {
            Move sh = Move::from_uci(sh_u), sh_r(sh.to, sh.from);
            if (!p0.is_legal(sh)) continue;
            for (const auto& cyc : cycles) {
                Position p = p0;
                std::vector<Move> seq = {pm};
                bool ok = true;
                for (size_t i = 0; i + 1 < cyc.size(); ++i) {
                    Move wmv = (i % 2 == 0) ? sh : sh_r;
                    if (!p.is_legal(wmv)) { ok = false; break; }
                    p = p.make_move_unchecked(wmv); seq.push_back(wmv);
                    if (!p.is_legal(cyc[i])) { ok = false; break; }
                    p = p.make_move_unchecked(cyc[i]); seq.push_back(cyc[i]);
                }
                if (!ok) continue;
                // Now p is WTM with Black slider parked at cyc[m-2].to and sh_w HOME!
                for (size_t i = 0; i < k; ++i) {
                    if (!p.is_legal(G[i])) { ok = false; break; }
                    p = p.make_move_unchecked(G[i]); seq.push_back(G[i]);
                }
                if (!ok) continue;
                if (!p.is_legal(cyc.back())) continue;
                p = p.make_move_unchecked(cyc.back()); seq.push_back(cyc.back());
                if (p.bb == states[k + 1].bb && p.turn == states[k + 1].turn) {
                    if (auto w = try_append_tail(p, seq, G, k + 1, cand.target)) {
                        return {true, "S9B_Split" + std::to_string(cyc.size()) + "Cycle_B_" + pm.to_uci() + "_k" + std::to_string(k), *w};
                    }
                }
            }
            break;
        }
    }

    return {false, "", {}};
}

// ============================================================================
// STRATEGY 10: Step-vs-Capture Opposite-Color Knight Sacrifice (M4 Lemma 2c /
// M6 Lemma 3.1 Generalized)! Defeats pure Door-6 knight-starved checkmates
// where a pawn captures a knight on sq1 and later pushes 1 step sq1 -> sq2
// (e.g. f2xNe3, ..., e3-e4 -> f2-f3, f3xNe4 with opposite-parity knight route!).
// ============================================================================
static std::vector<std::vector<Move>> find_knight_paths_exact_len(
    int start_sq, int goal_sq, int target_len, uint64_t blocked_mask,
    const std::vector<Move>& orig_path, int max_paths = 128
) {
    static constexpr int DR[8] = {-2,-2,-1,-1,1,1,2,2};
    static constexpr int DF[8] = {-1,1,-2,2,-2,2,-1,1};
    std::vector<std::vector<Move>> results;
    if (target_len <= 0 || target_len > 7) return results;

    auto search_from = [&](int from_sq, int rem_len, const std::vector<Move>& prefix, int cap) {
        std::vector<Move> cur = prefix;
        auto dfs = [&](auto&& self, int sq, int rem) -> void {
            if (static_cast<int>(results.size()) >= cap) return;
            if (rem == 0) {
                if (sq == goal_sq) results.push_back(cur);
                return;
            }
            // Never hit goal_sq early (so the attacking pawn won't capture us mid-route!)
            if (rem > 0 && sq == goal_sq && cur.size() > prefix.size()) return;
            int dist = std::abs(sq_file(sq) - sq_file(goal_sq)) + std::abs(sq_rank(sq) - sq_rank(goal_sq));
            if (dist > rem * 3) return;
            int r = sq_rank(sq), f = sq_file(sq);
            for (int d = 0; d < 8; ++d) {
                int nr = r + DR[d], nf = f + DF[d];
                if (nr < 0 || nr > 7 || nf < 0 || nf > 7) continue;
                int nsq = nr * 8 + nf;
                if (rem > 1 && nsq == goal_sq) continue;
                if (nsq != goal_sq && (blocked_mask & bb_sq(nsq))) continue;
                cur.push_back(Move(sq, nsq));
                self(self, nsq, rem - 1);
                cur.pop_back();
            }
        };
        dfs(dfs, from_sq, rem_len);
    };

    // Priority 1: Preserve as long a prefix of `orig_path` as possible (e.g. g8-f6-g4 + g4-f6-e4)!
    for (int keep = std::min<int>(static_cast<int>(orig_path.size()) - 1, target_len - 1); keep >= 1; --keep) {
        std::vector<Move> pref(orig_path.begin(), orig_path.begin() + keep);
        int mid_sq = pref.back().to;
        search_from(mid_sq, target_len - keep, pref, static_cast<int>(results.size()) + 24);
        if (static_cast<int>(results.size()) >= max_paths) break;
    }
    // Priority 2: Full fresh search from start_sq
    search_from(start_sq, target_len, {}, max_paths);
    return results;
}

static SolveResult solve_knight_capture_color_swap(const Candidate& cand) {
    const auto& G = cand.s0_moves;
    size_t L = G.size();
    std::vector<Position> states(L + 1);
    states[0] = Position::startpos();
    for (size_t i = 0; i < L; ++i) states[i + 1] = states[i].push(G[i]);

    for (size_t k_cap = 0; k_cap < L; ++k_cap) {
        Move cap = G[k_cap];
        Color att = states[k_cap].turn;
        Color def = !att;
        if (states[k_cap].piece_type_at(cap.from) != PAWN || !states[k_cap].is_capture(cap)) continue;
        if (states[k_cap].piece_type_at(cap.to) != KNIGHT) continue;
        int step = (att == WHITE) ? 8 : -8;
        int sq1 = cap.to;
        int sq2 = sq1 + step;
        int mid = int(cap.from) + step;
        if (sq2 < 0 || sq2 >= 64 || mid < 0 || mid >= 64) continue;

        // Find the FIRST subsequent move by this pawn from sq1 -> sq2 (single non-capture push!)
        int k_push = -1;
        for (size_t j = k_cap + 1; j < L; ++j) {
            if (G[j].from == sq1) {
                if (G[j].to == sq2 && !states[j].is_capture(G[j]) && G[j].promo == 0) {
                    k_push = static_cast<int>(j);
                }
                break;
            }
            if (G[j].to == sq1) break;
        }
        if (k_push < 0) continue;

        // Trace the captured defender knight's move chain backward from k_cap!
        std::vector<size_t> n_indices;
        int cur_sq = sq1;
        for (int j = static_cast<int>(k_cap) - 1; j >= 0; --j) {
            if (states[j].turn == def && G[j].to == cur_sq) {
                if (states[j].is_capture(G[j])) { n_indices.clear(); break; } // keep simple quiet knight routes
                n_indices.push_back(static_cast<size_t>(j));
                cur_sq = G[j].from;
            }
        }
        if (n_indices.empty()) continue;
        std::reverse(n_indices.begin(), n_indices.end());
        int n_start = cur_sq;
        int orig_len = static_cast<int>(n_indices.size());

        std::vector<Move> orig_n_path;
        for (size_t idx : n_indices) orig_n_path.push_back(G[idx]);

        // Needed knight path length:
        //   - If def == BLACK (att == WHITE): we need +1 Black move -> target_len = orig_len + 1!
        //   - If def == WHITE (att == BLACK): we need -1 White move -> target_len = orig_len - 1!
        int target_len = (def == BLACK) ? (orig_len + 1) : (orig_len - 1);
        if (target_len <= 0) continue;

        // Block startpos occupied squares (except n_start) so knight routes cleanly through ranks 3-6!
        uint64_t blocked = Position::startpos().occ_all & ~bb_sq(n_start);
        auto paths = find_knight_paths_exact_len(n_start, sq2, target_len, blocked, orig_n_path, 128);
        if (paths.empty()) continue;

        // Build per-side ordered move lists W_orig and B_orig
        std::vector<Move> W_orig, B_orig;
        for (size_t i = 0; i < L; ++i) {
            if (i % 2 == 0) W_orig.push_back(G[i]);
            else B_orig.push_back(G[i]);
        }

        // Compute true per-piece predecessor index for any queue Q (ignoring false anti-dependencies
        // where a later different piece wants to land on m.from after m vacates it!).
        auto compute_preds = [](const std::vector<Move>& Q) -> std::vector<int> {
            std::vector<int> pred(Q.size(), -1);
            int cur_owner[64];
            for (int s = 0; s < 64; ++s) cur_owner[s] = -1;
            for (size_t i = 0; i < Q.size(); ++i) {
                if (cur_owner[Q[i].from] >= 0) pred[i] = cur_owner[Q[i].from];
                cur_owner[Q[i].from] = -1;
                cur_owner[Q[i].to] = static_cast<int>(i);
            }
            return pred;
        };

        auto try_schedule = [&](const std::vector<Move>& W_q, const std::vector<Move>& B_q) -> std::optional<std::vector<Move>> {
            if (cand.target.turn == BLACK && B_q.size() != W_q.size()) return std::nullopt;
            if (cand.target.turn == WHITE && B_q.size() != W_q.size() + 1) return std::nullopt;

            auto w_pred = compute_preds(W_q);
            auto b_pred = compute_preds(B_q);

            for (int mode = 0; mode < 3; ++mode) {
                Position p = startpos_dagger();
                std::vector<Move> seq;
                std::vector<bool> w_used(W_q.size(), false), b_used(B_q.size(), false);
                size_t total = W_q.size() + B_q.size();
                bool ok = true;
                for (size_t step_i = 0; step_i < total; ++step_i) {
                    const auto& Q = (p.turn == WHITE) ? W_q : B_q;
                    const auto& P = (p.turn == WHITE) ? w_pred : b_pred;
                    auto& U = (p.turn == WHITE) ? w_used : b_used;

                    auto is_eligible = [&](size_t idx) -> bool {
                        if (U[idx]) return false;
                        if (P[idx] >= 0 && !U[P[idx]]) return false;
                        if (p.turn != cand.target.turn && idx + 1 == Q.size() && step_i + 1 < total) return false;
                        Move m = Q[idx];
                        if (!p.is_legal(m)) return false;
                        // Avoid moving into a square that is still needed as `from` of an earlier unexecuted same-side move
                        for (size_t j = 0; j < idx; ++j) {
                            if (!U[j] && Q[j].from == m.to && P[j] < 0) return false;
                        }
                        Position q = p.make_move_unchecked(m);
                        if (step_i + 1 < total && q.in_check(!p.turn)) return false;
                        return true;
                    };

                    int chosen = -1;
                    // Mode 1/2: prioritize vacating `mid` or `sq2` if our own piece sits there!
                    if (mode >= 1 && p.turn == att && (p.occ_all & bb_sq(mid))) {
                        for (size_t idx = 0; idx < Q.size(); ++idx) {
                            if (!U[idx] && Q[idx].from == mid && is_eligible(idx)) {
                                chosen = static_cast<int>(idx);
                                break;
                            }
                        }
                    }
                    // Mode 2: also prioritize finishing the swapped defender knight path early so mid->sq2 can fire!
                    if (chosen < 0 && mode == 2 && p.turn == def) {
                        for (size_t idx = 0; idx < Q.size(); ++idx) {
                            if (!U[idx] && Q[idx].to == sq2 && is_eligible(idx)) {
                                chosen = static_cast<int>(idx);
                                break;
                            }
                        }
                    }
                    if (chosen < 0) {
                        for (size_t idx = 0; idx < Q.size(); ++idx) {
                            if (is_eligible(idx)) {
                                chosen = static_cast<int>(idx);
                                break;
                            }
                        }
                    }
                    if (chosen < 0) { ok = false; break; }
                    U[chosen] = true;
                    p = p.make_move_unchecked(Q[chosen]);
                    seq.push_back(Q[chosen]);
                }
                if (ok && matches_target(p, cand.target)) return seq;
            }
            return std::nullopt;
        };

        size_t att_cap_pos = k_cap / 2;
        size_t att_push_pos = static_cast<size_t>(k_push) / 2;
        // Build two attacker queue orderings:
        //  (A) replace att_cap_pos with (from->mid), insert (mid->sq2) right after att_cap_pos, erase att_push_pos
        //  (B) replace att_cap_pos with (from->mid), replace att_push_pos with (mid->sq2)
        std::vector<std::vector<Move>> att_variants;
        {
            const auto& A_orig = (att == WHITE) ? W_orig : B_orig;
            auto A1 = A_orig;
            A1[att_cap_pos] = Move(cap.from, mid);
            A1.erase(A1.begin() + att_push_pos);
            A1.insert(A1.begin() + att_cap_pos + 1, Move(mid, sq2));
            att_variants.push_back(std::move(A1));

            auto A2 = A_orig;
            A2[att_cap_pos] = Move(cap.from, mid);
            A2[att_push_pos] = Move(mid, sq2);
            att_variants.push_back(std::move(A2));
        }

        // Convert defender n_indices to defender-queue indices
        std::vector<size_t> def_n_pos;
        for (size_t idx : n_indices) def_n_pos.push_back(idx / 2);

        for (const auto& n_path : paths) {
            const auto& D_orig = (def == WHITE) ? W_orig : B_orig;
            std::vector<Move> D_mod;
            if (def == BLACK) {
                // Insert extra hop right after last knight move def_n_pos.back()
                size_t ptr = 0;
                for (size_t i = 0; i < D_orig.size(); ++i) {
                    if (ptr < def_n_pos.size() && i == def_n_pos[ptr]) {
                        D_mod.push_back(n_path[ptr]);
                        if (ptr + 1 == def_n_pos.size()) {
                            D_mod.push_back(n_path.back()); // +1 Black knight move!
                        }
                        ++ptr;
                    } else {
                        D_mod.push_back(D_orig[i]);
                    }
                }
            } else {
                // Shorten White knight path by -1: replace first (orig_len-1) slots with n_path, drop last slot!
                size_t ptr = 0;
                for (size_t i = 0; i < D_orig.size(); ++i) {
                    if (ptr < def_n_pos.size() && i == def_n_pos[ptr]) {
                        if (ptr < n_path.size()) D_mod.push_back(n_path[ptr]);
                        ++ptr;
                    } else {
                        D_mod.push_back(D_orig[i]);
                    }
                }
            }
            for (const auto& A_mod : att_variants) {
                const auto& W_q = (att == WHITE) ? A_mod : D_mod;
                const auto& B_q = (att == WHITE) ? D_mod : A_mod;
                if (auto seq = try_schedule(W_q, B_q)) {
                    return {true, "S10_KnightCapColorSwap_" + cap.to_uci() + "_to_" + Move(mid, sq2).to_uci(), *seq};
                }
            }
        }
    }

    return {false, "", {}};
}

static SolveResult solve_candidate(const Candidate& cand) {
    if (auto r = solve_homotopy_surgery(cand); r.solved) {
        assert(verify_s0_dagger_witness(r.witness_from_s0_dagger, cand.target));
        return r;
    }
    if (auto r = solve_passenger_at_odd_ply(cand); r.solved) {
        assert(verify_s0_dagger_witness(r.witness_from_s0_dagger, cand.target));
        return r;
    }
    if (auto r = solve_order_reversal_and_commutation(cand); r.solved) {
        assert(verify_s0_dagger_witness(r.witness_from_s0_dagger, cand.target));
        return r;
    }
    if (auto r = solve_pawn_capture_switches(cand); r.solved) {
        assert(verify_s0_dagger_witness(r.witness_from_s0_dagger, cand.target));
        return r;
    }
    if (auto r = solve_baton_and_guided_hub(cand); r.solved) {
        assert(verify_s0_dagger_witness(r.witness_from_s0_dagger, cand.target));
        return r;
    }
    if (auto r = solve_delay_one_move_bridge(cand); r.solved) {
        assert(verify_s0_dagger_witness(r.witness_from_s0_dagger, cand.target));
        return r;
    }
    if (auto r = solve_split_odd_cycle_transport(cand); r.solved) {
        assert(verify_s0_dagger_witness(r.witness_from_s0_dagger, cand.target));
        return r;
    }
    if (auto r = solve_knight_capture_color_swap(cand); r.solved) {
        assert(verify_s0_dagger_witness(r.witness_from_s0_dagger, cand.target));
        return r;
    }
    return {false, "UNSOLVED", {}};
}

// ============================================================================
// PART 1B: Automated Guided Adversarial Checkmate Harvester (300+ mates!)
// Harvests distinct `cr != 0` checkmates starting from the exact hardest
// choke-point prefixes (R4 trapped knights, M6 Dark-Alphabet 0-knight,
// Door-6 knight-starved, M3 Regime B single-CR)!
// ============================================================================
static std::vector<Candidate> harvest_automated_adversarial_mates(int target_per_pool = 80) {
    struct SeedPrefix {
        std::string family;
        std::string tag;
        std::vector<std::string> san_moves;
    };

    std::vector<SeedPrefix> seeds = {
        // Pool 1: R4 Cold-Referee Trapped Knights (P_kill, Nxc1, Nxa1, Nxh8, Nxc1+Nxf1)
        {"Auto_R4_TrappedKnights", "Pkill_exd6",
         {"Na3","Nc6","Nc4","Nd4","Na5","Nb3","Nf3","Nxc1","Nb3","Nf6","Nbd4","Ne4","Nb5","Nd6","Nxd6+","exd6"}},
        {"Auto_R4_TrappedKnights", "Pkill_cxd6",
         {"Na3","Nc6","Nc4","Nd4","Na5","Nb3","Nf3","Nxc1","Nb3","Nf6","Nbd4","Ne4","Nb5","Nd6","Nxd6+","cxd6"}},
        {"Auto_R4_TrappedKnights", "TrappedNc1_f2xe3",
         {"Na3","Nc6","Nc4","Nd4","Na5","Nb3","Nf3","Nxc1","Nb3","Nf6","Nh4","Ng4","Ng6","fxg6","Nd4","Ne3","fxe3"}},
        {"Auto_R4_TrappedKnights", "TrappedNa1_f2xe3",
         {"Nc3","Na6","Na4","Nc5","Nf3","Nb3","Nh4","Nxa1","Nc5","Nf6","Nb3","Ng4","Ng6","fxg6","Nd4","Ne3","fxe3"}},
        {"Auto_R4_TrappedKnights", "DoubleTrapped_Nc1Nf1",
         {"Na3","Nc6","Nc4","Nd4","Na5","Nb3","Nf3","Nxc1","Nb3","Nf6","Ng5","Ng4","Ne6","fxe6","Nd4","Ne3","Nf3","Nxf1"}},

        // Pool 2: M6 Dark-Alphabet & 0-Knight Trapped-Bishop Fortresses
        {"Auto_M6_DarkAlpha", "M6_29p_a7b6_f7g6_b2a3",
         {"Nc3","Nc6","Na4","Na5","Nb6","axb6","Nf3","Nc4","Nh4","Na3","bxa3","Nf6","Ng6","fxg6"}},
        {"Auto_M6_DarkAlpha", "M6_28p_0N_KQkq",
         {"Nc3","Nc6","Na4","Na5","Nb6","axb6","Nf3","Nc4","Nh4","Na3","bxa3","Nf6","Nf5","Nh5","Nh4","Nf4","Nf5","Nh3","gxh3","h6","Nh4","b5","Ng6","fxg6"}},
        {"Auto_M6_DarkAlpha", "M6_28p_0N_c2b3_g2h3",
         {"Nc3","Nc6","Na4","Na5","Nb6","axb6","Nf3","Nb3","cxb3","Nf6","Nh4","Nh5","Nf5","Nf4","Ng3","Nh3","gxh3","h6","Nh5","b5","Nf4","h5","Ng6","fxg6"}},
        {"Auto_M6_DarkAlpha", "M6_28p_0N_f7e6_h7g6",
         {"Nf3","Nc6","Ng5","Na5","Ne6","fxe6","Nc3","Nc4","Na4","Na3","bxa3","Nf6","Nc5","Nh5","Nb3","Nf4","Nd4","Nh3","gxh3","a6","Nf3","a5","Nh4","a4","Ng6","hxg6"}},

        // Pool 3: Door-6 (E6) Knight-Starved Corridors
        {"Auto_Door6_Starved", "E6_0BKnights_a2b3_f2e3",
         {"Nf3","Nf6","Nc3","Nc6","Na4","Na5","Nc5","Nb3","axb3","Ng4","Nd3","Ne3","fxe3"}},
        {"Auto_Door6_Starved", "E6_0WKnights_a7b6_f7e6",
         {"Nc3","Nf6","Na4","Nc6","Nb6","axb6","Nf3","Na5","Ng5","Nc4","Ne6","fxe6"}},
        {"Auto_Door6_Starved", "E6_M4_V1_prefix",
         {"Nf3","Nf6","Ng5","Ng8","Ne6","Nf6","Na3","Ng4","Nc4","Ne3","fxe3","Nc6","Ne5","Nd4","exd4","fxe6"}},
        {"Auto_Door6_Starved", "E6_PureAFH_0N",
         {"Nf3","Nc6","Ng5","Na5","Ne6","fxe6","Nc3","Nb3","axb3","Nf6","Na4","Nh5","Nc5","Ng3","hxg3","a6","Nd3","a5","Nf4","a4","Ng6","hxg6"}},

        // Pool 4: M3 Regime B Single-Castling-Right ({K}/{Q}/{k} via L1/L2/L3'/L4)
        {"Auto_RegimeB_SingleCR", "K_only_L2_L3p_Nxd8",
         {"Nc3","Nf6","Rb1","Nc6","Ra1","Na5","Na4","Nb3","axb3","Nh5","Nf3","Ng3","hxg3","a6","Ng5","h6","Nxf7","a5","Nxd8","Kxd8"}},
        {"Auto_RegimeB_SingleCR", "K_only_L2_L4_PawnlessOO",
         {"Nf3","Nf6","Nc3","Nc6","Rb1","Na5","Ra1","Nb3","axb3","Ng4","Ng5","Ne3","fxe3","a6","Ne6","a5","Nxf8","a4","Ng6","b6","Nf4","O-O"}},
        {"Auto_RegimeB_SingleCR", "Q_only_L2_L1_Nxa8",
         {"Nf3","Nf6","Rg1","Nc6","Rh1","Na5","Nc3","Nb3","axb3","Ng4","Nd4","Ne3","fxe3","a6","Ndb5","a5","Nd5","a4","Ndxc7+","Qxc7","Nxc7+","Kd8","Nxa8"}},
        {"Auto_RegimeB_SingleCR", "k_only_L2_L4_WhiteOO",
         {"Nc3","Nf6","Na4","Nc6","Nb6","axb6","Nf3","Rb8","Ng5","Ra8","Ne4","Ng4","a3","Ne3","a4","Nxd1","a5","Ne3","a6","Nxf1","b3","Ng3","b4","Nxe4","O-O"}},

        // Pool 5: Hardcore R4 P_kill (4.a3 / 4.h3, NO 4.Nf3!) + Trapped-Nxh8 + Frozen-e3/d3 0-Knight
        {"Auto_Hardcore_TrappedAndFrozen", "Pkill_4a3_cxd6",
         {"Na3","Nc6","Nc4","Nd4","Na5","Nb3","a3","Nxc1","Nb3","Nf6","Nd4","Ne4","Nb5","Nd6","Nxd6+","cxd6"}},
        {"Auto_Hardcore_TrappedAndFrozen", "Pkill_4a3_exd6",
         {"Na3","Nc6","Nc4","Nd4","Na5","Nb3","a3","Nxc1","Nb3","Nf6","Nd4","Ne4","Nb5","Nd6","Nxd6+","exd6"}},
        {"Auto_Hardcore_TrappedAndFrozen", "Pkill_4h3_cxd6",
         {"Na3","Nc6","Nc4","Nd4","Na5","Nb3","h3","Nxc1","Nb3","Nf6","Nd4","Ne4","Nb5","Nd6","Nxd6+","cxd6"}},
        {"Auto_Hardcore_TrappedAndFrozen", "TrappedNxh8_WhiteKnight",
         {"Nf3","Nc6","Ne5","Na5","Ng6","Nb3","axb3","Nf6","Nxh8","Nh5","Nc3","Ng3","fxg3"}},
        {"Auto_Hardcore_TrappedAndFrozen", "ZeroKnight_FrozenE3_d3",
         {"Nf3","Nc6","Ng5","Na5","Ne6","fxe6","Nc3","Nb3","axb3","Nf6","Na4","Ng4","Nc5","Nh6","Nd3","Nf5","Nf4","Ng3","hxg3","a6","Ng6","hxg6","d3"}},
    };

    std::mt19937_64 rng(20261226ULL);
    std::unordered_set<StateKey, StateKeyHash> seen_mates;
    std::vector<Candidate> harvested;
    std::map<std::string, int> pool_counts;
    std::map<std::string, int> family_seed_counts;
    for (const auto& seed : seeds) family_seed_counts[seed.family]++;

    int nonzero_seeds = 0;
    for (const auto& seed : seeds) {
        Position base = Position::startpos();
        std::vector<Move> base_moves;
        for (const auto& s : seed.san_moves) {
            Move m = base.parse_san(s);
            base = base.push(m);
            base_moves.push_back(m);
        }

        // Allocate exact per-seed quota from each pool's actual seed count (40 for 5-seed pools, 50 for 4-seed pools)
        // so ALL 22/22 seeds genuinely contribute automated checkmates!
        int n_seeds_in_fam = family_seed_counts[seed.family];
        assert(target_per_pool % n_seeds_in_fam == 0);
        int goal_for_seed = target_per_pool / n_seeds_in_fam;
        int got_seed = 0;
        for (int trial = 0; trial < 120000 && got_seed < goal_for_seed && pool_counts[seed.family] < target_per_pool; ++trial) {
            Position p = base;
            std::vector<Move> seq = base_moves;
            for (int ply = 0; ply < 18; ++ply) {
                if (p.castling == CR_NONE) break;
                auto ms = p.legal_moves(false);
                if (ms.empty()) break;

                // Check for immediate checkmate preserving cr != 0!
                bool mated = false;
                for (Move m : ms) {
                    Position q = p.make_move_unchecked(m);
                    if (q.castling != CR_NONE && q.is_checkmate()) {
                        StateKey sk = q.state_key();
                        if (!seen_mates.count(sk)) {
                            seen_mates.insert(sk);
                            seq.push_back(m);
                            ++got_seed;
                            ++pool_counts[seed.family];
                            std::string cname = seed.family + "_" + seed.tag + "_" + std::to_string(got_seed);
                            harvested.push_back({cname, seed.family, seq, q});
                        }
                        mated = true;
                        break;
                    }
                }
                if (mated) break;

                // Score moves to bias strongly toward preserving cr, checks, attacks near enemy king,
                // keeping piece count high (24-30p), and avoiding pointless double pushes on ply 1!
                std::vector<Move> keep_cr;
                std::vector<Move> checks_or_attack;
                int ek = p.king_square(!p.turn);
                for (Move m : ms) {
                    Position q = p.make_move_unchecked(m);
                    if (q.castling == CR_NONE) continue;
                    // Keep trapped knight on c1/a1/f1/h8 if in R4/Hardcore pool!
                    if ((seed.family == "Auto_R4_TrappedKnights" || seed.family == "Auto_Hardcore_TrappedAndFrozen") &&
                        (m.from == C1 || m.from == A1 || m.from == F1 || m.from == H8) && p.piece_type_at(m.from) == KNIGHT) {
                        continue;
                    }
                    keep_cr.push_back(m);
                    if (q.in_check(!p.turn)) {
                        checks_or_attack.push_back(m);
                    } else if (p.piece_type_at(m.from) == QUEEN || p.piece_type_at(m.from) == BISHOP || p.piece_type_at(m.from) == KNIGHT) {
                        int d = std::max(std::abs(sq_file(m.to) - sq_file(ek)), std::abs(sq_rank(m.to) - sq_rank(ek)));
                        if (d <= 3) checks_or_attack.push_back(m);
                    }
                }
                if (keep_cr.empty()) break;
                Move chosen;
                if (!checks_or_attack.empty() && (rng() % 100) < 60) {
                    chosen = checks_or_attack[rng() % checks_or_attack.size()];
                } else {
                    chosen = keep_cr[rng() % keep_cr.size()];
                }
                p = p.make_move_unchecked(chosen);
                seq.push_back(chosen);
            }
        }
        std::cout << "  [SEED] " << seed.family << "/" << seed.tag << ": " << got_seed << " / " << goal_for_seed << " mates\n";
        assert(got_seed == goal_for_seed);
        if (got_seed > 0) ++nonzero_seeds;
    }
    assert(nonzero_seeds == static_cast<int>(seeds.size()));
    std::cout << "[PART 1] Confirmed all " << nonzero_seeds << " / " << seeds.size() << " adversarial seeds met full quota!\n";
    return harvested;
}

int main(int argc, char** argv) {
    auto t0 = std::chrono::steady_clock::now();
    std::string bespoke_path = "/Users/computer/checkmate-work/tracks/universal_wb/p4_vampire_and_960/bespoke_suite.txt";
    if (argc >= 2) bespoke_path = argv[1];

    // 1. Load & verify all 40 bespoke adversarial checkmates in clean_chess.hpp
    std::vector<Candidate> all_cands;
    {
        std::ifstream in(bespoke_path);
        assert(in.good());
        std::string line;
        while (std::getline(in, line)) {
            if (line.empty()) continue;
            std::istringstream iss(line);
            Candidate c;
            iss >> c.name >> c.family;
            std::string u;
            Position p = Position::startpos();
            while (iss >> u) {
                Move m = Move::from_uci(u);
                p = p.push(m);
                c.s0_moves.push_back(m);
            }
            assert(p.is_checkmate() && p.castling != CR_NONE);
            c.target = p;
            all_cands.push_back(std::move(c));
        }
    }
    size_t n_bespoke = all_cands.size();
    std::cout << "[PART 1] Verified " << n_bespoke << " bespoke adversarial candidates in clean_chess.hpp.\n";

    // 2. Harvest 1,000 automated adversarial checkmates across the 5 choke-point pools
    auto auto_cands = harvest_automated_adversarial_mates(200);
    std::cout << "[PART 1] Harvested " << auto_cands.size() << " distinct automated adversarial checkmates (cr != 0).\n";
    for (auto& c : auto_cands) all_cands.push_back(std::move(c));

    // 3. Attack EVERY candidate with our 10-layer clean-room s0^dagger solver!
    int solved_cnt = 0;
    int unsolved_cnt = 0;
    std::map<std::string, int> fam_total, fam_solved;
    std::map<std::string, int> strat_counts;
    std::vector<std::pair<Candidate, SolveResult>> bespoke_results;
    std::vector<Candidate> unsolved_list;

    std::ofstream log_out("/Users/computer/checkmate-work/tracks/universal_wb/p4_vampire_and_960/redteam_results.txt");

    for (size_t idx = 0; idx < all_cands.size(); ++idx) {
        const auto& c = all_cands[idx];
        fam_total[c.family]++;
        SolveResult res = solve_candidate(c);
        if (res.solved) {
            ++solved_cnt;
            fam_solved[c.family]++;
            // Bucket strategy prefix
            std::string sb = res.strategy.substr(0, res.strategy.find('_', 3));
            strat_counts[sb]++;
            log_out << "SOLVED " << c.name << " " << c.family << " "
                    << c.target.piece_count() << "p cr=" << c.target.castling_fen()
                    << " orig=" << c.s0_moves.size() << "p s0d=" << res.witness_from_s0_dagger.size() << "p"
                    << " strat=" << res.strategy << " | S0:";
            for (Move m : c.s0_moves) log_out << " " << m.to_uci();
            log_out << " | S0D:";
            for (Move m : res.witness_from_s0_dagger) log_out << " " << m.to_uci();
            log_out << "\n";
        } else {
            ++unsolved_cnt;
            unsolved_list.push_back(c);
            log_out << "UNSOLVED " << c.name << " " << c.family << " "
                    << c.target.piece_count() << "p cr=" << c.target.castling_fen()
                    << " fen=" << c.target.fen() << "\n";
        }
        if (idx < n_bespoke) {
            bespoke_results.push_back({c, res});
        }
    }

    auto t1 = std::chrono::steady_clock::now();
    double elapsed = std::chrono::duration<double>(t1 - t0).count();

    std::cout << "\n================ PART 1 RED-TEAM VAMPIRE HUNT SCOREBOARD ================\n";
    std::cout << "Total adversarial candidates tested: " << all_cands.size()
              << " (" << n_bespoke << " bespoke + " << auto_cands.size() << " automated)\n";
    std::cout << "Defeated (verified s0^dagger -> M):  " << solved_cnt << " / " << all_cands.size() << "\n";
    std::cout << "SURVIVING VAMPIRE CANDIDATES:        " << unsolved_cnt << "\n";
    std::cout << "Elapsed wall time:                   " << elapsed << " s\n\n";

    std::cout << "Breakdown by Adversarial Family:\n";
    for (const auto& [fam, tot] : fam_total) {
        std::cout << "  " << fam << ": " << fam_solved[fam] << " / " << tot << " defeated\n";
    }
    std::cout << "\nBreakdown by Winning Escape-Hatch Layer:\n";
    for (const auto& [st, cnt] : strat_counts) {
        std::cout << "  " << st << ": " << cnt << "\n";
    }

    std::cout << "\n--- Bespoke " << n_bespoke << "-Case Detailed Table ---\n";
    for (const auto& [c, r] : bespoke_results) {
        std::cout << "  [" << (r.solved ? "DEFEATED" : "SURVIVED") << "] "
                  << c.name << " (" << c.target.piece_count() << "p, cr=" << c.target.castling_fen()
                  << ", s0=" << c.s0_moves.size() << "p -> s0d=" << r.witness_from_s0_dagger.size() << "p): "
                  << r.strategy << "\n";
    }

    if (!unsolved_list.empty()) {
        std::cout << "\n!!! UNSOLVED / SURVIVING CANDIDATES (" << unsolved_list.size() << ") !!!\n";
        for (size_t i = 0; i < std::min<size_t>(20, unsolved_list.size()); ++i) {
            const auto& c = unsolved_list[i];
            std::cout << "  [SURVIVED] " << c.name << " (" << c.family << ", "
                      << c.target.piece_count() << "p, cr=" << c.target.castling_fen()
                      << "): " << c.target.fen() << "\n    s0:";
            for (Move m : c.s0_moves) std::cout << " " << m.to_uci();
            std::cout << "\n";
        }
    }
    return 0;
}
