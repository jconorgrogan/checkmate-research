#include "/Users/computer/checkmate-work/tracks/t20_cleanroom_qc/clean_chess.hpp"
#include <algorithm>
#include <bit>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <sstream>
#include <string>
#include <vector>

using namespace clean_chess;
namespace fs = std::filesystem;
static constexpr uint64_t PAWN_RANKS = 0x00FFFFFFFFFFFF00ULL;

static bool origins_feasible(uint64_t pm, Color c) {
    int cnt = 0; uint8_t adj[8]; uint64_t t = pm;
    while (t) {
        if (cnt >= 8) return false;
        int s = std::countr_zero(t); t &= t - 1;
        int f = sq_file(s), r = sq_rank(s);
        int d = (c == BLACK) ? (6 - r) : (r - 1);
        if (d < 0) return false;
        int lo = std::max(0, f - d), hi = std::min(7, f + d);
        adj[cnt++] = static_cast<uint8_t>(((1u << (hi + 1)) - 1u) & ~((1u << lo) - 1u));
    }
    if (cnt == 0) return true;
    int mf[8]; std::fill(std::begin(mf), std::end(mf), -1);
    for (int i = 0; i < cnt; ++i) {
        bool vis[8] = {};
        auto dfs = [&](auto&& self, int u) -> bool {
            for (int hf = 0; hf < 8; ++hf) {
                if (!(adj[u] & (1u << hf)) || vis[hf]) continue;
                vis[hf] = true;
                if (mf[hf] == -1 || self(self, mf[hf])) { mf[hf] = u; return true; }
            }
            return false;
        };
        if (!dfs(dfs, i)) return false;
    }
    return true;
}

