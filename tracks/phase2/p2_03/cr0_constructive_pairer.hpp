#pragma once
#ifdef NDEBUG
#error "Assertions must remain enabled (-UNDEBUG)"
#endif

#ifndef CLEAN_CHESS_HEADER
#define CLEAN_CHESS_HEADER "/workspace/checkmate-work/tracks/t20_cleanroom_qc/clean_chess.hpp"
#endif
#include CLEAN_CHESS_HEADER

#include <algorithm>
#include <array>
#include <bit>
#include <cassert>
#include <cstdint>
#include <deque>
#include <iostream>
#include <optional>
#include <queue>
#include <string>
#include <unordered_map>
#include <unordered_set>
#include <utility>
#include <vector>

namespace p2_03 {

using namespace clean_chess;

inline int sq_color(int sq) noexcept {
    return (sq_file(sq) + sq_rank(sq)) & 1; // 0 = dark (a1), 1 = light (b1)
}

// ============================================================================
// 1. Exact C_0^{W1} State Predicate & Parity Invariant Phi_0^{W1}
// ============================================================================

struct WingDef {
    int corner, adj, ph, pp, psl;
    Color own;
};

static constexpr std::array<WingDef, 4> WINGS = {{
    {A1, B1, A2, A3, B3, WHITE}, // 0: Wa1
    {H1, G1, H2, H3, G3, WHITE}, // 1: Wh1
    {A8, B8, A7, A6, B6, BLACK}, // 2: Ba8
    {H8, G8, H7, H6, G6, BLACK}, // 3: Bh8
}};

struct C0Info {
    int p[4] = {};   // 0=home, 1=push1, 2=seal(WN@corner), 3=seal(BN@corner)
    int r[4] = {};   // 0=corner, 1=adj, 2=ph
    int qW = 0, qB = 0; // 0=alive, 1=dead
    int kW = 0, kB = 0; // 0=e1/e8, 1=d1/d8
    int cW = 0, cB = 0;
    int tW = 0, tB = 0;
    int fW = 0, fB = 0;
    int phi = 0;
};

inline bool in_C0_W1_body(const Position& p, C0Info* out_info = nullptr, bool require_cr0 = true) noexcept {
    if (require_cr0 && p.clean_castling_rights() != CR_NONE) return false;
    if (p.effective_ep_square() != NO_SQ) return false;

    static constexpr uint64_t W_INT = bb_sq(B2)|bb_sq(C2)|bb_sq(D2)|bb_sq(E2)|bb_sq(F2)|bb_sq(G2);
    static constexpr uint64_t B_INT = bb_sq(B7)|bb_sq(C7)|bb_sq(D7)|bb_sq(E7)|bb_sq(F7)|bb_sq(G7);
    if ((p.pieces(WHITE, PAWN) & W_INT) != W_INT) return false;
    if ((p.pieces(BLACK, PAWN) & B_INT) != B_INT) return false;
    if (std::popcount(p.pieces(WHITE, PAWN)) != 8 || std::popcount(p.pieces(BLACK, PAWN)) != 8) return false;
    if (p.pieces(WHITE, BISHOP) != (bb_sq(C1) | bb_sq(F1))) return false;
    if (p.pieces(BLACK, BISHOP) != (bb_sq(C8) | bb_sq(F8))) return false;
    if (std::popcount(p.pieces(WHITE, ROOK)) != 2 || std::popcount(p.pieces(BLACK, ROOK)) != 2) return false;
    if (std::popcount(p.pieces(WHITE, KING)) != 1 || std::popcount(p.pieces(BLACK, KING)) != 1) return false;

    int wq = std::popcount(p.pieces(WHITE, QUEEN));
    int bq = std::popcount(p.pieces(BLACK, QUEEN));
    if (wq > 1 || bq > 1) return false;
    int wk = p.king_square(WHITE), bk = p.king_square(BLACK);

    C0Info info;
    info.qW = 1 - wq;
    info.qB = 1 - bq;
    if (wq == 1) {
        if (!(p.pieces(WHITE, QUEEN) & bb_sq(D1)) || wk != E1) return false;
        info.kW = 0;
    } else {
        if (wk == E1) info.kW = 0;
        else if (wk == D1) info.kW = 1;
        else return false;
    }
    if (bq == 1) {
        if (!(p.pieces(BLACK, QUEEN) & bb_sq(D8)) || bk != E8) return false;
        info.kB = 0;
    } else {
        if (bk == E8) info.kB = 0;
        else if (bk == D8) info.kB = 1;
        else return false;
    }

    int wn = std::popcount(p.pieces(WHITE, KNIGHT));
    int bn = std::popcount(p.pieces(BLACK, KNIGHT));
    if (wn > 2 || bn > 2) return false;

    int mW = 1 ^ info.kW;
    int mB = 1 ^ info.kB;
    uint64_t used_w_rooks = 0, used_b_rooks = 0;

    for (int w = 0; w < 4; ++w) {
        const auto& g = WINGS[w];
        uint64_t P = p.pieces(g.own, PAWN);
        uint64_t R = p.pieces(g.own, ROOK);
        int wpar = 0;
        int rsq = NO_SQ;
        if (P & bb_sq(g.ph)) {
            info.p[w] = 0;
            if (R & bb_sq(g.corner)) { info.r[w] = 0; wpar = 0; rsq = g.corner; }
            else if (R & bb_sq(g.adj)) { info.r[w] = 1; wpar = 1; rsq = g.adj; }
            else return false;
        } else if (P & bb_sq(g.pp)) {
            info.p[w] = 1;
            if (R & bb_sq(g.corner)) { info.r[w] = 0; wpar = 1; rsq = g.corner; }
            else if (R & bb_sq(g.adj)) { info.r[w] = 1; wpar = 0; rsq = g.adj; }
            else if (R & bb_sq(g.ph)) { info.r[w] = 2; wpar = 0; rsq = g.ph; }
            else return false;
        } else if (P & bb_sq(g.psl)) {
            if (!(R & bb_sq(g.adj))) return false;
            if (p.pieces(WHITE, KNIGHT) & bb_sq(g.corner)) { info.p[w] = 2; ++info.tW; }
            else if (p.pieces(BLACK, KNIGHT) & bb_sq(g.corner)) { info.p[w] = 3; ++info.tB; }
            else return false;
            info.r[w] = 1;
            wpar = 0;
            rsq = g.adj;
            if (g.own == WHITE) ++info.cW; else ++info.cB;
        } else {
            return false;
        }
        if (g.own == WHITE) { used_w_rooks |= bb_sq(rsq); mW ^= wpar; }
        else { used_b_rooks |= bb_sq(rsq); mB ^= wpar; }
    }
    if (used_w_rooks != p.pieces(WHITE, ROOK)) return false;
    if (used_b_rooks != p.pieces(BLACK, ROOK)) return false;
    if (wn != 2 - info.cB || bn != 2 - info.cW) return false;
    info.fW = wn - info.tW;
    info.fB = bn - info.tB;
    if (info.fW < 0 || info.fB < 0) return false;
    if (p.in_check(!p.turn)) return false;

    uint64_t wkn = p.pieces(WHITE, KNIGHT);
    while (wkn) { int s = std::countr_zero(wkn); wkn &= wkn - 1; mW ^= sq_color(s); }
    uint64_t bkn = p.pieces(BLACK, KNIGHT);
    while (bkn) { int s = std::countr_zero(bkn); bkn &= bkn - 1; mB ^= sq_color(s); }
    if (info.p[3] >= 2) mW ^= 1; // Bh8 seal killed W_N on g6(1)
    if (info.p[0] >= 2) mB ^= 1; // Wa1 seal killed B_N on b3(1)
    info.phi = (mW ^ mB ^ int(p.turn)) & 1;

    if (out_info) *out_info = info;
    return true;
}

// ============================================================================
// 2. Exact Verified Castling Strippers (S8_WQ, S8_WK, S8_BQ, S8_BK, S16)
// ============================================================================

static const std::vector<std::string> S8_WQ = {"b1c3","b8c6","a1b1","c6b8","b1a1","b8c6","c3b1","c6b8"};
static const std::vector<std::string> S8_WK = {"g1f3","g8f6","h1g1","f6g8","g1h1","g8f6","f3g1","f6g8"};
static const std::vector<std::string> S8_BQ = {"b1c3","b8c6","c3b1","a8b8","b1c3","b8a8","c3b1","c6b8"};
static const std::vector<std::string> S8_BK = {"g1f3","g8f6","f3g1","h8g8","g1f3","g8h8","f3g1","f6g8"};
static const std::vector<std::string> S16_ALL = {
    "b1c3","b8c6","a1b1","a8b8","b1a1","b8a8","c3b1","c6b8",
    "g1f3","g8f6","h1g1","h8g8","g1h1","g8h8","f3g1","f6g8"
};

inline std::vector<Move> parse_uci_seq(const std::vector<std::string>& ucis, bool mirror_moves = false) {
    std::vector<Move> out;
    out.reserve(ucis.size());
    for (const auto& s : ucis) {
        Move m = Move::from_uci(s);
        out.push_back(mirror_moves ? m.mirror() : m);
    }
    return out;
}

inline std::vector<Move> build_cr_stripper(uint8_t strip_mask, bool from_tau = false) {
    std::vector<Move> out;
    if (strip_mask == CR_ALL) {
        return parse_uci_seq(S16_ALL, from_tau);
    }
    // If from_tau, we mirror the strip_mask first, run S8 from startpos, then mirror moves!
    uint8_t eff = from_tau ? uint8_t(((strip_mask & 3) << 2) | ((strip_mask >> 2) & 3)) : strip_mask;
    auto append_seq = [&](const std::vector<std::string>& ucis) {
        for (const auto& s : ucis) {
            Move m = Move::from_uci(s);
            out.push_back(from_tau ? m.mirror() : m);
        }
    };
    if (eff & CR_WQ) append_seq(S8_WQ);
    if (eff & CR_WK) append_seq(S8_WK);
    if (eff & CR_BQ) append_seq(S8_BQ);
    if (eff & CR_BK) append_seq(S8_BK);
    return out;
}

// ============================================================================
// 3. Strict Legal Game Runner & Verifier
// ============================================================================

struct GameRunner {
    Position cur;
    std::vector<Move> moves;

    explicit GameRunner(const Position& start) : cur(start) {}

    void play(Move m) {
        if (!cur.is_legal(m)) {
            std::cerr << "[ILLEGAL MOVE] " << m.to_uci() << " in " << cur.fen() << "\n";
            assert(false);
        }
        cur = cur.make_move_unchecked(m);
        moves.push_back(m);
    }

    void play_uci(const std::string& uci) { play(Move::from_uci(uci)); }

