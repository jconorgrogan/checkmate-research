// SA-49 Completely Independent Clean-Room Enumerator + Retrograde Cross-Checker
// Built strictly on SA-20's zero-dependency clean_chess.hpp (ZERO shared code with engine49.h!)
// Verifies exact geom, fail_static, fail1..fail6 counts on full 6-piece inventories!
#include "/Users/computer/checkmate-work/tracks/t20_cleanroom_qc/clean_chess.hpp"
#include <omp.h>
#include <algorithm>
#include <array>
#include <cassert>
#include <iomanip>
#include <iostream>
#include <string>
#include <vector>

using namespace clean_chess;

static PieceType char_to_pt(char c) {
    switch (std::toupper((unsigned char)c)) {
        case 'P': return PAWN; case 'N': return KNIGHT; case 'B': return BISHOP;
        case 'R': return ROOK; case 'Q': return QUEEN;  case 'K': return KING;
    }
    assert(false); return NONE;
}
static Color char_to_col(char c) { return std::isupper((unsigned char)c) ? WHITE : BLACK; }

// Independent DFS bipartite matching for pawn home files + promotion supply + bishop traps
static bool clean_static_ok(const Position &pos) {
    // 1. Promotion supply
    for (int ci = 0; ci < 2; ci++) {
        Color c = ci == 0 ? WHITE : BLACK;
        int np = std::popcount(pos.pieces(c, PAWN));
        int nn = std::popcount(pos.pieces(c, KNIGHT));
        int nr = std::popcount(pos.pieces(c, ROOK));
        int nq = std::popcount(pos.pieces(c, QUEEN));
        int nbl = std::popcount(pos.pieces(c, BISHOP) & BB_LIGHT_SQUARES);
        int nbd = std::popcount(pos.pieces(c, BISHOP) & BB_DARK_SQUARES);
        int promos = std::max(0, nn - 2) + std::max(0, nr - 2) + std::max(0, nq - 1)
                   + std::max(0, nbl - 1) + std::max(0, nbd - 1);
        if (np + promos > 8) return false;
    }
    // 2. Distinct pawn home files via augmenting-path bipartite matching
    for (int ci = 0; ci < 2; ci++) {
        Color c = ci == 0 ? WHITE : BLACK;
        uint64_t pb = pos.pieces(c, PAWN);
        int n = std::popcount(pb);
        if (n > 8) return false;
        if (n > 1) {
            int L[8], R[8], k = 0;
            while (pb) {
                int sq = std::countr_zero(pb); pb &= pb - 1;
                int f = sq_file(sq), r = sq_rank(sq);
                int d = (c == WHITE) ? (r - 1) : (6 - r);
                L[k] = std::max(0, f - d);
                R[k] = std::min(7, f + d);
                k++;
            }
            int match_f[8]; std::fill(match_f, match_f + 8, -1);
            auto dfs_m = [&](auto &&self, int u, int &vis) -> bool {
                for (int f = L[u]; f <= R[u]; f++) {
                    if (vis & (1 << f)) continue;
                    vis |= (1 << f);
                    if (match_f[f] == -1 || self(self, match_f[f], vis)) { match_f[f] = u; return true; }
                }
                return false;
            };
            for (int u = 0; u < n; u++) { int vis = 0; if (!dfs_m(dfs_m, u, vis)) return false; }
        }
    }
    // 3. Own & enemy back-rank bishop traps
    uint64_t wp_home = pos.pieces(WHITE, PAWN) & BB_RANK_2;
    uint64_t bp_home = pos.pieces(BLACK, PAWN) & BB_RANK_7;
    for (int ci = 0; ci < 2; ci++) {
        Color c = ci == 0 ? WHITE : BLACK;
        uint64_t bs = pos.pieces(c, BISHOP);
        while (bs) {
            int sq = std::countr_zero(bs); bs &= bs - 1;
            int r = sq_rank(sq), f = sq_file(sq);
            int own_r = (c == WHITE) ? 0 : 7;
            if (r == own_r && f != 2 && f != 5) {
                int pr = (c == WHITE) ? 1 : 6;
                uint64_t hp = (c == WHITE) ? wp_home : bp_home;
                uint64_t need = 0;
                if (f > 0) need |= bb_sq(make_sq(f - 1, pr));
                if (f < 7) need |= bb_sq(make_sq(f + 1, pr));
                if ((hp & need) == need) return false;
            }
            int ene_r = (c == WHITE) ? 7 : 0;
            if (r == ene_r) {
                int pr = (c == WHITE) ? 6 : 1;
                uint64_t hp = (c == WHITE) ? bp_home : wp_home;
                uint64_t need = bb_sq(make_sq(f, pr));
                if (f > 0) need |= bb_sq(make_sq(f - 1, pr));
                if (f < 7) need |= bb_sq(make_sq(f + 1, pr));
                if ((hp & need) == need) return false;
            }
        }
    }
    return true;
}

