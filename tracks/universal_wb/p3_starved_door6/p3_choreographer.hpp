#pragma once

#include "/Users/computer/checkmate-work/tracks/t20_cleanroom_qc/clean_chess.hpp"

#include <algorithm>
#include <array>
#include <cassert>
#include <cstdint>
#include <iostream>
#include <optional>
#include <queue>
#include <stdexcept>
#include <string>
#include <vector>

namespace p3 {

using namespace clean_chess;

inline int sq_color(int sq) noexcept { return (sq_file(sq) + sq_rank(sq)) & 1; }

inline Position startpos_for(Color first_mover) {
    Position p = Position::startpos();
    p.turn = first_mover;
    return p;
}

// Replay a UCI/Move sequence from startpos (or mirrored startpos for S_B) and verify exact FIDE legality
inline Position replay_and_verify(Color first_mover, const std::vector<Move>& moves,
                                  bool verify_mirror_from_real_startpos = true) {
    Game g(startpos_for(first_mover));
    for (Move m : moves) {
        g.push(m);
        if (g.pos.halfmove_clock >= 150) {
            throw std::runtime_error("75-move draw triggered during replay!");
        }
        if (g.max_rep_seen >= 5) {
            throw std::runtime_error("5-fold repetition triggered during replay!");
        }
    }
    if (verify_mirror_from_real_startpos && first_mover == BLACK) {
        Game gm(Position::startpos());
        for (Move m : moves) {
            gm.push(m.mirror());
            assert(gm.pos.halfmove_clock < 150);
            assert(gm.max_rep_seen < 5);
        }
        assert(gm.pos.state_key() == g.pos.mirror().state_key());
    }
    return g.pos;
}

// Check if a move m in pos is a "reversible CR-preserving" move (quiet, non-pawn, preserves castling rights)
inline bool is_reversible_cr_preserving(const Position& pos, Move m) noexcept {
    if (pos.piece_type_at(m.from) == PAWN) return false;
    if (pos.is_capture(m)) return false;
    if (pos.is_castling(m)) return false;
    Position nxt = pos.make_move_unchecked(m);
    if (nxt.castling != pos.castling) return false;
    return true;
}

// Count reversible CR-preserving moves for color `c` in `pos` (flipping turn temporarily if needed)
inline int count_reversible_cr_moves(const Position& pos, Color c) {
    Position tmp = pos;
    tmp.turn = c;
    tmp.ep_square = NO_SQ;
    if (tmp.in_check(!c)) {
        // If !c is in check, this side-to-move isn't legal; caller only queries when c is not giving check
        return -1;
    }
    auto moves = tmp.legal_moves(false);
    int cnt = 0;
    for (Move m : moves) {
        if (is_reversible_cr_preserving(tmp, m)) ++cnt;
    }
    return cnt;
}

// Find a shortest legal knight path from `from` to `to` for color `c` on static board `pos`,
// avoiding `avoid_sqs` on all intermediate squares (and `to` unless `allow_final_cap`).
// Never checks enemy king on intermediate squares (nor on `to` unless `allow_final_check`).
// Also never leaves own king in check!
inline std::vector<int> bfs_knight_path(const Position& pos, Color c, int from, int to,
                                        uint64_t avoid_sqs = 0,
                                        bool allow_final_check = false,
                                        bool allow_final_cap = false) {
    assert(pos.mailbox[from] == (c == WHITE ? int(KNIGHT) : -int(KNIGHT)));
    if (from == to) return {from};

    // Build a reference position without this knight so we can test checks accurately
    Position base = pos;
    base.remove_piece(from);
    int opp_king = base.king_square(!c);
    uint64_t check_mask = (opp_king != NO_SQ) ? knight_attacks(opp_king) : 0ULL;

    // Can a square `sq` legally hold our knight without leaving our own king in check?
    auto own_king_safe = [&](int sq) -> bool {
        Position t = base;
        if (t.has_piece(sq)) t.remove_piece(sq);
        t.put_piece(sq, c, KNIGHT);
        return !t.in_check(c);
    };

    std::array<int, 64> parent;
    parent.fill(-1);
    std::queue<int> q;
    parent[from] = from;
    q.push(from);

    while (!q.empty()) {
        int u = q.front();
        q.pop();
        uint64_t nbrs = knight_attacks(u);
        while (nbrs) {
            int v = std::countr_zero(nbrs);
            nbrs &= nbrs - 1;
            if (parent[v] != -1) continue;
            if (v == to) {
                if (pos.has_piece(v)) {
                    if (!allow_final_cap || pos.color_at(v) == c) continue;
                }
                if (!allow_final_check && (check_mask & bb_sq(v))) continue;
                if (!own_king_safe(v)) continue;
                parent[v] = u;
                std::vector<int> path;
                for (int cur = to; cur != from; cur = parent[cur]) path.push_back(cur);
                path.push_back(from);
                std::reverse(path.begin(), path.end());
                return path;
            } else {
                if (pos.has_piece(v)) continue;
                if (avoid_sqs & bb_sq(v)) continue;
                if (check_mask & bb_sq(v)) continue;
                if (!own_king_safe(v)) continue;
                parent[v] = u;
                q.push(v);
            }
        }
    }
    return {};
}

// Find ANY legal 2-move reversible CR-preserving shuttle (m_out, m_back) for current `pos.turn`,
// avoiding `avoid_sqs` (neither origin nor destination in avoid_sqs, and no check to enemy king!).
inline std::optional<std::pair<Move, Move>> find_shuttle(const Position& pos,
                                                         uint64_t avoid_sqs = 0,
                                                         bool prefer_knight = true) {
    Color us = pos.turn;
    auto moves = pos.legal_moves(false);
    // Try knights first if prefer_knight, then sliders/rooks/king
    auto try_pass = [&](bool knights_only) -> std::optional<std::pair<Move, Move>> {
        for (Move m : moves) {
            PieceType pt = pos.piece_type_at(m.from);
            if (knights_only && pt != KNIGHT) continue;
            if (!knights_only && pt == KNIGHT) continue;
            if (!is_reversible_cr_preserving(pos, m)) continue;
            if (avoid_sqs & (bb_sq(m.from) | bb_sq(m.to))) continue;
            Position nxt = pos.make_move_unchecked(m);
            if (nxt.in_check(!us)) continue; // don't deliver check on a waiting shuttle!
            // Also verify reverse move is legal and check-free
            Move rev(m.to, m.from);
            Position back_test = nxt;
            back_test.turn = us;
            back_test.ep_square = NO_SQ;
            if (!back_test.is_legal(rev)) continue;
            Position back_pos = back_test.make_move_unchecked(rev);
            if (back_pos.in_check(!us)) continue;
            if (back_pos.castling != pos.castling) continue;
            return std::make_pair(m, rev);
        }
        return std::nullopt;
    };
    if (prefer_knight) {
        if (auto r = try_pass(true)) return r;
        return try_pass(false);
    } else {
        if (auto r = try_pass(false)) return r;
        return try_pass(true);
    }
}

struct Choreographer {
    Game g;
    Color start_turn;
    std::vector<Move> history;

