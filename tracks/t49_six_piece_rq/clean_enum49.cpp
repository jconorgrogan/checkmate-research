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

int main(int argc, char **argv) {
    if (argc < 3) {
        std::cerr << "Usage: clean_enum49 <retro_depth:4|6> <inv1> [inv2 ...]\n";
        return 1;
    }
    int rdepth = atoi(argv[1]);
    for (int ai = 2; ai < argc; ai++) {
        std::string id = argv[ai];
        assert(id.size() == 4);
        std::array<std::pair<Color, PieceType>, 4> pcs;
        for (int i = 0; i < 4; i++) pcs[i] = {char_to_col(id[i]), char_to_pt(id[i])};
        std::sort(pcs.begin(), pcs.end());
        int wcount = 0;
        for (auto &x : pcs) if (x.first == WHITE) wcount++;

        uint64_t geom = 0, st = 0, f1 = 0, f2 = 0, f3 = 0, f4 = 0, f5 = 0, f6 = 0, pass = 0;
        double t0 = omp_get_wtime();
        #pragma omp parallel reduction(+:geom,st,f1,f2,f3,f4,f5,f6,pass)
        {
            #pragma omp for schedule(dynamic, 1)
            for (int bk = 0; bk < 64; bk++) {
                uint64_t bk_att = king_attacks(bk);
                uint64_t base_wk = ~(bb_sq(bk) | bk_att);
                int sqs[4];
                auto dfs = [&](auto &&self, int d, uint64_t occ, uint64_t w_upper, bool has_chk) -> void {
                    auto [c, pt] = pcs[d];
                    uint64_t cand = (pt == PAWN ? ~(BB_RANK_1 | BB_RANK_8) : ~0ULL) & ~(occ | bb_sq(bk));
                    if (d > 0 && pcs[d] == pcs[d - 1]) cand &= ~(bb_sq(sqs[d - 1]) | (bb_sq(sqs[d - 1]) - 1));
                    if (c == WHITE && d == wcount - 1 && !has_chk) {
                        uint64_t chm = (pt == PAWN) ? pawn_attacks(BLACK, bk)
                                     : (pt == KNIGHT) ? knight_attacks(bk)
                                     : (pt == BISHOP) ? bishop_attacks(bk, 0)
                                     : (pt == ROOK) ? rook_attacks(bk, 0)
                                     : queen_attacks(bk, 0);
                        cand &= chm;
                    }
                    if (c == BLACK) {
                        uint64_t eu = bk_att & ~w_upper & ~occ;
                        int rem = 4 - d;
                        if (std::popcount(eu) > 3 + rem) return;
                    }
                    while (cand) {
                        int sq = std::countr_zero(cand); cand &= cand - 1;
                        sqs[d] = sq;
                        uint64_t nocc = occ | bb_sq(sq);
                        if (d < 3) {
                            uint64_t nw = w_upper; bool nc = has_chk;
                            if (c == WHITE) {
                                uint64_t a0 = (pt == PAWN) ? pawn_attacks(WHITE, sq)
                                            : (pt == KNIGHT) ? knight_attacks(sq)
                                            : (pt == BISHOP) ? bishop_attacks(sq, 0)
                                            : (pt == ROOK) ? rook_attacks(sq, 0)
                                            : queen_attacks(sq, 0);
                                nw |= a0;
                                if (a0 & bb_sq(bk)) nc = true;
                            }
                            self(self, d + 1, nocc, nw, nc);
                        } else {
                            // Compute White coverage ignoring K and k (overestimate)
                            uint64_t att = 0; bool chk = false;
                            for (int i = 0; i < wcount; i++) {
                                uint64_t occ_i = nocc ^ bb_sq(sqs[i]);
                                PieceType wpt = pcs[i].second;
                                uint64_t cv = (wpt == PAWN) ? pawn_attacks(WHITE, sqs[i])
                                            : (wpt == KNIGHT) ? knight_attacks(sqs[i])
                                            : (wpt == BISHOP) ? bishop_attacks(sqs[i], occ_i)
                                            : (wpt == ROOK) ? rook_attacks(sqs[i], occ_i)
                                            : queen_attacks(sqs[i], occ_i);
                                att |= cv;
                                if (cv & bb_sq(bk)) chk = true;
                            }
                            if (!chk) continue;
                            for (int i = wcount; i < 4; i++) att |= bb_sq(sqs[i]);
                            uint64_t wks = base_wk & ~nocc;
                            uint64_t open = bk_att & ~att;
                            while (open && wks) {
                                int e = std::countr_zero(open); open &= open - 1;
                                wks &= king_attacks(e);
                            }
                            if (!wks) continue;
                            Position pos = Position::empty();
                            pos.turn = BLACK;
                            pos.put_piece(bk, BLACK, KING);
                            for (int i = 0; i < 4; i++) pos.put_piece(sqs[i], pcs[i].first, pcs[i].second);
                            while (wks) {
                                int wk = std::countr_zero(wks); wks &= wks - 1;
                                pos.put_piece(wk, WHITE, KING);
                                if (!pos.in_check(WHITE) && pos.is_checkmate()) {
                                    geom++;
                                    if (!clean_static_ok(pos)) st++;
                                    else if (!clean_viable(pos, rdepth, true)) {
                                        if (!clean_viable(pos, 1, true)) f1++;
                                        else if (!clean_viable(pos, 2, true)) f2++;
                                        else if (!clean_viable(pos, 3, true)) f3++;
                                        else if (!clean_viable(pos, 4, true)) f4++;
                                        else if (rdepth >= 5 && !clean_viable(pos, 5, true)) f5++;
                                        else f6++;
                                    } else {
                                        pass++;
                                    }
                                }
                                pos.remove_piece(wk);
                            }
                        }
                    }
                };
                dfs(dfs, 0, 0, 0, false);
            }
        }
        std::cout << id << " CLEAN-ROOM: geom=" << geom << " st=" << st
                  << " f1..6=" << f1 << "/" << f2 << "/" << f3 << "/" << f4 << "/" << f5 << "/" << f6
                  << " pass=" << pass << " (" << std::fixed << std::setprecision(2)
                  << (omp_get_wtime() - t0) << "s)\n" << std::flush;
    }
    return 0;
}