static void clean_exact_preds(const Position& cur, bool is_mate_ply, int must_ep_sq, std::vector<std::pair<Position, int>>& out) {
    out.clear();
    Color mover = !cur.turn, opp = cur.turn;
    auto board_eq = [](const Position& a, const Position& b) { return a.bb == b.bb && a.turn == b.turn; };
    if (must_ep_sq != NO_SQ) {
        int step = (mover == BLACK) ? -8 : 8;
        int start_sq = must_ep_sq - 2 * step, mid_sq = must_ep_sq - step;
        if (!cur.has_piece(start_sq) && !cur.has_piece(mid_sq)) {
            Position prev = cur; prev.remove_piece(must_ep_sq); prev.put_piece(start_sq, mover, PAWN);
            prev.turn = mover; prev.ep_square = NO_SQ; prev.castling = CR_NONE;
            if (!prev.in_check(opp) && prev.is_legal(Move(start_sq, must_ep_sq))) {
                if (board_eq(prev.make_move_unchecked(Move(start_sq, must_ep_sq)), cur)) out.push_back({prev, NO_SQ});
            }
        }
        return;
    }
    for (int end_sq = 0; end_sq < 64; ++end_sq) {
        if (!cur.has_piece(end_sq) || cur.color_at(end_sq) != mover) continue;
        PieceType cur_pt = cur.piece_type_at(end_sq);
        int er = sq_rank(end_sq), ef = sq_file(end_sq);
        PieceType orig_pts[2] = {cur_pt, NONE}; int n_orig = 1;
        if (cur_pt != PAWN && cur_pt != KING && er == (mover == BLACK ? 0 : 7)) orig_pts[n_orig++] = PAWN;
        for (int oi = 0; oi < n_orig; ++oi) {
            PieceType opt = orig_pts[oi], promo_pt = (opt != cur_pt) ? cur_pt : NONE;
            uint64_t froms = 0;
            if (opt == PAWN) {
                int back = (mover == BLACK) ? 8 : -8;
                froms = pawn_attacks(opp, end_sq) | bb_sq(end_sq + back);
                if (er == (mover == BLACK ? 4 : 3)) froms |= bb_sq(end_sq + 2 * back);
                froms &= PAWN_RANKS;
            } else if (opt == KNIGHT) froms = knight_attacks(end_sq);
            else if (opt == KING) froms = king_attacks(end_sq);
            else if (opt == BISHOP) froms = bishop_attacks(end_sq, cur.occ_all);
            else if (opt == ROOK) froms = rook_attacks(end_sq, cur.occ_all);
            else if (opt == QUEEN) froms = queen_attacks(end_sq, cur.occ_all);
            froms &= ~cur.occ_all;
            while (froms) {
                int a = std::countr_zero(froms); froms &= froms - 1;
                if (opt == PAWN && std::abs(a - end_sq) == 16 && cur.has_piece((a + end_sq) / 2)) continue;
                bool is_diag = (opt == PAWN && sq_file(a) != ef);
                if (!is_diag) {
                    Position prev = cur; prev.remove_piece(end_sq); prev.put_piece(a, mover, opt);
                    prev.turn = mover; prev.ep_square = NO_SQ; prev.castling = CR_NONE;
                    Move mv(a, end_sq, promo_pt);
                    if (!prev.in_check(opp) && prev.is_legal(mv)) {
                        Position nx = prev.make_move_unchecked(mv);
                        if (board_eq(nx, cur) && (!is_mate_ply || nx.is_checkmate())) out.push_back({prev, NO_SQ});
                    }
                }
                if (opt != PAWN || is_diag) {
                    for (PieceType cpt : {KNIGHT, BISHOP, ROOK, QUEEN, PAWN}) {
                        if (cpt == PAWN && (er == 0 || er == 7)) continue;
                        Position prev = cur; prev.remove_piece(end_sq); prev.put_piece(a, mover, opt);
                        prev.put_piece(end_sq, opp, cpt); prev.turn = mover; prev.ep_square = NO_SQ; prev.castling = CR_NONE;
                        Move mv(a, end_sq, promo_pt);
                        if (!prev.in_check(opp) && prev.is_legal(mv)) {
                            Position nx = prev.make_move_unchecked(mv);
                            if (board_eq(nx, cur) && (!is_mate_ply || nx.is_checkmate())) out.push_back({prev, NO_SQ});
                        }
                    }
                }
                if (is_diag && promo_pt == NONE && er == (mover == BLACK ? 2 : 5)) {
                    int back = (mover == BLACK) ? 8 : -8;
                    int cap_sq = end_sq + back, start_ep = end_sq - back;
                    if (!cur.has_piece(cap_sq) && !cur.has_piece(start_ep)) {
                        Position prev = cur; prev.remove_piece(end_sq); prev.put_piece(a, mover, PAWN);
                        prev.put_piece(cap_sq, opp, PAWN); prev.turn = mover; prev.ep_square = static_cast<int8_t>(end_sq); prev.castling = CR_NONE;
                        Move mv(a, end_sq);
                        if (!prev.in_check(opp) && prev.is_legal(mv)) {
                            Position nx = prev.make_move_unchecked(mv);
                            if (board_eq(nx, cur) && (!is_mate_ply || nx.is_checkmate())) out.push_back({prev, cap_sq});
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

int main() {
    const std::string t15_dir = "/Users/computer/checkmate-work/tracks/t15_six_pawn";
    int total = 0, pass = 0, fail = 0;
    for (const auto& entry : fs::directory_iterator(t15_dir)) {
        std::string fn = entry.path().filename().string();
        if (fn.rfind("samples_", 0) != 0 || fn.find("4p") != std::string::npos || fn.find("5p") != std::string::npos) continue;
        std::ifstream f(entry.path());
        std::string line;
        while (std::getline(f, line)) {
            if (line.empty()) continue;
            size_t b1 = line.find(" | "), b2 = line.find(" | ", b1 + 3);
            if (b1 == std::string::npos || b2 == std::string::npos) continue;
            std::string fen = line.substr(b1 + 3, b2 - (b1 + 3));
            Position p = Position::from_fen(fen);
            ++total;
            if (p.is_checkmate() && clean_has_chain(p, 3, true, NO_SQ, true)) ++pass;
            else { ++fail; std::cout << "POS_CTRL_FAIL: " << fen << "\n"; }
        }
    }
    std::cout << "Positive control on ALL 6P sample checkmates: pass=" << pass << "/" << total << " fail=" << fail << "\n";
    return fail ? 1 : 0;
}