    explicit Choreographer(Color first_mover)
        : g(startpos_for(first_mover)), start_turn(first_mover) {}

    const Position& pos() const noexcept { return g.pos; }

    void push(Move m) {
        g.push(m);
        history.push_back(m);
    }

    void push_uci(std::string_view uci) { push(Move::from_uci(uci)); }

    // Execute a single move `m` by `mover`, automatically inserting a 1-move opponent shuttle step
    // before and after if `pos().turn != mover` (the 3-ply Shuttle Lift!).
    // If `pos().turn == mover`, executes `m` directly (1 ply).
    // Returns false if blocked/no shuttle available.
    bool play_with_lift(Color mover, Move m, uint64_t shuttle_avoid = 0) {
        if (pos().turn == mover) {
            if (!pos().is_legal(m)) return false;
            push(m);
            return true;
        }
        // Need opponent (!mover) to shuttle out, mover plays m, opponent shuttles back!
        uint64_t av = shuttle_avoid | bb_sq(m.from) | bb_sq(m.to);
        auto sh = find_shuttle(pos(), av, true);
        if (!sh) return false;
        push(sh->first);
        if (!pos().is_legal(m)) return false;
        push(m);
        if (!pos().is_legal(sh->second)) return false;
        push(sh->second);
        return true;
    }