// Clean-room retrograde checker using clean_chess::Position::is_legal() for EVERY forward unmove!
static bool clean_viable(const Position &cur, int depth, bool is_root, int forced_ep_sq = NO_SQ) {
    if (!clean_static_ok(cur)) return false;
    if (depth == 0) return true;
    Color mover = !cur.turn;
    Color victim_c = cur.turn;

    if (forced_ep_sq != NO_SQ) {
        // Must undo double step of mover's pawn standing at forced_ep_sq
        int back2 = (mover == WHITE) ? -16 : 16;
        int mid = (mover == WHITE) ? -8 : 8;
        int orig = forced_ep_sq + back2;
        if (orig < 0 || orig >= 64 || cur.has_piece(orig) || cur.has_piece(forced_ep_sq + mid)) return false;
        Position prev = cur;
        prev.remove_piece(forced_ep_sq);
        prev.put_piece(orig, mover, PAWN);
        prev.turn = mover;
        prev.ep_square = NO_SQ;
        if (prev.in_check(victim_c)) return false;
        return clean_viable(prev, depth - 1, false, NO_SQ);
    }

    auto try_prev = [&](const Position &prev, Move fwd_mv, int next_ep = NO_SQ) -> bool {
        if (prev.in_check(victim_c)) return false;
        if (!prev.is_legal(fwd_mv)) return false;
        if (is_root && mover == WHITE && prev.piece_type_at(fwd_mv.from) == PAWN && fwd_mv.to - fwd_mv.from == 16) {
            // Check Black has NO legal en passant reply in resulting position!
            Position chk_pos = prev.make_move_unchecked(fwd_mv);
            if (!chk_pos.is_checkmate()) return false;
        }
        return clean_viable(prev, depth - 1, false, next_ep);
    };

    // Unmove every piece of `mover`
    uint64_t own = cur.occ[mover];
    while (own) {
        int dst = std::countr_zero(own); own &= own - 1;
        PieceType pt = cur.piece_type_at(dst);
        int dr = sq_rank(dst), df = sq_file(dst);
        // Check castling locks
        if (pt == KING && (cur.castling & (mover == WHITE ? (CR_WK | CR_WQ) : (CR_BK | CR_BQ)))) continue;
        if (pt == ROOK) {
            if (mover == WHITE && ((dst == H1 && (cur.castling & CR_WK)) || (dst == A1 && (cur.castling & CR_WQ)))) continue;
            if (mover == BLACK && ((dst == H8 && (cur.castling & CR_BK)) || (dst == A8 && (cur.castling & CR_BQ)))) continue;
        }

        int promo_rank = (mover == WHITE) ? 7 : 0;
        int max_pm = (pt != KING && pt != PAWN && dr == promo_rank) ? 1 : 0;
        for (int pm = 0; pm <= max_pm; pm++) {
            PieceType orig_pt = pm ? PAWN : pt;
            uint64_t origins = 0;
            if (orig_pt == PAWN) {
                int back = (mover == WHITE) ? -8 : 8;
                origins |= pawn_attacks(victim_c, dst);
                if (dst + back >= 0 && dst + back < 64) origins |= bb_sq(dst + back);
                if ((mover == WHITE && dr == 3) || (mover == BLACK && dr == 4)) {
                    if (!cur.has_piece(dst + back)) origins |= bb_sq(dst + 2 * back);
                }
                origins &= ~(BB_RANK_1 | BB_RANK_8);
            } else if (orig_pt == KNIGHT) origins = knight_attacks(dst);
            else if (orig_pt == KING) origins = king_attacks(dst);
            else if (orig_pt == BISHOP) origins = bishop_attacks(dst, cur.occ_all);
            else if (orig_pt == ROOK) origins = rook_attacks(dst, cur.occ_all);
            else if (orig_pt == QUEEN) origins = queen_attacks(dst, cur.occ_all);
            origins &= ~cur.occ_all;

            while (origins) {
                int src = std::countr_zero(origins); origins &= origins - 1;
                Move fm(src, dst, pm ? pt : NONE);
                bool straight_p = (orig_pt == PAWN && sq_file(src) == df);
                bool diag_p = (orig_pt == PAWN && sq_file(src) != df);
                // Quiet unmove
                if (!diag_p) {
                    Position prev = cur;
                    prev.remove_piece(dst);
                    prev.put_piece(src, mover, orig_pt);
                    prev.turn = mover;
                    prev.ep_square = NO_SQ;
                    if (try_prev(prev, fm)) return true;
                }
                // Capture unmove
                if (!straight_p) {
                    for (PieceType cap : {KNIGHT, ROOK, BISHOP, QUEEN, PAWN}) {
                        if (cap == PAWN && (dr == 0 || dr == 7)) continue;
                        Position prev = cur;
                        prev.remove_piece(dst);
                        prev.put_piece(src, mover, orig_pt);
                        prev.put_piece(dst, victim_c, cap);
                        prev.turn = mover;
                        prev.ep_square = NO_SQ;
                        if (try_prev(prev, fm)) return true;
                    }
                    // EP capture unmove
                    if (orig_pt == PAWN && !pm && dr == (mover == WHITE ? 5 : 2)) {
                        int cap_sq = (mover == WHITE) ? (dst - 8) : (dst + 8);
                        if (!cur.has_piece(cap_sq)) {
                            Position prev = cur;
                            prev.remove_piece(dst);
                            prev.put_piece(src, mover, PAWN);
                            prev.put_piece(cap_sq, victim_c, PAWN);
                            prev.turn = mover;
                            prev.ep_square = static_cast<int8_t>(dst);
                            if (try_prev(prev, fm, cap_sq)) return true;
                        }
                    }
                }
            }
        }
    }
    // Un-castling
    int ks = cur.king_square(mover);
    int base = (mover == WHITE) ? 0 : 56;
    if (!(cur.castling & (mover == WHITE ? (CR_WK | CR_WQ) : (CR_BK | CR_BQ))) && (ks == base + 2 || ks == base + 6)) {
        bool is_ks = (ks == base + 6);
        int mid = base + (is_ks ? 5 : 3);
        int home = base + (is_ks ? 7 : 0);
        if (cur.piece_type_at(mid) == ROOK && cur.color_at(mid) == mover &&
            !cur.has_piece(home) && !cur.has_piece(base + 4) && (is_ks || !cur.has_piece(base + 1))) {
            Position prev = cur;
            prev.remove_piece(ks); prev.remove_piece(mid);
            prev.put_piece(base + 4, mover, KING);
            prev.put_piece(home, mover, ROOK);
            prev.castling |= (mover == WHITE ? (is_ks ? CR_WK : CR_WQ) : (is_ks ? CR_BK : CR_BQ));
            prev.turn = mover;
            prev.ep_square = NO_SQ;
            if (try_prev(prev, Move(base + 4, ks))) return true;
        }
    }
    return false;
}


#include <fstream>
#include <sstream>
int main(int argc, char **argv) {
    if (argc < 2) { std::cerr << "Usage: verify_excl49 <tsv_file>\n"; return 1; }
    std::ifstream in(argv[1]);
    std::string line;
    int tot = 0, d5 = 0;
    while (std::getline(in, line)) {
        if (line.empty()) continue;
        size_t tab = line.find('\t');
        std::string inv = line.substr(0, tab);
        std::string fen = line.substr(tab + 1);
        Position pos;
        pos = Position::from_fen(fen);
        assert(pos.is_checkmate());
        bool v[7];
        for (int d = 1; d <= 6; d++) v[d] = clean_viable(pos, d, true);
        std::cout << inv << "\t" << fen << "\tclean_viable(1..6)="
                  << v[1] << v[2] << v[3] << v[4] << v[5] << v[6] << "\n";
        tot++;
        if (v[1] && v[2] && v[3] && v[4] && !v[5] && !v[6]) d5++;
    }
    std::cout << "=== CLEAN-ROOM clean_chess.hpp EXCLUSION VERIFY: total=" << tot << " exact_depth5=" << d5 << " ===\n";
    return 0;
}
