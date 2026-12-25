#include "/Users/computer/checkmate-work/tracks/t20_cleanroom_qc/clean_chess.hpp"
#include <omp.h>

#include <algorithm>
#include <array>
#include <bit>
#include <cstdint>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <mutex>
#include <sstream>
#include <string>
#include <vector>

using namespace clean_chess;

static constexpr uint64_t PAWN_RANKS = 0x00FFFFFFFFFFFF00ULL;

// Clean-room ray between table (built from scratch, zero SA-15 code)
static uint64_t BETWEEN_SQ[64][64];
static void init_between() {
    for (int a = 0; a < 64; ++a) {
        int af = sq_file(a), ar = sq_rank(a);
        for (int b = 0; b < 64; ++b) {
            uint64_t m = 0;
            if (a != b) {
                int df = sq_file(b) - af, dr = sq_rank(b) - ar;
                if (df == 0 || dr == 0 || std::abs(df) == std::abs(dr)) {
                    int sf = (df > 0) - (df < 0);
                    int sr = (dr > 0) - (dr < 0);
                    int f = af + sf, r = ar + sr;
                    while (f != sq_file(b) || r != sq_rank(b)) {
                        m |= bb_sq(make_sq(f, r));
                        f += sf; r += sr;
                    }
                }
            }
            BETWEEN_SQ[a][b] = m;
        }
    }
}

// Exact minimum-cost injective home-file assignment for pawns of color c.
// Returns 99 if impossible, else minimum sum |file(sq) - home_file(sq)|.
static int min_origin_cost(uint64_t pm, Color c) {
    int sqs[8], f[8], d[8], cnt = 0;
    uint64_t t = pm;
    while (t) {
        if (cnt >= 8) return 99;
        int s = std::countr_zero(t);
        t &= t - 1;
        sqs[cnt] = s;
        f[cnt] = sq_file(s);
        int r = sq_rank(s);
        d[cnt] = (c == BLACK) ? (6 - r) : (r - 1);
        if (d[cnt] < 0) return 99;
        ++cnt;
    }
    if (cnt == 0) return 0;
    // Fast feasibility via greedy interval matching (proof of exactness in Six-Pawn-Proof.md)
    // AND exact branch-and-bound for minimum capture cost
    int best = 99;
    auto dfs = [&](auto&& self, int idx, unsigned used, int cost) -> void {
        if (cost >= best) return;
        if (idx == cnt) { best = cost; return; }
        int lo = std::max(0, f[idx] - d[idx]);
        int hi = std::min(7, f[idx] + d[idx]);
        for (int dist = 0; dist <= d[idx]; ++dist) {
            if (cost + dist >= best) break;
            int cand[2] = { f[idx] - dist, f[idx] + dist };
            int nc = (dist == 0) ? 1 : 2;
            for (int k = 0; k < nc; ++k) {
                int h = cand[k];
                if (h < lo || h > hi || (used & (1u << h))) continue;
                self(self, idx + 1, used | (1u << h), cost + dist);
            }
        }
    };
    dfs(dfs, 0, 0, 0);
    return best;
}

static bool origins_feasible(uint64_t pm, Color c) {
    int cnt = 0;
    uint8_t adj[8];
    uint64_t t = pm;
    while (t) {
        if (cnt >= 8) return false;
        int s = std::countr_zero(t);
        t &= t - 1;
        int f = sq_file(s), r = sq_rank(s);
        int d = (c == BLACK) ? (6 - r) : (r - 1);
        if (d < 0) return false;
        int lo = std::max(0, f - d), hi = std::min(7, f + d);
        adj[cnt++] = static_cast<uint8_t>(((1u << (hi + 1)) - 1u) & ~((1u << lo) - 1u));
    }
    if (cnt == 0) return true;
    int match_f[8];
    std::fill(std::begin(match_f), std::end(match_f), -1);
    for (int i = 0; i < cnt; ++i) {
        bool vis[8] = {};
        auto dfs = [&](auto&& self, int u) -> bool {
            for (int hf = 0; hf < 8; ++hf) {
                if (!(adj[u] & (1u << hf)) || vis[hf]) continue;
                vis[hf] = true;
                if (match_f[hf] == -1 || self(self, match_f[hf])) {
                    match_f[hf] = u;
                    return true;
                }
            }
            return false;
        };
        if (!dfs(dfs, i)) return false;
    }
    return true;
}