    void play_seq(const std::vector<Move>& seq) {
        for (Move m : seq) play(m);
    }
};

inline bool verify_dual_games(const std::vector<Move>& game_W,
                              const std::vector<Move>& game_B,
                              const Position& target,
                              bool check_board_stm_only = false) {
    Position pw = Position::startpos();
    for (Move m : game_W) {
        if (!pw.is_legal(m)) return false;
        pw = pw.make_move_unchecked(m);
    }
    Position pb = Position::startpos().mirror();
    for (Move m : game_B) {
        if (!pb.is_legal(m)) return false;
        pb = pb.make_move_unchecked(m);
    }
    if (check_board_stm_only) {
        return pw.bb == target.bb && pw.turn == target.turn &&
               pb.bb == target.bb && pb.turn == target.turn;
    }
    StateKey tk = target.state_key();
    return pw.state_key() == tk && pb.state_key() == tk;
}

// ============================================================================
// 4. Knight BFS & Single-Side Interleaved Planner
// ============================================================================

inline std::vector<int> knight_path_bfs(const Position& p, Color c, int src, int dst,
                                        uint64_t forbid_mid = 0, bool allow_dst_check = false) {
    if (src == dst) return {src};
    int ek = p.king_square(!c);
    uint64_t chk_mask = knight_attacks(ek);
    uint64_t occ = p.occ_all & ~bb_sq(src);

    int prev[64];
    std::fill(std::begin(prev), std::end(prev), -1);
    std::queue<int> q;
    prev[src] = src;
    q.push(src);

    while (!q.empty()) {
        int u = q.front();
        q.pop();
        uint64_t nbrs = knight_attacks(u);
        while (nbrs) {
            int v = std::countr_zero(nbrs);
            nbrs &= nbrs - 1;
            if (prev[v] != -1) continue;
            if (v == dst) {
                if (!allow_dst_check && (chk_mask & bb_sq(v))) continue;
                prev[v] = u;
                std::vector<int> path;
                for (int x = dst; x != src; x = prev[x]) path.push_back(x);
                path.push_back(src);
                std::reverse(path.begin(), path.end());
                return path;
            }
            if (occ & bb_sq(v)) continue;
            if (forbid_mid & bb_sq(v)) continue;
            if (chk_mask & bb_sq(v)) continue;
            prev[v] = u;
            q.push(v);
        }
    }
    return {};
}

// Find a reversible non-checking quiet shuttle (m1, m2) for color `c` that respects `forbid_sq` and `keep_cr`
inline bool find_shuttle(const Position& p, Color c, uint64_t forbid_from, uint64_t forbid_to,
                         uint8_t keep_cr, Move& m1, Move& m2) {
    // Temporarily evaluate legal moves of color c (p.turn must be c!)
    assert(p.turn == c);
    auto moves = p.legal_moves(false);
    int best_score = -1;
    Move best1, best2;

    for (Move m : moves) {
        if (p.is_capture(m) || p.is_castling(m)) continue;
        PieceType pt = p.piece_type_at(m.from);
        if (pt == PAWN) continue;
        if (forbid_from & bb_sq(m.from)) continue;
        if (forbid_to & bb_sq(m.to)) continue;
        Position q = p.make_move_unchecked(m);
        if (q.in_check()) continue; // never give check
        if ((q.clean_castling_rights() & keep_cr) != keep_cr) continue;
        // Check reverse move m_rev = (m.to -> m.from) would be legal on c's turn (ignoring !c's move)
        Position q2 = q;
        q2.turn = c;
        q2.ep_square = NO_SQ;
        Move rev(m.to, m.from);
        if (!q2.is_legal(rev)) continue;
        Position q3 = q2.make_move_unchecked(rev);
        if (q3.in_check()) continue;

        int score = 0;
        if (pt == KNIGHT) {
            int r = sq_rank(m.to);
            score = (r >= 2 && r <= 5) ? 100 : 80;
        } else if (pt == ROOK) {
            score = 60;
        } else if (pt == KING) {
            score = 50;
        } else {
            score = 40;
        }
        if (score > best_score) {
            best_score = score;
            best1 = m;
            best2 = rev;
        }
    }
    if (best_score < 0) return false;
    m1 = best1;
    m2 = best2;
    return true;
}

// Execute a single move `m` for `c` (handling turn alignment by playing 1 shuttle of `!c` if needed),
// OR execute a full sequence of moves for `c` while interleaving a shuttle for `!c` and leaving `!c` unchanged!
inline bool exec_plan_preserving_opp(GameRunner& g, Color c, const std::vector<Move>& plan,
                                     uint64_t opp_forbid_sq = 0, uint8_t keep_cr = 0) {
    if (plan.empty()) return true;
    Color opp = !c;
    // Build forbid mask for opponent: never touch any square used by plan!
    // AND if `plan` moves our KING, never let opponent shuttle onto any knight-attack square of the King's path!
    uint64_t plan_sqs = opp_forbid_sq;
    uint64_t opp_to_forbid = opp_forbid_sq;
    bool moves_king = (g.cur.piece_type_at(plan[0].from) == KING);
    for (Move m : plan) {
        plan_sqs |= bb_sq(m.from) | bb_sq(m.to);
        opp_to_forbid |= bb_sq(m.from) | bb_sq(m.to);
        if (moves_king) opp_to_forbid |= knight_attacks(m.to) | knight_attacks(m.from);
    }

    bool opp_toggled = false;
    Move s1, s2;

    if (g.cur.turn != c) {
        // Opponent must move first (1 shuttle half)
        if (!find_shuttle(g.cur, opp, plan_sqs, opp_to_forbid, keep_cr, s1, s2)) return false;
        g.play(s1);
        opp_toggled = true;
    }

    for (size_t i = 0; i < plan.size(); ++i) {
        if (!g.cur.is_legal(plan[i])) return false;
        g.play(plan[i]);
        if (i + 1 < plan.size()) {
            if (opp_toggled) {
                if (!g.cur.is_legal(s2)) return false;
                g.play(s2);
                opp_toggled = false;
            } else {
                if (!find_shuttle(g.cur, opp, plan_sqs, opp_to_forbid, keep_cr, s1, s2)) return false;
                g.play(s1);
                opp_toggled = true;
            }
        }
    }
    if (opp_toggled) {
        if (!g.cur.is_legal(s2)) return false;
        g.play(s2);
        opp_toggled = false;
    }
    return true;
}

// Move a knight of color `c` from `src` to `dst`, preserving opponent's pieces!
inline bool move_knight_to(GameRunner& g, Color c, int src, int dst,
                           uint64_t forbid_mid = 0, uint64_t opp_forbid = 0,
                           bool allow_dst_check = false, uint8_t keep_cr = 0) {
    if (src == dst) return true;
    auto path = knight_path_bfs(g.cur, c, src, dst, forbid_mid, allow_dst_check);
    if (path.empty()) return false;
    std::vector<Move> plan;
    for (size_t i = 0; i + 1 < path.size(); ++i) plan.emplace_back(path[i], path[i + 1]);
    return exec_plan_preserving_opp(g, c, plan, opp_forbid, keep_cr);
}

// Pick an empty safe parking square on ranks 3-5 for a knight of color `c`
inline int pick_safe_park(const Position& p, Color c, uint64_t avoid_mask) {
    int ek = p.king_square(!c);
    uint64_t bad = p.occ_all | knight_attacks(ek) | avoid_mask;
    // Prefer center ranks 4-5 (indices 24..39), then ranks 3,6 (16..23, 40..47)
    static constexpr int PREF[] = {
        D4, E4, C4, F4, D5, E5, C5, F5, B4, G4, B5, G5, A4, H4, A5, H5,
        C3, D3, E3, F3, C6, D6, E6, F6, B3, G3, B6, G6, A3, H3, A6, H6
    };
    for (int sq : PREF) {
        if (!(bad & bb_sq(sq))) return sq;
    }
    for (int sq = 0; sq < 64; ++sq) {
        if (!(bad & bb_sq(sq))) return sq;
    }
    return NO_SQ;
}

// Move all knights of color `c` off `bad_mask` to safe parking squares
inline bool clear_knights_from(GameRunner& g, Color c, uint64_t bad_mask, uint64_t opp_forbid = 0, uint8_t keep_cr = 0) {
    for (int iter = 0; iter < 4; ++iter) {
        uint64_t kn = g.cur.pieces(c, KNIGHT) & bad_mask;
        if (!kn) return true;
        int sq = std::countr_zero(kn);
        int dst = pick_safe_park(g.cur, c, bad_mask | opp_forbid);
        if (dst == NO_SQ) return false;
        if (!move_knight_to(g, c, sq, dst, 0, opp_forbid, false, keep_cr)) return false;
    }
    return (g.cur.pieces(c, KNIGHT) & bad_mask) == 0;
}

// Route up to 2 knights of color `c` to exact target bitboard `dst_bb` (same popcount!)
inline bool route_knights_to_set(GameRunner& g, Color c, uint64_t dst_bb,
                                 uint64_t forbid_sqs = 0, uint64_t opp_forbid = 0,
                                 uint8_t keep_cr = 0) {
    uint64_t cur_bb = g.cur.pieces(c, KNIGHT);
    if (cur_bb == dst_bb) return true;
    int cnt = std::popcount(cur_bb);
    assert(cnt == std::popcount(dst_bb));
    if (cnt == 0) return true;

    // Collect targets, putting back-rank / corner targets FIRST (harder to enter if blocked)
    std::vector<int> dsts;
    uint64_t t = dst_bb;
    while (t) { int s = std::countr_zero(t); t &= t - 1; dsts.push_back(s); }
    auto target_prio = [](int sq) {
        int r = sq_rank(sq), f = sq_file(sq);
        if ((r == 0 || r == 7) && (f == 0 || f == 7)) return 0;
        if (r == 0 || r == 7) return 1;
        if (r == 1 || r == 6) return 2;
        return 3;
    };
    std::sort(dsts.begin(), dsts.end(), [&](int a, int b) { return target_prio(a) < target_prio(b); });

    if (cnt == 1) {
        int src = std::countr_zero(cur_bb);
        int dst = dsts[0];
        return move_knight_to(g, c, src, dst, forbid_sqs, opp_forbid, false, keep_cr);
    }

    // cnt == 2: try direct routing in both permutations, or park first if colliding
    int s0 = std::countr_zero(cur_bb);
    int s1 = std::countr_zero(cur_bb ^ bb_sq(s0));
    int d0 = dsts[0], d1 = dsts[1];

    // If neither knight is already blocking the other's target, try direct match
    auto try_pair = [&](int a, int b) -> bool {
        if (a == d0 && b == d1) return true;
        if (b == d0) {
            int pk = pick_safe_park(g.cur, c, dst_bb | forbid_sqs | opp_forbid | bb_sq(a));
            if (pk == NO_SQ) return false;
            if (!move_knight_to(g, c, b, pk, forbid_sqs, opp_forbid, false, keep_cr)) return false;
            b = pk;
        }
        if (!move_knight_to(g, c, a, d0, forbid_sqs, opp_forbid, false, keep_cr)) return false;
        return move_knight_to(g, c, b, d1, forbid_sqs, opp_forbid, false, keep_cr);
    };

    // Snapshot & try both assignments
    GameRunner snap = g;
    if (try_pair(s0, s1)) return true;
    g = snap;
    if (try_pair(s1, s0)) return true;
    g = snap;
    // Park both on arena first, then route
    int pk0 = pick_safe_park(g.cur, c, dst_bb | forbid_sqs | opp_forbid);
    if (pk0 != NO_SQ && move_knight_to(g, c, s0, pk0, forbid_sqs, opp_forbid, false, keep_cr)) {
        int pk1 = pick_safe_park(g.cur, c, dst_bb | forbid_sqs | opp_forbid | bb_sq(pk0));
        if (pk1 != NO_SQ && move_knight_to(g, c, s1, pk1, forbid_sqs, opp_forbid, false, keep_cr)) {
            if (move_knight_to(g, c, pk0, d0, forbid_sqs, opp_forbid, false, keep_cr) &&
                move_knight_to(g, c, pk1, d1, forbid_sqs, opp_forbid, false, keep_cr)) {
                return true;
            }
        }
    }
    g = snap;
    return false;
}

// Route remaining free knights of BOTH colors cleanly: fewest safe entry neighbors FIRST
// (back-rank corners & degree-1 traps like H5 before F4!), then back-rank, then interior!
inline bool route_both_knights_ordered(GameRunner& g, uint64_t want_wk, uint64_t want_bk,
                                       uint64_t sealed_mask, uint8_t keep_cr = 0) {
    struct Target { Color c; int dst; int deg; int prio; };
    std::vector<Target> targets;
    uint64_t static_occ = g.cur.occ_all & ~g.cur.pieces(KNIGHT);
    auto add_targets = [&](Color c, uint64_t bb) {
        int ek = g.cur.king_square(!c);
        uint64_t f = bb & ~sealed_mask;
        while (f) {
            int s = std::countr_zero(f);
            f &= f - 1;
            int r = sq_rank(s), fl = sq_file(s);
            int pr = 3;
            if ((r == 0 || r == 7) && (fl == 0 || fl == 7)) pr = 0; // a1,h1,a8,h8 FIRST!
            else if (r == 0 || r == 7) pr = 1;                      // b1,d1,e1,g1,b8,d8,e8,g8 SECOND!
            else if (r == 1 || r == 6) pr = 2;
            int deg = std::popcount(knight_attacks(s) & ~static_occ & ~knight_attacks(ek));
            targets.push_back({c, s, deg, pr});
        }
    };
    add_targets(WHITE, want_wk);
    add_targets(BLACK, want_bk);
    std::sort(targets.begin(), targets.end(), [](const Target& a, const Target& b) {
        if ((a.deg <= 1) != (b.deg <= 1)) return (a.deg <= 1) > (b.deg <= 1); // degree-1 traps (a1,h1,H5!) FIRST!
        if (a.prio != b.prio) return a.prio < b.prio;
        if (a.deg != b.deg) return a.deg < b.deg;
        return a.dst < b.dst;
    });

    // Clear all free knights off target squares that belong to another knight/priority first if needed
    uint64_t fixed = sealed_mask;
    for (const auto& t : targets) {
        if (g.cur.pieces(t.c, KNIGHT) & bb_sq(t.dst)) {
            fixed |= bb_sq(t.dst);
            continue;
        }
        // Vacate t.dst if occupied by a non-fixed knight
        if (g.cur.occ_all & bb_sq(t.dst)) {
            if (!(g.cur.pieces(KNIGHT) & bb_sq(t.dst)) || (fixed & bb_sq(t.dst))) return false;
            Color oc = g.cur.color_at(t.dst);
            int pk = pick_safe_park(g.cur, oc, fixed | want_wk | want_bk);
            if (pk == NO_SQ) pk = pick_safe_park(g.cur, oc, fixed | bb_sq(t.dst));
            if (pk == NO_SQ) return false;
            if (!move_knight_to(g, oc, t.dst, pk, fixed, fixed, false, keep_cr)) return false;
        }
        uint64_t cand = g.cur.pieces(t.c, KNIGHT) & ~fixed;
        if (!cand) return false;
        // Prefer an adjacent knight (1 hop, e.g. F4->H5!), else a knight not on another target, else any!
        uint64_t want_c = (t.c == WHITE) ? want_wk : want_bk;
        uint64_t adj1 = cand & knight_attacks(t.dst);
        uint64_t pref = adj1 ? adj1 : ((cand & ~want_c) ? (cand & ~want_c) : cand);
        int src = std::countr_zero(pref);
        if (!move_knight_to(g, t.c, src, t.dst, fixed, fixed, false, keep_cr)) {
            // Try clearing any non-fixed blocking knight on t.dst's knight neighbors (e.g. b3 for a1!)
            uint64_t nbrs = knight_attacks(t.dst) & g.cur.pieces(KNIGHT) & ~fixed;
            while (nbrs) {
                int ns = std::countr_zero(nbrs);
                nbrs &= nbrs - 1;
                Color nc = g.cur.color_at(ns);
                int pk = pick_safe_park(g.cur, nc, fixed | knight_attacks(t.dst) | bb_sq(t.dst));
                if (pk != NO_SQ) move_knight_to(g, nc, ns, pk, fixed, fixed, false, keep_cr);
            }
            cand = g.cur.pieces(t.c, KNIGHT) & ~fixed;
            pref = (cand & ~want_c) ? (cand & ~want_c) : cand;
            src = std::countr_zero(pref);
            if (!move_knight_to(g, t.c, src, t.dst, fixed, fixed, false, keep_cr)) return false;
        }
        fixed |= bb_sq(t.dst);
    }
    return (g.cur.pieces(WHITE, KNIGHT) == want_wk && g.cur.pieces(BLACK, KNIGHT) == want_bk);
}

// Helper: route ANY free knight in `cand_bb` of color `c` to `dst` (clearing `knight_attacks(dst)` if wall-blocked!)
inline bool move_any_knight_to(GameRunner& g, Color c, uint64_t cand_bb, int dst,
                               uint64_t forbid_mid = 0, uint64_t opp_forbid = 0,
                               bool allow_dst_check = false, uint8_t keep_cr = 0) {
    uint64_t t = cand_bb;
    while (t) {
        int src = std::countr_zero(t); t &= t - 1;
        GameRunner snap = g;
        if (move_knight_to(g, c, src, dst, forbid_mid, opp_forbid, allow_dst_check, keep_cr)) return true;
        g = snap;
    }
    // If wall-blocked (e.g. `e4, f5, f4` all occupied blocking entry into `g3 -> h1`), clear neighbors & retry!
    uint64_t entry_mask = knight_attacks(dst);
    // Also include 2-hop entry squares for back-rank corners (`b3/g3/b6/g6` neighbors!)
    if (dst == A1) entry_mask |= knight_attacks(B3);
    else if (dst == H1) entry_mask |= knight_attacks(G3);
    else if (dst == A8) entry_mask |= knight_attacks(B6);
    else if (dst == H8) entry_mask |= knight_attacks(G6);
    entry_mask &= ~(forbid_mid | opp_forbid | bb_sq(dst));
    clear_knights_from(g, !c, entry_mask, opp_forbid, keep_cr);
    clear_knights_from(g, c, entry_mask & ~cand_bb, opp_forbid, keep_cr);
    t = g.cur.pieces(c, KNIGHT) & ~opp_forbid & ~forbid_mid;
    while (t) {
        int src = std::countr_zero(t); t &= t - 1;
        GameRunner snap = g;
        if (move_knight_to(g, c, src, dst, forbid_mid, opp_forbid, allow_dst_check, keep_cr)) return true;
        g = snap;
    }
    return false;
}

inline void clear_knight_attacks_on(GameRunner& g, Color opp, uint64_t protect_sqs, uint64_t sealed_mask, uint8_t keep_cr = 0);

// Smart knight router: tries `route_both_knights_ordered`, then 1-hop pre-staging + Zero-Shuttle Interleave,
// then General Quiet Piece Peel (`N, B, Q, R, K` + 2-ply single-knight check-evasion peel like `BN->h1+ / Kf2->e1`)!
inline bool route_knights_smart(GameRunner& g, const Position& goal, uint64_t sealed_mask, uint8_t keep_cr = 0) {
    uint64_t want_wk = goal.pieces(WHITE, KNIGHT);
    uint64_t want_bk = goal.pieces(BLACK, KNIGHT);
    GameRunner snap = g;

    if (route_both_knights_ordered(g, want_wk, want_bk, sealed_mask, keep_cr) &&
        g.cur.bb == goal.bb && g.cur.turn == goal.turn) {
        return true;
    }

    // Attempt 2a: Pre-stage non-corner knights 1 hop away -> lock corners -> 1-hop non-corners
    static constexpr uint64_t CORNERS = bb_sq(A1) | bb_sq(H1) | bb_sq(A8) | bb_sq(H8);
    uint64_t free_w = want_wk & ~sealed_mask;
    uint64_t free_b = want_bk & ~sealed_mask;
    uint64_t c_w = free_w & CORNERS, c_b = free_b & CORNERS;
    uint64_t nc_w = free_w & ~CORNERS, nc_b = free_b & ~CORNERS;

    auto try_interleave = [&](GameRunner& gr, const Position& tgt) -> bool {
        uint64_t tw = tgt.pieces(WHITE, KNIGHT) & ~sealed_mask;
        uint64_t tb = tgt.pieces(BLACK, KNIGHT) & ~sealed_mask;
        uint64_t cw = tw & CORNERS, cb = tb & CORNERS;
        uint64_t ncw = tw & ~CORNERS, ncb = tb & ~CORNERS;
        if (!(cw | cb) || !(ncw | ncb)) return false;

        auto corner_entry = [](int csq) -> int {
            if (csq == A1) return B3;
            if (csq == H1) return G3;
            if (csq == A8) return B6;
            if (csq == H8) return G6;
            return NO_SQ;
        };

        struct Hop { Color c; int st; int dst; bool is_corner; };
        std::vector<Hop> hops;
        uint64_t reserved = sealed_mask | cw | cb;
        for (uint64_t t = cw | cb; t; ) {
            int csq = std::countr_zero(t); t &= t - 1;
            int ent = corner_entry(csq);
            if (ent == NO_SQ || (gr.cur.occ_all & ~gr.cur.pieces(KNIGHT) & bb_sq(ent))) return false;
            reserved |= bb_sq(ent);
        }
        uint64_t k_shuttle_atk = knight_attacks(F2) | knight_attacks(D2) | knight_attacks(F7) | knight_attacks(D7);

        // Stage non-corner knights FIRST (outside reserved corner/entry squares!)
        uint64_t used_st = reserved;
        auto stage_nc = [&](Color c, uint64_t bb) -> bool {
            uint64_t t = bb;
            while (t) {
                int dst = std::countr_zero(t); t &= t - 1;
                int ek = gr.cur.king_square(!c);
                uint64_t cands = knight_attacks(dst) & ~(gr.cur.occ_all & ~gr.cur.pieces(KNIGHT)) & ~used_st & ~knight_attacks(ek);
                uint64_t best = cands & ~k_shuttle_atk;
                if (!best) best = cands;
                if (!best) return false;
                int st = std::countr_zero(best);
                // Clear any non-fixed knight off st if needed
                if ((gr.cur.pieces(KNIGHT) & bb_sq(st)) && !(gr.cur.pieces(c, KNIGHT) & bb_sq(st))) {
                    Color oc = gr.cur.color_at(st);
                    int pk = pick_safe_park(gr.cur, oc, used_st | bb_sq(st));
                    if (pk == NO_SQ || !move_knight_to(gr, oc, st, pk, used_st & ~reserved, used_st & ~reserved, false, keep_cr)) return false;
                }
                uint64_t avail = gr.cur.pieces(c, KNIGHT) & ~(used_st & ~reserved);
                if (!avail) return false;
                uint64_t fixed_so_far = used_st & ~reserved;
                if (!(gr.cur.pieces(c, KNIGHT) & bb_sq(st))) {
                    if (!move_any_knight_to(gr, c, avail, st, fixed_so_far, fixed_so_far, false, keep_cr)) return false;
                }
                used_st |= bb_sq(st);
                hops.push_back({c, st, dst, false});
            }
            return true;
        };
        if (!stage_nc(BLACK, ncb) || !stage_nc(WHITE, ncw)) return false;

        // Now stage corner knights onto their entry squares (`b3, g3, b6, g6`)!
        uint64_t fixed_nc = used_st & ~reserved;
        auto stage_c = [&](Color c, uint64_t bb) -> bool {
            uint64_t t = bb;
            while (t) {
                int csq = std::countr_zero(t); t &= t - 1;
                int ent = corner_entry(csq);
                if ((gr.cur.pieces(KNIGHT) & bb_sq(ent)) && !(gr.cur.pieces(c, KNIGHT) & bb_sq(ent))) {
                    Color oc = gr.cur.color_at(ent);
                    int pk = pick_safe_park(gr.cur, oc, fixed_nc | bb_sq(ent));
                    if (pk == NO_SQ || !move_knight_to(gr, oc, ent, pk, fixed_nc, fixed_nc, false, keep_cr)) return false;
                }
                uint64_t avail = gr.cur.pieces(c, KNIGHT) & ~fixed_nc;
                if (!avail) return false;
                if (!(gr.cur.pieces(c, KNIGHT) & bb_sq(ent))) {
                    if (!move_any_knight_to(gr, c, avail, ent, fixed_nc, fixed_nc, false, keep_cr)) return false;
                }
                fixed_nc |= bb_sq(ent);
                hops.push_back({c, ent, csq, true});
            }
            return true;
        };
        if (!stage_c(WHITE, cw) || !stage_c(BLACK, cb)) return false;

        // Execute zero-shuttle alternating 1-hop finale! (Corners move first to vacate b3/g3/b6/g6 for blockers!)
        std::vector<bool> done(hops.size(), false);
        for (size_t step = 0; step < hops.size(); ++step) {
            int pick = -1;
            // Priority 1: legal corner hop matching current turn!
            for (size_t i = 0; i < hops.size(); ++i) {
                if (!done[i] && hops[i].is_corner && hops[i].c == gr.cur.turn &&
                    gr.cur.is_legal(Move(hops[i].st, hops[i].dst))) { pick = (int)i; break; }
            }
            // Priority 2: legal non-corner hop matching current turn!
            if (pick < 0) {
                for (size_t i = 0; i < hops.size(); ++i) {
                    if (!done[i] && !hops[i].is_corner && hops[i].c == gr.cur.turn &&
                        gr.cur.is_legal(Move(hops[i].st, hops[i].dst))) { pick = (int)i; break; }
                }
            }
            if (pick >= 0) {
                gr.play(Move(hops[pick].st, hops[pick].dst));
                done[pick] = true;
            } else {
                // Need a shuttle to flip turn for a legal pending hop (preferring corner hops first!)
                for (int pass_c = 0; pass_c < 2 && pick < 0; ++pass_c) {
                    for (size_t i = 0; i < hops.size(); ++i) {
                        if (!done[i] && (pass_c == 0 ? hops[i].is_corner : !hops[i].is_corner) &&
                            !(gr.cur.occ_all & bb_sq(hops[i].dst))) { pick = (int)i; break; }
                    }
                }
                if (pick < 0) return false;
                uint64_t f_rem = sealed_mask;
                for (size_t i = 0; i < hops.size(); ++i) {
                    if (done[i]) f_rem |= bb_sq(hops[i].dst);
                    else if ((int)i != pick) f_rem |= bb_sq(hops[i].st);
                }
                if (!exec_plan_preserving_opp(gr, hops[pick].c, {Move(hops[pick].st, hops[pick].dst)}, f_rem, keep_cr)) return false;
                done[pick] = true;
            }
        }
        return (gr.cur.bb == tgt.bb && gr.cur.turn == tgt.turn);
    };

    if ((c_w | c_b) && (nc_w | nc_b)) {
        g = snap;
        if (try_interleave(g, goal)) return true;

        g = snap;
        uint64_t corner_block = c_w | c_b;
        for (int csq : {A1, H1, A8, H8}) {
            if (corner_block & bb_sq(csq)) corner_block |= knight_attacks(csq);
        }
        uint64_t k_shuttle_atk = knight_attacks(F2) | knight_attacks(D2) | knight_attacks(F7) | knight_attacks(D7);
        struct StagedMove { Color c; int stage_sq; int dst_sq; };
        std::vector<StagedMove> staged;
        uint64_t used_stage = sealed_mask | corner_block;
        bool ok = true;
        auto stage_color = [&](Color c, uint64_t nc_bb) {
            uint64_t t = nc_bb;
            while (t && ok) {
                int dst = std::countr_zero(t); t &= t - 1;
                int ek = g.cur.king_square(!c);
                uint64_t cands = knight_attacks(dst) & ~g.cur.occ_all & ~used_stage & ~knight_attacks(ek);
                uint64_t best = cands & ~k_shuttle_atk;
                if (!best) best = cands;
                if (!best) { ok = false; return; }
                int st = std::countr_zero(best);
                uint64_t avail_kn = g.cur.pieces(c, KNIGHT) & ~used_stage;
                if (!avail_kn || !move_any_knight_to(g, c, avail_kn, st, used_stage, used_stage, false, keep_cr)) { ok = false; return; }
                used_stage |= bb_sq(st);
                staged.push_back({c, st, dst});
            }
        };
        stage_color(BLACK, nc_b);
        stage_color(WHITE, nc_w);
        if (ok) {
            uint64_t cur_fixed = used_stage & ~corner_block;
            auto lock_corners = [&](Color c, uint64_t c_bb) {
                uint64_t t = c_bb;
                while (t && ok) {
                    int dst = std::countr_zero(t); t &= t - 1;
                    uint64_t avail_kn = g.cur.pieces(c, KNIGHT) & ~cur_fixed;
                    if (!avail_kn || !move_any_knight_to(g, c, avail_kn, dst, cur_fixed, cur_fixed, false, keep_cr)) { ok = false; return; }
                    cur_fixed |= bb_sq(dst);
                }
            };
            lock_corners(WHITE, c_w);
            lock_corners(BLACK, c_b);
            uint64_t done_mask = cur_fixed;
            for (const auto& sm : staged) done_mask &= ~bb_sq(sm.stage_sq);
            std::vector<bool> done(staged.size(), false);
            for (size_t step = 0; step < staged.size() && ok; ++step) {
                int pick = -1;
                for (size_t i = 0; i < staged.size(); ++i) {
                    if (!done[i] && staged[i].c == g.cur.turn && g.cur.is_legal(Move(staged[i].stage_sq, staged[i].dst_sq))) { pick = (int)i; break; }
                }
                if (pick >= 0) {
                    g.play(Move(staged[pick].stage_sq, staged[pick].dst_sq));
                    done[pick] = true; done_mask |= bb_sq(staged[pick].dst_sq);
                } else {
                    for (size_t i = 0; i < staged.size(); ++i) if (!done[i]) { pick = (int)i; break; }
                    if (pick < 0) break;
                    uint64_t f_rem = done_mask;
                    for (size_t i = 0; i < staged.size(); ++i) if (!done[i] && (int)i != pick) f_rem |= bb_sq(staged[i].stage_sq);
                    if (!exec_plan_preserving_opp(g, staged[pick].c, {Move(staged[pick].stage_sq, staged[pick].dst_sq)}, f_rem, keep_cr)) { ok = false; break; }
                    done[pick] = true; done_mask |= bb_sq(staged[pick].dst_sq);
                }
            }
            if (ok && g.cur.bb == goal.bb && g.cur.turn == goal.turn) return true;
        }
    }

    // Attempt 3: General Quiet Piece Peel (`N, B, Q, R, K` + 2-ply check-evasion peel like `BN->h1+ / Kf2->e1`)!
    {
        Color pm = !goal.turn;
        // 3a. Knight unmoves of pm
        uint64_t pkn = goal.pieces(pm, KNIGHT) & ~sealed_mask;
        int tried = 0;
        while (pkn && tried < 10) {
            int dst = std::countr_zero(pkn); pkn &= pkn - 1;
            uint64_t srcs = knight_attacks(dst) & ~goal.occ_all;
            while (srcs && tried < 10) {
                int s0 = std::countr_zero(srcs); srcs &= srcs - 1;
                Position gp = goal;
                gp.remove_piece(dst); gp.put_piece(s0, pm, KNIGHT);
                gp.turn = pm; gp.ep_square = NO_SQ;
                if (!gp.in_check(WHITE) && !gp.in_check(BLACK) && gp.is_legal(Move(s0, dst))) {
                    ++tried;
                    g = snap;
                    if ((route_both_knights_ordered(g, gp.pieces(WHITE, KNIGHT), gp.pieces(BLACK, KNIGHT), sealed_mask, keep_cr) ||
                         (g = snap, try_interleave(g, gp))) &&
                        g.cur.bb == gp.bb && g.cur.turn == pm && g.cur.is_legal(Move(s0, dst))) {
                        g.play(Move(s0, dst));
                        if (g.cur.bb == goal.bb && g.cur.turn == goal.turn) return true;
                    }
                }
            }
        }
        // 3b. Non-knight quiet unmoves of pm (`B, Q, R, K` — e.g. `Bg2->f1`, `Bb2->c1`, `Kf2->e1` check-free!)
        {
            Position gt = goal;
            gt.turn = pm;
            gt.ep_square = NO_SQ;
            int ntried = 0;
            for (Move cand : gt.legal_moves(false)) {
                if (ntried >= 8) break;
                PieceType pt = gt.piece_type_at(cand.from);
                if (pt == PAWN || pt == KNIGHT || gt.is_capture(cand) || gt.is_castling(cand)) continue;
                if (sealed_mask & bb_sq(cand.from)) continue;
                Position gp = gt.make_move_unchecked(cand);
                if (gp.in_check()) continue;
                gp.turn = pm; gp.ep_square = NO_SQ;
                Move lm(cand.to, cand.from);
                if (!gp.is_legal(lm)) continue;
                ++ntried;
                g = snap;
                // Park `cand.from -> cand.to` on `g` FIRST (while knights are free!), then route knights to `gp`, then play `lm`!
                if (!clear_knights_from(g, WHITE, bb_sq(cand.to) & ~sealed_mask, sealed_mask, keep_cr)) continue;
                if (!clear_knights_from(g, BLACK, bb_sq(cand.to) & ~sealed_mask, sealed_mask, keep_cr)) continue;
                if (!exec_plan_preserving_opp(g, pm, {cand}, sealed_mask, keep_cr)) continue;
                uint64_t f_p = sealed_mask | bb_sq(cand.to);
                if ((route_both_knights_ordered(g, gp.pieces(WHITE, KNIGHT), gp.pieces(BLACK, KNIGHT), f_p, keep_cr) ||
                     (g = snap, clear_knights_from(g, WHITE, bb_sq(cand.to) & ~sealed_mask, sealed_mask, keep_cr) &&
                      clear_knights_from(g, BLACK, bb_sq(cand.to) & ~sealed_mask, sealed_mask, keep_cr) &&
                      exec_plan_preserving_opp(g, pm, {cand}, sealed_mask, keep_cr) && try_interleave(g, gp))) &&
                    g.cur.bb == gp.bb && g.cur.turn == pm && g.cur.is_legal(lm)) {
                    g.play(lm);
                    if (g.cur.bb == goal.bb && g.cur.turn == goal.turn) return true;
                }
            }
        }
        // 3c. 2-Ply Single-Knight Check-Evasion Peel (`K: s0 -> ksq` evading `!pm` knight check `s_pre -> chk_sq+`, e.g. `BN: g3->h1+ / Kf2->e1`!)
        {
            int ksq = goal.king_square(pm);
            uint64_t kadj = king_attacks(ksq) & ~goal.occ_all;
            while (kadj) {
                int s0 = std::countr_zero(kadj); kadj &= kadj - 1;
                Position gp = goal;
                gp.remove_piece(ksq); gp.put_piece(s0, pm, KING);
                gp.turn = pm; gp.ep_square = NO_SQ;
                if (!gp.is_valid() || gp.in_check(!pm)) continue;
                if (!gp.in_check(pm)) continue; // check-free already handled in 3b!
                uint64_t chks = gp.checkers_mask();
                if (std::popcount(chks) != 1) continue;
                int chk_sq = std::countr_zero(chks);
                if (!(gp.pieces(!pm, KNIGHT) & bb_sq(chk_sq))) continue;
                Move k_evade(s0, ksq);
                if (!gp.is_legal(k_evade)) continue;
                uint64_t pre_sqs = knight_attacks(chk_sq) & ~gp.occ_all;
                while (pre_sqs) {
                    int s_pre = std::countr_zero(pre_sqs); pre_sqs &= pre_sqs - 1;
                    Position gp2 = gp;
                    gp2.remove_piece(chk_sq); gp2.put_piece(s_pre, !pm, KNIGHT);
                    gp2.turn = !pm; gp2.ep_square = NO_SQ;
                    if (gp2.in_check(WHITE) || gp2.in_check(BLACK)) continue;
                    Move chk_mv(s_pre, chk_sq);
                    if (!gp2.is_legal(chk_mv)) continue;
                    // Assemble `gp2` from `snap`: step King `ksq -> s0` while knights are free, route knights to `gp2`, play `chk_mv, k_evade`!
                    g = snap;
                    if (!clear_knights_from(g, WHITE, bb_sq(s0) & ~sealed_mask, sealed_mask, keep_cr)) continue;
                    if (!clear_knights_from(g, BLACK, bb_sq(s0) & ~sealed_mask, sealed_mask, keep_cr)) continue;
                    clear_knight_attacks_on(g, !pm, bb_sq(s0), sealed_mask, keep_cr);
                    if (!exec_plan_preserving_opp(g, pm, {Move(ksq, s0)}, sealed_mask, keep_cr)) continue;
                    GameRunner snap_k = g;
                    if ((route_both_knights_ordered(g, gp2.pieces(WHITE, KNIGHT), gp2.pieces(BLACK, KNIGHT), sealed_mask, keep_cr) ||
                         (g = snap_k, try_interleave(g, gp2))) &&
                        g.cur.bb == gp2.bb && g.cur.turn == !pm && g.cur.is_legal(chk_mv)) {
                        g.play(chk_mv);
                        if (g.cur.is_legal(k_evade)) {
                            g.play(k_evade);
                            if (g.cur.bb == goal.bb && g.cur.turn == goal.turn) return true;
                        }
                    }
                }
            }
        }
    }

    g = snap;
    return false;
}

// Helper: park all free knights of color `opp` off squares that attack `protect_sqs` (e.g. king odd-cycle squares!)
inline void clear_knight_attacks_on(GameRunner& g, Color opp, uint64_t protect_sqs, uint64_t sealed_mask, uint8_t keep_cr) {
    uint64_t bad_origins = 0;
    uint64_t t = protect_sqs;
    while (t) { int s = std::countr_zero(t); t &= t - 1; bad_origins |= knight_attacks(s); }
    bad_origins |= protect_sqs;
    for (int iter = 0; iter < 4; ++iter) {
        uint64_t kn = g.cur.pieces(opp, KNIGHT) & bad_origins & ~sealed_mask;
        if (!kn) break;
        int sq = std::countr_zero(kn);
        int dst = pick_safe_park(g.cur, opp, bad_origins | sealed_mask);
        if (dst == NO_SQ) break;
        if (!move_knight_to(g, opp, sq, dst, sealed_mask, sealed_mask, false, keep_cr)) break;
    }
}

// ============================================================================
// 5. Exact Quiet-Component Local Parity Flipper & Target Router (BFS!)
// ============================================================================

struct QuietKey {
    std::array<uint64_t, 6> w_bb{};
    std::array<uint64_t, 6> b_bb{};
    uint8_t turn = 0;
    bool operator==(const QuietKey& o) const noexcept {
        return w_bb == o.w_bb && b_bb == o.b_bb && turn == o.turn;
    }
};

struct QuietKeyHash {
    size_t operator()(const QuietKey& k) const noexcept {
        uint64_t h = 0x9e3779b97f4a7c15ULL ^ k.turn;
        for (uint64_t x : k.w_bb) h ^= (x * 0xbf58476d1ce4e5b9ULL) + 0x9e3779b97f4a7c15ULL + (h << 6) + (h >> 2);
        for (uint64_t x : k.b_bb) h ^= (x * 0x94d049bb133111ebULL) + 0x9e3779b97f4a7c15ULL + (h << 6) + (h >> 2);
        return static_cast<size_t>(h);
    }
};

inline QuietKey make_qkey(const Position& p) noexcept {
    return QuietKey{p.bb[WHITE], p.bb[BLACK], uint8_t(p.turn)};
}

// Bidirectional BFS in the quiet-move graph (no pawn moves, no captures, preserving `keep_cr`)
// Finds shortest quiet path from `start` to exact `goal` (including exact `goal.turn`!).
// To keep branching tiny, optionally restricts moves to pieces matching `piece_type_mask[color]` or all quiet moves.
inline bool quiet_bfs_path(const Position& start, const Position& goal,
                           std::vector<Move>& out_path,
                           uint8_t keep_cr = 0,
                           int max_nodes = 40000,
                           bool restrict_to_local = false,
                           uint64_t active_mask_w = ~0ULL,
                           uint64_t active_mask_b = ~0ULL) {
    out_path.clear();
    if (start.bb == goal.bb && start.turn == goal.turn &&
        (start.clean_castling_rights() & keep_cr) == keep_cr) {
        return true;
    }
    struct Node {
        Position pos;
        int parent;
        Move move;
    };
    std::vector<Node> nodes;
    nodes.reserve(std::min(max_nodes, 8192));
    std::unordered_map<QuietKey, int, QuietKeyHash> vis;
    vis.reserve(std::min(max_nodes * 2, 16384));

    QuietKey gk = make_qkey(goal);
    nodes.push_back({start, -1, Move()});
    vis[make_qkey(start)] = 0;

    std::vector<Move> mvs;
    mvs.reserve(64);

    for (size_t qi = 0; qi < nodes.size() && (int)nodes.size() < max_nodes; ++qi) {
        const Position cur = nodes[qi].pos;
        cur.generate_legal_moves(mvs, false);
        uint64_t am = (cur.turn == WHITE) ? active_mask_w : active_mask_b;
        for (Move m : mvs) {
            if (cur.is_capture(m) || cur.is_castling(m)) continue;
            if (cur.piece_type_at(m.from) == PAWN) continue;
            if (restrict_to_local && !(am & bb_sq(m.from))) continue;
            Position nxt = cur.make_move_unchecked(m);
            if ((nxt.clean_castling_rights() & keep_cr) != keep_cr) continue;
            QuietKey nk = make_qkey(nxt);
            if (nk == gk) {
                std::vector<Move> rev;
                rev.push_back(m);
                int idx = (int)qi;
                while (idx > 0) {
                    rev.push_back(nodes[idx].move);
                    idx = nodes[idx].parent;
                }
                std::reverse(rev.begin(), rev.end());
                out_path = std::move(rev);
                return true;
            }
            if (vis.find(nk) == vis.end()) {
                int nid = (int)nodes.size();
                vis.emplace(nk, nid);
                nodes.push_back({nxt, (int)qi, m});
                if ((int)nodes.size() >= max_nodes) break;
            }
        }
    }
    return false;
}

// ============================================================================
// 6. Exact C_0^{W1} Constructive Assembler (Handles ALL 2.079B Reachable States!)
// ============================================================================

// Helper: enumerate all legal in-C_0^{W1} 1-ply predecessors of a check-free or checking state `target`
struct C0Pred {
    Position prev;
    Move move;
    bool is_quiet;
    bool is_seal;
};

inline std::vector<C0Pred> gen_C0_predecessors(const Position& target) {
    std::vector<C0Pred> out;
    C0Info info;
    if (!in_C0_W1_body(target, &info, true)) return out;
    Color pm = !target.turn; // previous mover

    // Check if target is in check (must be single knight check by pm)
    uint64_t chks = target.checkers_mask();
    int n_chk = std::popcount(chks);
    if (n_chk >= 2) return out; // unreachable double-check

    // 1. Quiet knight unmoves (and checking knight unmoves)
    uint64_t p_kn = (n_chk == 1) ? chks : target.pieces(pm, KNIGHT);
    uint64_t sealed_corners = 0;
    for (int w = 0; w < 4; ++w) if (info.p[w] >= 2) sealed_corners |= bb_sq(WINGS[w].corner);
    p_kn &= ~sealed_corners;

    while (p_kn) {
        int dst = std::countr_zero(p_kn);
        p_kn &= p_kn - 1;
        uint64_t srcs = knight_attacks(dst) & ~target.occ_all;
        while (srcs) {
            int src = std::countr_zero(srcs);
            srcs &= srcs - 1;
            Position prev = target;
            prev.remove_piece(dst);
            prev.put_piece(src, pm, KNIGHT);
            prev.turn = pm;
            prev.ep_square = NO_SQ;
            if (prev.in_check(!pm)) continue;
            if (prev.in_check(pm)) continue; // cannot leave own king in check? wait: in C0, knight cannot block check!
            Move m(src, dst);
            if (!prev.is_legal(m)) continue;
            if (in_C0_W1_body(prev, nullptr, true)) {
                out.push_back({prev, m, true, false});
            }
        }
    }

    if (n_chk == 1) {
        // Also check if checking move was Nxd8 / Nxd1? No, d8/d1 don't check e8/e1!
        return out;
    }

    // 2. Quiet rook unmoves on unsealed wings of pm
    for (int w = 0; w < 4; ++w) {
        if (WINGS[w].own != pm) continue;
        if (info.p[w] >= 2) continue; // sealed
        const auto& g = WINGS[w];
        int rsq = (info.r[w] == 0) ? g.corner : ((info.r[w] == 1) ? g.adj : g.ph);
        std::vector<int> nbrs;
        if (rsq == g.corner) {
            nbrs.push_back(g.adj);
            if (info.p[w] == 1) nbrs.push_back(g.ph);
        } else {
            nbrs.push_back(g.corner);
        }
        for (int src : nbrs) {
            if (target.occ_all & bb_sq(src)) continue;
            Position prev = target;
            prev.remove_piece(rsq);
            prev.put_piece(src, pm, ROOK);
            prev.turn = pm;
            prev.ep_square = NO_SQ;
            Move m(src, rsq);
            if (prev.is_legal(m) && in_C0_W1_body(prev, nullptr, true)) {
                out.push_back({prev, m, true, false});
            }
        }
    }

    // 3. Quiet king unmoves (if pm's queen is dead)
    if ((pm == WHITE && info.qW == 1) || (pm == BLACK && info.qB == 1)) {
        int ksq = target.king_square(pm);
        int other = (pm == WHITE) ? (ksq == E1 ? D1 : E1) : (ksq == E8 ? D8 : E8);
        if (!(target.occ_all & bb_sq(other))) {
            Position prev = target;
            prev.remove_piece(ksq);
            prev.put_piece(other, pm, KING);
            prev.turn = pm;
            prev.ep_square = NO_SQ;
            Move m(other, ksq);
            if (prev.is_legal(m) && in_C0_W1_body(prev, nullptr, true)) {
                out.push_back({prev, m, true, false});
            }
        }
    }

    // 4. Single edge pawn pushes (a2-a3, h2-h3, a7-a6, h7-h6)
    for (int w = 0; w < 4; ++w) {
        if (WINGS[w].own != pm) continue;
        if (info.p[w] != 1) continue;
        const auto& g = WINGS[w];
        if (target.occ_all & bb_sq(g.ph)) continue; // blocked by rook or knight
        Position prev = target;
        prev.remove_piece(g.pp);
        prev.put_piece(g.ph, pm, PAWN);
        prev.turn = pm;
        prev.ep_square = NO_SQ;
        Move m(g.ph, g.pp);
        if (prev.is_legal(m) && in_C0_W1_body(prev, nullptr, true)) {
            out.push_back({prev, m, false, false});
        }
    }

    // 5. G3-Seal captures owned by pm
    for (int w = 0; w < 4; ++w) {
        if (WINGS[w].own != pm) continue;
        if (info.p[w] < 2) continue;
        const auto& g = WINGS[w];
        if (target.occ_all & bb_sq(g.ph)) continue;
        Position prev = target;
        prev.remove_piece(g.psl);
        prev.put_piece(g.ph, pm, PAWN);
        prev.put_piece(g.psl, !pm, KNIGHT);
        prev.turn = pm;
        prev.ep_square = NO_SQ;
        Move m(g.ph, g.psl);
        if (prev.is_legal(m) && in_C0_W1_body(prev, nullptr, true)) {
            out.push_back({prev, m, false, true});
        }
    }

    // 6. Isolated Queen capture Nxd8 / Nxd1
    int qsq = (pm == WHITE) ? D8 : D1;
    int opp_q_dead = (pm == WHITE) ? info.qB : info.qW;
    if (opp_q_dead && (target.pieces(pm, KNIGHT) & bb_sq(qsq))) {
        int opp_k_home = (pm == WHITE) ? E8 : E1;
        if (target.king_square(!pm) == opp_k_home) {
            uint64_t srcs = knight_attacks(qsq) & ~target.occ_all;
            while (srcs) {
                int src = std::countr_zero(srcs);
                srcs &= srcs - 1;
                Position prev = target;
                prev.remove_piece(qsq);
                prev.put_piece(src, pm, KNIGHT);
                prev.put_piece(qsq, !pm, QUEEN);
                prev.turn = pm;
                prev.ep_square = NO_SQ;
                Move m(src, qsq);
                if (prev.is_legal(m) && in_C0_W1_body(prev, nullptr, true)) {
                    out.push_back({prev, m, false, false});
                }
            }
        }
    }

    return out;
}

// Forward declaration
inline bool assemble_C0_state(bool from_tau, const Position& target, std::vector<Move>& out_moves, int peel_depth = 0);

// Helper: place any knight destined for a push-trapped back-rank square (`g8` before `h7-h6`, `g1` before `h2-h3`,
// `b8` before `a7-a6`, `b1` before `a2-a3`) BEFORE those edge pushes occur!
inline bool place_push_trapped_knights(GameRunner& g, const Position& target, const C0Info& ti,
                                       uint64_t& sealed_mask, uint64_t avoid_mask = 0) {
    struct TrapSlot { int w; int sq; };
    static constexpr TrapSlot SLOTS[4] = {
        {0, B1}, // a2-a3 traps b1 (esp. with Kd1 or c3 blocked)
        {1, G1}, // h2-h3 traps g1 (check-trapped by f3+!)
        {2, B8}, // a7-a6 traps b8 (esp. with Kd8 or c6 blocked)
        {3, G8}, // h7-h6 traps g8 (check-trapped by f6+!)
    };
    for (const auto& sl : SLOTS) {
        if (ti.p[sl.w] != 1) continue; // only when edge pawn is pushed!
        if (sealed_mask & bb_sq(sl.sq)) continue;
        if (!(target.pieces(KNIGHT) & bb_sq(sl.sq))) continue;
        // Make sure the wing rook isn't sitting on sl.sq (it should be on corner or ph!)
        const auto& wg = WINGS[sl.w];
        if (g.cur.pieces(wg.own, ROOK) & bb_sq(sl.sq)) {
            if (!exec_plan_preserving_opp(g, wg.own, {Move(sl.sq, wg.corner)}, sealed_mask | avoid_mask)) return false;
        }
        Color kc = target.color_at(sl.sq);
        uint64_t cand = g.cur.pieces(kc, KNIGHT) & ~sealed_mask;
        if (!cand) return false;
        int src = std::countr_zero(cand);
        if (!move_knight_to(g, kc, src, sl.sq, sealed_mask | avoid_mask, sealed_mask | avoid_mask)) return false;
        sealed_mask |= bb_sq(sl.sq);
    }
    return true;
}

// Helper: JUST-IN-TIME placement of a wing's push-trapped adjacent knight (`b1` before `a2-a3`,
// `g1` before `h2-h3`, `b8` before `a7-a6`, `g8` before `h7-h6`) followed immediately by `wg.ph -> wg.pp`!
// Handles even the extreme sole-rook-shuttle case where `wg.own`'s rook `corner <-> adj` is its ONLY shuttle!
inline bool place_adj_knight_and_push_edge(GameRunner& g, int w, const Position& target, uint64_t& sealed_mask) {
    const auto& wg = WINGS[w];
    if (!(g.cur.pieces(wg.own, PAWN) & bb_sq(wg.ph))) return true;
    if ((target.pieces(KNIGHT) & bb_sq(wg.adj)) && !(sealed_mask & bb_sq(wg.adj))) {
        if (g.cur.pieces(wg.own, ROOK) & bb_sq(wg.adj)) {
            if (!exec_plan_preserving_opp(g, wg.own, {Move(wg.adj, wg.corner)}, sealed_mask)) return false;
        }
        Color kc = target.color_at(wg.adj);
        uint64_t ck = g.cur.pieces(kc, KNIGHT) & ~sealed_mask;
        if (!ck) return false;
        GameRunner snap_k = g;
        if (move_any_knight_to(g, kc, ck, wg.adj, sealed_mask, sealed_mask)) {
            sealed_mask |= bb_sq(wg.adj);
        } else {
            // Sole-rook-shuttle lock! Stage `kc`'s knight 1 hop from `wg.adj` (without touching `wg.adj`),
            // align to `kc`'s turn using `wg.own`'s rook `corner <-> adj` + 1 reversible `kc` move,
            // then immediately play `st -> wg.adj` and `wg.ph -> wg.pp` (unlocking `wg.own`'s rook `corner <-> ph`)!
            g = snap_k;
            uint64_t st_cands = knight_attacks(wg.adj) & ~g.cur.occ_all & ~sealed_mask & ~knight_attacks(g.cur.king_square(!kc));
            bool ok_st = false;
            int st = NO_SQ;
            for (uint64_t t = st_cands; t; ) {
                int cand = std::countr_zero(t); t &= t - 1;
                GameRunner s2 = g;
                uint64_t ck2 = g.cur.pieces(kc, KNIGHT) & ~sealed_mask;
                if (move_any_knight_to(g, kc, ck2, cand, sealed_mask, sealed_mask)) {
                    st = cand; ok_st = true; break;
                }
                g = s2;
            }
            if (!ok_st) return false;
            Move kc_undo;
            bool need_undo = false;
            if (g.cur.turn != kc) {
                // `g.cur.turn == !kc` (`wg.own` if `kc != wg.own`!) -> play 1 shuttle of `!kc`, 1 reversible move of `kc`, undo shuttle!
                Move o1, o2;
                uint64_t fo = sealed_mask | bb_sq(st) | bb_sq(wg.ph);
                if (!find_shuttle(g.cur, !kc, fo, fo, 0, o1, o2)) return false;
                g.play(o1);
                Move k1, k2;
                uint64_t fk = sealed_mask | bb_sq(st) | bb_sq(wg.adj) | bb_sq(o2.from) | bb_sq(o2.to) | bb_sq(wg.ph) | bb_sq(wg.pp);
                if (!find_shuttle(g.cur, kc, fk, fk, 0, k1, k2)) return false;
                g.play(k1);
                if (!g.cur.is_legal(o2)) return false;
                g.play(o2);
                kc_undo = k2;
                need_undo = true;
            }
            if (g.cur.turn != kc || !g.cur.is_legal(Move(st, wg.adj))) return false;
            g.play(Move(st, wg.adj));
            sealed_mask |= bb_sq(wg.adj);
            if (kc != wg.own) {
                // Now `g.cur.turn == wg.own` -> immediately push `wg.ph -> wg.pp`!
                if (!g.cur.is_legal(Move(wg.ph, wg.pp))) return false;
                g.play(Move(wg.ph, wg.pp));
                if (need_undo) {
                    if (!g.cur.is_legal(kc_undo)) return false;
                    g.play(kc_undo);
                }
                return true;
            } else if (need_undo) {
                // `kc == wg.own`, `g.cur.turn == !kc` -> need `!kc` to shuttle before undoing `kc_undo`
                if (!exec_plan_preserving_opp(g, kc, {kc_undo}, sealed_mask)) return false;
            }
        }
    }
    if (!clear_knights_from(g, WHITE, bb_sq(wg.pp) & ~sealed_mask, sealed_mask)) return false;
    if (!clear_knights_from(g, BLACK, bb_sq(wg.pp) & ~sealed_mask, sealed_mask)) return false;
    return exec_plan_preserving_opp(g, wg.own, {Move(wg.ph, wg.pp)}, sealed_mask);
}

// Direct constructive assembler for an UNFROZEN check-free state in C_0^{W1}
inline bool assemble_C0_direct(bool from_tau, const Position& target, std::vector<Move>& out_moves) {
    C0Info ti;
    if (!in_C0_W1_body(target, &ti, true)) return false;
    if (ti.phi != (from_tau ? 1 : 0)) return false;
    if (target.in_check()) return false;

    // Start at s_0^{(0)} or tau(s_0^{(0)}) via S_16
    Position start = from_tau ? Position::startpos().mirror() : Position::startpos();
    GameRunner g(start);
    g.play_seq(build_cr_stripper(CR_ALL, from_tau));

    // Park all 4 knights on ranks 4-5 first so back ranks are 100% clean!
    static constexpr int INIT_PARK_W[2] = {C4, F4};
    static constexpr int INIT_PARK_B[2] = {C5, F5};
    if (!route_knights_to_set(g, WHITE, bb_sq(INIT_PARK_W[0]) | bb_sq(INIT_PARK_W[1]))) return false;
    if (!route_knights_to_set(g, BLACK, bb_sq(INIT_PARK_B[0]) | bb_sq(INIT_PARK_B[1]))) return false;

    // Step 1: Queen captures (Nxd8 if ti.qB == 1, Nxd1 if ti.qW == 1)
    if (ti.qB == 1) {
        int wk = std::countr_zero(g.cur.pieces(WHITE, KNIGHT));
        if (!move_knight_to(g, WHITE, wk, C6)) return false;
        if (!exec_plan_preserving_opp(g, WHITE, {Move(C6, D8)})) return false;
        int pk = pick_safe_park(g.cur, WHITE, 0);
        if (!move_knight_to(g, WHITE, D8, pk)) return false;
    }
    if (ti.qW == 1) {
        int bk = std::countr_zero(g.cur.pieces(BLACK, KNIGHT));
        if (!move_knight_to(g, BLACK, bk, C3)) return false;
        if (!exec_plan_preserving_opp(g, BLACK, {Move(C3, D1)})) return false;
        int pk = pick_safe_park(g.cur, BLACK, 0);
        if (!move_knight_to(g, BLACK, D1, pk)) return false;
    }

    // Step 2: Execute G3-Seals (0, 1, or 2 seals).
    // If there are 2 seals, execute the seal NOT owned by !target.turn first (if possible),
    // and execute the final seal ONLY AFTER placing all unsealed pawns/rooks/kings!
    std::vector<int> seal_wings;
    for (int w = 0; w < 4; ++w) if (ti.p[w] >= 2) seal_wings.push_back(w);

    auto do_seal = [&](int w, uint64_t fixed_sqs) -> bool {
        const auto& wg = WINGS[w];
        Color own = wg.own;
        Color opp = !own;
        Color trap_col = (ti.p[w] == 2) ? WHITE : BLACK;

        // 1. Move wing rook from corner -> adj
        if (!clear_knights_from(g, WHITE, bb_sq(wg.adj) | bb_sq(wg.psl) | bb_sq(wg.corner), fixed_sqs)) return false;
        if (!clear_knights_from(g, BLACK, bb_sq(wg.adj) | bb_sq(wg.psl) | bb_sq(wg.corner), fixed_sqs)) return false;
        if (g.cur.pieces(own, ROOK) & bb_sq(wg.corner)) {
            if (!exec_plan_preserving_opp(g, own, {Move(wg.corner, wg.adj)}, fixed_sqs)) return false;
        }
        // 2. Route trapped knight (`trap_col`) into `wg.corner` (avoiding fixed_sqs)
        uint64_t cand_trap = g.cur.pieces(trap_col, KNIGHT) & ~fixed_sqs;
        if (!cand_trap) return false;
        int t_src = std::countr_zero(cand_trap);
        if (!move_knight_to(g, trap_col, t_src, wg.corner, fixed_sqs, fixed_sqs)) return false;
        // 3. Route victim knight (`opp`) into `wg.psl`
        uint64_t cand_vic = g.cur.pieces(opp, KNIGHT) & ~(fixed_sqs | bb_sq(wg.corner));
        if (!cand_vic) return false;
        int v_src = std::countr_zero(cand_vic);
        if (!move_knight_to(g, opp, v_src, wg.psl, fixed_sqs | bb_sq(wg.corner), fixed_sqs | bb_sq(wg.corner))) return false;
        // 4. Execute sealing capture `wg.ph -> wg.psl`!
        return exec_plan_preserving_opp(g, own, {Move(wg.ph, wg.psl)}, fixed_sqs | bb_sq(wg.corner) | bb_sq(wg.psl));
    };

    uint64_t sealed_mask = 0;
    if (seal_wings.size() == 2) {
        // Check if we should do Seal 0 now, then unsealed wings/kings, then Seal 1 last!
        // Sort so that if one seal is owned by !target.turn, it goes SECOND (last!).
        if (WINGS[seal_wings[0]].own == !target.turn && WINGS[seal_wings[1]].own != !target.turn) {
            std::swap(seal_wings[0], seal_wings[1]);
        }
        if (!do_seal(seal_wings[0], sealed_mask)) return false;
        sealed_mask |= bb_sq(WINGS[seal_wings[0]].corner) | bb_sq(WINGS[seal_wings[0]].adj) | bb_sq(WINGS[seal_wings[0]].psl);

        // Now place ALL unsealed wings & kings (still 2 free knights alive!)
        for (int w = 0; w < 4; ++w) {
            if (ti.p[w] >= 2) continue;
            const auto& wg = WINGS[w];
            if (ti.p[w] == 1) {
                if (!clear_knights_from(g, WHITE, bb_sq(wg.pp), sealed_mask)) return false;
                if (!clear_knights_from(g, BLACK, bb_sq(wg.pp), sealed_mask)) return false;
                if (!exec_plan_preserving_opp(g, wg.own, {Move(wg.ph, wg.pp)}, sealed_mask)) return false;
            }
            int want_r = (ti.r[w] == 0) ? wg.corner : ((ti.r[w] == 1) ? wg.adj : wg.ph);
            int cur_r = (g.cur.pieces(wg.own, ROOK) & bb_sq(wg.corner)) ? wg.corner :
                        ((g.cur.pieces(wg.own, ROOK) & bb_sq(wg.adj)) ? wg.adj : wg.ph);
            if (cur_r != want_r) {
                if (!clear_knights_from(g, WHITE, bb_sq(want_r) | bb_sq(wg.corner), sealed_mask)) return false;
                if (!clear_knights_from(g, BLACK, bb_sq(want_r) | bb_sq(wg.corner), sealed_mask)) return false;
                std::vector<Move> rp;
                if (cur_r == wg.corner || want_r == wg.corner) rp.emplace_back(cur_r, want_r);
                else { rp.emplace_back(cur_r, wg.corner); rp.emplace_back(wg.corner, want_r); }
                if (!exec_plan_preserving_opp(g, wg.own, rp, sealed_mask)) return false;
            }
        }
        if (ti.qW == 1 && ti.kW == 1 && g.cur.king_square(WHITE) == E1) {
            if (!clear_knights_from(g, WHITE, bb_sq(D1), sealed_mask)) return false;
            if (!clear_knights_from(g, BLACK, bb_sq(D1), sealed_mask)) return false;
            if (!exec_plan_preserving_opp(g, WHITE, {Move(E1, D1)}, sealed_mask)) return false;
        }
        if (ti.qB == 1 && ti.kB == 1 && g.cur.king_square(BLACK) == E8) {
            if (!clear_knights_from(g, WHITE, bb_sq(D8), sealed_mask)) return false;
            if (!clear_knights_from(g, BLACK, bb_sq(D8), sealed_mask)) return false;
            if (!exec_plan_preserving_opp(g, BLACK, {Move(E8, D8)}, sealed_mask)) return false;
        }

        // Now execute Seal #2! Note: after Seal #2, 0 free knights remain!
        // Because ALL other pieces are already on their exact target squares, if we avoid disturbing them
        // during Seal #2 (forbidding unsealed rooks/kings via sealed_mask), we land right on target!
        int w2 = seal_wings[1];
        const auto& wg2 = WINGS[w2];
        Color own2 = wg2.own, opp2 = !own2;
        Color trap2 = (ti.p[w2] == 2) ? WHITE : BLACK;

        // First move wg2's rook to adj, route trap2 to wg2.corner, and route opp2 to 1 hop away from wg2.psl!
        uint64_t freeze_all_nonkn = ~g.cur.pieces(KNIGHT) | sealed_mask;
        if (!clear_knights_from(g, WHITE, bb_sq(wg2.adj) | bb_sq(wg2.psl) | bb_sq(wg2.corner), freeze_all_nonkn)) return false;
        if (!clear_knights_from(g, BLACK, bb_sq(wg2.adj) | bb_sq(wg2.psl) | bb_sq(wg2.corner), freeze_all_nonkn)) return false;
        if (g.cur.pieces(own2, ROOK) & bb_sq(wg2.corner)) {
            if (!exec_plan_preserving_opp(g, own2, {Move(wg2.corner, wg2.adj)}, sealed_mask)) return false;
        }
        // Now route trap2 knight into wg2.corner (keeping opp2 knight free as shuttle if trap2 == own2, else use unsealed rook!)
        uint64_t cand_t2 = g.cur.pieces(trap2, KNIGHT) & ~sealed_mask;
        if (!cand_t2) return false;
        int t2_src = std::countr_zero(cand_t2);
        if (!move_knight_to(g, trap2, t2_src, wg2.corner, sealed_mask, sealed_mask)) return false;
        uint64_t cand_v2 = g.cur.pieces(opp2, KNIGHT) & ~(sealed_mask | bb_sq(wg2.corner));
        if (!cand_v2) return false;
        int v2_src = std::countr_zero(cand_v2);
        // Move victim onto wg2.psl! Wait: once victim is on wg2.psl, we want cur.turn == own2!
        if (!move_knight_to(g, opp2, v2_src, wg2.psl, sealed_mask | bb_sq(wg2.corner), sealed_mask | bb_sq(wg2.corner))) return false;
        if (g.cur.turn != own2) {
            // opp2 must make 1 move? Wait: victim is on wg2.psl, so if cur.turn == opp2, just step victim out and back? No, that's 2 moves!
            // If cur.turn != own2, use a free shuttle of own2? No, cur.turn is opp2!
            // Wait: if cur.turn == opp2 right now, opp2 MUST have a move (or else we toggle before victim lands!).
            // Actually, after move_knight_to(opp2, ..., wg2.psl), check who moved last:
            // If `opp2` made an odd number of hops, cur.turn IS ALREADY `own2`!
            // If `opp2` made an even number of hops, `exec_plan_preserving_opp` ended with `own2` undoing its shuttle, so cur.turn == opp2!
            // Then `own2` couldn't play wg2.ph->wg2.psl yet because parity of `board` vs `target` forces `cur.turn == own2` iff all other pieces match `target`!
            // Let's check: when `own2` plays `wg2.ph -> wg2.psl`, `board(g.cur)` becomes `board(target)`!
            // By Phi_0 conservation, `board(g.cur) == board(target)` forces `g.cur.turn == target.turn`!
            // So `g.cur.turn` BEFORE `wg2.ph -> wg2.psl` MUST equal `own2` IF `target.turn == opp2`,
            // OR `g.cur.turn` MUST equal `opp2` IF `target.turn == own2` (meaning `own2` wasn't the last mover — `opp2` must hold 1 unsealed rook/king off by 1 step!!).
            return false; // Caught cleanly by peel_C0_predecessor!
        }
        g.play(Move(wg2.ph, wg2.psl));
        if (g.cur.bb == target.bb && g.cur.turn == target.turn) {
            out_moves = std::move(g.moves);
            return true;
        }
        return false;
    }

    // 0 or 1 seal!
    if (seal_wings.size() == 1) {
        int w0 = seal_wings[0];
        if (!do_seal(w0, sealed_mask)) return false;
        sealed_mask |= bb_sq(WINGS[w0].corner) | bb_sq(WINGS[w0].adj) | bb_sq(WINGS[w0].psl);
    }

    // Step 3: Place push-trapped back-rank knights (g8 before h7-h6, g1 before h2-h3, b8 before a7-a6, b1 before a2-a3!)
    if (!place_push_trapped_knights(g, target, ti, sealed_mask)) return false;

    // Place unsealed edge pawns (`a2-a3`, `h2-h3`, `a7-a6`, `h7-h6`) and rooks and kings!
    // First clear knights out of all rank 1, 2, 7, 8 squares & pp squares (except sealed_mask!)
    uint64_t edge_clear = BB_RANK_1 | BB_RANK_2 | BB_RANK_7 | BB_RANK_8 | bb_sq(A3) | bb_sq(H3) | bb_sq(A6) | bb_sq(H6);
    if (!clear_knights_from(g, WHITE, edge_clear & ~sealed_mask, sealed_mask)) return false;
    if (!clear_knights_from(g, BLACK, edge_clear & ~sealed_mask, sealed_mask)) return false;

    for (int w = 0; w < 4; ++w) {
        if (ti.p[w] >= 2) continue;
        const auto& wg = WINGS[w];
        if (ti.p[w] == 1) {
            if (!exec_plan_preserving_opp(g, wg.own, {Move(wg.ph, wg.pp)}, sealed_mask)) return false;
        }
        int want_r = (ti.r[w] == 0) ? wg.corner : ((ti.r[w] == 1) ? wg.adj : wg.ph);
        int cur_r = (g.cur.pieces(wg.own, ROOK) & bb_sq(wg.corner)) ? wg.corner :
                    ((g.cur.pieces(wg.own, ROOK) & bb_sq(wg.adj)) ? wg.adj : wg.ph);
        if (cur_r != want_r) {
            std::vector<Move> rp;
            if (cur_r == wg.corner || want_r == wg.corner) rp.emplace_back(cur_r, want_r);
            else { rp.emplace_back(cur_r, wg.corner); rp.emplace_back(wg.corner, want_r); }
            if (!exec_plan_preserving_opp(g, wg.own, rp, sealed_mask)) return false;
        }
    }
    if (ti.qW == 1 && ti.kW == 1 && g.cur.king_square(WHITE) == E1) {
        if (!exec_plan_preserving_opp(g, WHITE, {Move(E1, D1)}, sealed_mask)) return false;
    }
    if (ti.qB == 1 && ti.kB == 1 && g.cur.king_square(BLACK) == E8) {
        if (!exec_plan_preserving_opp(g, BLACK, {Move(E8, D8)}, sealed_mask)) return false;
    }

    // Step 4: Route remaining free knights!
    // Careful order: put whichever side has knights sitting on the OTHER side's target squares off first,
    // and route the side that does NOT end up frozen FIRST, or try both color orders!
    uint64_t want_wkn = target.pieces(WHITE, KNIGHT);
    uint64_t want_bkn = target.pieces(BLACK, KNIGHT);

    // Clear any White knight sitting on a Black knight's target, and vice versa
    if (!clear_knights_from(g, WHITE, want_bkn & ~sealed_mask, sealed_mask)) return false;
    if (!clear_knights_from(g, BLACK, want_wkn & ~sealed_mask, sealed_mask)) return false;

    auto finish_knights = [&](Color first_c) -> bool {
        Color second_c = !first_c;
        uint64_t dst1 = (first_c == WHITE) ? want_wkn : want_bkn;
        uint64_t dst2 = (second_c == WHITE) ? want_wkn : want_bkn;
        // Free knights only (exclude sealed corners!)
        uint64_t cur1_free = g.cur.pieces(first_c, KNIGHT) & ~sealed_mask;
        uint64_t dst1_free = dst1 & ~sealed_mask;
        uint64_t cur2_free = g.cur.pieces(second_c, KNIGHT) & ~sealed_mask;
        uint64_t dst2_free = dst2 & ~sealed_mask;

        // Clear second_c knights off dst1_free first
        if (cur2_free & dst1_free) {
            if (!clear_knights_from(g, second_c, dst1_free, sealed_mask)) return false;
        }
        // Route first_c knights to dst1_free (avoiding sealed_mask)
        if (cur1_free != dst1_free) {
            // Temporarily route only free knights of first_c
            if (std::popcount(dst1_free) == 1) {
                int s = std::countr_zero(cur1_free), d = std::countr_zero(dst1_free);
                if (!move_knight_to(g, first_c, s, d, sealed_mask, sealed_mask)) return false;
            } else if (std::popcount(dst1_free) == 2) {
                if (!route_knights_to_set(g, first_c, dst1, sealed_mask, sealed_mask)) return false;
            }
        }
        // Now route second_c knights to dst2_free (keeping first_c's dst1 fixed!)
        cur2_free = g.cur.pieces(second_c, KNIGHT) & ~sealed_mask;
        if (cur2_free != dst2_free) {
            uint64_t keep1 = sealed_mask | dst1;
            if (std::popcount(dst2_free) == 1) {
                int s = std::countr_zero(cur2_free), d = std::countr_zero(dst2_free);
                if (!move_knight_to(g, second_c, s, d, keep1, keep1)) return false;
            } else if (std::popcount(dst2_free) == 2) {
                if (!route_knights_to_set(g, second_c, dst2, keep1, keep1)) return false;
            }
        }
        return (g.cur.bb == target.bb && g.cur.turn == target.turn);
    };

    GameRunner snap = g;
    if (route_both_knights_ordered(g, want_wkn, want_bkn, sealed_mask) &&
        g.cur.bb == target.bb && g.cur.turn == target.turn) {
        out_moves = std::move(g.moves);
        return true;
    }
    g = snap;
    if (finish_knights(WHITE)) { out_moves = std::move(g.moves); return true; }
    g = snap;
    if (finish_knights(BLACK)) { out_moves = std::move(g.moves); return true; }
    g = snap;

    // Fallback: route via bounded quiet_bfs_path from current knights-parked state if close!
    std::vector<Move> tail;
    if (quiet_bfs_path(g.cur, target, tail, 0, 4000)) {
        g.play_seq(tail);
        if (g.cur.bb == target.bb && g.cur.turn == target.turn) {
            out_moves = std::move(g.moves);
            return true;
        }
    }
    return false;
}

inline bool assemble_C0_state(bool from_tau, const Position& target, std::vector<Move>& out_moves, int peel_depth) {
    // 0. Fast-fail on genuine 0-predecessor Gardens of Eden (50x speedup on GOE_930!)
    auto preds = gen_C0_predecessors(target);
    if (preds.empty()) return false;

    // 1. If check-free and not 2-seal-mismatched, try direct assembly first!
    if (!target.in_check()) {
        if (assemble_C0_direct(from_tau, target, out_moves)) return true;
    }
    if (peel_depth >= 4) return false;

    // 2. Peel 1 legal C_0^{W1} predecessor (preferring seal-unmoves or quiet moves that unfreeze!)

    // Sort predecessors: seals & non-quiet first (reduces seals!), then moves that give !prev.turn lots of freedom
    std::sort(preds.begin(), preds.end(), [](const C0Pred& a, const C0Pred& b) {
        if (a.is_seal != b.is_seal) return a.is_seal > b.is_seal;
        if (a.is_quiet != b.is_quiet) return !a.is_quiet > !b.is_quiet;
        return a.move < b.move;
    });

    // Try up to 12 diverse predecessors (first ones from each category)
    int tried = 0;
    for (const auto& pr : preds) {
        if (tried >= 12) break;
        // Quick skip if pr.prev itself has 0 predecessors!
        if (gen_C0_predecessors(pr.prev).empty()) continue;
        ++tried;
        std::vector<Move> pre_moves;
        if (assemble_C0_state(from_tau, pr.prev, pre_moves, peel_depth + 1)) {
            pre_moves.push_back(pr.move);
            out_moves = std::move(pre_moves);
            return true;
        }
    }
    return false;
}

// ============================================================================
// 7. Exact Exit Classifier & Universal Depth-0 First-Exit Pairer for C_0^{W1}
// ============================================================================

enum C0ExitClass {
    EX_I_DOUBLE_PUSH = 0,
    EX_I_MERGE_EDGE2,
    EX_IIa_CAP_FREE_KNIGHT,
    EX_IIa_CAP_ROOK,
    EX_IIb_CAP_SEALED_BISHOP,
    EX_III_CHECK_NXP,
    EX_IV_NONMERGE_EDGE2,
    EX_IV_UNSEALED_BISHOP_CAP,
    EX_IV_SEAL_BREAKER,
    EX_IV_UNSEALED_EDGE_CAP,
    EX_IV_F_PAWN_MOVE,
    EX_IV_INNER_PAWN_MOVE,
    EX_UNKNOWN,
    EX_COUNT
};

static const char* C0_EXIT_NAMES[EX_COUNT] = {
    "Class I   | Double pawn push (x2-x4 / x7-x5)",
    "Class I   | Mergeable 2nd edge push (p_home empty)",
    "Class IIa | Capture free knight (N/R/K x N)",
    "Class IIa | Capture corner rook (N x R, incl. trapped)",
    "Class IIb | Sealed-wing bishop cap (N x Bc/Bf)",
    "Class III | Checking N x pawn+ (all 8 + sealed chk)",
    "Class IV  | Non-mergeable 2nd edge push (p_home occ)",
    "Class IV  | Unsealed bishop cap (N x Bc/Bf)",
    "Class IV  | Check-free G3-Seal breaker",
    "Class IV  | Unsealed edge cap / a3xb4 / N x edge-P",
    "Class IV  | f-pawn move (f3/fxe3/fxg3) / non-chk Nxf",
    "Class IV  | Inner b/c/d/e/g 1-step / cap / non-chk Nxp",
    "GUARDRAIL | EX_UNKNOWN (MUST BE 0)"
};

inline C0ExitClass classify_C0_exit(const Position& u, Move m, const Position& v) noexcept {
    C0Info ui;
    bool ok = in_C0_W1_body(u, &ui, true);
    assert(ok);
    PieceType mpt = u.piece_type_at(m.from);
    PieceType cpt = u.piece_type_at(m.to);
    int fr = sq_rank(m.from), ff = sq_file(m.from);
    int tr = sq_rank(m.to), tf = sq_file(m.to);

    bool wa1_s = ui.p[0] >= 2, wh1_s = ui.p[1] >= 2, ba8_s = ui.p[2] >= 2, bh8_s = ui.p[3] >= 2;

    if (mpt == PAWN) {
        if (std::abs(tr - fr) == 2) return EX_I_DOUBLE_PUSH;
        if ((wa1_s && m.from == B3) || (wh1_s && m.from == G3) ||
            (ba8_s && m.from == B6) || (bh8_s && m.from == G6))
            return EX_IV_SEAL_BREAKER;
        if (ff == 0 || ff == 7) {
            if (ff == tf) {
                int p_home = (u.turn == WHITE) ? (8 + ff) : (48 + ff);
                return (u.occ_all & bb_sq(p_home)) ? EX_IV_NONMERGE_EDGE2 : EX_I_MERGE_EDGE2;
            }
            return EX_IV_UNSEALED_EDGE_CAP;
        }
        if (ff == 5) return EX_IV_F_PAWN_MOVE;
        return EX_IV_INNER_PAWN_MOVE;
    }
    if (cpt == BISHOP) {
        bool sw = (m.to == C1 && wa1_s) || (m.to == F1 && wh1_s) ||
                  (m.to == C8 && ba8_s) || (m.to == F8 && bh8_s);
        return sw ? EX_IIb_CAP_SEALED_BISHOP : EX_IV_UNSEALED_BISHOP_CAP;
    }
    if (cpt == ROOK) return EX_IIa_CAP_ROOK;
    if (cpt == KNIGHT) {
        if (mpt == ROOK && ((wa1_s && m.to == A1) || (wh1_s && m.to == H1) ||
                            (ba8_s && m.to == A8) || (bh8_s && m.to == H8)))
            return EX_IV_SEAL_BREAKER;
        return EX_IIa_CAP_FREE_KNIGHT;
    }
    if (cpt == PAWN && mpt == KNIGHT) {
        if (v.in_check()) return EX_III_CHECK_NXP;
        if ((wa1_s && (m.to == B3 || m.from == A1)) || (wh1_s && (m.to == G3 || m.from == H1)) ||
            (ba8_s && (m.to == B6 || m.from == A8)) || (bh8_s && (m.to == G6 || m.from == H8)))
            return EX_IV_SEAL_BREAKER;
        if (tf == 0 || tf == 7) return EX_IV_UNSEALED_EDGE_CAP;
        if (tf == 5) return EX_IV_F_PAWN_MOVE;
        return EX_IV_INNER_PAWN_MOVE;
    }
    return EX_UNKNOWN;
}

// ============================================================================
// 8. Constructive Opposite-Parity Path Builder for ANY First Exit (u, m) -> v
//    Given u in C_0^{W1} with Phi(u) = p0 (so u in R(starter_p0)),
//    builds a VERIFIED legal castling-free game from the OPPOSITE starter (!p0)
//    reaching EXACT v.state_key() (cr=0, eff_ep=None)!
// ============================================================================

// Helper: execute an explicit unlocked odd cycle for Class IV on `cur` (starting & ending on exact same board, flipping turn!)
// Works even when Qd1/qd8 is dead (using Ke1 7-/9-cycle for c2-c3/c2xb3/c2xd3!).
inline bool try_explicit_or_bfs_odd_cycle(GameRunner& g, const Position& target_v,
                                          uint8_t keep_cr = 0, int max_nodes = 80000) {
    // Goal: reach exact (target_v.bb, target_v.turn) via quiet moves!
    std::vector<Move> path;
    // First try fast local BFS restricted to unlocked/nearby pieces (fast!)
    uint64_t active_w = g.cur.pieces(WHITE, QUEEN) | g.cur.pieces(WHITE, BISHOP) |
                        g.cur.pieces(WHITE, ROOK) | g.cur.pieces(WHITE, KING) |
                        g.cur.pieces(WHITE, KNIGHT);
    uint64_t active_b = g.cur.pieces(BLACK, QUEEN) | g.cur.pieces(BLACK, BISHOP) |
                        g.cur.pieces(BLACK, ROOK) | g.cur.pieces(BLACK, KING) |
                        g.cur.pieces(BLACK, KNIGHT);
    if (quiet_bfs_path(g.cur, target_v, path, keep_cr, max_nodes, false, active_w, active_b)) {
        g.play_seq(path);
        return (g.cur.bb == target_v.bb && g.cur.turn == target_v.turn);
    }
    return false;
}

// Universal O(1) slider 3-cycle finder: finds ANY rook/bishop/queen of color `c` with >= 2 empty
// consecutive squares on a ray yielding a legal, check-free, `keep_cr`-preserving 3-cycle `sq->s1->s2->sq`!
inline std::vector<Move> find_any_slider_3cycle(const Position& p, Color c, uint8_t keep_cr = 0) {
    static constexpr int B_DR[4] = {-1, -1, 1, 1}, B_DF[4] = {-1, 1, -1, 1};
    static constexpr int R_DR[4] = {-1, 1, 0, 0},  R_DF[4] = {0, 0, -1, 1};
    auto test_ray = [&](int sq, int dr, int df) -> std::vector<Move> {
        int r = sq_rank(sq), f = sq_file(sq);
        int s1 = NO_SQ, s2 = NO_SQ;
        for (int k = 1; k < 8; ++k) {
            int nr = r + dr * k, nf = f + df * k;
            if (nr < 0 || nr >= 8 || nf < 0 || nf >= 8) break;
            int ns = nr * 8 + nf;
            if (p.occ_all & bb_sq(ns)) break;
            if (s1 == NO_SQ) s1 = ns;
            else { s2 = ns; break; }
        }
        if (s1 == NO_SQ || s2 == NO_SQ) return {};
        std::vector<Move> cyc = {Move(sq, s1), Move(s1, s2), Move(s2, sq)};
        Position tmp = p;
        for (Move mv : cyc) {
            tmp.turn = c; tmp.ep_square = NO_SQ;
            if (!tmp.is_legal(mv)) return {};
            tmp = tmp.make_move_unchecked(mv);
            if (tmp.in_check() || (tmp.clean_castling_rights() & keep_cr) != keep_cr) return {};
        }
        if (tmp.bb == p.bb) return cyc;
        return {};
    };
    for (PieceType pt : {BISHOP, QUEEN, ROOK}) {
        uint64_t bb = p.pieces(c, pt);
        while (bb) {
            int sq = std::countr_zero(bb); bb &= bb - 1;
            if (pt == BISHOP || pt == QUEEN) {
                for (int d = 0; d < 4; ++d) {
                    auto cyc = test_ray(sq, B_DR[d], B_DF[d]);
                    if (!cyc.empty()) return cyc;
                }
            }
            if (pt == ROOK || pt == QUEEN) {
                for (int d = 0; d < 4; ++d) {
                    auto cyc = test_ray(sq, R_DR[d], R_DF[d]);
                    if (!cyc.empty()) return cyc;
                }
            }
        }
    }
    return {};
}

// Helper: explicit odd-cycle move lists for breached side `us` on `cur` (when `g.cur` has `us` to move or `!us` to move)
// Returns a sequence of moves for `us` of ODD length returning every piece of `us` to its exact square!
inline std::vector<Move> build_explicit_odd_cycle(const Position& p, Color us, C0ExitClass ec, Move u_move) {
    // Mirror to White-perspective if us == BLACK, then mirror moves back!
    if (us == BLACK) {
        auto w_cyc = build_explicit_odd_cycle(p.mirror(), WHITE, ec, u_move.mirror());
        for (auto& mv : w_cyc) mv = mv.mirror();
        return w_cyc;
    }
    auto empty = [&](int sq) { return !(p.occ_all & bb_sq(sq)); };
    auto has = [&](int sq, PieceType pt) { return (p.pieces(WHITE, pt) & bb_sq(sq)) != 0; };
    auto safe_k = [&](int sq) { return empty(sq) && !p.is_square_attacked(sq, BLACK); };
    // Check an entire cycle of moves for `us` ignoring opponent turns (valid if opponent shuttles away from cycle squares!)
    auto test_cycle = [&](const std::vector<Move>& seq) -> std::vector<Move> {
        if ((seq.size() & 1) == 0) return {};
        Position tmp = p;
        for (Move mv : seq) {
            tmp.turn = WHITE;
            tmp.ep_square = NO_SQ;
            if (!tmp.is_legal(mv)) return {};
            tmp = tmp.make_move_unchecked(mv);
        }
        if (tmp.bb[WHITE] == p.bb[WHITE] && tmp.bb[BLACK] == p.bb[BLACK]) return seq;
        return {};
    };

    // 1. Open a-file or h-file Rook 3-cycles (Ra1 on {a1,b1,a2} with a2,a3 empty, or b-file {b2,b3,b4}!)
    for (int rsq_cand : {A1, B1, A2}) {
        if (has(rsq_cand, ROOK)) {
            if (rsq_cand == A1) {
                auto c = test_cycle({Move(A1,A2), Move(A2,A3), Move(A3,A1)});
                if (!c.empty()) return c;
                c = test_cycle({Move(A1,B1), Move(B1,C1), Move(C1,A1)});
                if (!c.empty()) return c;
                c = test_cycle({Move(A1,A2), Move(A2,B2), Move(B2,B3), Move(B3,B4), Move(B4,B2), Move(B2,A2), Move(A2,A1)});
                if (!c.empty()) return c;
            } else if (rsq_cand == B1) {
                auto c = test_cycle({Move(B1,A1), Move(A1,A2), Move(A2,A3), Move(A3,A1), Move(A1,B1)});
                if (!c.empty()) return c;
                c = test_cycle({Move(B1,C1), Move(C1,A1), Move(A1,B1)});
                if (!c.empty()) return c;
                c = test_cycle({Move(B1,B2), Move(B2,B3), Move(B3,B4), Move(B4,B2), Move(B2,B1)});
                if (!c.empty()) return c;
            } else if (rsq_cand == A2) {
                auto c = test_cycle({Move(A2,A3), Move(A3,A1), Move(A1,A2)});
                if (!c.empty()) return c;
                c = test_cycle({Move(A2,B2), Move(B2,B3), Move(B3,B4), Move(B4,B2), Move(B2,A2)});
                if (!c.empty()) return c;
            }
        }
    }
    for (int rsq_cand : {H1, G1, H2}) {
        if (has(rsq_cand, ROOK)) {
            if (rsq_cand == H1) {
                auto c = test_cycle({Move(H1,H2), Move(H2,H3), Move(H3,H1)});
                if (!c.empty()) return c;
                c = test_cycle({Move(H1,G1), Move(G1,F1), Move(F1,H1)});
                if (!c.empty()) return c;
                c = test_cycle({Move(H1,H2), Move(H2,G2), Move(G2,G3), Move(G3,G4), Move(G4,G2), Move(G2,H2), Move(H2,H1)});
                if (!c.empty()) return c;
            } else if (rsq_cand == G1) {
                auto c = test_cycle({Move(G1,H1), Move(H1,H2), Move(H2,H3), Move(H3,H1), Move(H1,G1)});
                if (!c.empty()) return c;
                c = test_cycle({Move(G1,F1), Move(F1,H1), Move(H1,G1)});
                if (!c.empty()) return c;
                c = test_cycle({Move(G1,G2), Move(G2,G3), Move(G3,G4), Move(G4,G2), Move(G2,G1)});
                if (!c.empty()) return c;
            } else if (rsq_cand == H2) {
                auto c = test_cycle({Move(H2,H3), Move(H3,H1), Move(H1,H2)});
                if (!c.empty()) return c;
                c = test_cycle({Move(H2,G2), Move(G2,G3), Move(G3,G4), Move(G4,G2), Move(G2,H2)});
                if (!c.empty()) return c;
            }
        }
    }

    // 2. Bishop 3-cycles & 5-cycles (`Bc1` and `Bf1`)
    if (has(C1, BISHOP)) {
        const std::vector<std::vector<Move>> b1_cands = {
            {Move(C1,B2), Move(B2,A3), Move(A3,C1)},
            {Move(C1,B2), Move(B2,C3), Move(C3,D4), Move(D4,B2), Move(B2,C1)},
            {Move(C1,D2), Move(D2,E3), Move(E3,C1)},
            {Move(C1,D2), Move(D2,C3), Move(C3,B4), Move(B4,D2), Move(D2,C1)},
        };
        for (const auto& cand : b1_cands) { auto c = test_cycle(cand); if (!c.empty()) return c; }
    }
    if (has(F1, BISHOP)) {
        const std::vector<std::vector<Move>> b2_cands = {
            {Move(F1,E2), Move(E2,D3), Move(D3,F1)},
            {Move(F1,E2), Move(E2,F3), Move(F3,G4), Move(G4,E2), Move(E2,F1)},
            {Move(F1,G2), Move(G2,H3), Move(H3,F1)},
            {Move(F1,G2), Move(G2,F3), Move(F3,E4), Move(E4,G2), Move(G2,F1)},
        };
        for (const auto& cand : b2_cands) { auto c = test_cycle(cand); if (!c.empty()) return c; }
    }

    // 3. Queen 3-cycles & 5-cycles (`Qd1`)
    if (has(D1, QUEEN)) {
        const std::vector<std::vector<Move>> q_cands = {
            {Move(D1,C2), Move(C2,D3), Move(D3,E4), Move(E4,C2), Move(C2,D1)},
            {Move(D1,C2), Move(C2,C3), Move(C3,C4), Move(C4,C2), Move(C2,D1)},
            {Move(D1,C2), Move(C2,B3), Move(B3,A4), Move(A4,C2), Move(C2,D1)},
            {Move(D1,C1), Move(C1,B1), Move(B1,D1)},
            {Move(D1,E2), Move(E2,D3), Move(D3,D1)},
            {Move(D1,D2), Move(D2,D3), Move(D3,D1)},
        };
        for (const auto& cand : q_cands) { auto c = test_cycle(cand); if (!c.empty()) return c; }
    }

    // 4. King 5-cycles, 7-cycles, and 9-cycles (incl. DEAD Qd1 + c2-c3 / c2xb3 / c2xd3 fix for M8 lines 212 & 314!)
    int ks = p.king_square(WHITE);
    if (ks == E1) {
        const std::vector<std::vector<Move>> k_cands = {
            // f2 vacated: 5-cycle & 7-cycle
            {Move(E1,F2), Move(F2,E3), Move(E3,F3), Move(F3,F2), Move(F2,E1)},
            {Move(E1,F2), Move(F2,G3), Move(G3,F3), Move(F3,F2), Move(F2,E1)},
            {Move(E1,F2), Move(F2,E3), Move(E3,D3), Move(D3,D4), Move(D4,E3), Move(E3,F2), Move(F2,E1)},
            {Move(E1,F2), Move(F2,G3), Move(G3,H3), Move(H3,G4), Move(G4,G3), Move(G3,F2), Move(F2,E1)},
            {Move(E1,F2), Move(F2,E3), Move(E3,D4), Move(D4,E4), Move(E4,E3), Move(E3,F2), Move(F2,E1)},
            // c2 vacated with Qd1 DEAD (FIX FOR M8 LINES 212 & 314!): 9-cycles via d1->c2!
            {Move(E1,D1), Move(D1,C2), Move(C2,D3), Move(D3,E3), Move(E3,D4), Move(D4,D3), Move(D3,C2), Move(C2,D1), Move(D1,E1)},
            {Move(E1,D1), Move(D1,C2), Move(C2,C3), Move(C3,C4), Move(C4,D4), Move(D4,C3), Move(C3,C2), Move(C2,D1), Move(D1,E1)},
            {Move(E1,D1), Move(D1,C2), Move(C2,B3), Move(B3,B4), Move(B4,C4), Move(C4,B3), Move(B3,C2), Move(C2,D1), Move(D1,E1)},
            // d2 or e2 vacated:
            {Move(E1,D2), Move(D2,E3), Move(E3,D3), Move(D3,D2), Move(D2,E1)},
            {Move(E1,E2), Move(E2,D3), Move(D3,E3), Move(E3,E2), Move(E2,E1)},
        };
        for (const auto& cand : k_cands) { auto c = test_cycle(cand); if (!c.empty()) return c; }
    } else if (ks == D1) {
        const std::vector<std::vector<Move>> k_cands = {
            // c2 vacated with Qd1 DEAD & Ke1@d1: 7-cycles!
            {Move(D1,C2), Move(C2,D3), Move(D3,E3), Move(E3,D4), Move(D4,D3), Move(D3,C2), Move(C2,D1)},
            {Move(D1,C2), Move(C2,C3), Move(C3,C4), Move(C4,D4), Move(D4,C3), Move(C3,C2), Move(C2,D1)},
            {Move(D1,C2), Move(C2,B3), Move(B3,B4), Move(B4,C4), Move(C4,B3), Move(B3,C2), Move(C2,D1)},
            // f2 vacated with Ke1@d1: 7- or 9-cycle via e1->f2!
            {Move(D1,E1), Move(E1,F2), Move(F2,E3), Move(E3,F3), Move(F3,F2), Move(F2,E1), Move(E1,D1)},
            {Move(D1,E1), Move(E1,F2), Move(F2,G3), Move(G3,F3), Move(F3,F2), Move(F2,E1), Move(E1,D1)},
            {Move(D1,E1), Move(E1,F2), Move(F2,E3), Move(E3,D3), Move(D3,D4), Move(D4,E3), Move(E3,F2), Move(F2,E1), Move(E1,D1)},
            {Move(D1,E1), Move(E1,F2), Move(F2,E3), Move(E3,D4), Move(D4,E4), Move(E4,E3), Move(E3,F2), Move(F2,E1), Move(E1,D1)},
            {Move(D1,E1), Move(E1,F2), Move(F2,G3), Move(G3,H3), Move(H3,G4), Move(G4,G3), Move(G3,F2), Move(F2,E1), Move(E1,D1)},
            // d2 or e2 vacated:
            {Move(D1,D2), Move(D2,E3), Move(E3,D3), Move(D3,D2), Move(D2,D1)},
            {Move(D1,E2), Move(E2,D3), Move(D3,E3), Move(E3,E2), Move(E2,D1)},
        };
        for (const auto& cand : k_cands) { auto c = test_cycle(cand); if (!c.empty()) return c; }
    }
    (void)ec; (void)u_move; (void)safe_k;
    return {};
}

// ============================================================================
// 9. Master First-Exit Constructive Pairer:
//    Given ANY reachable (u in C_0^{W1}, m -> v not in C_0^{W1}),
//    builds BOTH `game_W: s_0 -> v` AND `game_B: tau(s_0) -> v` (exact StateKey!).
// ============================================================================

inline bool pair_C0_exit_opposite_starter(const Position& u, Move m, const Position& v,
                                          bool opp_from_tau, std::vector<Move>& out_moves) {
    C0Info ui;
    assert(in_C0_W1_body(u, &ui, true));
    assert(u.is_legal(m));
    assert(!in_C0_W1_body(v, nullptr, true));
    assert(v.clean_castling_rights() == CR_NONE);
    assert(v.effective_ep_square() == NO_SQ);
    // Notice: u has Phi(u) = (opp_from_tau ? 0 : 1)!
    // So u^{opp} = (board(u), !u.turn) has Phi(u^{opp}) = (opp_from_tau ? 1 : 0) — matching `opp_from_tau`!

    C0ExitClass ec = classify_C0_exit(u, m, v);
    assert(ec != EX_UNKNOWN);

    // Symmetry reduction: if u.turn == BLACK, mirror everything to WHITE-moving, solve, and mirror moves back!
    if (u.turn == BLACK) {
        std::vector<Move> m_moves;
        bool ok = pair_C0_exit_opposite_starter(u.mirror(), m.mirror(), v.mirror(), !opp_from_tau, m_moves);
        if (!ok) return false;
        out_moves.clear();
        out_moves.reserve(m_moves.size());
        for (Move mv : m_moves) out_moves.push_back(mv.mirror());
        return true;
    }

    // Now WLOG: u.turn == WHITE, v.turn == BLACK!
    // We must start from `start_pos` (`s_0` if !opp_from_tau, `tau(s_0)` if opp_from_tau)
    // and end at exact `v.state_key()`!
    Position start_pos = opp_from_tau ? Position::startpos().mirror() : Position::startpos();

    auto finalize_check = [&](const std::vector<Move>& seq) -> bool {
        Position p = start_pos;
        for (Move mv : seq) {
            if (!p.is_legal(mv)) return false;
            p = p.make_move_unchecked(mv);
        }
        if (p.state_key() == v.state_key()) {
            out_moves = seq;
            return true;
        }
        return false;
    };

    // ------------------------------------------------------------------------
    // CLASS I-a: Double pawn push `x2-x4` (m.from in {A2..H2}, m.to = m.from + 16)
    // ------------------------------------------------------------------------
    if (ec == EX_I_DOUBLE_PUSH) {
        int x2 = m.from, x3 = m.from + 8, x4 = m.to;
        // Standard M8 split: push x2-x3 early (after putting any knight destined for a corner sealed by x3),
        // assemble A' = (u with x2 on x3, WTM), then play x3-x4!
        // Plus our Gate-3 A'-FROZEN FIX: if Black is frozen in A', push x2-x3 + x3-x4 EARLY and end with White's unblocked move!
        auto try_split = [&](bool push_x4_early) -> bool {
            GameRunner g(start_pos);
            g.play_seq(build_cr_stripper(CR_ALL, opp_from_tau));
            // Park all 4 knights on ranks 4-5 avoiding x3, x4
            uint64_t xmask = bb_sq(x3) | bb_sq(x4);
            if (!clear_knights_from(g, WHITE, BB_RANK_1 | xmask)) return false;
            if (!clear_knights_from(g, BLACK, BB_RANK_8 | xmask)) return false;
            // Execute queen captures first if needed
            if (ui.qB == 1) {
                int wk = std::countr_zero(g.cur.pieces(WHITE, KNIGHT));
                if (!move_knight_to(g, WHITE, wk, C6, xmask)) return false;
                if (!exec_plan_preserving_opp(g, WHITE, {Move(C6, D8)}, xmask)) return false;
                int pk = pick_safe_park(g.cur, WHITE, xmask);
                if (!move_knight_to(g, WHITE, D8, pk, xmask)) return false;
            }
            if (ui.qW == 1) {
                int bk = std::countr_zero(g.cur.pieces(BLACK, KNIGHT));
                if (!move_knight_to(g, BLACK, bk, C3, xmask)) return false;
                if (!exec_plan_preserving_opp(g, BLACK, {Move(C3, D1)}, xmask)) return false;
                int pk = pick_safe_park(g.cur, BLACK, xmask);
                if (!move_knight_to(g, BLACK, D1, pk, xmask)) return false;
            }

            // Before pushing x2-x3, place any knight whose target is on a back-rank square blocked by x3
            // (specifically a1 if x3=b3, h1 if x3=g3, b1 if x3=c3, g1 if x3=f3)
            uint64_t sealed_mask = 0;
            uint64_t pre_x3_sq = 0;
            if (x3 == B3) pre_x3_sq = bb_sq(A1);
            else if (x3 == G3) pre_x3_sq = bb_sq(H1);
            else if (x3 == C3) pre_x3_sq = bb_sq(B1);
            else if (x3 == F3) pre_x3_sq = bb_sq(G1);

            if (!push_x4_early && (v.pieces(KNIGHT) & pre_x3_sq)) {
                int sq = std::countr_zero(pre_x3_sq);
                // If that wing is sealed, execute that seal first? No, Wa1 seal occupies b3, so b2-b4 wouldn't be legal!
                // If unsealed and a1/h1 needs a knight, move Ra1->b1 / Rh1->g1 first!
                if (sq == A1 && (g.cur.pieces(WHITE, ROOK) & bb_sq(A1))) {
                    if (!clear_knights_from(g, WHITE, bb_sq(B1) | xmask)) return false;
                    if (!clear_knights_from(g, BLACK, bb_sq(B1) | xmask)) return false;
                    if (!exec_plan_preserving_opp(g, WHITE, {Move(A1, B1)}, xmask)) return false;
                } else if (sq == H1 && (g.cur.pieces(WHITE, ROOK) & bb_sq(H1))) {
                    if (!clear_knights_from(g, WHITE, bb_sq(G1) | xmask)) return false;
                    if (!clear_knights_from(g, BLACK, bb_sq(G1) | xmask)) return false;
                    if (!exec_plan_preserving_opp(g, WHITE, {Move(H1, G1)}, xmask)) return false;
                }
                Color kc = (v.pieces(WHITE, KNIGHT) & bb_sq(sq)) ? WHITE : BLACK;
                int ks = std::countr_zero(g.cur.pieces(kc, KNIGHT));
                if (!move_knight_to(g, kc, ks, sq, xmask)) return false;
                sealed_mask |= bb_sq(sq);
            }

            // Push x2-x3 (and x3-x4 immediately if push_x4_early!)
            if (!clear_knights_from(g, WHITE, xmask, sealed_mask)) return false;
            if (!clear_knights_from(g, BLACK, xmask, sealed_mask)) return false;
            if (!exec_plan_preserving_opp(g, WHITE, {Move(x2, x3)}, sealed_mask)) return false;
            if (push_x4_early) {
                if (!exec_plan_preserving_opp(g, WHITE, {Move(x3, x4)}, sealed_mask)) return false;
            }

            // Execute G3-seals from ui (0, 1, or 2 seals!)
            auto do_seal = [&](int w) -> bool {
                const auto& wg = WINGS[w];
                Color own = wg.own, opp = !own;
                Color tc = (ui.p[w] == 2) ? WHITE : BLACK;
                uint64_t avoid = sealed_mask | bb_sq(x3) | bb_sq(x4);
                if (!clear_knights_from(g, WHITE, (bb_sq(wg.adj)|bb_sq(wg.psl)|bb_sq(wg.corner)) & ~sealed_mask, avoid)) return false;
                if (!clear_knights_from(g, BLACK, (bb_sq(wg.adj)|bb_sq(wg.psl)|bb_sq(wg.corner)) & ~sealed_mask, avoid)) return false;
                if (g.cur.pieces(own, ROOK) & bb_sq(wg.corner)) {
                    if (!exec_plan_preserving_opp(g, own, {Move(wg.corner, wg.adj)}, avoid)) return false;
                }
                uint64_t ct = g.cur.pieces(tc, KNIGHT) & ~sealed_mask;
                if (!ct || !move_any_knight_to(g, tc, ct, wg.corner, avoid, avoid)) return false;
                uint64_t cv = g.cur.pieces(opp, KNIGHT) & ~(sealed_mask | bb_sq(wg.corner));
                if (!cv || !move_any_knight_to(g, opp, cv, wg.psl, avoid | bb_sq(wg.corner), avoid | bb_sq(wg.corner))) return false;
                if (!exec_plan_preserving_opp(g, own, {Move(wg.ph, wg.psl)}, avoid | bb_sq(wg.corner) | bb_sq(wg.psl))) return false;
                sealed_mask |= bb_sq(wg.corner) | bb_sq(wg.adj) | bb_sq(wg.psl);
                return true;
            };

            std::vector<int> sws;
            for (int w = 0; w < 4; ++w) if (ui.p[w] >= 2) sws.push_back(w);
            if (sws.size() == 2) {
                // Put BLACK seal second (`sws[1]`) if one is WHITE and one is BLACK!
                if (WINGS[sws[0]].own == BLACK && WINGS[sws[1]].own == WHITE) std::swap(sws[0], sws[1]);
                // Execute seal 0, then unsealed wings/kings, then seal 1!
                if (!do_seal(sws[0])) return false;
            } else if (sws.size() == 1) {
                if (!do_seal(sws[0])) return false;
            }

            // Place push-trapped knights (g8 before h7-h6, g1 before h2-h3, etc.) FIRST!
            uint64_t avoid_p = sealed_mask | bb_sq(x3) | bb_sq(x4);
            if (sws.size() < 2) {
                if (!place_push_trapped_knights(g, v, ui, sealed_mask, bb_sq(x3) | bb_sq(x4))) return false;
                avoid_p = sealed_mask | bb_sq(x3) | bb_sq(x4);
            }

            // Place unsealed edge pawns, rooks, kings
            for (int w = 0; w < 4; ++w) {
                if (ui.p[w] >= 2) continue;
                const auto& wg = WINGS[w];
                if (wg.ph == x2) {
                    // Edge pawn x2 ALREADY moved to x3/x4! Only move rook!
                    int want_r = (ui.r[w] == 0) ? wg.corner : wg.adj;
                    int cur_r = (g.cur.pieces(wg.own, ROOK) & bb_sq(wg.corner)) ? wg.corner : wg.adj;
                    if (cur_r != want_r) {
                        if (!clear_knights_from(g, WHITE, bb_sq(want_r) & ~sealed_mask, avoid_p)) return false;
                        if (!clear_knights_from(g, BLACK, bb_sq(want_r) & ~sealed_mask, avoid_p)) return false;
                        if (!exec_plan_preserving_opp(g, wg.own, {Move(cur_r, want_r)}, avoid_p)) return false;
                    }
                    continue;
                }
                if (ui.p[w] == 1) {
                    if (!clear_knights_from(g, WHITE, bb_sq(wg.pp) & ~sealed_mask, avoid_p)) return false;
                    if (!clear_knights_from(g, BLACK, bb_sq(wg.pp) & ~sealed_mask, avoid_p)) return false;
                    if (!exec_plan_preserving_opp(g, wg.own, {Move(wg.ph, wg.pp)}, avoid_p)) return false;
                }
                int want_r = (ui.r[w] == 0) ? wg.corner : ((ui.r[w] == 1) ? wg.adj : wg.ph);
                int cur_r = (g.cur.pieces(wg.own, ROOK) & bb_sq(wg.corner)) ? wg.corner :
                            ((g.cur.pieces(wg.own, ROOK) & bb_sq(wg.adj)) ? wg.adj : wg.ph);
                if (cur_r != want_r) {
                    if (!clear_knights_from(g, WHITE, (bb_sq(want_r)|bb_sq(wg.corner)) & ~sealed_mask, avoid_p)) return false;
                    if (!clear_knights_from(g, BLACK, (bb_sq(want_r)|bb_sq(wg.corner)) & ~sealed_mask, avoid_p)) return false;
                    std::vector<Move> rp;
                    if (cur_r == wg.corner || want_r == wg.corner) rp.emplace_back(cur_r, want_r);
                    else { rp.emplace_back(cur_r, wg.corner); rp.emplace_back(wg.corner, want_r); }
                    if (!exec_plan_preserving_opp(g, wg.own, rp, avoid_p)) return false;
                }
            }
            if (ui.qW == 1 && ui.kW == 1 && g.cur.king_square(WHITE) == E1) {
                if (!clear_knights_from(g, WHITE, bb_sq(D1) & ~sealed_mask, avoid_p)) return false;
                if (!clear_knights_from(g, BLACK, bb_sq(D1) & ~sealed_mask, avoid_p)) return false;
                if (!exec_plan_preserving_opp(g, WHITE, {Move(E1, D1)}, avoid_p)) return false;
            }
            if (ui.qB == 1 && ui.kB == 1 && g.cur.king_square(BLACK) == E8) {
                if (!clear_knights_from(g, WHITE, bb_sq(D8) & ~sealed_mask, avoid_p)) return false;
                if (!clear_knights_from(g, BLACK, bb_sq(D8) & ~sealed_mask, avoid_p)) return false;
                if (!exec_plan_preserving_opp(g, BLACK, {Move(E8, D8)}, avoid_p)) return false;
            }

            if (sws.size() == 2) {
                // Execute 2nd seal now using zero-shuttle staged finale!
                int w2 = sws[1];
                const auto& wg2 = WINGS[w2];
                Color own2 = wg2.own, opp2 = !own2;
                Color tc2 = (ui.p[w2] == 2) ? WHITE : BLACK;
                if (!clear_knights_from(g, WHITE, (bb_sq(wg2.adj)|bb_sq(wg2.psl)|bb_sq(wg2.corner)) & ~sealed_mask, avoid_p)) return false;
                if (!clear_knights_from(g, BLACK, (bb_sq(wg2.adj)|bb_sq(wg2.psl)|bb_sq(wg2.corner)) & ~sealed_mask, avoid_p)) return false;
                if (g.cur.pieces(own2, ROOK) & bb_sq(wg2.corner)) {
                    if (!exec_plan_preserving_opp(g, own2, {Move(wg2.corner, wg2.adj)}, avoid_p)) return false;
                }
                if (!push_x4_early) {
                    if (own2 == BLACK && tc2 == BLACK) {
                        // Zero-shuttle 4-ply finale (2-Black-seal / cross-seal where trapped knight is BLACK!):
                        //   1... BN: wg2.psl -> wg2.corner (WTM)
                        //   2.   WN: wn_stage -> wg2.psl   (BTM)
                        //   3... wg2.ph x wg2.psl          (WTM)
                        //   4.   x3 -> x4                  (BTM == exact v!)
                        uint64_t f_p = avoid_p | bb_sq(wg2.adj) | bb_sq(wg2.corner);
                        uint64_t st_cands = knight_attacks(wg2.psl) & ~f_p & ~g.cur.occ_all & ~knight_attacks(g.cur.king_square(BLACK));
                        if (!st_cands) return false;
                        int wn_stage = std::countr_zero(st_cands);
                        uint64_t cv2 = g.cur.pieces(WHITE, KNIGHT) & ~f_p;
                        if (!cv2 || !move_knight_to(g, WHITE, std::countr_zero(cv2), wn_stage, f_p, f_p)) return false;
                        uint64_t ct2 = g.cur.pieces(BLACK, KNIGHT) & ~f_p;
                        if (!ct2 || !move_knight_to(g, BLACK, std::countr_zero(ct2), wg2.psl, f_p | bb_sq(wn_stage), f_p | bb_sq(wn_stage))) return false;
                        if (g.cur.turn != BLACK) return false;
                        g.play(Move(wg2.psl, wg2.corner));
                        g.play(Move(wn_stage, wg2.psl));
                        g.play(Move(wg2.ph, wg2.psl));
                        if (!g.cur.is_legal(Move(x3, x4))) return false;
                        g.play(Move(x3, x4));
                        return finalize_check(g.moves);
                    } else if (own2 == WHITE && tc2 == WHITE) {
                        // Zero-shuttle 6-ply finale (2-White-seal where trapped knight is WHITE; Black has 2 unsealed rooks!):
                        //   1... bs1                       (WTM)
                        //   2.   WN: wg2.psl -> wg2.corner (BTM)
                        //   3... BN: bn_stage -> wg2.psl   (WTM)
                        //   4.   wg2.ph x wg2.psl          (BTM)
                        //   5... bs2                       (WTM)
                        //   6.   x3 -> x4                  (BTM == exact v!)
                        uint64_t f_p = avoid_p | bb_sq(wg2.adj) | bb_sq(wg2.corner);
                        uint64_t st_cands = knight_attacks(wg2.psl) & ~f_p & ~g.cur.occ_all & ~knight_attacks(g.cur.king_square(WHITE));
                        if (!st_cands) return false;
                        int bn_stage = std::countr_zero(st_cands);
                        uint64_t cv2 = g.cur.pieces(BLACK, KNIGHT) & ~f_p;
                        if (!cv2 || !move_knight_to(g, BLACK, std::countr_zero(cv2), bn_stage, f_p, f_p)) return false;
                        uint64_t ct2 = g.cur.pieces(WHITE, KNIGHT) & ~f_p;
                        if (!ct2 || !move_knight_to(g, WHITE, std::countr_zero(ct2), wg2.psl, f_p | bb_sq(bn_stage), f_p | bb_sq(bn_stage))) return false;
                        if (g.cur.turn != BLACK) return false;
                        Move bs1, bs2;
                        uint64_t blk_f = f_p | bb_sq(wg2.psl) | bb_sq(wg2.ph) | bb_sq(bn_stage);
                        if (!find_shuttle(g.cur, BLACK, blk_f, blk_f, 0, bs1, bs2)) return false;
                        g.play(bs1);
                        g.play(Move(wg2.psl, wg2.corner));
                        g.play(Move(bn_stage, wg2.psl));
                        g.play(Move(wg2.ph, wg2.psl));
                        g.play(bs2);
                        if (!g.cur.is_legal(Move(x3, x4))) return false;
                        g.play(Move(x3, x4));
                        return finalize_check(g.moves);
                    } else {
                        // Cross-color trapped knight (`tc2 == opp2` — opponent has an unsealed rook or free knight!)
                        uint64_t ct2 = g.cur.pieces(tc2, KNIGHT) & ~sealed_mask;
                        if (!ct2 || !move_knight_to(g, tc2, std::countr_zero(ct2), wg2.corner, avoid_p, avoid_p)) return false;
                        uint64_t cv2 = g.cur.pieces(opp2, KNIGHT) & ~(sealed_mask | bb_sq(wg2.corner));
                        if (!cv2 || !move_knight_to(g, opp2, std::countr_zero(cv2), wg2.psl, avoid_p | bb_sq(wg2.corner), avoid_p | bb_sq(wg2.corner))) return false;
                        if (own2 == BLACK) {
                            if (g.cur.turn != BLACK) return false;
                            g.play(Move(wg2.ph, wg2.psl));
                            if (!g.cur.is_legal(Move(x3, x4))) return false;
                            g.play(Move(x3, x4));
                            return finalize_check(g.moves);
                        } else {
                            if (g.cur.turn != BLACK) return false;
                            Move bs1, bs2;
                            uint64_t blk_f = sealed_mask | bb_sq(wg2.corner) | bb_sq(wg2.psl) | bb_sq(wg2.ph) | bb_sq(x3) | bb_sq(x4);
                            if (!find_shuttle(g.cur, BLACK, blk_f, blk_f, 0, bs1, bs2)) return false;
                            g.play(bs1);
                            g.play(Move(wg2.ph, wg2.psl));
                            g.play(bs2);
                            if (!g.cur.is_legal(Move(x3, x4))) return false;
                            g.play(Move(x3, x4));
                            return finalize_check(g.moves);
                        }
                    }
                } else {
                    // push_x4_early with 2 seals
                    uint64_t ct2 = g.cur.pieces(tc2, KNIGHT) & ~sealed_mask;
                    if (!ct2 || !move_knight_to(g, tc2, std::countr_zero(ct2), wg2.corner, avoid_p, avoid_p)) return false;
                    uint64_t cv2 = g.cur.pieces(opp2, KNIGHT) & ~(sealed_mask | bb_sq(wg2.corner));
                    if (!cv2 || !move_knight_to(g, opp2, std::countr_zero(cv2), wg2.psl, avoid_p | bb_sq(wg2.corner), avoid_p | bb_sq(wg2.corner))) return false;
                    if (g.cur.turn != own2) return false;
                    g.play(Move(wg2.ph, wg2.psl));
                    return finalize_check(g.moves);
                }
            }

            // 0 or 1 seal: route remaining free knights to target!
            // If !push_x4_early, target right now is `A' = (u with x2@x3, WTM)`, then play `x3-x4`!
            Position goal_mid = v;
            if (!push_x4_early) {
                goal_mid.remove_piece(x4);
                goal_mid.put_piece(x3, WHITE, PAWN);
                goal_mid.turn = WHITE;
            }
            uint64_t want_wk = goal_mid.pieces(WHITE, KNIGHT);
            uint64_t want_bk = goal_mid.pieces(BLACK, KNIGHT);

            // Try both routing orders (Black first then White, or White first then Black), then quiet_bfs_path fallback!
            auto try_route = [&](Color c1) -> bool {
                Color c2 = !c1;
                uint64_t d1 = (c1 == WHITE) ? want_wk : want_bk;
                uint64_t d2 = (c2 == WHITE) ? want_wk : want_bk;
                uint64_t f1 = d1 & ~sealed_mask, f2 = d2 & ~sealed_mask;
                if ((g.cur.pieces(c2, KNIGHT) & ~sealed_mask) & f1) {
                    if (!clear_knights_from(g, c2, f1, sealed_mask)) return false;
                }
                if ((g.cur.pieces(c1, KNIGHT) & ~sealed_mask) != f1) {
                    if (std::popcount(f1) == 1) {
                        int s = std::countr_zero(g.cur.pieces(c1, KNIGHT) & ~sealed_mask);
                        if (!move_knight_to(g, c1, s, std::countr_zero(f1), sealed_mask, sealed_mask)) return false;
                    } else if (std::popcount(f1) == 2) {
                        if (!route_knights_to_set(g, c1, d1, sealed_mask, sealed_mask)) return false;
                    }
                }
                uint64_t keep1 = sealed_mask | d1;
                if ((g.cur.pieces(c2, KNIGHT) & ~sealed_mask) != f2) {
                    if (std::popcount(f2) == 1) {
                        int s = std::countr_zero(g.cur.pieces(c2, KNIGHT) & ~sealed_mask);
                        if (!move_knight_to(g, c2, s, std::countr_zero(f2), keep1, keep1)) return false;
                    } else if (std::popcount(f2) == 2) {
                        if (!route_knights_to_set(g, c2, d2, keep1, keep1)) return false;
                    }
                }
                if (g.cur.bb == goal_mid.bb && g.cur.turn == goal_mid.turn) {
                    if (!push_x4_early) g.play(Move(x3, x4));
                    return finalize_check(g.moves);
                }
                return false;
            };

            GameRunner snap = g;
            if (route_knights_smart(g, goal_mid, sealed_mask)) {
                if (!push_x4_early) g.play(Move(x3, x4));
                if (finalize_check(g.moves)) return true;
            }
            g = snap;
            if (try_route(BLACK)) return true;
            g = snap;
            if (try_route(WHITE)) return true;
            g = snap;
            // Fallback: try quiet BFS to goal_mid (capped at 5000 nodes for speed)
            std::vector<Move> tail;
            if (quiet_bfs_path(g.cur, goal_mid, tail, 0, 5000)) {
                g.play_seq(tail);
                if (!push_x4_early) g.play(Move(x3, x4));
                return finalize_check(g.moves);
            }
            return false;
        };

        if (try_split(false)) return true;
        if (try_split(true)) return true;
        return false;
    }

    // ------------------------------------------------------------------------
    // CLASS I-c: Mergeable 2nd edge push `a3-a4` / `h3-h4` with p_home empty!
    // ------------------------------------------------------------------------
    if (ec == EX_I_MERGE_EDGE2) {
        int p_home = m.from - 8; // A2 or H2
        Position a_home = u;
        a_home.remove_piece(m.from);
        a_home.put_piece(p_home, WHITE, PAWN);
        // Note: a_home is in C_0^{W1} with opposite Phi_0 (matches opp_from_tau!), and m_merge = (p_home -> m.to) reaches exact v!
        std::vector<Move> pre;
        if (assemble_C0_state(opp_from_tau, a_home, pre)) {
            pre.emplace_back(p_home, m.to);
            if (finalize_check(pre)) return true;
        }
        return false;
    }

    // ------------------------------------------------------------------------
    // CLASS IIa: Free knight or corner rook capture (incl. trapped Rb1 via pre-seal Nb3xa1!)
    // ------------------------------------------------------------------------
    if (ec == EX_IIa_CAP_FREE_KNIGHT || ec == EX_IIa_CAP_ROOK) {
        // White captures a Black knight or Black rook (`ra8` or `rh8`)!
        // Strategy: capture that exact piece type EARLY on an OPPOSITE-COLOR square s' (c(s') != c(m.to)),
        // execute queen captures, seals, unsealed pawns/rooks/kings, and route surviving pieces to exact v!
        PieceType victim_pt = u.piece_type_at(m.to);
        int cap_col = sq_color(m.to);
        int want_cap_col = 1 - cap_col;

        // Check if victim is a trapped Black rook on a sealed Black wing (Ba8: ra8@b8, or Bh8: rh8@g8)!
        int trapped_rook_wing = -1;
        if (victim_pt == ROOK) {
            if (ui.p[2] >= 2 && m.to == B8) trapped_rook_wing = 2;
            else if (ui.p[3] >= 2 && m.to == G8) trapped_rook_wing = 3;
        }

        auto try_class2a = [&](int target_rook_wing, Color route_first) -> bool {
            GameRunner g(start_pos);
            g.play_seq(build_cr_stripper(CR_ALL, opp_from_tau));
            // Park all 4 knights on arena
            if (!route_knights_to_set(g, WHITE, bb_sq(C4) | bb_sq(F4))) return false;
            if (!route_knights_to_set(g, BLACK, bb_sq(C5) | bb_sq(F5))) return false;

            // Step 1: Execute opposite-color capture of victim!
            if (victim_pt == KNIGHT) {
                // Capture BN on an opposite-color square on ranks 4-5 (e.g. D5 [light=1] or E5 [dark=0]!)
                int kill_sq = (want_cap_col == 1) ? D5 : E5;
                int pre_wk = (kill_sq == D5) ? C3 : F3;
                int bk = std::countr_zero(g.cur.pieces(BLACK, KNIGHT));
                int wk = std::countr_zero(g.cur.pieces(WHITE, KNIGHT));
                if (!move_knight_to(g, BLACK, bk, kill_sq)) return false;
                if (!move_knight_to(g, WHITE, wk, pre_wk, bb_sq(kill_sq))) return false;
                if (!exec_plan_preserving_opp(g, WHITE, {Move(pre_wk, kill_sq)}, bb_sq(kill_sq))) return false;
                // Re-park capturing knight
                int pk = pick_safe_park(g.cur, WHITE, 0);
                if (!move_knight_to(g, WHITE, kill_sq, pk)) return false;
            } else {
                // victim_pt == ROOK (`ra8` [w=2] or `rh8` [w=3])!
                const auto& rwg = WINGS[target_rook_wing];
                // Corner color: a8=Light(1), b8=Dark(0); h8=Dark(0), g8=Light(1)
                int kill_sq = (sq_color(rwg.corner) == want_cap_col) ? rwg.corner : rwg.adj;
                if (kill_sq == rwg.adj) {
                    if (!exec_plan_preserving_opp(g, BLACK, {Move(rwg.corner, rwg.adj)})) return false;
                }
                int pre_wk = (kill_sq == A8) ? B6 : ((kill_sq == B8) ? C6 : ((kill_sq == H8) ? G6 : F6));
                // Wait: F6 checks Ke8! For G8, use H6 instead of F6!
                if (kill_sq == G8) pre_wk = H6;
                int wk = std::countr_zero(g.cur.pieces(WHITE, KNIGHT));
                if (!move_knight_to(g, WHITE, wk, pre_wk)) return false;
                if (!exec_plan_preserving_opp(g, WHITE, {Move(pre_wk, kill_sq)}, bb_sq(kill_sq))) return false;
                int pk = pick_safe_park(g.cur, WHITE, 0);
                if (!move_knight_to(g, WHITE, kill_sq, pk)) return false;
            }

            // Step 2: Queen captures (Nxd8, Nxd1)
            if (ui.qB == 1) {
                int wk = std::countr_zero(g.cur.pieces(WHITE, KNIGHT));
                if (!move_knight_to(g, WHITE, wk, C6)) return false;
                if (!exec_plan_preserving_opp(g, WHITE, {Move(C6, D8)})) return false;
                int pk = pick_safe_park(g.cur, WHITE, 0);
                if (!move_knight_to(g, WHITE, D8, pk)) return false;
            }
            if (ui.qW == 1) {
                uint64_t bks = g.cur.pieces(BLACK, KNIGHT);
                if (!bks) return false;
                int bk = std::countr_zero(bks);
                if (!move_knight_to(g, BLACK, bk, C3)) return false;
                if (!exec_plan_preserving_opp(g, BLACK, {Move(C3, D1)})) return false;
                int pk = pick_safe_park(g.cur, BLACK, 0);
                if (!move_knight_to(g, BLACK, D1, pk)) return false;
            }

            // Step 3: Seals (at most 1 seal since White had a free knight/piece and Black had a free victim or trapped rook!)
            uint64_t sealed_mask = 0;
            for (int w = 0; w < 4; ++w) {
                if (ui.p[w] < 2) continue;
                const auto& wg = WINGS[w];
                Color own = wg.own, opp = !own;
                Color tc = (ui.p[w] == 2) ? WHITE : BLACK;
                if (!clear_knights_from(g, WHITE, (bb_sq(wg.adj)|bb_sq(wg.psl)|bb_sq(wg.corner)) & ~sealed_mask, sealed_mask)) return false;
                if (!clear_knights_from(g, BLACK, (bb_sq(wg.adj)|bb_sq(wg.psl)|bb_sq(wg.corner)) & ~sealed_mask, sealed_mask)) return false;
                if (w != trapped_rook_wing && (g.cur.pieces(own, ROOK) & bb_sq(wg.corner))) {
                    if (!exec_plan_preserving_opp(g, own, {Move(wg.corner, wg.adj)}, sealed_mask)) return false;
                }
                uint64_t ct = g.cur.pieces(tc, KNIGHT) & ~sealed_mask;
                if (!ct || !move_any_knight_to(g, tc, ct, wg.corner, sealed_mask, sealed_mask)) return false;
                uint64_t cv = g.cur.pieces(opp, KNIGHT) & ~(sealed_mask | bb_sq(wg.corner));
                if (!cv || !move_any_knight_to(g, opp, cv, wg.psl, sealed_mask | bb_sq(wg.corner), sealed_mask | bb_sq(wg.corner))) return false;
                if (!exec_plan_preserving_opp(g, own, {Move(wg.ph, wg.psl)}, sealed_mask | bb_sq(wg.corner) | bb_sq(wg.psl))) return false;
                sealed_mask |= bb_sq(wg.corner) | bb_sq(wg.psl);
                if (w != trapped_rook_wing) sealed_mask |= bb_sq(wg.adj);
            }

            // Step 4: Place unsealed edge pawns & surviving rooks JUST-IN-TIME (wings WITHOUT a push-trapped
            // back-rank knight FIRST so opponent rooks stay free as shuttles before locking b8/g8/b1/g1!)
            uint64_t clear_e = (BB_RANK_1 | BB_RANK_2 | BB_RANK_7 | BB_RANK_8 | bb_sq(A3) | bb_sq(H3) | bb_sq(A6) | bb_sq(H6)) & ~sealed_mask;
            if (!clear_knights_from(g, WHITE, clear_e, sealed_mask)) return false;
            if (!clear_knights_from(g, BLACK, clear_e, sealed_mask)) return false;
            std::vector<int> wing_order = {0, 1, 2, 3};
            std::sort(wing_order.begin(), wing_order.end(), [&](int a, int b) {
                bool ta = (ui.p[a] == 1 && (v.pieces(KNIGHT) & bb_sq(WINGS[a].adj)));
                bool tb = (ui.p[b] == 1 && (v.pieces(KNIGHT) & bb_sq(WINGS[b].adj)));
                return ta < tb;
            });
            for (int w : wing_order) {
                if (ui.p[w] >= 2) continue;
                const auto& wg = WINGS[w];
                if (ui.p[w] == 1) {
                    if (!place_adj_knight_and_push_edge(g, w, v, sealed_mask)) return false;
                }
                if (victim_pt == ROOK && w == target_rook_wing) continue; // this rook is dead!
                // Find target square of this surviving rook in `v`!
                uint64_t v_rooks = v.pieces(wg.own, ROOK);
                int want_r = (v_rooks & bb_sq(wg.corner)) ? wg.corner :
                             ((v_rooks & bb_sq(wg.adj)) ? wg.adj : wg.ph);
                int cur_r = (g.cur.pieces(wg.own, ROOK) & bb_sq(wg.corner)) ? wg.corner :
                            ((g.cur.pieces(wg.own, ROOK) & bb_sq(wg.adj)) ? wg.adj : wg.ph);
                if (cur_r != want_r) {
                    std::vector<Move> rp;
                    if (cur_r == wg.corner || want_r == wg.corner) rp.emplace_back(cur_r, want_r);
                    else { rp.emplace_back(cur_r, wg.corner); rp.emplace_back(wg.corner, want_r); }
                    if (!exec_plan_preserving_opp(g, wg.own, rp, sealed_mask)) return false;
                }
            }
            if (ui.qW == 1 && v.king_square(WHITE) == D1 && g.cur.king_square(WHITE) == E1) {
                if (!exec_plan_preserving_opp(g, WHITE, {Move(E1, D1)}, sealed_mask)) return false;
            }
            if (ui.qB == 1 && v.king_square(BLACK) == D8 && g.cur.king_square(BLACK) == E8) {
                if (!exec_plan_preserving_opp(g, BLACK, {Move(E8, D8)}, sealed_mask)) return false;
            }

            // Step 5: Route surviving knights to `v` (handling checking `v` AND Black-frozen `B_prev` fix!)
            // If `v` is in check, peel 1 checking knight hop `s_orig -> chk_sq` (on empty rank 4-5 neighbor)!
            // Also if Black would be frozen in `v`, try peeling 1 White knight hop `s_orig -> rank8_blocker`!
            std::vector<std::pair<Position, Move>> targets_to_try;
            if (v.in_check()) {
                int chk_sq = std::countr_zero(v.checkers_mask());
                uint64_t srcs = knight_attacks(chk_sq) & ~v.occ_all;
                while (srcs) {
                    int s0 = std::countr_zero(srcs);
                    srcs &= srcs - 1;
                    Position vp = v;
                    vp.remove_piece(chk_sq);
                    vp.put_piece(s0, WHITE, KNIGHT);
                    vp.turn = WHITE;
                    vp.ep_square = NO_SQ;
                    if (!vp.in_check(BLACK) && !vp.in_check(WHITE) && vp.is_legal(Move(s0, chk_sq))) {
                        targets_to_try.push_back({vp, Move(s0, chk_sq)});
                    }
                }
            } else {
                targets_to_try.push_back({v, Move()});
                // Also add peeled White-knight-last targets (handles Black-frozen B_prev bug!)
                uint64_t wkn = v.pieces(WHITE, KNIGHT) & ~sealed_mask;
                while (wkn) {
                    int dst = std::countr_zero(wkn);
                    wkn &= wkn - 1;
                    uint64_t srcs = knight_attacks(dst) & ~v.occ_all;
                    while (srcs) {
                        int s0 = std::countr_zero(srcs);
                        srcs &= srcs - 1;
                        Position vp = v;
                        vp.remove_piece(dst);
                        vp.put_piece(s0, WHITE, KNIGHT);
                        vp.turn = WHITE;
                        vp.ep_square = NO_SQ;
                        if (!vp.in_check(BLACK) && !vp.in_check(WHITE) && vp.is_legal(Move(s0, dst))) {
                            targets_to_try.push_back({vp, Move(s0, dst)});
                            if (targets_to_try.size() >= 10) break;
                        }
                    }
                    if (targets_to_try.size() >= 10) break;
                }
            }

            for (const auto& [goal_mid, last_m] : targets_to_try) {
                GameRunner g2 = g;
                if (route_knights_smart(g2, goal_mid, sealed_mask)) {
                    if (last_m.from != last_m.to) g2.play(last_m);
                    if (finalize_check(g2.moves)) return true;
                }
                g2 = g;
                uint64_t want_wk = goal_mid.pieces(WHITE, KNIGHT);
                uint64_t want_bk = goal_mid.pieces(BLACK, KNIGHT);
                Color c1 = route_first, c2 = !c1;
                uint64_t d1 = (c1 == WHITE) ? want_wk : want_bk;
                uint64_t d2 = (c2 == WHITE) ? want_wk : want_bk;
                uint64_t f1 = d1 & ~sealed_mask, f2 = d2 & ~sealed_mask;
                bool ok = true;
                if ((g2.cur.pieces(c2, KNIGHT) & ~sealed_mask) & f1)
                    ok = clear_knights_from(g2, c2, f1, sealed_mask);
                if (ok && (g2.cur.pieces(c1, KNIGHT) & ~sealed_mask) != f1) {
                    if (std::popcount(f1) == 1)
                        ok = move_knight_to(g2, c1, std::countr_zero(g2.cur.pieces(c1, KNIGHT) & ~sealed_mask), std::countr_zero(f1), sealed_mask, sealed_mask);
                    else if (std::popcount(f1) == 2)
                        ok = route_knights_to_set(g2, c1, d1, sealed_mask, sealed_mask);
                }
                uint64_t keep1 = sealed_mask | d1;
                if (ok && (g2.cur.pieces(c2, KNIGHT) & ~sealed_mask) != f2) {
                    if (std::popcount(f2) == 1)
                        ok = move_knight_to(g2, c2, std::countr_zero(g2.cur.pieces(c2, KNIGHT) & ~sealed_mask), std::countr_zero(f2), keep1, keep1);
                    else if (std::popcount(f2) == 2)
                        ok = route_knights_to_set(g2, c2, d2, keep1, keep1);
                }
                if (ok && g2.cur.bb == goal_mid.bb && g2.cur.turn == goal_mid.turn) {
                    if (last_m.from != last_m.to) g2.play(last_m);
                    if (finalize_check(g2.moves)) return true;
                }
                // Try bounded quiet BFS from g2.cur to goal_mid
                std::vector<Move> tail;
                if (quiet_bfs_path(g2.cur, goal_mid, tail, 0, 15000)) {
                    g2.play_seq(tail);
                    if (last_m.from != last_m.to) g2.play(last_m);
                    if (finalize_check(g2.moves)) return true;
                }
            }
            return false;
        };

        int rw = -1;
        if (victim_pt == ROOK) {
            rw = (sq_file(m.to) <= 1) ? 2 : 3;
        }
        if (try_class2a(rw, BLACK)) return true;
        if (try_class2a(rw, WHITE)) return true;
        return false;
    }

    // ------------------------------------------------------------------------
    // CLASS IIb: Sealed-wing bishop capture (`Nxc8` after Ba8-seal, `Nxf8` after Bh8-seal)
    // ------------------------------------------------------------------------
    if (ec == EX_IIb_CAP_SEALED_BISHOP) {
        int sw = (m.to == C8) ? 2 : 3;
        const auto& wg = WINGS[sw];
        GameRunner g(start_pos);
        g.play_seq(build_cr_stripper(CR_ALL, opp_from_tau));
        if (!route_knights_to_set(g, WHITE, bb_sq(C4) | bb_sq(F4))) return false;
        if (!route_knights_to_set(g, BLACK, bb_sq(C5) | bb_sq(F5))) return false;

        // 1. Kill bc8 (via Nb6xc8) or bf8 (via Ne6xf8) BEFORE the seal!
        int pre_sq = (m.to == C8) ? B6 : E6;
        int wk = std::countr_zero(g.cur.pieces(WHITE, KNIGHT));
        if (!move_knight_to(g, WHITE, wk, pre_sq)) return false;
        if (!exec_plan_preserving_opp(g, WHITE, {Move(pre_sq, m.to)})) return false;
        int pk = pick_safe_park(g.cur, WHITE, 0);
        if (!move_knight_to(g, WHITE, m.to, pk)) return false;

        // 2. Flip parity via unsealed 3-cycle `ra8-b8-c8-a8` or `rh8-g8-f8-h8`!
        std::vector<Move> rcyc = (m.to == C8)
            ? std::vector<Move>{Move(A8, B8), Move(B8, C8), Move(C8, A8)}
            : std::vector<Move>{Move(H8, G8), Move(G8, F8), Move(F8, H8)};
        if (!exec_plan_preserving_opp(g, BLACK, rcyc)) return false;

        // 3. Queen captures (Nxd8, Nxd1)
        if (ui.qB == 1) {
            int wk2 = std::countr_zero(g.cur.pieces(WHITE, KNIGHT));
            if (!move_knight_to(g, WHITE, wk2, C6)) return false;
            if (!exec_plan_preserving_opp(g, WHITE, {Move(C6, D8)})) return false;
            int pk2 = pick_safe_park(g.cur, WHITE, 0);
            if (!move_knight_to(g, WHITE, D8, pk2)) return false;
        }
        if (ui.qW == 1) {
            int bk2 = std::countr_zero(g.cur.pieces(BLACK, KNIGHT));
            if (!move_knight_to(g, BLACK, bk2, C3)) return false;
            if (!exec_plan_preserving_opp(g, BLACK, {Move(C3, D1)})) return false;
            int pk2 = pick_safe_park(g.cur, BLACK, 0);
            if (!move_knight_to(g, BLACK, D1, pk2)) return false;
        }

        // 4. Execute the seal `wg`!
        if (!exec_plan_preserving_opp(g, BLACK, {Move(wg.corner, wg.adj)})) return false;
        Color tc = (ui.p[sw] == 2) ? WHITE : BLACK;
        int t_src = std::countr_zero(g.cur.pieces(tc, KNIGHT));
        if (!move_knight_to(g, tc, t_src, wg.corner)) return false;
        uint64_t cv = g.cur.pieces(WHITE, KNIGHT) & ~bb_sq(wg.corner);
        if (!cv || !move_knight_to(g, WHITE, std::countr_zero(cv), wg.psl, bb_sq(wg.corner), bb_sq(wg.corner))) return false;
        if (!exec_plan_preserving_opp(g, BLACK, {Move(wg.ph, wg.psl)}, bb_sq(wg.corner) | bb_sq(wg.psl))) return false;
        uint64_t sealed_mask = bb_sq(wg.corner) | bb_sq(wg.adj) | bb_sq(wg.psl);

        // 5. Place push-trapped knights BEFORE edge pushes, then remaining unsealed wings, rooks, kings, and surviving knights!
        if (!place_push_trapped_knights(g, v, ui, sealed_mask)) return false;
        uint64_t clear_e = (BB_RANK_1 | BB_RANK_2 | BB_RANK_7 | BB_RANK_8 | bb_sq(A3) | bb_sq(H3) | bb_sq(A6) | bb_sq(H6)) & ~sealed_mask;
        if (!clear_knights_from(g, WHITE, clear_e, sealed_mask)) return false;
        if (!clear_knights_from(g, BLACK, clear_e, sealed_mask)) return false;
        for (int w = 0; w < 4; ++w) {
            if (w == sw) continue;
            const auto& g2 = WINGS[w];
            if (ui.p[w] == 1) {
                if (!exec_plan_preserving_opp(g, g2.own, {Move(g2.ph, g2.pp)}, sealed_mask)) return false;
            }
            int want_r = (ui.r[w] == 0) ? g2.corner : ((ui.r[w] == 1) ? g2.adj : g2.ph);
            int cur_r = (g.cur.pieces(g2.own, ROOK) & bb_sq(g2.corner)) ? g2.corner :
                        ((g.cur.pieces(g2.own, ROOK) & bb_sq(g2.adj)) ? g2.adj : g2.ph);
            if (cur_r != want_r) {
                std::vector<Move> rp;
                if (cur_r == g2.corner || want_r == g2.corner) rp.emplace_back(cur_r, want_r);
                else { rp.emplace_back(cur_r, g2.corner); rp.emplace_back(g2.corner, want_r); }
                if (!exec_plan_preserving_opp(g, g2.own, rp, sealed_mask)) return false;
            }
        }
        if (ui.qW == 1 && ui.kW == 1 && g.cur.king_square(WHITE) == E1)
            if (!exec_plan_preserving_opp(g, WHITE, {Move(E1, D1)}, sealed_mask)) return false;
        if (ui.qB == 1 && ui.kB == 1 && g.cur.king_square(BLACK) == E8)
            if (!exec_plan_preserving_opp(g, BLACK, {Move(E8, D8)}, sealed_mask)) return false;

        // Route surviving knights (1 free WN -> m.to, and 1..2 free BN)
        uint64_t want_wk = v.pieces(WHITE, KNIGHT);
        uint64_t want_bk = v.pieces(BLACK, KNIGHT);
        uint64_t f_bk = want_bk & ~sealed_mask;
        uint64_t f_wk = want_wk & ~sealed_mask;
        auto finish_2b = [&](Color c1) -> bool {
            GameRunner g2 = g;
            Color c2 = !c1;
            uint64_t d1 = (c1 == WHITE) ? want_wk : want_bk;
            uint64_t d2 = (c2 == WHITE) ? want_wk : want_bk;
            uint64_t ff1 = (c1 == WHITE) ? f_wk : f_bk;
            uint64_t ff2 = (c2 == WHITE) ? f_wk : f_bk;
            if ((g2.cur.pieces(c2, KNIGHT) & ~sealed_mask) & ff1)
                if (!clear_knights_from(g2, c2, ff1, sealed_mask)) return false;
            if ((g2.cur.pieces(c1, KNIGHT) & ~sealed_mask) != ff1) {
                if (std::popcount(ff1) == 1) {
                    if (!move_knight_to(g2, c1, std::countr_zero(g2.cur.pieces(c1, KNIGHT) & ~sealed_mask), std::countr_zero(ff1), sealed_mask, sealed_mask)) return false;
                } else if (std::popcount(ff1) == 2) {
                    if (!route_knights_to_set(g2, c1, d1, sealed_mask, sealed_mask)) return false;
                }
            }
            uint64_t keep1 = sealed_mask | d1;
            if ((g2.cur.pieces(c2, KNIGHT) & ~sealed_mask) != ff2) {
                if (std::popcount(ff2) == 1) {
                    if (!move_knight_to(g2, c2, std::countr_zero(g2.cur.pieces(c2, KNIGHT) & ~sealed_mask), std::countr_zero(ff2), keep1, keep1)) return false;
                } else if (std::popcount(ff2) == 2) {
                    if (!route_knights_to_set(g2, c2, d2, keep1, keep1)) return false;
                }
            }
            if (g2.cur.bb == v.bb && g2.cur.turn == v.turn) return finalize_check(g2.moves);
            std::vector<Move> tail;
            if (quiet_bfs_path(g2.cur, v, tail, 0, 20000)) {
                g2.play_seq(tail);
                return finalize_check(g2.moves);
            }
            return false;
        };
        if (finish_2b(BLACK)) return true;
        if (finish_2b(WHITE)) return true;
        return false;
    }

    // ------------------------------------------------------------------------
    // CLASS III: All 8 checking `N x pawn+` unlocks (`b7, c7, f7, g7`)
    // ------------------------------------------------------------------------
    if (ec == EX_III_CHECK_NXP) {
        int p7 = m.to; // B7, C7, F7, G7
        int p6 = p7 - 8;
        GameRunner g(start_pos);
        g.play_seq(build_cr_stripper(CR_ALL, opp_from_tau));
        if (!route_knights_to_set(g, WHITE, bb_sq(C4) | bb_sq(F4))) return false;
        if (!route_knights_to_set(g, BLACK, bb_sq(C5) | bb_sq(F5))) return false;

        // Step 1: Early-Pawn-Push `p7 -> p6` and capture `WN x p6`!
        if (!exec_plan_preserving_opp(g, BLACK, {Move(p7, p6)})) return false;
        int wk = std::countr_zero(g.cur.pieces(WHITE, KNIGHT));
        int pre_sq = (p6 == B6) ? D5 : ((p6 == C6) ? D4 : ((p6 == G6) ? H4 : E4));
        if (!move_knight_to(g, WHITE, wk, pre_sq)) return false;
        if (p6 == F6) {
            // Nxf6+ checks Ke8! Play Ne4xf6+ Kf7, Nf6-g4 Ke8 (returns Ke8 in 2 moves, preserving Black parity!)
            if (g.cur.turn != WHITE) {
                Move s1, s2;
                if (!find_shuttle(g.cur, BLACK, bb_sq(E8)|bb_sq(F7)|bb_sq(F6)|bb_sq(G4)|bb_sq(E4), bb_sq(E8)|bb_sq(F7)|bb_sq(F6)|bb_sq(G4)|bb_sq(E4), 0, s1, s2)) return false;
                g.play(s1);
                g.play(Move(E4, F6));
                g.play(Move(E8, F7));
                g.play(Move(F6, G4));
                g.play(Move(F7, E8));
                // Now WTM, s1 still toggled -> White makes 1 move, Black plays s2!
                int pk = pick_safe_park(g.cur, WHITE, bb_sq(s2.from)|bb_sq(s2.to));
                auto path = knight_path_bfs(g.cur, WHITE, G4, pk);
                if (path.size() < 2) return false;
                g.play(Move(path[0], path[1]));
                g.play(s2);
            } else {
                g.play(Move(E4, F6));
                g.play(Move(E8, F7));
                g.play(Move(F6, G4));
                g.play(Move(F7, E8));
            }
        } else {
            if (!exec_plan_preserving_opp(g, WHITE, {Move(pre_sq, p6)})) return false;
            int pk = pick_safe_park(g.cur, WHITE, 0);
            if (!move_knight_to(g, WHITE, p6, pk)) return false;
        }

        // Step 2: Queen captures, up to 1 seal, edge pawns, rooks, kings!
        if (ui.qB == 1) {
            int wk2 = std::countr_zero(g.cur.pieces(WHITE, KNIGHT));
            if (!move_knight_to(g, WHITE, wk2, C6)) return false;
            if (!exec_plan_preserving_opp(g, WHITE, {Move(C6, D8)})) return false;
            int pk = pick_safe_park(g.cur, WHITE, 0);
            if (!move_knight_to(g, WHITE, D8, pk)) return false;
        }
        if (ui.qW == 1) {
            int bk2 = std::countr_zero(g.cur.pieces(BLACK, KNIGHT));
            if (!move_knight_to(g, BLACK, bk2, C3)) return false;
            if (!exec_plan_preserving_opp(g, BLACK, {Move(C3, D1)})) return false;
            int pk = pick_safe_park(g.cur, BLACK, 0);
            if (!move_knight_to(g, BLACK, D1, pk)) return false;
        }
        uint64_t sealed_mask = 0;
        for (int w = 0; w < 4; ++w) {
            if (ui.p[w] < 2) continue;
            const auto& wg = WINGS[w];
            Color own = wg.own, opp = !own;
            Color tc = (ui.p[w] == 2) ? WHITE : BLACK;
            if (!clear_knights_from(g, WHITE, bb_sq(wg.adj)|bb_sq(wg.psl)|bb_sq(wg.corner), sealed_mask)) return false;
            if (!clear_knights_from(g, BLACK, bb_sq(wg.adj)|bb_sq(wg.psl)|bb_sq(wg.corner), sealed_mask)) return false;
            if (g.cur.pieces(own, ROOK) & bb_sq(wg.corner))
                if (!exec_plan_preserving_opp(g, own, {Move(wg.corner, wg.adj)}, sealed_mask)) return false;
            uint64_t ct = g.cur.pieces(tc, KNIGHT) & ~sealed_mask;
            if (!ct || !move_any_knight_to(g, tc, ct, wg.corner, sealed_mask, sealed_mask)) return false;
            uint64_t cv = g.cur.pieces(opp, KNIGHT) & ~(sealed_mask | bb_sq(wg.corner));
            if (!cv || !move_any_knight_to(g, opp, cv, wg.psl, sealed_mask | bb_sq(wg.corner), sealed_mask | bb_sq(wg.corner))) return false;
            if (!exec_plan_preserving_opp(g, own, {Move(wg.ph, wg.psl)}, sealed_mask | bb_sq(wg.corner) | bb_sq(wg.psl))) return false;
            sealed_mask |= bb_sq(wg.corner) | bb_sq(wg.adj) | bb_sq(wg.psl);
        }
        if (!place_push_trapped_knights(g, u, ui, sealed_mask)) return false;
        uint64_t clear_e = (BB_RANK_1 | BB_RANK_2 | BB_RANK_7 | BB_RANK_8 | bb_sq(A3) | bb_sq(H3) | bb_sq(A6) | bb_sq(H6)) & ~sealed_mask;
        if (!clear_knights_from(g, WHITE, clear_e, sealed_mask)) return false;
        if (!clear_knights_from(g, BLACK, clear_e, sealed_mask)) return false;
        for (int w = 0; w < 4; ++w) {
            if (ui.p[w] >= 2) continue;
            const auto& wg = WINGS[w];
            if (ui.p[w] == 1)
                if (!exec_plan_preserving_opp(g, wg.own, {Move(wg.ph, wg.pp)}, sealed_mask)) return false;
            int want_r = (ui.r[w] == 0) ? wg.corner : ((ui.r[w] == 1) ? wg.adj : wg.ph);
            int cur_r = (g.cur.pieces(wg.own, ROOK) & bb_sq(wg.corner)) ? wg.corner :
                        ((g.cur.pieces(wg.own, ROOK) & bb_sq(wg.adj)) ? wg.adj : wg.ph);
            if (cur_r != want_r) {
                std::vector<Move> rp;
                if (cur_r == wg.corner || want_r == wg.corner) rp.emplace_back(cur_r, want_r);
                else { rp.emplace_back(cur_r, wg.corner); rp.emplace_back(wg.corner, want_r); }
                if (!exec_plan_preserving_opp(g, wg.own, rp, sealed_mask)) return false;
            }
        }
        if (ui.qW == 1 && ui.kW == 1 && g.cur.king_square(WHITE) == E1)
            if (!exec_plan_preserving_opp(g, WHITE, {Move(E1, D1)}, sealed_mask)) return false;
        if (ui.qB == 1 && ui.kB == 1 && g.cur.king_square(BLACK) == E8)
            if (!exec_plan_preserving_opp(g, BLACK, {Move(E8, D8)}, sealed_mask)) return false;

        // Step 3: Route to `A \ {p7}` (check-free, WTM), then play `m` (`s_orig -> p7+`) LAST!
        Position a_minus = u;
        a_minus.remove_piece(p7);
        a_minus.turn = WHITE;
        a_minus.ep_square = NO_SQ;

        // Notice: if `m.from` was a sealed corner (Na8xc7+ / Nh8xf7+), `m.from` is ALREADY in sealed_mask!
        {
            GameRunner g_sm = g;
            if (route_knights_smart(g_sm, a_minus, sealed_mask) && g_sm.cur.is_legal(m)) {
                g_sm.play(m);
                if (finalize_check(g_sm.moves)) return true;
            }
        }
        uint64_t want_wk = a_minus.pieces(WHITE, KNIGHT);
        uint64_t want_bk = a_minus.pieces(BLACK, KNIGHT);

        auto finish_3 = [&](Color c1) -> bool {
            GameRunner g2 = g;
            Color c2 = !c1;
            uint64_t d1 = (c1 == WHITE) ? want_wk : want_bk;
            uint64_t d2 = (c2 == WHITE) ? want_wk : want_bk;
            uint64_t ff1 = d1 & ~sealed_mask, ff2 = d2 & ~sealed_mask;
            if ((g2.cur.pieces(c2, KNIGHT) & ~sealed_mask) & ff1)
                if (!clear_knights_from(g2, c2, ff1, sealed_mask)) return false;
            if ((g2.cur.pieces(c1, KNIGHT) & ~sealed_mask) != ff1) {
                if (std::popcount(ff1) == 1) {
                    if (!move_knight_to(g2, c1, std::countr_zero(g2.cur.pieces(c1, KNIGHT) & ~sealed_mask), std::countr_zero(ff1), sealed_mask, sealed_mask)) return false;
                } else if (std::popcount(ff1) == 2) {
                    if (!route_knights_to_set(g2, c1, d1, sealed_mask, sealed_mask)) return false;
                }
            }
            uint64_t keep1 = sealed_mask | d1;
            if ((g2.cur.pieces(c2, KNIGHT) & ~sealed_mask) != ff2) {
                if (std::popcount(ff2) == 1) {
                    if (!move_knight_to(g2, c2, std::countr_zero(g2.cur.pieces(c2, KNIGHT) & ~sealed_mask), std::countr_zero(ff2), keep1, keep1)) return false;
                } else if (std::popcount(ff2) == 2) {
                    if (!route_knights_to_set(g2, c2, d2, keep1, keep1)) return false;
                }
            }
            if (g2.cur.bb == a_minus.bb && g2.cur.turn == WHITE) {
                g2.play(m);
                return finalize_check(g2.moves);
            }
            std::vector<Move> tail;
            if (quiet_bfs_path(g2.cur, a_minus, tail, 0, 20000)) {
                g2.play_seq(tail);
                g2.play(m);
                return finalize_check(g2.moves);
            }
            return false;
        };
        if (finish_3(BLACK)) return true;
        if (finish_3(WHITE)) return true;
        return false;
    }

    // ------------------------------------------------------------------------
    // CLASS IV (All check-free unlocking resets — including DEAD Qd1 + c2-c3 & ALL 2-seal & GoE cases!)
    // ------------------------------------------------------------------------
    // Strategy 1 (Cleanest & Fastest — handles 95%+ of Class IV!):
    //   Assemble u^{opp} = (board(u), BTM) from `opp_from_tau` (which has exact matching Phi_0!),
    //   play 1 non-checking reversible Black move `m_B` (avoiding `m.to`), play `m` -> reaches check-free B_1,
    //   then run explicit odd cycle (or quiet_bfs_path) from B_1 to exact `v`!
    {
        Position u_opp = u;
        u_opp.turn = BLACK;
        u_opp.ep_square = NO_SQ;
        if (!u_opp.in_check(WHITE) && !u_opp.in_check(BLACK)) {
            std::vector<Move> pre_uopp;
            if (assemble_C0_state(opp_from_tau, u_opp, pre_uopp)) {
                // Find a legal non-checking reversible Black move m_B not blocking m.from/m.to
                auto bmvs = u_opp.legal_moves(false);
                // Prefer quiet moves of unsealed rooks / knights / kings
                for (Move mb : bmvs) {
                    if (u_opp.is_capture(mb) || u_opp.piece_type_at(mb.from) == PAWN) continue;
                    if (mb.to == m.to || mb.to == m.from) continue;
                    Position u1 = u_opp.make_move_unchecked(mb);
                    if (u1.in_check()) continue;
                    if (!u1.is_legal(m)) continue;
                    Position b1 = u1.make_move_unchecked(m);
                    if (b1.in_check()) continue;

                    // Try 1a: Undo mb to reach (v.bb, WTM), then run explicit odd cycle for WHITE!
                    Move mb_rev(mb.to, mb.from);
                    if (b1.is_legal(mb_rev)) {
                        Position v_opp = b1.make_move_unchecked(mb_rev);
                        if (v_opp.bb == v.bb && v_opp.turn == WHITE) {
                            auto w_cyc = build_explicit_odd_cycle(v_opp, WHITE, ec, m);
                            if (!w_cyc.empty()) {
                                GameRunner g(start_pos);
                                g.play_seq(pre_uopp);
                                g.play(mb);
                                g.play(m);
                                g.play(mb_rev);
                                if (exec_plan_preserving_opp(g, WHITE, w_cyc)) {
                                    if (finalize_check(g.moves)) return true;
                                }
                            }
                            // Also try running a Black odd cycle if Black was the breached side (e.g. White played Nxc8/Nxf8/Nxp!)
                            auto b_cyc = build_explicit_odd_cycle(v, BLACK, ec, m);
                            if (!b_cyc.empty()) {
                                GameRunner g(start_pos);
                                g.play_seq(pre_uopp);
                                g.play(mb);
                                g.play(m);
                                // Now at b1 (BTM). Try moving Black on b_cyc (or undo mb first via quiet_bfs_path)
                                g.play(mb_rev); // v_opp (WTM)
                                if (exec_plan_preserving_opp(g, BLACK, b_cyc)) {
                                    if (finalize_check(g.moves)) return true;
                                }
                            }
                        }
                    }

                    // Try 1b: Direct quiet_bfs_path from b1 to exact v!
                    std::vector<Move> tail;
                    if (quiet_bfs_path(b1, v, tail, 0, 5000)) {
                        GameRunner g(start_pos);
                        g.play_seq(pre_uopp);
                        g.play(mb);
                        g.play(m);
                        g.play_seq(tail);
                        if (finalize_check(g.moves)) return true;
                    }
                    break; // only need to test first good mb if BFS ran, or try 2-3 diverse mb
                }
            }
        }
    }

    // Strategy 2 (Deferred-Seal / Early-Unlock + Explicit Odd Cycle — handles 100% of:
    //   - 2-Black-seal + Qd8 alive (incl. DEAD Qd1 + c2-c3, M8 line 314!),
    //   - White-pawn-capture of BN2 (incl. Black-frozen B_prev!),
    //   - Black-frozen A^{opp} (all 930 GoE-type geometries, incl. BN@g1 check-trapped!),
    //   - Seal-breakers & unsealed bishop captures where A^{opp} is frozen!)
    {
        // Notice: in `v`, we want exact `v` (`stm = BLACK`) starting from `opp_from_tau`!
        // Execute the unlocking move `m` EARLY (right after queen captures, BEFORE any seals and BEFORE blocking Black!),
        // run the unlocked odd cycle (WHITE or BLACK) while ALL knights/rooks are free (so parity is ALREADY FLIPPED!),
        // then assemble ALL seals, unsealed wings, kings, and knights cleanly to `v`!
        auto try_early_unlock = [&](bool capture_victim_on_m_to, bool defer_last_black_seal) -> bool {
            GameRunner g(start_pos);
            g.play_seq(build_cr_stripper(CR_ALL, opp_from_tau));
            if (!route_knights_to_set(g, WHITE, bb_sq(C4) | bb_sq(F4))) return false;
            if (!route_knights_to_set(g, BLACK, bb_sq(C5) | bb_sq(F5))) return false;

            // Step A: Queen captures (unless m itself needs something else — no, Nxd8/Nxd1 never hurt!)
            if (ui.qB == 1) {
                int wk = std::countr_zero(g.cur.pieces(WHITE, KNIGHT));
                if (!move_knight_to(g, WHITE, wk, C6)) return false;
                if (!exec_plan_preserving_opp(g, WHITE, {Move(C6, D8)})) return false;
                int pk = pick_safe_park(g.cur, WHITE, 0);
                if (!move_knight_to(g, WHITE, D8, pk)) return false;
            }
            if (ui.qW == 1) {
                int bk = std::countr_zero(g.cur.pieces(BLACK, KNIGHT));
                if (!move_knight_to(g, BLACK, bk, C3)) return false;
                if (!exec_plan_preserving_opp(g, BLACK, {Move(C3, D1)})) return false;
                int pk = pick_safe_park(g.cur, BLACK, 0);
                if (!move_knight_to(g, BLACK, D1, pk)) return false;
            }
            // Move dead-queen kings to d8 / d1 EARLY (before Step B) so check-free captures like `Na8xc7` vs `Kd8` don't check `Ke8`!
            if (ui.qB == 1 && v.king_square(BLACK) == D8 && g.cur.king_square(BLACK) == E8) {
                if (!clear_knights_from(g, WHITE, bb_sq(D8) | knight_attacks(D8))) return false;
                if (!clear_knights_from(g, BLACK, bb_sq(D8))) return false;
                if (!exec_plan_preserving_opp(g, BLACK, {Move(E8, D8)})) return false;
            }
            if (ui.qW == 1 && v.king_square(WHITE) == D1 && g.cur.king_square(WHITE) == E1) {
                if (!clear_knights_from(g, WHITE, bb_sq(D1))) return false;
                if (!clear_knights_from(g, BLACK, bb_sq(D1) | knight_attacks(D1))) return false;
                if (!exec_plan_preserving_opp(g, WHITE, {Move(E1, D1)})) return false;
            }

            // Step B: Prepare prerequisites for move `m` (e.g., if `m` is `a3-a4`, push `a2-a3` first;
            // if `m` is a White pawn capture of BN, put BN on `m.to`; if `m` is a seal-breaker on Wa1/Wh1, execute that seal first!)
            uint64_t sealed_mask = 0;
            auto do_seal_w = [&](int w, uint64_t avoid) -> bool {
                const auto& wg = WINGS[w];
                Color own = wg.own, opp = !own;
                Color tc = (ui.p[w] == 2) ? WHITE : BLACK;
                if (!clear_knights_from(g, WHITE, (bb_sq(wg.adj)|bb_sq(wg.psl)|bb_sq(wg.corner)) & ~sealed_mask, avoid)) return false;
                if (!clear_knights_from(g, BLACK, (bb_sq(wg.adj)|bb_sq(wg.psl)|bb_sq(wg.corner)) & ~sealed_mask, avoid)) return false;
                if (g.cur.pieces(own, ROOK) & bb_sq(wg.corner))
                    if (!exec_plan_preserving_opp(g, own, {Move(wg.corner, wg.adj)}, avoid)) return false;
                uint64_t ct = g.cur.pieces(tc, KNIGHT) & ~sealed_mask;
                if (!ct || !move_any_knight_to(g, tc, ct, wg.corner, avoid, avoid)) return false;
                uint64_t cv = g.cur.pieces(opp, KNIGHT) & ~(sealed_mask | bb_sq(wg.corner));
                if (!cv || !move_any_knight_to(g, opp, cv, wg.psl, avoid | bb_sq(wg.corner), avoid | bb_sq(wg.corner))) return false;
                if (!exec_plan_preserving_opp(g, own, {Move(wg.ph, wg.psl)}, avoid | bb_sq(wg.corner) | bb_sq(wg.psl))) return false;
                sealed_mask |= bb_sq(wg.corner) | bb_sq(wg.adj) | bb_sq(wg.psl);
                return true;
            };

            int broken_wing = -1;
            bool parity_flipped_early = false;
            if (ec == EX_IV_SEAL_BREAKER) {
                for (int w = 0; w < 4; ++w) {
                    if (ui.p[w] >= 2 && (m.from == WINGS[w].psl || m.from == WINGS[w].corner ||
                                         m.to == WINGS[w].psl || m.to == WINGS[w].corner)) {
                        broken_wing = w;
                        // Special case: `g3-g4` with `BN@h2` or `b3-b4` with `BN@a2` (where `g4`/`b4` traps `BN@h2`/`a2`!):
                        // Execute `wg.ph x wg.psl` with corner EMPTY -> run rook 5-cycle EARLY -> put `BN -> wg.ph` -> THEN play `m`!
                        if ((w == 1 && m.from == G3 && m.to == G4 && (v.pieces(BLACK, KNIGHT) & bb_sq(H2))) ||
                            (w == 0 && m.from == B3 && m.to == B4 && (v.pieces(BLACK, KNIGHT) & bb_sq(A2)))) {
                            const auto& wg = WINGS[w];
                            if (!clear_knights_from(g, WHITE, bb_sq(wg.adj)|bb_sq(wg.psl)|bb_sq(wg.corner)|bb_sq(wg.ph)|bb_sq(wg.pp), sealed_mask)) return false;
                            if (!clear_knights_from(g, BLACK, bb_sq(wg.adj)|bb_sq(wg.psl)|bb_sq(wg.corner)|bb_sq(wg.ph)|bb_sq(wg.pp), sealed_mask)) return false;
                            if (!exec_plan_preserving_opp(g, WHITE, {Move(wg.corner, wg.adj)}, sealed_mask)) return false;
                            uint64_t cv = g.cur.pieces(BLACK, KNIGHT) & ~sealed_mask;
                            if (!cv || !move_any_knight_to(g, BLACK, cv, wg.psl, sealed_mask, sealed_mask)) return false;
                            if (!exec_plan_preserving_opp(g, WHITE, {Move(wg.ph, wg.psl)}, sealed_mask | bb_sq(wg.psl))) return false;
                            // Run rook 5-cycle NOW (parity flipped while h2/a2 is empty!)
                            std::vector<Move> rc5 = (w == 1)
                                ? std::vector<Move>{Move(G1,H1), Move(H1,H2), Move(H2,H3), Move(H3,H1), Move(H1,G1)}
                                : std::vector<Move>{Move(B1,A1), Move(A1,A2), Move(A2,A3), Move(A3,A1), Move(A1,B1)};
                            if (!exec_plan_preserving_opp(g, WHITE, rc5, sealed_mask)) return false;
                            parity_flipped_early = true;
                            // Now place `BN -> wg.ph` (`h2` / `a2`) BEFORE `m` (`g3-g4` / `b3-b4`) traps it!
                            uint64_t cb = g.cur.pieces(BLACK, KNIGHT) & ~sealed_mask;
                            if (!cb || !move_any_knight_to(g, BLACK, cb, wg.ph, sealed_mask, sealed_mask)) return false;
                            sealed_mask |= bb_sq(wg.ph);
                        } else {
                            if (!do_seal_w(w, sealed_mask)) return false;
                        }
                        break;
                    }
                }
            }
            bool m_already_played = false;
            if (ec == EX_IV_NONMERGE_EDGE2 || (ec == EX_IV_UNSEALED_EDGE_CAP && sq_rank(m.from) == 2)) {
                int ph = m.from - 8;
                // Place push-trapped b1/g1 knight FIRST if m.from == A3 / H3!
                int b_sq = (m.from == A3) ? B1 : G1;
                if ((v.pieces(KNIGHT) & bb_sq(b_sq)) && !(sealed_mask & bb_sq(b_sq))) {
                    Color kc = v.color_at(b_sq);
                    uint64_t ck = g.cur.pieces(kc, KNIGHT) & ~sealed_mask;
                    if (!ck || !move_any_knight_to(g, kc, ck, b_sq, sealed_mask, sealed_mask)) return false;
                    sealed_mask |= bb_sq(b_sq);
                }
                // Special case: `h3 x BN(g4)` with `BN@h2`, or `a3 x BN(b4)` with `BN@a2`!
                // Capture BN on opposite-color `g3`/`b3` (`h2xg3`, flips parity automatically!), put `BN -> h2`/`a2`, then push `g3-g4`/`b3-b4`!
                if ((m.from == H3 && m.to == G4 && (v.pieces(BLACK, KNIGHT) & bb_sq(H2))) ||
                    (m.from == A3 && m.to == B4 && (v.pieces(BLACK, KNIGHT) & bb_sq(A2)))) {
                    int psl = (m.from == H3) ? G3 : B3;
                    if (!clear_knights_from(g, WHITE, bb_sq(psl) | bb_sq(m.to) | bb_sq(ph), sealed_mask)) return false;
                    uint64_t bks = g.cur.pieces(BLACK, KNIGHT) & ~sealed_mask;
                    if (!bks || !move_any_knight_to(g, BLACK, bks, psl, sealed_mask, sealed_mask)) return false;
                    if (!exec_plan_preserving_opp(g, WHITE, {Move(ph, psl)}, sealed_mask | bb_sq(psl))) return false;
                    bks = g.cur.pieces(BLACK, KNIGHT) & ~sealed_mask;
                    if (!bks || !move_any_knight_to(g, BLACK, bks, ph, sealed_mask, sealed_mask)) return false;
                    sealed_mask |= bb_sq(ph);
                    if (!clear_knights_from(g, WHITE, bb_sq(m.to), sealed_mask)) return false;
                    if (!clear_knights_from(g, BLACK, bb_sq(m.to), sealed_mask)) return false;
                    if (!exec_plan_preserving_opp(g, WHITE, {Move(psl, m.to)}, sealed_mask)) return false;
                    parity_flipped_early = true;
                    m_already_played = true;
                } else {
                    if (!clear_knights_from(g, WHITE, bb_sq(m.from), sealed_mask)) return false;
                    if (!clear_knights_from(g, BLACK, bb_sq(m.from), sealed_mask)) return false;
                    if (!exec_plan_preserving_opp(g, WHITE, {Move(ph, m.from)}, sealed_mask)) return false;
                }
            }
            // Push `a2-a3` / `h2-h3` in Step B ONLY if needed by `b2`/`g2` odd cycle, AND place push-trapped b1/g1 FIRST!
            if (ui.p[0] == 1 && m.from == B2 && (g.cur.pieces(WHITE, PAWN) & bb_sq(A2))) {
                if ((v.pieces(KNIGHT) & bb_sq(B1)) && !(sealed_mask & bb_sq(B1))) {
                    Color kc = v.color_at(B1);
                    uint64_t ck = g.cur.pieces(kc, KNIGHT) & ~sealed_mask;
                    if (!ck || !move_any_knight_to(g, kc, ck, B1, sealed_mask, sealed_mask)) return false;
                    sealed_mask |= bb_sq(B1);
                }
                if (!clear_knights_from(g, WHITE, bb_sq(A3), sealed_mask)) return false;
                if (!clear_knights_from(g, BLACK, bb_sq(A3), sealed_mask)) return false;
                if (!exec_plan_preserving_opp(g, WHITE, {Move(A2, A3)}, sealed_mask)) return false;
            }
            if (ui.p[1] == 1 && m.from == G2 && (g.cur.pieces(WHITE, PAWN) & bb_sq(H2))) {
                if ((v.pieces(KNIGHT) & bb_sq(G1)) && !(sealed_mask & bb_sq(G1))) {
                    Color kc = v.color_at(G1);
                    uint64_t ck = g.cur.pieces(kc, KNIGHT) & ~sealed_mask;
                    if (!ck || !move_any_knight_to(g, kc, ck, G1, sealed_mask, sealed_mask)) return false;
                    sealed_mask |= bb_sq(G1);
                }
                if (!clear_knights_from(g, WHITE, bb_sq(H3), sealed_mask)) return false;
                if (!clear_knights_from(g, BLACK, bb_sq(H3), sealed_mask)) return false;
                if (!exec_plan_preserving_opp(g, WHITE, {Move(H2, H3)}, sealed_mask)) return false;
            }
            // If `m` captures a pushed Black edge pawn (`a6` or `h6`, e.g. `Ng8xh6`, `Nb8xa6`), push `a7-a6`/`h7-h6` FIRST!
            if (ui.p[2] == 1 && u.piece_type_at(m.to) == PAWN && m.to == A6 && (g.cur.pieces(BLACK, PAWN) & bb_sq(A7))) {
                if (!clear_knights_from(g, WHITE, bb_sq(A6), sealed_mask)) return false;
                if (!clear_knights_from(g, BLACK, bb_sq(A6), sealed_mask)) return false;
                if (!exec_plan_preserving_opp(g, BLACK, {Move(A7, A6)}, sealed_mask)) return false;
            }
            if (ui.p[3] == 1 && u.piece_type_at(m.to) == PAWN && m.to == H6 && (g.cur.pieces(BLACK, PAWN) & bb_sq(H7))) {
                if (!clear_knights_from(g, WHITE, bb_sq(H6), sealed_mask)) return false;
                if (!clear_knights_from(g, BLACK, bb_sq(H6), sealed_mask)) return false;
                if (!exec_plan_preserving_opp(g, BLACK, {Move(H7, H6)}, sealed_mask)) return false;
            }

            // Before executing ANY pawn move `m` onto {b3, g3, c3, f3} (push OR capture like f2xg3, e2xf3, d2xc3, c2xb3!),
            // place any knight destined for the back-rank square blocked by `m.to` (`a1` for b3, `h1` for g3, `b1` for c3, `g1` for f3)!
            if (u.piece_type_at(m.from) == PAWN && broken_wing < 0) {
                int trap_sq = NO_SQ;
                if (m.to == B3) trap_sq = A1;
                else if (m.to == G3) trap_sq = H1;
                else if (m.to == C3) trap_sq = B1;
                else if (m.to == F3) trap_sq = G1;
                if (trap_sq != NO_SQ && (v.pieces(KNIGHT) & bb_sq(trap_sq)) && !(sealed_mask & bb_sq(trap_sq))) {
                    if (trap_sq == A1 && (g.cur.pieces(WHITE, ROOK) & bb_sq(A1))) {
                        int dst_r = (v.pieces(WHITE, ROOK) & bb_sq(A2)) ? A2 : B1;
                        if (dst_r == A2 && (g.cur.pieces(WHITE, PAWN) & bb_sq(A2))) {
                            if (!clear_knights_from(g, WHITE, bb_sq(A3), sealed_mask)) return false;
                            if (!clear_knights_from(g, BLACK, bb_sq(A3), sealed_mask)) return false;
                            if (!exec_plan_preserving_opp(g, WHITE, {Move(A2, A3)}, sealed_mask)) return false;
                        }
                        if (!clear_knights_from(g, WHITE, bb_sq(dst_r), sealed_mask)) return false;
                        if (!clear_knights_from(g, BLACK, bb_sq(dst_r), sealed_mask)) return false;
                        if (!exec_plan_preserving_opp(g, WHITE, {Move(A1, dst_r)}, sealed_mask)) return false;
                    } else if (trap_sq == H1 && (g.cur.pieces(WHITE, ROOK) & bb_sq(H1))) {
                        int dst_r = (v.pieces(WHITE, ROOK) & bb_sq(H2)) ? H2 : G1;
                        if (dst_r == H2 && (g.cur.pieces(WHITE, PAWN) & bb_sq(H2))) {
                            if (!clear_knights_from(g, WHITE, bb_sq(H3), sealed_mask)) return false;
                            if (!clear_knights_from(g, BLACK, bb_sq(H3), sealed_mask)) return false;
                            if (!exec_plan_preserving_opp(g, WHITE, {Move(H2, H3)}, sealed_mask)) return false;
                        }
                        if (!clear_knights_from(g, WHITE, bb_sq(dst_r), sealed_mask)) return false;
                        if (!clear_knights_from(g, BLACK, bb_sq(dst_r), sealed_mask)) return false;
                        if (!exec_plan_preserving_opp(g, WHITE, {Move(H1, dst_r)}, sealed_mask)) return false;
                    }
                    Color kc = v.color_at(trap_sq);
                    uint64_t cand_k = g.cur.pieces(kc, KNIGHT) & ~sealed_mask;
                    if (!cand_k || !move_any_knight_to(g, kc, cand_k, trap_sq, sealed_mask, sealed_mask)) return false;
                    sealed_mask |= bb_sq(trap_sq);
                }
            }

            // Execute move `m`!
            if (m_already_played) {
                // Already executed via opposite-color pawn-capture detour (`h2xg3 -> BN@h2 -> g3-g4`)!
            } else if (u.piece_type_at(m.from) == PAWN) {
                if (capture_victim_on_m_to && u.is_capture(m)) {
                    uint64_t bks = g.cur.pieces(BLACK, KNIGHT) & ~sealed_mask;
                    if (!bks) return false;
                    if (!clear_knights_from(g, WHITE, bb_sq(m.to), sealed_mask)) return false;
                    bool checks_wk = (knight_attacks(g.cur.king_square(WHITE)) & bb_sq(m.to)) != 0;
                    if (checks_wk) {
                        // Stage BN on an interior 1-hop neighbor of `m.to` (ranks 3-5 preferred over trapped h2/g1!),
                        // align to BTM, play `BN -> m.to+`, then immediately capture with `m`!
                        uint64_t st_cands = knight_attacks(m.to) & ~g.cur.occ_all & ~sealed_mask & ~knight_attacks(g.cur.king_square(WHITE));
                        uint64_t pref_st = st_cands & (BB_RANK_4 | BB_RANK_5 | BB_RANK_3);
                        std::vector<int> st_list;
                        for (uint64_t t = pref_st; t; ) { st_list.push_back(std::countr_zero(t)); t &= t - 1; }
                        for (uint64_t t = st_cands & ~pref_st; t; ) { st_list.push_back(std::countr_zero(t)); t &= t - 1; }
                        bool staged_ok = false;
                        int st = NO_SQ;
                        for (int cand_st : st_list) {
                            GameRunner snap_s = g;
                            if (move_any_knight_to(g, BLACK, bks, cand_st, sealed_mask, sealed_mask)) {
                                st = cand_st; staged_ok = true; break;
                            }
                            g = snap_s;
                        }
                        if (!staged_ok) return false;
                        if (g.cur.turn == WHITE) {
                            Move ws1, ws2;
                            uint64_t fw = sealed_mask | bb_sq(st) | bb_sq(m.from) | bb_sq(m.to);
                            if (!find_shuttle(g.cur, WHITE, fw, fw, 0, ws1, ws2)) return false;
                            g.play(ws1);
                        }
                        if (!g.cur.is_legal(Move(st, m.to))) return false;
                        g.play(Move(st, m.to));
                        if (!g.cur.is_legal(m)) return false;
                        g.play(m);
                        if (broken_wing >= 0) sealed_mask &= ~(bb_sq(WINGS[broken_wing].corner) | bb_sq(WINGS[broken_wing].adj) | bb_sq(WINGS[broken_wing].psl));
                    } else {
                        if (!move_any_knight_to(g, BLACK, bks, m.to, sealed_mask, sealed_mask)) return false;
                        if (!exec_plan_preserving_opp(g, WHITE, {m}, sealed_mask | bb_sq(m.to))) return false;
                        if (broken_wing >= 0) sealed_mask &= ~(bb_sq(WINGS[broken_wing].corner) | bb_sq(WINGS[broken_wing].adj) | bb_sq(WINGS[broken_wing].psl));
                    }
                } else {
                    if (!u.is_capture(m)) {
                        if (!clear_knights_from(g, WHITE, bb_sq(m.to), sealed_mask)) return false;
                        if (!clear_knights_from(g, BLACK, bb_sq(m.to), sealed_mask)) return false;
                    }
                    if (!exec_plan_preserving_opp(g, WHITE, {m}, sealed_mask | bb_sq(m.to))) return false;
                    if (broken_wing >= 0) sealed_mask &= ~(bb_sq(WINGS[broken_wing].corner) | bb_sq(WINGS[broken_wing].adj) | bb_sq(WINGS[broken_wing].psl));
                }
            } else if (u.piece_type_at(m.from) == KNIGHT) {
                // Capture of Black bishop or pawn (or sealed pawn/knight)
                if (broken_wing >= 0 && m.from == WINGS[broken_wing].corner) {
                    if (!exec_plan_preserving_opp(g, WHITE, {m}, sealed_mask)) return false;
                    sealed_mask &= ~(bb_sq(WINGS[broken_wing].corner) | bb_sq(WINGS[broken_wing].adj) | bb_sq(WINGS[broken_wing].psl));
                } else {
                    // Pick ANY reachable empty non-checking knight neighbor of `m.to` (prefer interior ranks 3-5 over trapped g8/b8!)
                    uint64_t nbrs = knight_attacks(m.to) & ~g.cur.occ_all & ~knight_attacks(g.cur.king_square(BLACK));
                    std::vector<int> src_cands;
                    for (uint64_t t = nbrs; t; ) {
                        int s = std::countr_zero(t); t &= t - 1;
                        if (sq_rank(s) >= 2 && sq_rank(s) <= 5) src_cands.push_back(s);
                    }
                    for (uint64_t t = nbrs; t; ) {
                        int s = std::countr_zero(t); t &= t - 1;
                        if (sq_rank(s) < 2 || sq_rank(s) > 5) src_cands.push_back(s);
                    }
                    if (src_cands.empty()) return false;
                    bool cap_ok = false;
                    uint64_t wks = g.cur.pieces(WHITE, KNIGHT) & ~sealed_mask;
                    for (int sn : src_cands) {
                        GameRunner snap_c = g;
                        if (wks && move_any_knight_to(g, WHITE, wks, sn, sealed_mask, sealed_mask) &&
                            exec_plan_preserving_opp(g, WHITE, {Move(sn, m.to)}, sealed_mask)) {
                            cap_ok = true;
                            break;
                        }
                        g = snap_c;
                    }
                    if (!cap_ok) return false;
                    if (broken_wing >= 0) sealed_mask &= ~(bb_sq(WINGS[broken_wing].corner) | bb_sq(WINGS[broken_wing].adj) | bb_sq(WINGS[broken_wing].psl));
                }
            } else if (u.piece_type_at(m.from) == ROOK) {
                // Rb1xa1 / Rg1xh1 seal-breaker!
                if (!exec_plan_preserving_opp(g, WHITE, {m}, sealed_mask)) return false;
                if (broken_wing >= 0) sealed_mask &= ~(bb_sq(WINGS[broken_wing].corner) | bb_sq(WINGS[broken_wing].adj) | bb_sq(WINGS[broken_wing].psl));
            }

            // If a seal was just broken and a knight still sits on a1/h1/a8/h8, jump it out so the rook can cycle!
            if (broken_wing >= 0) {
                int csq = WINGS[broken_wing].corner;
                if (g.cur.pieces(KNIGHT) & bb_sq(csq)) {
                    Color kc = g.cur.color_at(csq);
                    int pk = pick_safe_park(g.cur, kc, sealed_mask);
                    if (pk != NO_SQ) move_knight_to(g, kc, csq, pk, sealed_mask, sealed_mask);
                }
            }
            // Clear any knight sitting on White's rank 1-3, Black's rank 6-8, OR core King-cycle squares
            // Choose exact 5-7 square King-cycle core for f2-f3 (needs d3/d4) vs f2xe3 (needs f3/g3) vs f2xg3 (needs e3/f3)!
            const uint64_t W_KCYC_CORE = (sq_file(m.from) == 5 && m.to == E3)
                ? (bb_sq(D1)|bb_sq(E1)|bb_sq(F2)|bb_sq(F3)|bb_sq(G3))
                : ((sq_file(m.from) == 5 && m.to == G3)
                    ? (bb_sq(D1)|bb_sq(E1)|bb_sq(F2)|bb_sq(E3)|bb_sq(F3))
                    : (bb_sq(D1)|bb_sq(E1)|bb_sq(C2)|bb_sq(F2)|bb_sq(D3)|bb_sq(E3)|bb_sq(D4)));
            const uint64_t B_KCYC_CORE = (sq_file(m.from) == 5 && m.to == E3)
                ? (bb_sq(D8)|bb_sq(E8)|bb_sq(F7)|bb_sq(F6)|bb_sq(G6))
                : ((sq_file(m.from) == 5 && m.to == G3)
                    ? (bb_sq(D8)|bb_sq(E8)|bb_sq(F7)|bb_sq(E6)|bb_sq(F6))
                    : (bb_sq(D8)|bb_sq(E8)|bb_sq(C7)|bb_sq(F7)|bb_sq(D6)|bb_sq(E6)|bb_sq(D5)));
            uint64_t cyc_clear = (BB_RANK_1 | BB_RANK_2 | BB_RANK_3 | BB_RANK_6 | BB_RANK_7 | BB_RANK_8 |
                                  bb_sq(C4) | bb_sq(D4) | bb_sq(E4) | bb_sq(C5) | bb_sq(D5) | bb_sq(E5)) & ~sealed_mask;
            if (!parity_flipped_early) {
                clear_knights_from(g, WHITE, cyc_clear, sealed_mask);
                clear_knights_from(g, BLACK, cyc_clear, sealed_mask);
                clear_knight_attacks_on(g, BLACK, W_KCYC_CORE, sealed_mask);
                clear_knight_attacks_on(g, WHITE, B_KCYC_CORE, sealed_mask);

                // Step C: RUN THE EXPLICIT ODD CYCLE NOW (flipping global parity!!)!
                auto try_step_c = [&]() -> bool {
                    auto w_cyc = build_explicit_odd_cycle(g.cur, WHITE, ec, m);
                    if (w_cyc.empty()) w_cyc = find_any_slider_3cycle(g.cur, WHITE, 0);
                    if (!w_cyc.empty()) return exec_plan_preserving_opp(g, WHITE, w_cyc, sealed_mask);
                    auto b_cyc = build_explicit_odd_cycle(g.cur, BLACK, ec, m);
                    if (b_cyc.empty()) b_cyc = find_any_slider_3cycle(g.cur, BLACK, 0);
                    if (!b_cyc.empty()) return exec_plan_preserving_opp(g, BLACK, b_cyc, sealed_mask);
                    return false;
                };
                if (!try_step_c()) {
                    // Clear rank-4/5 wing squares `{a4,b4,g4,h4,a5,b5,g5,h5}` (for `Bf1-e2-f3-g4-e2-f1`, `Bc1-d2-c3-b4-d2-c1`, etc.) and retry!
                    uint64_t wing45 = (bb_sq(A4)|bb_sq(B4)|bb_sq(G4)|bb_sq(H4)|bb_sq(A5)|bb_sq(B5)|bb_sq(G5)|bb_sq(H5)) & ~sealed_mask;
                    clear_knights_from(g, WHITE, wing45, sealed_mask);
                    clear_knights_from(g, BLACK, wing45, sealed_mask);
                    if (!try_step_c()) return false;
                }
            }

            // Step D: PARITY IS NOW FLIPPED! Reassemble ALL remaining seals, pawns, rooks, kings, and knights to exact `v`!
            std::vector<int> rem_seals;
            for (int w = 0; w < 4; ++w) {
                if (w == broken_wing) continue;
                if (ui.p[w] >= 2) rem_seals.push_back(w);
            }
            // If defer_last_black_seal and a Black seal is in rem_seals, put a Black seal LAST!
            int deferred_b_seal = -1;
            if (defer_last_black_seal) {
                for (auto it = rem_seals.begin(); it != rem_seals.end(); ++it) {
                    if (WINGS[*it].own == BLACK) { deferred_b_seal = *it; rem_seals.erase(it); break; }
                }
            }
            for (int sw : rem_seals) {
                if (!do_seal_w(sw, sealed_mask)) return false;
            }

            // Place remaining unsealed edge pawns (`a7-a6`, `h7-h6`, etc.) JUST-IN-TIME:
            // push wings WITHOUT a push-trapped knight first so rooks stay free as shuttles,
            // then use `place_adj_knight_and_push_edge` for wings WITH a push-trapped knight!
            {
                std::vector<int> w_ord = {0, 1, 2, 3};
                std::sort(w_ord.begin(), w_ord.end(), [&](int a, int b) {
                    bool ta = (ui.p[a] == 1 && (v.pieces(KNIGHT) & bb_sq(WINGS[a].adj)));
                    bool tb = (ui.p[b] == 1 && (v.pieces(KNIGHT) & bb_sq(WINGS[b].adj)));
                    return ta < tb;
                });
                for (int w : w_ord) {
                    if (w == broken_wing) continue;
                    if (ui.p[w] != 1) continue;
                    if (deferred_b_seal >= 0 && (v.pieces(KNIGHT) & bb_sq(WINGS[w].adj))) {
                        // With deferred Black seal, still push wing if it has no trapped knight, else skip trap check
                        if (!clear_knights_from(g, WHITE, bb_sq(WINGS[w].pp) & ~sealed_mask, sealed_mask)) return false;
                        if (!clear_knights_from(g, BLACK, bb_sq(WINGS[w].pp) & ~sealed_mask, sealed_mask)) return false;
                        if (!exec_plan_preserving_opp(g, WINGS[w].own, {Move(WINGS[w].ph, WINGS[w].pp)}, sealed_mask)) return false;
                    } else {
                        if (!place_adj_knight_and_push_edge(g, w, v, sealed_mask)) return false;
                    }
                }
            }
            // Place rooks on their exact `v` squares
            for (int w = 0; w < 4; ++w) {
                if (ui.p[w] >= 2 && w != broken_wing) continue;
                const auto& wg = WINGS[w];
                uint64_t v_rk = v.pieces(wg.own, ROOK);
                uint64_t c_rk = g.cur.pieces(wg.own, ROOK);
                uint64_t wing_sqs = bb_sq(wg.corner) | bb_sq(wg.adj) | bb_sq(wg.ph);
                uint64_t vr_w = v_rk & wing_sqs, cr_w = c_rk & wing_sqs;
                if (std::popcount(vr_w) == 1 && std::popcount(cr_w) == 1 && vr_w != cr_w) {
                    int cs = std::countr_zero(cr_w), vs = std::countr_zero(vr_w);
                    if (!clear_knights_from(g, WHITE, (bb_sq(vs)|bb_sq(wg.corner)) & ~sealed_mask, sealed_mask)) return false;
                    if (!clear_knights_from(g, BLACK, (bb_sq(vs)|bb_sq(wg.corner)) & ~sealed_mask, sealed_mask)) return false;
                    std::vector<Move> rp;
                    if (cs == wg.corner || vs == wg.corner) rp.emplace_back(cs, vs);
                    else { rp.emplace_back(cs, wg.corner); rp.emplace_back(wg.corner, vs); }
                    if (!exec_plan_preserving_opp(g, wg.own, rp, sealed_mask)) return false;
                }
            }
            if (ui.qW == 1 && v.king_square(WHITE) == D1 && g.cur.king_square(WHITE) == E1) {
                if (!clear_knights_from(g, WHITE, bb_sq(D1) & ~sealed_mask, sealed_mask)) return false;
                if (!clear_knights_from(g, BLACK, bb_sq(D1) & ~sealed_mask, sealed_mask)) return false;
                if (!exec_plan_preserving_opp(g, WHITE, {Move(E1, D1)}, sealed_mask)) return false;
            }
            if (ui.qB == 1 && v.king_square(BLACK) == D8 && g.cur.king_square(BLACK) == E8) {
                if (!clear_knights_from(g, WHITE, bb_sq(D8) & ~sealed_mask, sealed_mask)) return false;
                if (!clear_knights_from(g, BLACK, bb_sq(D8) & ~sealed_mask, sealed_mask)) return false;
                if (!exec_plan_preserving_opp(g, BLACK, {Move(E8, D8)}, sealed_mask)) return false;
            }

            if (deferred_b_seal >= 0) {
                // Deferred-seal finish (M8 Lemma 5.2 Subcase (a) + our DEAD Qd1 fix!):
                // Park 1 White piece 1 move off its `v`-square (e.g., `Ra1<->b1`, `Rh1<->g1`, `Ke1<->d1`, `Bc1-b2`, `Bf1-e2`, `Qd1-c2`, or `WN` 1 hop away!),
                // set up the deferred Black seal (`wg.adj` rook, trapped knight on `wg.corner`, victim `WN` on `wg.psl`) with BTM,
                // play Black's sealing capture (WTM!), and play White's 1-move return onto exact `v`!
                const auto& wg = WINGS[deferred_b_seal];
                Color tc = (ui.p[deferred_b_seal] == 2) ? WHITE : BLACK;
                // Find a 1-move White parking move `w_park` -> `w_ret` on `v`!
                Move w_park, w_ret;
                bool found_wp = false;
                {
                    Position vt = v;
                    vt.turn = WHITE;
                    vt.ep_square = NO_SQ;
                    for (Move cand : vt.legal_moves(false)) {
                        if (vt.is_capture(cand) || vt.piece_type_at(cand.from) == PAWN) continue;
                        if (cand.from == wg.corner || cand.to == wg.corner || cand.to == wg.psl || cand.to == wg.ph || cand.to == wg.adj) continue;
                        Position vt2 = vt.make_move_unchecked(cand);
                        if (vt2.in_check()) continue;
                        vt2.turn = WHITE;
                        Move rev(cand.to, cand.from);
                        if (vt2.is_legal(rev)) {
                            w_park = cand;
                            w_ret = rev;
                            found_wp = true;
                            break;
                        }
                    }
                }
                if (!found_wp) return false;

                // First execute the deferred seal prerequisites without starving Black shuttles!
                // Key 4-ply finale (for tc == BLACK, e.g. 2-Black-seal Q+C+C!):
                //   Park `w_park` (White 1 move off v), move `wg.rook -> wg.adj`, route `BN` to `wg.psl` (1 hop from corner!),
                //   route `WN` to a clean 1-hop staging square `wn_stage` adjacent to `wg.psl` (e.g. e5 for g6, d5 for b6)!
                //   Then execute the zero-shuttle 4-ply lock:
                //     1... BN: wg.psl -> wg.corner (WTM)
                //     2.   WN: wn_stage -> wg.psl  (BTM)
                //     3... wg.ph x wg.psl          (WTM)
                //     4.   w_ret                   (BTM == exact v!)
                if (!clear_knights_from(g, WHITE, (bb_sq(wg.adj)|bb_sq(wg.psl)|bb_sq(wg.corner)) & ~sealed_mask, sealed_mask)) return false;
                if (!clear_knights_from(g, BLACK, (bb_sq(wg.adj)|bb_sq(wg.psl)|bb_sq(wg.corner)) & ~sealed_mask, sealed_mask)) return false;
                if (g.cur.pieces(BLACK, ROOK) & bb_sq(wg.corner))
                    if (!exec_plan_preserving_opp(g, BLACK, {Move(wg.corner, wg.adj)}, sealed_mask)) return false;

                if (tc == BLACK) {
                    // Pick staging square 1 knight hop from wg.psl (not checking BK, not wg.corner, not w_park sqs)
                    uint64_t f_p = sealed_mask | bb_sq(w_park.from) | bb_sq(w_park.to) | bb_sq(wg.adj) | bb_sq(wg.corner);
                    int wn_stage = NO_SQ;
                    uint64_t st_cands = knight_attacks(wg.psl) & ~f_p & ~g.cur.occ_all & ~knight_attacks(g.cur.king_square(BLACK));
                    if (st_cands) wn_stage = std::countr_zero(st_cands);
                    if (wn_stage == NO_SQ) return false;

                    // Park White's 1-move return piece FIRST (while both knights are still free on the arena!)
                    if (!exec_plan_preserving_opp(g, WHITE, {w_park}, sealed_mask | bb_sq(wg.adj))) return false;
                    // Route WN (victim) to `wn_stage` (1 hop from wg.psl)
                    uint64_t cv = g.cur.pieces(WHITE, KNIGHT) & ~f_p;
                    if (!cv || !move_knight_to(g, WHITE, std::countr_zero(cv), wn_stage, f_p, f_p)) return false;
                    // Route BN (trapped) to `wg.psl` (1 hop from wg.corner), preserving WN@wn_stage and w_park!
                    uint64_t ct = g.cur.pieces(BLACK, KNIGHT) & ~f_p;
                    if (!ct || !move_knight_to(g, BLACK, std::countr_zero(ct), wg.psl, f_p | bb_sq(wn_stage), f_p | bb_sq(wn_stage))) return false;
                    // Now if there are any remaining free knights (1-seal case), route them before the 4-ply finale!
                    // For 2-seal (0 remaining free knights), g.cur.turn MUST be BLACK right now!
                    if (g.cur.turn != BLACK) return false;
                    g.play(Move(wg.psl, wg.corner));   // 1... BN -> corner (WTM)
                    g.play(Move(wn_stage, wg.psl));    // 2.   WN -> psl    (BTM)
                    g.play(Move(wg.ph, wg.psl));       // 3... Black seal   (WTM)
                    g.play(w_ret);                     // 4.   w_ret        (BTM == exact v!)
                    return finalize_check(g.moves);
                } else {
                    // tc == WHITE (only happens in 1-seal or cross-seal where Black still has a free knight or unsealed rook!)
                    uint64_t f_p = sealed_mask | bb_sq(w_park.from) | bb_sq(w_park.to) | bb_sq(wg.adj);
                    if (!exec_plan_preserving_opp(g, WHITE, {w_park}, sealed_mask | bb_sq(wg.adj))) return false;
                    uint64_t ct = g.cur.pieces(WHITE, KNIGHT) & ~f_p;
                    if (!ct || !move_knight_to(g, WHITE, std::countr_zero(ct), wg.corner, f_p, f_p)) return false;
                    uint64_t cv = g.cur.pieces(WHITE, KNIGHT) & ~(f_p | bb_sq(wg.corner));
                    if (!cv || !move_knight_to(g, WHITE, std::countr_zero(cv), wg.psl, f_p | bb_sq(wg.corner), f_p | bb_sq(wg.corner))) return false;
                    if (g.cur.turn != BLACK) return false;
                    g.play(Move(wg.ph, wg.psl));
                    g.play(w_ret);
                    return finalize_check(g.moves);
                }
            }

            // Route remaining free knights to `v`!
            uint64_t want_wk = v.pieces(WHITE, KNIGHT);
            uint64_t want_bk = v.pieces(BLACK, KNIGHT);
            {
                GameRunner g_ord = g;
                if (route_knights_smart(g_ord, v, sealed_mask)) {
                    if (finalize_check(g_ord.moves)) return true;
                }
            }
            auto finish_iv = [&](Color c1) -> bool {
                GameRunner g2 = g;
                Color c2 = !c1;
                uint64_t d1 = (c1 == WHITE) ? want_wk : want_bk;
                uint64_t d2 = (c2 == WHITE) ? want_wk : want_bk;
                uint64_t f1 = d1 & ~sealed_mask, f2 = d2 & ~sealed_mask;
                if ((g2.cur.pieces(c2, KNIGHT) & ~sealed_mask) & f1)
                    if (!clear_knights_from(g2, c2, f1, sealed_mask)) return false;
                if ((g2.cur.pieces(c1, KNIGHT) & ~sealed_mask) != f1) {
                    if (std::popcount(f1) == 1) {
                        if (!move_knight_to(g2, c1, std::countr_zero(g2.cur.pieces(c1, KNIGHT) & ~sealed_mask), std::countr_zero(f1), sealed_mask, sealed_mask)) return false;
                    } else if (std::popcount(f1) == 2) {
                        if (!route_knights_to_set(g2, c1, d1, sealed_mask, sealed_mask)) return false;
                    }
                }
                uint64_t keep1 = sealed_mask | d1;
                if ((g2.cur.pieces(c2, KNIGHT) & ~sealed_mask) != f2) {
                    if (std::popcount(f2) == 1) {
                        if (!move_knight_to(g2, c2, std::countr_zero(g2.cur.pieces(c2, KNIGHT) & ~sealed_mask), std::countr_zero(f2), keep1, keep1)) return false;
                    } else if (std::popcount(f2) == 2) {
                        if (!route_knights_to_set(g2, c2, d2, keep1, keep1)) return false;
                    }
                }
                if (g2.cur.bb == v.bb && g2.cur.turn == v.turn) return finalize_check(g2.moves);
                std::vector<Move> tail;
                if (quiet_bfs_path(g2.cur, v, tail, 0, 5000)) {
                    g2.play_seq(tail);
                    return finalize_check(g2.moves);
                }
                return false;
            };
            if (finish_iv(BLACK)) return true;
            if (finish_iv(WHITE)) return true;
            return false;
        };

        if (ui.cB == 2 || ui.cB == 1) {
            if (try_early_unlock(true, true)) return true;
        }
        if (try_early_unlock(true, false)) return true;
        if (try_early_unlock(false, false)) return true;
    }

    return false;
}

// ============================================================================
// 10. Universal Game-Splicing Dual-Starter Pairer for ANY Reachable cr = 0 Game!
//     Given a verified legal game `G_W: s_0 -> target` with `cr(target) == 0`
//     and `!in_C0_W1(target)` (possibly WITH castling, checks, effective EP,
//     promotions, underpromotions, n = 2..32, p = 0..16!),
//     constructs a verified legal game `G_B: tau(s_0) -> target` matching exact `target.state_key()`!
// ============================================================================

inline bool pair_from_s0_game(const std::vector<Move>& game_W, std::vector<Move>& out_game_B,
                              std::string* out_method = nullptr) {
    // Replay game_W to get trajectory and target
    std::vector<Position> traj_W;
    traj_W.reserve(game_W.size() + 1);
    traj_W.push_back(Position::startpos());
    for (Move m : game_W) {
        assert(traj_W.back().is_legal(m));
        traj_W.push_back(traj_W.back().make_move_unchecked(m));
    }
    const Position& target = traj_W.back();
    assert(target.clean_castling_rights() == CR_NONE);
    assert(!in_C0_W1_body(target, nullptr, true));

    // Check castling usage in game_W
    uint8_t cr_used = CR_NONE;
    for (size_t i = 0; i < game_W.size(); ++i) {
        if (traj_W[i].is_castling(game_W[i])) {
            Move cm = game_W[i];
            if (cm.from == E1 && cm.to == G1) cr_used |= CR_WK;
            else if (cm.from == E1 && cm.to == C1) cr_used |= CR_WQ;
            else if (cm.from == E8 && cm.to == G8) cr_used |= CR_BK;
            else if (cm.from == E8 && cm.to == C8) cr_used |= CR_BQ;
        }
    }

    // ------------------------------------------------------------------------
    // CASE A: ZERO castling moves in game_W!
    // Prepend S_16 -> find exact first exit (A in C_0^{W1}, u -> B not in C_0^{W1})!
    // Pair (A, u) -> B from tau(s_0) at Depth 0, then append suffix verbatim!
    // ------------------------------------------------------------------------
    if (cr_used == CR_NONE) {
        auto s16 = build_cr_stripper(CR_ALL, false);
        Position p = Position::startpos();
        for (Move mv : s16) p = p.make_move_unchecked(mv);
        assert(in_C0_W1_body(p, nullptr, true));

        for (size_t i = 0; i < game_W.size(); ++i) {
            Move u = game_W[i];
            Position nxt = p.make_move_unchecked(u);
            if (!in_C0_W1_body(nxt, nullptr, true)) {
                // Found exact first exit (p -> nxt) with cr = 0!
                std::vector<Move> b_prefix;
                if (pair_C0_exit_opposite_starter(p, u, nxt, true, b_prefix)) {
                    for (size_t j = i + 1; j < game_W.size(); ++j) b_prefix.push_back(game_W[j]);
                    if (verify_dual_games(game_W, b_prefix, target)) {
                        out_game_B = std::move(b_prefix);
                        if (out_method) *out_method = std::string("CASE_A:") + C0_EXIT_NAMES[classify_C0_exit(p, u, nxt)];
                        return true;
                    }
                }
                break;
            }
            p = nxt;
        }
    }

    // ------------------------------------------------------------------------
    // CASE B: game_W executes 1 or 2 castling moves!
    // Strip unused bits via `strip_b = build_cr_stripper(CR_ALL & ~cr_used, true)`
    // from `tau(s_0)` (landing cleanly at `(startpos.bb, BTM, cr_used)`!), AND skip
    // any leading `startpos -> startpos` cr-stripping prefix in `game_W`!
    // ------------------------------------------------------------------------
    {
        uint8_t strip_mask = uint8_t(CR_ALL & ~cr_used);
        auto strip_b = build_cr_stripper(strip_mask, true);
        Position p0_b = Position::startpos().mirror();
        for (Move mv : strip_b) p0_b = p0_b.make_move_unchecked(mv);
        assert(p0_b.bb == Position::startpos().bb && p0_b.turn == BLACK &&
               p0_b.clean_castling_rights() == cr_used);

        // Skip any leading cr-stripper prefix in `game_W` that returns to `startpos.bb` with WTM!
        size_t s_skip = 0;
        for (size_t i = 0; i < traj_W.size(); ++i) {
            if (traj_W[i].bb == Position::startpos().bb && traj_W[i].turn == WHITE &&
                (traj_W[i].clean_castling_rights() & cr_used) == cr_used) {
                s_skip = i;
            }
        }
        std::vector<Move> gcore(game_W.begin() + (ptrdiff_t)s_skip, game_W.end());
        size_t L = gcore.size();
        // Build reference trajectory `tr` starting from `(startpos.bb, WTM, cr_used)`!
        std::vector<Position> tr;
        tr.reserve(L + 1);
        Position p0_w = Position::startpos();
        p0_w.castling = cr_used;
        tr.push_back(p0_w);
        for (Move mv : gcore) {
            assert(tr.back().is_legal(mv));
            tr.push_back(tr.back().make_move_unchecked(mv));
        }
        assert(tr.back().state_key() == target.state_key());

        std::vector<uint8_t> cr_need(L + 1, CR_NONE);
        for (int i = (int)L - 1; i >= 0; --i) {
            uint8_t bit = CR_NONE;
            if (tr[i].is_castling(gcore[i])) {
                Move cm = gcore[i];
                if (cm.from == E1 && cm.to == G1) bit = CR_WK;
                else if (cm.from == E1 && cm.to == C1) bit = CR_WQ;
                else if (cm.from == E8 && cm.to == G8) bit = CR_BK;
                else if (cm.from == E8 && cm.to == C8) bit = CR_BQ;
            }
            cr_need[i] = uint8_t(cr_need[i + 1] | bit);
        }

        // Helper: run Castling Corridor 5-Cycle from `p_opp` (`!goal.turn`) -> `goal`,
        // including stepping away 1 opponent piece blocking the corridor (fixes Castle-C6 BN@f2 -> h1!)!
        auto try_corridor_5cycle = [&](const Position& p_opp, Color cc, Move cm, uint8_t keep_cr,
                                       const Position& goal, std::vector<Move>& out_cyc) -> bool {
            std::vector<Move> c5;
            uint64_t cor_sqs = 0;
            if (cm.from == E1 && cm.to == G1) {
                c5 = {Move(G1,H1), Move(F1,E1), Move(E1,G1), Move(G1,F1), Move(H1,G1)};
                cor_sqs = bb_sq(E1)|bb_sq(F1)|bb_sq(G1)|bb_sq(H1);
            } else if (cm.from == E1 && cm.to == C1) {
                c5 = {Move(C1,B1), Move(D1,C1), Move(C1,E1), Move(E1,D1), Move(B1,C1)};
                cor_sqs = bb_sq(B1)|bb_sq(C1)|bb_sq(D1)|bb_sq(E1);
            } else if (cm.from == E8 && cm.to == G8) {
                c5 = {Move(G8,H8), Move(F8,E8), Move(E8,G8), Move(G8,F8), Move(H8,G8)};
                cor_sqs = bb_sq(E8)|bb_sq(F8)|bb_sq(G8)|bb_sq(H8);
            } else if (cm.from == E8 && cm.to == C8) {
                c5 = {Move(C8,B8), Move(D8,C8), Move(C8,E8), Move(E8,D8), Move(B8,C8)};
                cor_sqs = bb_sq(B8)|bb_sq(C8)|bb_sq(D8)|bb_sq(E8);
            } else return false;

            {
                GameRunner gr(p_opp);
                if (exec_plan_preserving_opp(gr, cc, c5, 0, keep_cr) &&
                    gr.cur.bb == goal.bb && gr.cur.turn == goal.turn) {
                    out_cyc = std::move(gr.moves);
                    return true;
                }
            }
            // Fallback: temporarily step 1 opponent piece off a corridor-attacking square (e.g. BN@f2 attacking h1!),
            // run c5, and restore both the shuttle (if needed) and the stepped piece!
            Color opp = !cc;
            if (p_opp.turn == cc) {
                // Play a cc shuttle `w1`, then opp unblocks `b1`, run `c5`, opp restores `b2`, cc restores `w2`!
                for (Move w1 : p_opp.legal_moves(false)) {
                    if (p_opp.is_capture(w1) || p_opp.is_castling(w1) || p_opp.piece_type_at(w1.from) == PAWN) continue;
                    if ((bb_sq(w1.from) | bb_sq(w1.to)) & cor_sqs) continue;
                    Position p1 = p_opp.make_move_unchecked(w1);
                    if (p1.in_check() || (p1.clean_castling_rights() & keep_cr) != keep_cr) continue;
                    Move w2(w1.to, w1.from);
                    for (Move b1 : p1.legal_moves(false)) {
                        if (p1.is_capture(b1) || p1.is_castling(b1) || p1.piece_type_at(b1.from) == PAWN) continue;
                        if ((bb_sq(b1.from) | bb_sq(b1.to)) & (bb_sq(w1.from) | bb_sq(w1.to) | cor_sqs)) continue;
                        Position p2 = p1.make_move_unchecked(b1);
                        if (p2.in_check() || (p2.clean_castling_rights() & keep_cr) != keep_cr) continue;
                        Move b2(b1.to, b1.from);
                        GameRunner gr(p2);
                        uint64_t f_mask = bb_sq(w1.from) | bb_sq(w1.to) | bb_sq(b1.from) | bb_sq(b1.to);
                        if (exec_plan_preserving_opp(gr, cc, c5, f_mask, keep_cr) &&
                            gr.cur.turn == opp && gr.cur.is_legal(b2)) {
                            gr.play(b2);
                            if (gr.cur.turn == cc && gr.cur.is_legal(w2)) {
                                gr.play(w2);
                                if (gr.cur.bb == goal.bb && gr.cur.turn == goal.turn) {
                                    out_cyc.clear();
                                    out_cyc.push_back(w1);
                                    out_cyc.push_back(b1);
                                    out_cyc.insert(out_cyc.end(), gr.moves.begin(), gr.moves.end());
                                    return true;
                                }
                            }
                        }
                    }
                    break; // 1 clean shuttle of cc suffices
                }
            } else {
                // p_opp.turn == opp: opp unblocks `b1`, run `c5`, opp restores `b2`!
                for (Move b1 : p_opp.legal_moves(false)) {
                    if (p_opp.is_capture(b1) || p_opp.is_castling(b1) || p_opp.piece_type_at(b1.from) == PAWN) continue;
                    if ((bb_sq(b1.from) | bb_sq(b1.to)) & cor_sqs) continue;
                    Position p1 = p_opp.make_move_unchecked(b1);
                    if (p1.in_check() || (p1.clean_castling_rights() & keep_cr) != keep_cr) continue;
                    Move b2(b1.to, b1.from);
                    GameRunner gr(p1);
                    uint64_t f_mask = bb_sq(b1.from) | bb_sq(b1.to);
                    if (exec_plan_preserving_opp(gr, cc, c5, f_mask, keep_cr) &&
                        gr.cur.turn == opp && gr.cur.is_legal(b2)) {
                        gr.play(b2);
                        if (gr.cur.bb == goal.bb && gr.cur.turn == goal.turn) {
                            out_cyc.clear();
                            out_cyc.push_back(b1);
                            out_cyc.insert(out_cyc.end(), gr.moves.begin(), gr.moves.end());
                            return true;
                        }
                    }
                }
            }
            return false;
        };

        // Splicer B1 (Double-Push Split right on `gcore` starting cleanly after `strip_b`!):
        for (size_t i = 0; i < L; ++i) {
            Move mv = gcore[i];
            if (tr[i].piece_type_at(mv.from) != PAWN || std::abs(sq_rank(mv.to) - sq_rank(mv.from)) != 2) continue;
            if (tr[i + 1].effective_ep_square() != NO_SQ) continue;
            int mid = (mv.from + mv.to) / 2;
            if (tr[i].turn == WHITE) {
                for (Move mb : {Move(B8, C6), Move(B8, A6), Move(G8, F6), Move(G8, H6)}) {
                    Position p = p0_b;
                    std::vector<Move> seq = strip_b;
                    auto tp = [&](Move x) { if (!p.is_legal(x)) return false; p = p.make_move_unchecked(x); seq.push_back(x); return true; };
                    bool ok = tp(mb);
                    for (size_t j = 0; ok && j < i; ++j) ok = tp(gcore[j]);
                    if (ok) ok = tp(Move(mv.from, mid));
                    if (ok) ok = tp(Move(mb.to, mb.from));
                    if (ok) ok = tp(Move(mid, mv.to));
                    if (ok && p.bb == tr[i + 1].bb && p.turn == tr[i + 1].turn &&
                        (p.clean_castling_rights() & cr_need[i + 1]) == cr_need[i + 1] &&
                        p.effective_ep_square() == tr[i + 1].effective_ep_square()) {
                        for (size_t j = i + 1; j < L; ++j) if (!tp(gcore[j])) { ok = false; break; }
                        if (ok && verify_dual_games(game_W, seq, target)) {
                            out_game_B = std::move(seq);
                            if (out_method) *out_method = "CASE_B:B1_DP_SPLIT";
                            return true;
                        }
                    }
                }
            }
        }

        // Splicer B3 (Pair-Commuting `(w_i, b_i) -> (b_i, w_i)` on `gcore` cleanly after `strip_b`!):
        {
            Position p = p0_b;
            std::vector<Move> pref = strip_b;
            bool alive = true;
            for (size_t i = 0; i + 1 < L && alive; i += 2) {
                Move wi = gcore[i];
                Move bi = gcore[i + 1];
                // Check double-push split of `wi` or `bi` BEFORE commuting (O(1) instant!)
                if (tr[i].piece_type_at(wi.from) == PAWN && std::abs(sq_rank(wi.to) - sq_rank(wi.from)) == 2 &&
                    tr[i + 1].effective_ep_square() == NO_SQ) {
                    int mid = (wi.from + wi.to) / 2;
                    Move s1, s2;
                    uint64_t f_w = bb_sq(wi.from) | bb_sq(mid) | bb_sq(wi.to);
                    if (find_shuttle(p, BLACK, f_w, f_w, cr_need[i + 1], s1, s2)) {
                        std::vector<Move> full = pref;
                        Position q = p;
                        auto tp = [&](Move x) { if (!q.is_legal(x)) return false; q = q.make_move_unchecked(x); full.push_back(x); return true; };
                        if (tp(s1) && tp(Move(wi.from, mid)) && tp(s2) && tp(Move(mid, wi.to))) {
                            bool ok = true;
                            for (size_t j = i + 1; j < L; ++j) if (!tp(gcore[j])) { ok = false; break; }
                            if (ok && verify_dual_games(game_W, full, target)) {
                                out_game_B = std::move(full);
                                if (out_method) *out_method = "CASE_B:B3_COMMUTE_DP_SPLIT";
                                return true;
                            }
                        }
                    }
                }
                if (tr[i + 1].piece_type_at(bi.from) == PAWN && std::abs(sq_rank(bi.to) - sq_rank(bi.from)) == 2 &&
                    tr[i + 2].effective_ep_square() == NO_SQ) {
                    int mid = (bi.from + bi.to) / 2;
                    std::vector<Move> full = pref;
                    Position q = p;
                    auto tp = [&](Move x) { if (!q.is_legal(x)) return false; q = q.make_move_unchecked(x); full.push_back(x); return true; };
                    if (tp(Move(bi.from, mid)) && tp(wi) && tp(Move(mid, bi.to))) {
                        bool ok = true;
                        for (size_t j = i + 2; j < L; ++j) if (!tp(gcore[j])) { ok = false; break; }
                        if (ok && verify_dual_games(game_W, full, target)) {
                            out_game_B = std::move(full);
                            if (out_method) *out_method = "CASE_B:B3_COMMUTE_BDP_SPLIT";
                            return true;
                        }
                    }
                }
                // Try commuting `(wi, bi) -> (bi, wi)`!
                if (p.is_legal(bi)) {
                    Position p1 = p.make_move_unchecked(bi);
                    if (p1.is_legal(wi)) {
                        p = p1.make_move_unchecked(wi);
                        pref.push_back(bi);
                        pref.push_back(wi);
                        if (p.bb == tr[i + 2].bb && p.turn == BLACK &&
                            (p.clean_castling_rights() & cr_need[i + 2]) == cr_need[i + 2] &&
                            tr[i + 2].effective_ep_square() == NO_SQ) {
                            std::vector<Move> cyc;
                            if (tr[i].is_castling(wi)) {
                                try_corridor_5cycle(p, WHITE, wi, cr_need[i + 2], tr[i + 2], cyc);
                            }
                            if (cyc.empty() && tr[i + 1].is_castling(bi)) {
                                try_corridor_5cycle(p, BLACK, bi, cr_need[i + 2], tr[i + 2], cyc);
                            }
                            // O(1) slider 3-cycle check (catches `Bc1-d2-e3-c1`, `Bf1-e2-d3-f1`, `bc8-b7-a6-c8`, etc. immediately!)
                            if (cyc.empty()) {
                                for (Color sc : {WHITE, BLACK}) {
                                    auto s3 = find_any_slider_3cycle(p, sc, cr_need[i + 2]);
                                    if (!s3.empty()) {
                                        GameRunner gr(p);
                                        if (exec_plan_preserving_opp(gr, sc, s3, 0, cr_need[i + 2]) &&
                                            gr.cur.bb == tr[i + 2].bb && gr.cur.turn == tr[i + 2].turn) {
                                            cyc = std::move(gr.moves);
                                            break;
                                        }
                                    }
                                }
                            }
                            bool try_bfs = tr[i].is_castling(wi) || tr[i + 1].is_castling(bi) ||
                                           tr[i].piece_type_at(wi.from) == PAWN || tr[i + 1].piece_type_at(bi.from) == PAWN ||
                                           tr[i].is_capture(wi) || tr[i + 1].is_capture(bi);
                            if (cyc.empty() && try_bfs) {
                                quiet_bfs_path(p, tr[i + 2], cyc, cr_need[i + 2], 4000);
                            }
                            if (!cyc.empty()) {
                                std::vector<Move> full = pref;
                                full.insert(full.end(), cyc.begin(), cyc.end());
                                for (size_t j = i + 2; j < L; ++j) full.push_back(gcore[j]);
                                if (verify_dual_games(game_W, full, target)) {
                                    out_game_B = std::move(full);
                                    if (out_method) *out_method = "CASE_B:B3_PAIR_COMMUTE_CYCLE";
                                    return true;
                                }
                            }
                        }
                        continue;
                    }
                }
                alive = false;
            }
            // Odd final move (`L` odd and all pairs commuted, e.g. Castle-C1, C3, C5, C6!)
            if (alive && (L & 1) == 1) {
                Move wm = gcore[L - 1];
                if (tr[L - 1].is_castling(wm)) {
                    for (Move s1 : p.legal_moves(false)) {
                        if (p.is_capture(s1) || p.is_castling(s1) || p.piece_type_at(s1.from) == PAWN) continue;
                        Position q1 = p.make_move_unchecked(s1);
                        if (q1.in_check() || !q1.is_legal(wm)) continue;
                        Position q2 = q1.make_move_unchecked(wm);
                        Move s2(s1.to, s1.from);
                        if (!q2.is_legal(s2)) continue;
                        Position q3 = q2.make_move_unchecked(s2);
                        if (q3.bb != target.bb || q3.turn != WHITE) continue;
                        std::vector<Move> cyc;
                        if (try_corridor_5cycle(q3, WHITE, wm, 0, target, cyc) ||
                            quiet_bfs_path(q3, target, cyc, 0, 8000)) {
                            std::vector<Move> full = pref;
                            full.push_back(s1); full.push_back(wm); full.push_back(s2);
                            full.insert(full.end(), cyc.begin(), cyc.end());
                            if (verify_dual_games(game_W, full, target)) {
                                out_game_B = std::move(full);
                                if (out_method) *out_method = "CASE_B:B3_FINAL_CASTLE_CORRIDOR";
                                return true;
                            }
                        }
                    }
                }
            }
        }

        // Splicer B4 (Universal Relay-Baton Transport on `gcore` cleanly after `strip_b`!):
        // Carries a 1-move reversible baton `baton` from `p0_b` through `gcore`, swapping W <-> B on collisions,
        // and closing at the FIRST double-push split OR castling Corridor 5-Cycle OR quiet odd cycle!
        {
            auto try_close_at = [&](const Position& p_opp, size_t k, std::vector<Move>& pref_with_drop,
                                    const char*& meth_tag) -> bool {
                // Option 1: If `gcore[k]` is a double pawn push (`x2-x4` / `x7-x5`) with `eff_ep == NO_SQ`, SPLIT IT!
                if (k < L && tr[k].piece_type_at(gcore[k].from) == PAWN &&
                    std::abs(sq_rank(gcore[k].to) - sq_rank(gcore[k].from)) == 2 &&
                    tr[k + 1].effective_ep_square() == NO_SQ &&
                    p_opp.bb == tr[k].bb && p_opp.turn == !tr[k].turn &&
                    (p_opp.clean_castling_rights() & cr_need[k]) == cr_need[k]) {
                    Move mv = gcore[k];
                    int mid = (mv.from + mv.to) / 2;
                    uint64_t f_p = bb_sq(mv.from) | bb_sq(mid) | bb_sq(mv.to);
                    Move s1, s2;
                    if (find_shuttle(p_opp, p_opp.turn, f_p, f_p, cr_need[k + 1], s1, s2)) {
                        Position q = p_opp;
                        std::vector<Move> full = pref_with_drop;
                        auto tp = [&](Move x) { if (!q.is_legal(x)) return false; q = q.make_move_unchecked(x); full.push_back(x); return true; };
                        if (tp(s1) && tp(Move(mv.from, mid)) && tp(s2) && tp(Move(mid, mv.to))) {
                            bool ok = true;
                            for (size_t j = k + 1; j < L; ++j) if (!tp(gcore[j])) { ok = false; break; }
                            if (ok && verify_dual_games(game_W, full, target)) {
                                out_game_B = std::move(full);
                                meth_tag = "CASE_B:B4_RELAY_DP_SPLIT";
                                return true;
                            }
                        }
                    }
                }
                if (tr[k].effective_ep_square() != NO_SQ) return false;
                if (p_opp.bb != tr[k].bb || p_opp.turn != !tr[k].turn) return false;
                if ((p_opp.clean_castling_rights() & cr_need[k]) != cr_need[k]) return false;

                std::vector<Move> cyc;
                if (k > 0 && tr[k - 1].is_castling(gcore[k - 1])) {
                    try_corridor_5cycle(p_opp, tr[k - 1].turn, gcore[k - 1], cr_need[k], tr[k], cyc);
                }
                // O(1) universal slider 3-cycle check at EVERY drop opportunity (catches d3/e3/b6/e6 immediately!)
                if (cyc.empty()) {
                    for (Color sc : {WHITE, BLACK}) {
                        auto s3 = find_any_slider_3cycle(p_opp, sc, cr_need[k]);
                        if (!s3.empty()) {
                            GameRunner gr(p_opp);
                            if (exec_plan_preserving_opp(gr, sc, s3, 0, cr_need[k]) &&
                                gr.cur.bb == tr[k].bb && gr.cur.turn == tr[k].turn) {
                                cyc = std::move(gr.moves);
                                break;
                            }
                        }
                    }
                }
                if (cyc.empty()) {
                    bool good = (k == L) || (k > 0 && tr[k - 1].is_castling(gcore[k - 1])) ||
                                (k > 0 && (tr[k - 1].is_capture(gcore[k - 1]) ||
                                           tr[k - 1].piece_type_at(gcore[k - 1].from) == PAWN));
                    if (good) quiet_bfs_path(p_opp, tr[k], cyc, cr_need[k], (k == L) ? 20000 : 4000);
                }
                if (!cyc.empty()) {
                    std::vector<Move> full = pref_with_drop;
                    full.insert(full.end(), cyc.begin(), cyc.end());
                    for (size_t j = k; j < L; ++j) full.push_back(gcore[j]);
                    if (verify_dual_games(game_W, full, target)) {
                        out_game_B = std::move(full);
                        meth_tag = (k > 0 && tr[k - 1].is_castling(gcore[k - 1])) ? "CASE_B:B4_RELAY_CORRIDOR" : "CASE_B:B4_RELAY_CYCLE";
                        return true;
                    }
                }
                return false;
            };

            auto pick_baton = [&](const Position& base, size_t idx, int look, Move& out_b) -> bool {
                Color bc = base.turn;
                for (Move cand : base.legal_moves(false)) {
                    if (base.is_capture(cand) || base.is_castling(cand) || base.piece_type_at(cand.from) == PAWN) continue;
                    Position q = base.make_move_unchecked(cand);
                    if (q.in_check()) continue;
                    if ((q.clean_castling_rights() & cr_need[idx]) != cr_need[idx]) continue;
                    Position q_rev = q; q_rev.turn = bc; q_rev.ep_square = NO_SQ;
                    if (!q_rev.is_legal(Move(cand.to, cand.from))) continue;
                    Position sim = q;
                    bool ok_la = true;
                    for (int d = 0; d < look && idx + (size_t)d < L; ++d) {
                        if (!sim.is_legal(gcore[idx + (size_t)d])) { ok_la = false; break; }
                        sim = sim.make_move_unchecked(gcore[idx + (size_t)d]);
                    }
                    if (ok_la) { out_b = cand; return true; }
                }
                return false;
            };

            // Also test closing right at k=0 (`p0_b` itself if `gcore[0]` is a double push!)
            {
                const char* mtag = nullptr;
                std::vector<Move> p0_pref = strip_b;
                if (try_close_at(p0_b, 0, p0_pref, mtag)) {
                    if (out_method) *out_method = mtag;
                    return true;
                }
            }

            // Collect candidate initial batons on `p0_b` (including unstripped-free rooks if available!)
            std::vector<Move> init_batons;
            for (Move cand : p0_b.legal_moves(false)) {
                if (p0_b.is_capture(cand) || p0_b.is_castling(cand) || p0_b.piece_type_at(cand.from) == PAWN) continue;
                Position q = p0_b.make_move_unchecked(cand);
                if (!q.in_check() && (q.clean_castling_rights() & cr_need[0]) == cr_need[0]) {
                    init_batons.push_back(cand);
                }
            }

            for (Move init_b : init_batons) {
                Position p = p0_b.make_move_unchecked(init_b);
                std::vector<Move> pref = strip_b;
                pref.push_back(init_b);
                Move baton = init_b;
                Color baton_owner = BLACK;

                struct SnapB { size_t k; size_t pref_sz; Position p; Move baton; Color owner; };
                std::vector<SnapB> drop_snaps;
                size_t k = 0;
                int swaps = 0;

                while (k <= L && swaps < 48) {
                    Move b_rev(baton.to, baton.from);
                    if (p.turn == baton_owner && p.is_legal(b_rev)) {
                        Position p_opp = p.make_move_unchecked(b_rev);
                        if (p_opp.bb == tr[k].bb && p_opp.turn == !tr[k].turn) {
                            drop_snaps.push_back({k, pref.size(), p, baton, baton_owner});
                            std::vector<Move> pref_drop = pref;
                            pref_drop.push_back(b_rev);
                            const char* mtag = nullptr;
                            if (try_close_at(p_opp, k, pref_drop, mtag)) {
                                if (out_method) *out_method = mtag;
                                return true;
                            }
                        }
                    }
                    if (k == L) break;
                    Move mv = gcore[k];
                    if (p.is_legal(mv)) {
                        p = p.make_move_unchecked(mv);
                        pref.push_back(mv);
                        ++k;
                    } else {
                        bool swapped = false;
                        while (!drop_snaps.empty()) {
                            auto sp = drop_snaps.back();
                            drop_snaps.pop_back();
                            Move sp_rev(sp.baton.to, sp.baton.from);
                            Position p_opp = sp.p.make_move_unchecked(sp_rev);
                            Move nb;
                            int need_look = (int)(k - sp.k) + 1;
                            if (pick_baton(p_opp, sp.k, need_look, nb)) {
                                pref.resize(sp.pref_sz);
                                pref.push_back(sp_rev);
                                pref.push_back(nb);
                                p = p_opp.make_move_unchecked(nb);
                                baton = nb;
                                baton_owner = !sp.owner;
                                k = sp.k;
                                ++swaps;
                                swapped = true;
                                break;
                            }
                        }
                        if (!swapped) break;
                    }
                }
            }
        }
    }

    return false;
}

} // namespace p2_03