    // Execute a sequence of moves by a SINGLE color `mover`, interleaving a single opponent shuttle
    // (sh.first, sh.second) so the opponent's board state is 100% restored at the end!
    // If `pos().turn == mover`:
    //   - odd k moves -> ends at `pos().turn == !mover` (uses (k-1)/2 full shuttle cycles, exact restore!)
    //   - even k moves -> ends at `pos().turn == mover` (uses k/2 full shuttle cycles, exact restore!)
    // If `pos().turn != mover`:
    //   - odd k moves -> ends at `pos().turn == mover` (uses (k+1)/2 full shuttle cycles: sh_out, m0, sh_back... wait:
    //     for k=1: sh_out, m0, sh_back -> ends at mover!
    //     for k=3: sh_out, m0, sh_back, m1, sh_out, m2, sh_back -> ends at mover!)
    //   - even k moves -> ends at `pos().turn == !mover` (uses k/2? Wait: k=2: sh_out, m0, sh_back, m1 -> ends at !mover!)
    // Notice: IN EVERY SINGLE CASE, opponent's shuttle ends FULLY RESTORED (even number of opponent moves)!
    // Wait: check k=2 starting at !mover:
    //   sh_out (!m), m0 (m), sh_back (!m), m1 (m) -> 2 !m moves (RESTORED!), 2 m moves, ends at !mover!
    // Check k=3 starting at !mover:
    //   sh_out (!m), m0 (m), sh_back (!m), m1 (m), sh_out (!m), m2 (m), sh_back (!m) -> 4 !m moves (RESTORED!), 3 m moves, ends at mover!
    // Check k=2 starting at mover:
    //   m0 (m), sh_out (!m), m1 (m), sh_back (!m) -> 2 !m moves (RESTORED!), 2 m moves, ends at mover!
    // Check k=3 starting at mover:
    //   m0 (m), sh_out (!m), m1 (m), sh_back (!m), m2 (m) -> 2 !m moves (RESTORED!), 3 m moves, ends at !mover!
    // Check k=0: nothing to do!
    bool play_seq_for(Color mover, const std::vector<Move>& seq, uint64_t extra_avoid = 0) {
        if (seq.empty()) return true;
        uint64_t av = extra_avoid;
        for (Move m : seq) av |= bb_sq(m.from) | bb_sq(m.to);
        // Also avoid any intermediate squares on slider rays of seq!
        for (Move m : seq) {
            int f1 = sq_file(m.from), r1 = sq_rank(m.from);
            int f2 = sq_file(m.to), r2 = sq_rank(m.to);
            int df = (f2 > f1) ? 1 : (f2 < f1 ? -1 : 0);
            int dr = (r2 > r1) ? 1 : (r2 < r1 ? -1 : 0);
            if (df == 0 || dr == 0 || std::abs(f2 - f1) == std::abs(r2 - r1)) {
                int cf = f1 + df, cr = r1 + dr;
                while (cf != f2 || cr != r2) {
                    av |= bb_sq(make_sq(cf, cr));
                    cf += df;
                    cr += dr;
                }
            }
        }

        // Wait: if `pos().turn == mover` and `seq.size() == 1`, we don't even need a shuttle!
        if (pos().turn == mover && seq.size() == 1) {
            if (!pos().is_legal(seq[0])) return false;
            push(seq[0]);
            return true;
        }

        // Find a shuttle for opponent `!mover`
        Position opp_probe = pos();
        opp_probe.turn = !mover;
        opp_probe.ep_square = NO_SQ;
        // Careful: if `pos().turn == mover`, `seq[0]` executes before opponent moves;
        // find a shuttle valid AFTER seq[0] (or right now if !mover moves first).
        if (pos().turn == mover) {
            if (!pos().is_legal(seq[0])) return false;
            push(seq[0]);
            // Now it's !mover's turn, with seq[1..] remaining
            if (seq.size() == 1) return true;
            auto sh = find_shuttle(pos(), av, true);
            if (!sh) return false;
            bool out = false;
            for (size_t i = 1; i < seq.size(); ++i) {
                Move sm = out ? sh->second : sh->first;
                if (!pos().is_legal(sm)) return false;
                push(sm);
                out = !out;
                if (!pos().is_legal(seq[i])) return false;
                push(seq[i]);
            }
            if (out) {
                if (!pos().is_legal(sh->second)) return false;
                push(sh->second);
            }
            return true;
        } else {
            // !mover moves first!
            auto sh = find_shuttle(pos(), av, true);
            if (!sh) return false;
            bool out = false;
            for (size_t i = 0; i < seq.size(); ++i) {
                Move sm = out ? sh->second : sh->first;
                if (!pos().is_legal(sm)) return false;
                push(sm);
                out = !out;
                if (!pos().is_legal(seq[i])) return false;
                push(seq[i]);
            }
            if (out) {
                if (!pos().is_legal(sh->second)) return false;
                push(sh->second);
            }
            return true;
        }
    }

    // Walk a knight of color `c` from `from` to `to` (using opponent shuttles to keep opponent invariant!)
    // `bfs_only_avoid` keeps `c`'s path off those squares WITHOUT forbidding opponent's shuttle from using them!
    bool walk_knight(Color c, int from, int to, uint64_t avoid_sqs = 0,
                     bool allow_final_check = false, bool allow_final_cap = false,
                     uint64_t bfs_only_avoid = 0) {
        auto path = bfs_knight_path(pos(), c, from, to, avoid_sqs | bfs_only_avoid, allow_final_check, allow_final_cap);
        if (path.empty()) return false;
        std::vector<Move> moves;
        for (size_t i = 0; i + 1 < path.size(); ++i) {
            moves.push_back(Move(path[i], path[i + 1]));
        }
        return play_seq_for(c, moves, avoid_sqs);
    }

    // Find ANY living knight of color `c` and return its square (preferring `pref_sq` if occupied by own knight)
    int pick_knight(Color c, int pref_sq = NO_SQ, uint64_t exclude_mask = 0) const {
        uint64_t kn = pos().pieces(c, KNIGHT) & ~exclude_mask;
        if (pref_sq != NO_SQ && (kn & bb_sq(pref_sq))) return pref_sq;
        return kn ? std::countr_zero(kn) : NO_SQ;
    }

    // Bounce a knight (or any shuttle) of `pos().turn` once (+2 moves of pos().turn, +0 of opponent? No, wait:
    // if BOTH sides shuttle once, +2 plies each -> no change in turn!).
    // Wait: to waste 1 move of `mover`? Impossible with a bipartite shuttle!
    // To flip `pos().turn` WITHOUT changing board? Only via an odd cycle (which we run explicitly!).
    // To do a single 2-move bounce of `c` when `pos().turn == c`? That takes 1 opponent shuttle too (4 plies, no net change).
    // The ONLY reason to do a single move of `c` + opponent move is already handled by play_seq_for!
};

} // namespace p3