// Full connected-component king reachability from start_sq avoiding permanent unmoved pawns & their attacks
static bool king_can_reach_past_unmoved(int start_sq, int target_sq, Color king_col, uint64_t wp, uint64_t bp) {
    uint64_t w_r2 = wp & BB_RANK_2;
    uint64_t b_r7 = bp & BB_RANK_7;
    uint64_t perm_occ = w_r2 | b_r7;
    uint64_t perm_atk = 0;
    if (king_col == WHITE) {
        uint64_t t = b_r7;
        while (t) { int s = std::countr_zero(t); t &= t - 1; perm_atk |= pawn_attacks(BLACK, s); }
    } else {
        uint64_t t = w_r2;
        while (t) { int s = std::countr_zero(t); t &= t - 1; perm_atk |= pawn_attacks(WHITE, s); }
    }
    uint64_t forbidden = perm_occ | perm_atk;
    if (forbidden & (bb_sq(start_sq) | bb_sq(target_sq))) return false;
    uint64_t vis = bb_sq(start_sq);
    uint64_t frontier = vis;
    while (frontier) {
        uint64_t next = 0;
        uint64_t cur = frontier;
        while (cur) {
            int u = std::countr_zero(cur);
            cur &= cur - 1;
            next |= king_attacks(u);
        }
        next &= ~(forbidden | vis);
        if (next & bb_sq(target_sq)) return true;
        vis |= next;
        frontier = next;
    }
    return (vis & bb_sq(target_sq)) != 0;
}

// Fast clean-room retrograde state for full census enumeration
struct RetroNode {
    Color stm = BLACK;
    int n = 0;
    int ep_idx = -1;
    std::array<Color, 16> col{};
    std::array<PieceType, 16> pt{};
    std::array<uint8_t, 16> sq{}; // 0=wK, 1=bK

    uint64_t occ() const noexcept {
        uint64_t o = 0;
        for (int i = 0; i < n; ++i) o |= bb_sq(sq[i]);
        return o;
    }

    bool piece_attacks(int i, int target, uint64_t o) const noexcept {
        int s = sq[i];
        switch (pt[i]) {
            case PAWN:   return (pawn_attacks(col[i], s) & bb_sq(target)) != 0;
            case KNIGHT: return (knight_attacks(s) & bb_sq(target)) != 0;
            case KING:   return (king_attacks(s) & bb_sq(target)) != 0;
            case BISHOP: return (bishop_attacks(s, o) & bb_sq(target)) != 0;
            case ROOK:   return (rook_attacks(s, o) & bb_sq(target)) != 0;
            case QUEEN:  return (queen_attacks(s, o) & bb_sq(target)) != 0;
            default:     return false;
        }
    }

    bool in_check(Color c) const noexcept {
        uint64_t o = occ();
        int ks = sq[c == WHITE ? 0 : 1];
        for (int i = 0; i < n; ++i) {
            if (col[i] != c && piece_attacks(i, ks, o)) return true;
        }
        return false;
    }

    bool origins_ok() const noexcept {
        uint64_t wp = 0, bp = 0;
        for (int i = 2; i < n; ++i) {
            if (pt[i] == PAWN) {
                if (col[i] == WHITE) wp |= bb_sq(sq[i]);
                else bp |= bb_sq(sq[i]);
            }
        }
        return origins_feasible(wp, WHITE) && origins_feasible(bp, BLACK);
    }

    template <bool IsMatePly, bool CheckOrigins, class Fn>
    bool for_each_pred(Fn&& fn) const {
        uint64_t o = occ();
        Color mover = !stm;
        int opp_k = sq[stm == WHITE ? 0 : 1];

        if (ep_idx != -1) {
            RetroNode g = *this;
            g.sq[ep_idx] = static_cast<uint8_t>(g.sq[ep_idx] + (mover == BLACK ? 16 : -16));
            g.ep_idx = -1;
            g.stm = mover;
            if (!g.in_check(stm) && (!CheckOrigins || g.origins_ok())) {
                if (fn(g)) return true;
            }
            return false;
        }

        unsigned checkers = 0;
        for (int i = 2; i < n; ++i) {
            if (col[i] == mover && piece_attacks(i, opp_k, o)) checkers |= (1u << i);
        }
        uint64_t opp_pawns = 0;
        if constexpr (IsMatePly) {
            for (int i = 2; i < n; ++i) if (col[i] == stm && pt[i] == PAWN) opp_pawns |= bb_sq(sq[i]);
        }

        for (int j = 0; j < n; ++j) {
            if (col[j] != mover) continue;
            uint64_t allow = ~o;
            for (unsigned rem = checkers & ~(1u << j); rem; rem &= rem - 1) {
                int ci = std::countr_zero(rem);
                allow &= BETWEEN_SQ[sq[ci]][opp_k];
            }
            int end = sq[j];
            PieceType p = pt[j];
            bool can_ep = (p == PAWN && sq_rank(end) == (mover == BLACK ? 2 : 5));
            if (!allow && !can_ep) continue;

            bool can_unpromo = (p != PAWN && p != KING && sq_rank(end) == (mover == BLACK ? 0 : 7));
            for (int up = 0; up <= (can_unpromo ? 1 : 0); ++up) {
                PieceType zt = up ? PAWN : p;
                int back = (mover == BLACK) ? 8 : -8;
                uint64_t froms = 0;
                if (zt == PAWN) {
                    froms = pawn_attacks(stm, end) | bb_sq(end + back);
                    if (sq_rank(end) == (mover == BLACK ? 4 : 3)) froms |= bb_sq(end + 2 * back);
                    froms &= PAWN_RANKS;
                } else if (zt == KNIGHT) froms = knight_attacks(end);
                else if (zt == BISHOP)   froms = bishop_attacks(end, o);
                else if (zt == ROOK)     froms = rook_attacks(end, o);
                else if (zt == QUEEN)    froms = queen_attacks(end, o);
                else if (zt == KING)     froms = king_attacks(end);

                froms &= ~o;
                if (!can_ep) froms &= allow;

                while (froms) {
                    int a = std::countr_zero(froms);
                    froms &= froms - 1;
                    if (BETWEEN_SQ[end][a] & o) continue;

                    if constexpr (IsMatePly) {
                        if (zt == PAWN && std::abs(end - a) == 16) {
                            int fl = sq_file(end);
                            uint64_t adj = (fl > 0 ? bb_sq(end - 1) : 0ULL) | (fl < 7 ? bb_sq(end + 1) : 0ULL);
                            if (opp_pawns & adj) continue;
                        }
                    }

                    RetroNode g = *this;
                    g.stm = mover;
                    g.sq[j] = static_cast<uint8_t>(a);
                    g.pt[j] = zt;

                    // Quiet unmove
                    if (zt != PAWN || sq_file(a) == sq_file(end)) {
                        if ((allow & bb_sq(a)) && !g.in_check(stm) && (!CheckOrigins || g.origins_ok())) {
                            if (fn(g)) return true;
                        }
                        if (zt == PAWN) continue;
                    }

                    // Capture unmove
                    if (allow & bb_sq(a)) {
                        g.sq[n] = static_cast<uint8_t>(end);
                        g.col[n] = stm;
                        g.n = n + 1;
                        static constexpr PieceType cap_pts[5] = {KNIGHT, ROOK, BISHOP, QUEEN, PAWN};
                        for (PieceType ct : cap_pts) {
                            if (ct == PAWN && !(bb_sq(end) & PAWN_RANKS)) continue;
                            g.pt[n] = ct;
                            if (!g.in_check(stm) && (!CheckOrigins || g.origins_ok())) {
                                if (fn(g)) return true;
                            }
                        }
                    }

                    // En passant unmove
                    if (can_ep && zt == PAWN && sq_file(a) != sq_file(end)) {
                        int cap_sq = end + back;
                        int start_ep = end - back;
                        if (!(o & (bb_sq(cap_sq) | bb_sq(start_ep)))) {
                            RetroNode gep = *this;
                            gep.stm = mover;
                            gep.sq[j] = static_cast<uint8_t>(a);
                            gep.pt[j] = PAWN;
                            gep.sq[n] = static_cast<uint8_t>(cap_sq);
                            gep.col[n] = stm;
                            gep.pt[n] = PAWN;
                            gep.n = n + 1;
                            gep.ep_idx = n;
                            if (!gep.in_check(stm) && (!CheckOrigins || gep.origins_ok())) {
                                if (fn(gep)) return true;
                            }
                        }
                    }
                }
            }
        }
        return false;
    }

    template <bool IsMatePly, bool CheckOrigins>
    bool has_chain(int depth) const {
        if (depth == 0) return true;
        return for_each_pred<IsMatePly, CheckOrigins>([&](const RetroNode& g) {
            return g.has_chain<false, CheckOrigins>(depth - 1);
        });
    }
};

// Pure clean_chess::Position forward-checked predecessor generator for exclusion audit (ZERO shortcuts!)
static void clean_exact_preds(
    const Position& cur,
    bool is_mate_ply,
    int must_ep_sq,
    std::vector<std::pair<Position, int>>& out
) {
    out.clear();
    Color mover = !cur.turn;
    Color opp = cur.turn;

    auto board_eq = [](const Position& a, const Position& b) {
        return a.bb == b.bb && a.turn == b.turn;
    };

    if (must_ep_sq != NO_SQ) {
        int step = (mover == BLACK) ? -8 : 8;
        int start_sq = must_ep_sq - 2 * step;
        int mid_sq = must_ep_sq - step;
        if (!cur.has_piece(start_sq) && !cur.has_piece(mid_sq)) {
            Position prev = cur;
            prev.remove_piece(must_ep_sq);
            prev.put_piece(start_sq, mover, PAWN);
            prev.turn = mover;
            prev.ep_square = NO_SQ;
            prev.castling = CR_NONE;
            if (!prev.in_check(opp)) {
                Move mv(start_sq, must_ep_sq);
                if (prev.is_legal(mv)) {
                    Position nx = prev.make_move_unchecked(mv);
                    if (board_eq(nx, cur)) out.push_back({prev, NO_SQ});
                }
            }
        }
        return;
    }

    for (int end_sq = 0; end_sq < 64; ++end_sq) {
        if (!cur.has_piece(end_sq) || cur.color_at(end_sq) != mover) continue;
        PieceType cur_pt = cur.piece_type_at(end_sq);
        int er = sq_rank(end_sq), ef = sq_file(end_sq);

        PieceType orig_pts[2] = {cur_pt, NONE};
        int n_orig = 1;
        if (cur_pt != PAWN && cur_pt != KING && er == (mover == BLACK ? 0 : 7)) {
            orig_pts[n_orig++] = PAWN;
        }

        for (int oi = 0; oi < n_orig; ++oi) {
            PieceType opt = orig_pts[oi];
            PieceType promo_pt = (opt != cur_pt) ? cur_pt : NONE;
            uint64_t froms = 0;
            if (opt == PAWN) {
                int back = (mover == BLACK) ? 8 : -8;
                froms = pawn_attacks(opp, end_sq) | bb_sq(end_sq + back);
                if (er == (mover == BLACK ? 4 : 3)) froms |= bb_sq(end_sq + 2 * back);
                froms &= PAWN_RANKS;
            } else if (opt == KNIGHT) froms = knight_attacks(end_sq);
            else if (opt == KING)     froms = king_attacks(end_sq);
            else if (opt == BISHOP)   froms = bishop_attacks(end_sq, cur.occ_all);
            else if (opt == ROOK)     froms = rook_attacks(end_sq, cur.occ_all);
            else if (opt == QUEEN)    froms = queen_attacks(end_sq, cur.occ_all);
            froms &= ~cur.occ_all;

            while (froms) {
                int a = std::countr_zero(froms);
                froms &= froms - 1;
                if (opt == PAWN && std::abs(a - end_sq) == 16 && cur.has_piece((a + end_sq) / 2)) continue;
                bool is_diag_pawn = (opt == PAWN && sq_file(a) != ef);

                // 1) Quiet unmove
                if (!is_diag_pawn) {
                    Position prev = cur;
                    prev.remove_piece(end_sq);
                    prev.put_piece(a, mover, opt);
                    prev.turn = mover;
                    prev.ep_square = NO_SQ;
                    prev.castling = CR_NONE;
                    if (!prev.in_check(opp)) {
                        Move mv(a, end_sq, promo_pt);
                        if (prev.is_legal(mv)) {
                            Position nx = prev.make_move_unchecked(mv);
                            if (board_eq(nx, cur) && (!is_mate_ply || nx.is_checkmate())) {
                                out.push_back({prev, NO_SQ});
                            }
                        }
                    }
                }
                // 2) Capture unmove
                if (opt != PAWN || is_diag_pawn) {
                    static constexpr PieceType cpts[5] = {KNIGHT, BISHOP, ROOK, QUEEN, PAWN};
                    for (PieceType cpt : cpts) {
                        if (cpt == PAWN && (er == 0 || er == 7)) continue;
                        Position prev = cur;
                        prev.remove_piece(end_sq);
                        prev.put_piece(a, mover, opt);
                        prev.put_piece(end_sq, opp, cpt);
                        prev.turn = mover;
                        prev.ep_square = NO_SQ;
                        prev.castling = CR_NONE;
                        if (!prev.in_check(opp)) {
                            Move mv(a, end_sq, promo_pt);
                            if (prev.is_legal(mv)) {
                                Position nx = prev.make_move_unchecked(mv);
                                if (board_eq(nx, cur) && (!is_mate_ply || nx.is_checkmate())) {
                                    out.push_back({prev, NO_SQ});
                                }
                            }
                        }
                    }
                }
                // 3) En passant unmove
                if (is_diag_pawn && promo_pt == NONE && er == (mover == BLACK ? 2 : 5)) {
                    int back = (mover == BLACK) ? 8 : -8;
                    int cap_sq = end_sq + back;
                    int start_ep = end_sq - back;
                    if (!cur.has_piece(cap_sq) && !cur.has_piece(start_ep)) {
                        Position prev = cur;
                        prev.remove_piece(end_sq);
                        prev.put_piece(a, mover, PAWN);
                        prev.put_piece(cap_sq, opp, PAWN);
                        prev.turn = mover;
                        prev.ep_square = static_cast<int8_t>(end_sq);
                        prev.castling = CR_NONE;
                        if (!prev.in_check(opp)) {
                            Move mv(a, end_sq);
                            if (prev.is_legal(mv)) {
                                Position nx = prev.make_move_unchecked(mv);
                                if (board_eq(nx, cur) && (!is_mate_ply || nx.is_checkmate())) {
                                    out.push_back({prev, cap_sq});
                                }
                            }
                        }
                    }
                }
            }
        }
    }
}

static bool clean_has_chain(const Position& cur, int depth, bool is_mate_ply, int must_ep_sq, bool check_orig_ply1) {
    if (depth == 0) return true;
    std::vector<std::pair<Position, int>> preds;
    clean_exact_preds(cur, is_mate_ply, must_ep_sq, preds);
    for (const auto& [prev, next_ep] : preds) {
        if (check_orig_ply1 && is_mate_ply) {
            if (!origins_feasible(prev.pieces(WHITE, PAWN), WHITE) ||
                !origins_feasible(prev.pieces(BLACK, PAWN), BLACK)) continue;
        }
        if (clean_has_chain(prev, depth - 1, false, next_ep, false)) return true;
    }
    return false;
}

static std::string make_fen(int wk, int bk, uint64_t wp, uint64_t bp) {
    Position p = Position::empty();
    p.put_piece(wk, WHITE, KING);
    p.put_piece(bk, BLACK, KING);
    uint64_t t = wp; while (t) { int s = std::countr_zero(t); t &= t - 1; p.put_piece(s, WHITE, PAWN); }
    t = bp; while (t) { int s = std::countr_zero(t); t &= t - 1; p.put_piece(s, BLACK, PAWN); }
    p.turn = BLACK;
    return p.fen();
}

int main() {
    omp_set_num_threads(4);
    init_between();
    const std::string t15_dir = "/Users/computer/checkmate-work/tracks/t15_six_pawn";

    std::cout << "=== SA-57 Clean-Room Enumerator, Exhaustive Barrier Hunt & Exclusion Audit ===\n" << std::flush;

    // PART A: Independent Clean-Room Audit of ALL 3,607 Exclusions in exclusions_audit.txt using clean_chess::Position!
    {
        std::vector<std::pair<std::string, std::string>> items;
        std::ifstream f(t15_dir + "/exclusions_audit.txt");
        if (!f) { std::cerr << "Cannot open exclusions_audit.txt\n"; return 1; }
        std::string line;
        while (std::getline(f, line)) {
            if (line.empty()) continue;
            size_t bar = line.find(" | ");
            std::string left = line.substr(0, bar);
            std::string kind = left.substr(0, left.find(' '));
            std::string fen = line.substr(bar + 3);
            items.push_back({kind, fen});
        }
        double t0 = omp_get_wtime();
        uint64_t c_f1 = 0, c_f2 = 0, c_f3 = 0, c_om = 0, c_op = 0, c_dw = 0, c_false = 0;
        std::mutex mtx;
        std::vector<std::string> false_msgs;

        #pragma omp parallel for schedule(dynamic, 16) reduction(+:c_f1,c_f2,c_f3,c_om,c_op,c_dw,c_false)
        for (size_t i = 0; i < items.size(); ++i) {
            const auto& [kind, fen] = items[i];
            Position pos = Position::from_fen(fen);
            bool ok = pos.is_checkmate();
            if (ok) {
                if (kind == "f1") { ok = !clean_has_chain(pos, 1, true, NO_SQ, false); ++c_f1; }
                else if (kind == "f2") { ok = !clean_has_chain(pos, 2, true, NO_SQ, false); ++c_f2; }
                else if (kind == "f3") { ok = !clean_has_chain(pos, 3, true, NO_SQ, false); ++c_f3; }
                else if (kind == "om") {
                    ok = !(origins_feasible(pos.pieces(WHITE, PAWN), WHITE) && origins_feasible(pos.pieces(BLACK, PAWN), BLACK));
                    ++c_om;
                } else if (kind == "op") {
                    ok = !clean_has_chain(pos, 3, true, NO_SQ, true);
                    ++c_op;
                } else if (kind == "dw") {
                    bool wk_reach = king_can_reach_past_unmoved(E1, pos.king_square(WHITE), WHITE,
                                                                pos.pieces(WHITE, PAWN), pos.pieces(BLACK, PAWN));
                    bool d6_ok = clean_has_chain(pos, 6, true, NO_SQ, true);
                    ok = (!wk_reach) && d6_ok;
                    ++c_dw;
                }
            }
            if (!ok) {
                ++c_false;
                std::lock_guard<std::mutex> lk(mtx);
                if (false_msgs.size() < 20) false_msgs.push_back(kind + " | " + fen);
            }
        }
        std::cout << "[A] Clean-room exclusions_audit.txt (" << items.size() << " records) in "
                  << std::fixed << std::setprecision(2) << (omp_get_wtime() - t0) << "s: "
                  << "f1=" << c_f1 << " f2=" << c_f2 << " f3=" << c_f3
                  << " om=" << c_om << " op=" << c_op << " dw=" << c_dw
                  << " FALSE_EXCLUSIONS=" << c_false << "\n";
        for (const auto& m : false_msgs) std::cout << "    [FALSE_EXCL] " << m << "\n";
        std::cout << std::flush;
    }

    // PART B: Clean-Room Full-Board 2K+6P Enumeration + Exhaustive Unmoved-Pawn Barrier & Capture-Budget Hunt!
    double t0 = omp_get_wtime();
    uint64_t g_cand = 0, g_f1 = 0, g_f2 = 0, g_f3 = 0, g_om = 0, g_op = 0, g_dw_wk = 0, g_dw_bk = 0, g_cap_viol = 0, g_cap_eq15_W = 0, g_cap_eq15_B = 0, g_surv = 0;
    std::vector<std::string> wk_barrier_fens, bk_barrier_fens, cap_viol_fens, cap15_fens;
    std::mutex mtx;

    for (int w = 1; w <= 6; ++w) {
        int b = 6 - w;
        std::vector<std::array<int, 3>> tasks;
        for (int bk = 63; bk >= 16; --bk) {
            uint64_t cs = pawn_attacks(BLACK, bk) & PAWN_RANKS;
            while (cs) {
                int chkp = std::countr_zero(cs);
                cs &= cs - 1;
                for (int wk = 0; wk < 64; ++wk) {
                    if (wk == bk || wk == chkp || (king_attacks(bk) & bb_sq(wk))) continue;
                    tasks.push_back({bk, chkp, wk});
                }
            }
        }

        double ts = omp_get_wtime();
        uint64_t s_cand = 0, s_f1 = 0, s_f2 = 0, s_f3 = 0, s_om = 0, s_op = 0, s_dw_wk = 0, s_dw_bk = 0, s_cap_viol = 0, s_cap15_W = 0, s_cap15_B = 0, s_surv = 0;

        #pragma omp parallel reduction(+:s_cand,s_f1,s_f2,s_f3,s_om,s_op,s_dw_wk,s_dw_bk,s_cap_viol,s_cap15_W,s_cap15_B,s_surv)
        {
            std::vector<std::string> l_wk_b, l_bk_b, l_cv, l_c15;
            #pragma omp for schedule(dynamic, 4)
            for (size_t ti = 0; ti < tasks.size(); ++ti) {
                int bk = tasks[ti][0], chkp = tasks[ti][1], wk = tasks[ti][2];
                uint64_t occ0 = bb_sq(wk) | bb_sq(bk) | bb_sq(chkp);
                uint64_t banW = occ0 | ~PAWN_RANKS | pawn_attacks(BLACK, bk);
                uint64_t banB = occ0 | ~PAWN_RANKS | pawn_attacks(WHITE, wk) | pawn_attacks(WHITE, chkp);
                uint64_t esc = king_attacks(bk) & ~king_attacks(wk);

                auto eval_cand = [&](uint64_t wp_o, uint64_t bp) {
                    uint64_t wp = wp_o | bb_sq(chkp);
                    // Clean-room checkmate verification
                    if ((king_attacks(wk) & bb_sq(bk)) || (pawn_attacks(WHITE, wk) & bp)) return;
                    if ((pawn_attacks(BLACK, bk) & wp) != bb_sq(chkp)) return;
                    if (pawn_attacks(WHITE, chkp) & bp) return;
                    uint64_t wp_att = 0;
                    { uint64_t t = wp; while (t) { int s = std::countr_zero(t); t &= t - 1; wp_att |= pawn_attacks(WHITE, s); } }
                    if (king_attacks(bk) & ~(bp | king_attacks(wk) | wp_att)) return;

                    ++s_cand;

                    RetroNode rn;
                    rn.stm = BLACK; rn.ep_idx = -1;
                    rn.col[0] = WHITE; rn.pt[0] = KING; rn.sq[0] = static_cast<uint8_t>(wk);
                    rn.col[1] = BLACK; rn.pt[1] = KING; rn.sq[1] = static_cast<uint8_t>(bk);
                    rn.col[2] = WHITE; rn.pt[2] = PAWN; rn.sq[2] = static_cast<uint8_t>(chkp);
                    int idx = 3;
                    { uint64_t t = wp_o; while (t) { int s = std::countr_zero(t); t &= t - 1; rn.col[idx] = WHITE; rn.pt[idx] = PAWN; rn.sq[idx] = static_cast<uint8_t>(s); ++idx; } }
                    { uint64_t t = bp;   while (t) { int s = std::countr_zero(t); t &= t - 1; rn.col[idx] = BLACK; rn.pt[idx] = PAWN; rn.sq[idx] = static_cast<uint8_t>(s); ++idx; } }
                    rn.n = idx;

                    if (!rn.has_chain<true, false>(1)) { ++s_f1; return; }
                    if (!rn.has_chain<true, false>(2)) { ++s_f2; return; }
                    if (!rn.has_chain<true, false>(3)) { ++s_f3; return; }
                    if (!origins_feasible(wp, WHITE) || !origins_feasible(bp, BLACK)) { ++s_om; return; }
                    bool pre_ok = rn.for_each_pred<true, true>([&](const RetroNode& p1) {
                        return p1.has_chain<false, false>(2);
                    });
                    if (!pre_ok) { ++s_op; return; }

                    // EXHAUSTIVE BARRIER HUNT on EVERY 3-ply+origin survivor!
                    bool wk_ok = king_can_reach_past_unmoved(E1, wk, WHITE, wp, bp);
                    bool bk_ok = king_can_reach_past_unmoved(E8, bk, BLACK, wp, bp);
                    if (!wk_ok) {
                        ++s_dw_wk;
                        l_wk_b.push_back(std::to_string(w) + "v" + std::to_string(b) + " | " + make_fen(wk, bk, wp, bp));
                        return;
                    }
                    if (!bk_ok) {
                        ++s_dw_bk;
                        l_bk_b.push_back(std::to_string(w) + "v" + std::to_string(b) + " | " + make_fen(wk, bk, wp, bp));
                        return;
                    }

                    // EXHAUSTIVE CAPTURE-BUDGET HUNT!
                    // Fast necessary bound before running exact min_origin_cost
                    int max_rw = 0, max_rb = 0;
                    { uint64_t t = wp; while (t) { int s = std::countr_zero(t); t &= t - 1; max_rw += sq_rank(s) - 1; } }
                    { uint64_t t = bp; while (t) { int s = std::countr_zero(t); t &= t - 1; max_rb += 6 - sq_rank(s); } }
                    if (max_rw >= 15 - b || max_rb >= 15 - w) {
                        int cW = min_origin_cost(wp, WHITE);
                        int cB = min_origin_cost(bp, BLACK);
                        if (cW > 15 - b || cB > 15 - w) {
                            ++s_cap_viol;
                            if (l_cv.size() < 20) l_cv.push_back(std::to_string(w) + "v" + std::to_string(b) + " cW=" + std::to_string(cW) + " cB=" + std::to_string(cB) + " | " + make_fen(wk, bk, wp, bp));
                        } else {
                            if (cW == 15 - b) {
                                ++s_cap15_W;
                                if (l_c15.size() < 30) l_c15.push_back("W15 " + std::to_string(w) + "v" + std::to_string(b) + " | " + make_fen(wk, bk, wp, bp));
                            }
                            if (cB == 15 - w) {
                                ++s_cap15_B;
                                if (l_c15.size() < 30) l_c15.push_back("B15 " + std::to_string(w) + "v" + std::to_string(b) + " | " + make_fen(wk, bk, wp, bp));
                            }
                        }
                    }

                    ++s_surv;
                };

                auto place_b = [&](auto&& selfB, int remB, uint64_t avB, uint64_t wp_o, uint64_t bp) -> void {
                    if (remB == 0) { eval_cand(wp_o, bp); return; }
                    int cnt = std::popcount(avB);
                    if (cnt < remB) return;
                    uint64_t m = avB;
                    while (cnt >= remB) { int s = std::countr_zero(m); m &= m - 1; --cnt; selfB(selfB, remB - 1, m, wp_o, bp | bb_sq(s)); }
                };
                auto place_w = [&](auto&& selfW, int remW, int remB, uint64_t avW, uint64_t avB, uint64_t wp_o, uint64_t bp) -> void {
                    if (remW == 0) { place_b(place_b, remB, avB & ~wp_o, wp_o, bp); return; }
                    int cnt = std::popcount(avW);
                    if (cnt < remW) return;
                    uint64_t m = avW;
                    while (cnt >= remW) { int s = std::countr_zero(m); m &= m - 1; --cnt; selfW(selfW, remW - 1, remB, m, avB, wp_o | bb_sq(s), bp); }
                };
                auto cover = [&](auto&& selfC, uint64_t rem_esc, int remW, int remB, uint64_t bW, uint64_t bB, uint64_t wp_o, uint64_t bp) -> void {
                    if (rem_esc == 0) {
                        place_w(place_w, remW, remB, PAWN_RANKS & ~bW & ~wp_o & ~bp, PAWN_RANKS & ~bB & ~wp_o & ~bp, wp_o, bp);
                        return;
                    }
                    if (std::popcount(rem_esc) > 2 * remW + remB) return;
                    int e = std::countr_zero(rem_esc);
                    uint64_t cBW = bW, cBB = bB;
                    if (remW > 0) {
                        uint64_t wo = pawn_attacks(BLACK, e) & PAWN_RANKS & ~cBW;
                        while (wo) { int s = std::countr_zero(wo); wo &= wo - 1; uint64_t bs = bb_sq(s); selfC(selfC, rem_esc & ~pawn_attacks(WHITE, s), remW - 1, remB, cBW | bs, cBB | bs, wp_o | bs, bp); cBW |= bs; }
                    }
                    if (remB > 0 && ((PAWN_RANKS & ~cBB) & bb_sq(e))) {
                        uint64_t be = bb_sq(e); selfC(selfC, rem_esc & ~be, remW, remB - 1, cBW | be, cBB | be, wp_o, bp | be);
                    }
                };
                cover(cover, esc, w - 1, b, banW, banB, 0, 0);
            }

            #pragma omp critical
            {
                for (auto& x : l_wk_b) wk_barrier_fens.push_back(std::move(x));
                for (auto& x : l_bk_b) bk_barrier_fens.push_back(std::move(x));
                for (auto& x : l_cv) cap_viol_fens.push_back(std::move(x));
                for (auto& x : l_c15) cap15_fens.push_back(std::move(x));
            }
        }

        std::cout << "[B] " << w << "v" << b << ": cand=" << s_cand << " f1=" << s_f1 << " f2=" << s_f2
                  << " f3=" << s_f3 << " om=" << s_om << " op=" << s_op
                  << " dw_wK=" << s_dw_wk << " dw_bK=" << s_dw_bk
                  << " cap_viol=" << s_cap_viol << " cap15(W/B)=" << s_cap15_W << "/" << s_cap15_B
                  << " surv=" << s_surv
                  << " (" << std::fixed << std::setprecision(2) << (omp_get_wtime() - ts) << "s)\n" << std::flush;

        g_cand += s_cand; g_f1 += s_f1; g_f2 += s_f2; g_f3 += s_f3; g_om += s_om; g_op += s_op;
        g_dw_wk += s_dw_wk; g_dw_bk += s_dw_bk; g_cap_viol += s_cap_viol;
        g_cap_eq15_W += s_cap15_W; g_cap_eq15_B += s_cap15_B; g_surv += s_surv;
    }

    std::cout << "\n[B] TOTAL 6P: cand=" << g_cand << " f1=" << g_f1 << " f2=" << g_f2
              << " f3=" << g_f3 << " om=" << g_om << " op=" << g_op
              << " dw_wK=" << g_dw_wk << " dw_bK=" << g_dw_bk
              << " cap_viol=" << g_cap_viol << " cap15(W/B)=" << g_cap_eq15_W << "/" << g_cap_eq15_B
              << " surv=" << g_surv
              << " (" << std::fixed << std::setprecision(2) << (omp_get_wtime() - t0) << "s)\n";
    std::cout << "  ALL wK unmoved-pawn barriers (" << wk_barrier_fens.size() << "):\n";
    for (const auto& s : wk_barrier_fens) std::cout << "    " << s << "\n";
    std::cout << "  ALL bK unmoved-pawn barriers (" << bk_barrier_fens.size() << "):\n";
    for (const auto& s : bk_barrier_fens) std::cout << "    " << s << "\n";
    std::cout << "  Capture-budget violations (" << cap_viol_fens.size() << "):\n";
    for (const auto& s : cap_viol_fens) std::cout << "    " << s << "\n";
    std::cout << "  Tight 15-capture boundary mates (" << cap15_fens.size() << " listed):\n";
    for (const auto& s : cap15_fens) std::cout << "    " << s << "\n";
    return 0;
}
