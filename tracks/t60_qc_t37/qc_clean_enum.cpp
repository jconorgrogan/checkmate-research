// SA-60 Independent Clean-Room 6-Piece Enumerator & False-Exclusion Cross-Checker
// Uses ONLY /Users/computer/checkmate-work/tracks/t20_cleanroom_qc/clean_chess.hpp (ZERO t37/t16 code!)
// Runs with 4 OpenMP threads and verifies exact geom, fail_static, fail1..5, pass5/6 on full K+P+B+... inventories.
#include "/Users/computer/checkmate-work/tracks/t20_cleanroom_qc/clean_chess.hpp"
#include <omp.h>
#include <algorithm>
#include <chrono>
#include <iomanip>
#include <iostream>
#include <string>
#include <vector>

using namespace clean_chess;

static bool match_files_dfs(const uint8_t *masks, int cnt, int idx, uint8_t used) {
    if (idx == cnt) return true;
    uint8_t avail = masks[idx] & ~used;
    while (avail) {
        int f = std::countr_zero(avail);
        avail &= avail - 1;
        if (match_files_dfs(masks, cnt, idx + 1, used | static_cast<uint8_t>(1u << f))) return true;
    }
    return false;
}

static bool clean_static_ok(const Position &pos) {
    if (pos.pieces(PAWN) & (BB_RANK_1 | BB_RANK_8)) return false;
    for (int ci = 0; ci < 2; ++ci) {
        Color c = (ci == 0) ? WHITE : BLACK;
        uint64_t ps = pos.pieces(c, PAWN);
        int n = std::popcount(ps);
        if (n > 8) return false;
        if (n >= 2) {
            uint8_t masks[8];
            int cnt = 0;
            while (ps) {
                int sq = std::countr_zero(ps);
                ps &= ps - 1;
                int f = sq_file(sq), r = sq_rank(sq);
                int d = (c == WHITE) ? (r - 1) : (6 - r);
                if (d < 0) return false;
                int lo = std::max(0, f - d), hi = std::min(7, f + d);
                uint8_t m = 0;
                for (int hf = lo; hf <= hi; ++hf) m |= static_cast<uint8_t>(1u << hf);
                masks[cnt++] = m;
            }
            if (!match_files_dfs(masks, cnt, 0, 0)) return false;
        }
    }
    uint64_t wp_home = pos.pieces(WHITE, PAWN) & BB_RANK_2;
    uint64_t bp_home = pos.pieces(BLACK, PAWN) & BB_RANK_7;
    for (int ci = 0; ci < 2; ++ci) {
        Color c = (ci == 0) ? WHITE : BLACK;
        uint64_t bs = pos.pieces(c, BISHOP);
        int own_back = (c == WHITE) ? 0 : 7;
        int opp_back = (c == WHITE) ? 7 : 0;
        while (bs) {
            int sq = std::countr_zero(bs);
            bs &= bs - 1;
            int f = sq_file(sq), r = sq_rank(sq);
            if (r == own_back && f != 2 && f != 5) {
                int in_r = (c == WHITE) ? 1 : 6;
                uint64_t own_hp = (c == WHITE) ? wp_home : bp_home;
                uint64_t need = 0;
                if (f > 0) need |= bb_sq(make_sq(f - 1, in_r));
                if (f < 7) need |= bb_sq(make_sq(f + 1, in_r));
                if ((own_hp & need) == need) return false;
            } else if (r == opp_back) {
                int in_r = (c == WHITE) ? 6 : 1;
                uint64_t opp_hp = (c == WHITE) ? bp_home : wp_home;
                uint64_t need = bb_sq(make_sq(f, in_r));
                if (f > 0) need |= bb_sq(make_sq(f - 1, in_r));
                if (f < 7) need |= bb_sq(make_sq(f + 1, in_r));
                if ((opp_hp & need) == need) return false;
            }
        }
    }
    return true;
}

static bool clean_root_ep_escape(const Position &mate_pos, int from_sq, int to_sq) {
    // Only when White double-pushed pawn from_sq -> to_sq to deliver checkmate
    if (mate_pos.turn != BLACK || mate_pos.piece_type_at(to_sq) != PAWN || mate_pos.color_at(to_sq) != WHITE)
        return false;
    if (to_sq - from_sq != 16) return false;
    Position ep_pos = mate_pos;
    ep_pos.ep_square = static_cast<int8_t>(to_sq - 8);
    return ep_pos.has_legal_en_passant();
}

template <class Callback>
static bool clean_unmoves(const Position &pos, int must_ep_sq, bool root_mate_check, Callback cb) {
    Color opp = pos.turn;
    Color mover = !opp;
    if (pos.in_check(mover)) return false;

    if (must_ep_sq != NO_SQ) {
        if (!pos.has_piece(must_ep_sq) || pos.color_at(must_ep_sq) != mover || pos.piece_type_at(must_ep_sq) != PAWN)
            return false;
        int step = (mover == WHITE) ? -8 : 8;
        int mid = must_ep_sq + step;
        int orig = must_ep_sq + 2 * step;
        int home_r = (mover == WHITE) ? 1 : 6;
        if (orig < 0 || orig >= 64 || sq_rank(orig) != home_r) return false;
        if (pos.has_piece(mid) || pos.has_piece(orig)) return false;
        Position prev = pos;
        prev.remove_piece(must_ep_sq);
        prev.put_piece(orig, mover, PAWN);
        prev.turn = mover;
        prev.ep_square = NO_SQ;
        if (!prev.in_check(opp) && prev.is_legal(Move(orig, must_ep_sq))) {
            if (cb(prev, NO_SQ)) return true;
        }
        return false;
    }

    // Fast checker pruning for quiet/normal unmoves (sound because any remaining checker must be blocked by `from`)
    uint64_t checkers = pos.attackers_to(pos.king_square(opp), pos.occ_all, mover);

    static constexpr PieceType VICTIMS[5] = {KNIGHT, ROOK, BISHOP, QUEEN, PAWN};
    uint64_t own = pos.occ[mover];
    while (own) {
        int to = std::countr_zero(own);
        own &= own - 1;
        PieceType pt = pos.piece_type_at(to);
        int tf = sq_file(to), tr = sq_rank(to);

        // Quick prune: if >2 checkers, impossible; if 2 checkers and `to` isn't one of them, impossible (cannot block 2 lines simultaneously unless single square intersection; check directly!)
        uint64_t other_chk = checkers & ~bb_sq(to);

        auto try_prev = [&](const Position &prev, int from_sq, bool is_double_push, int next_must_ep) -> bool {
            if (prev.in_check(opp)) return false;
            if (root_mate_check && is_double_push && clean_root_ep_escape(pos, from_sq, to)) return false;
            return cb(prev, next_must_ep);
        };

        if (pt == PAWN) {
            int dr = (mover == WHITE) ? -1 : 1;
            // Quiet push 1 or 2
            if (tr + dr >= 1 && tr + dr <= 6) {
                int s1 = make_sq(tf, tr + dr);
                if (!pos.has_piece(s1)) {
                    Position prev = pos;
                    prev.remove_piece(to);
                    prev.put_piece(s1, mover, PAWN);
                    prev.turn = mover; prev.ep_square = NO_SQ;
                    if (try_prev(prev, s1, false, NO_SQ)) return true;
                    if ((mover == WHITE && tr == 3) || (mover == BLACK && tr == 4)) {
                        int s2 = make_sq(tf, tr + 2 * dr);
                        if (!pos.has_piece(s2)) {
                            Position prev2 = pos;
                            prev2.remove_piece(to);
                            prev2.put_piece(s2, mover, PAWN);
                            prev2.turn = mover; prev2.ep_square = NO_SQ;
                            if (try_prev(prev2, s2, true, NO_SQ)) return true;
                        }
                    }
                }
            }
            // Diagonal captures + EP
            for (int df : {-1, 1}) {
                int nf = tf + df, nr = tr + dr;
                if (nf < 0 || nf >= 8 || nr < 1 || nr > 6) continue;
                int sc = make_sq(nf, nr);
                if (pos.has_piece(sc)) continue;
                for (PieceType vt : VICTIMS) {
                    if (vt == PAWN && (tr == 0 || tr == 7)) continue;
                    Position prev = pos;
                    prev.put_piece(to, opp, vt);
                    prev.put_piece(sc, mover, PAWN);
                    prev.turn = mover; prev.ep_square = NO_SQ;
                    if (try_prev(prev, sc, false, NO_SQ)) return true;
                }
                if ((mover == WHITE && tr == 5) || (mover == BLACK && tr == 2)) {
                    int vic_sq = make_sq(tf, tr + dr);
                    int home_sq = make_sq(tf, tr - dr);
                    if (!pos.has_piece(vic_sq) && !pos.has_piece(home_sq)) {
                        Position prev = pos;
                        prev.remove_piece(to);
                        prev.put_piece(sc, mover, PAWN);
                        prev.put_piece(vic_sq, opp, PAWN);
                        prev.turn = mover; prev.ep_square = static_cast<int8_t>(to);
                        if (try_prev(prev, sc, false, vic_sq)) return true;
                    }
                }
            }
        } else {
            // Promo unmove
            if (pt >= KNIGHT && pt <= QUEEN) {
                int pr_r = (mover == WHITE) ? 7 : 0;
                int fr_r = (mover == WHITE) ? 6 : 1;
                if (tr == pr_r) {
                    int s0 = make_sq(tf, fr_r);
                    if (!pos.has_piece(s0)) {
                        Position prev = pos;
                        prev.remove_piece(to);
                        prev.put_piece(s0, mover, PAWN);
                        prev.turn = mover; prev.ep_square = NO_SQ;
                        if (try_prev(prev, s0, false, NO_SQ)) return true;
                    }
                    for (int df : {-1, 1}) {
                        int nf = tf + df;
                        if (nf < 0 || nf >= 8) continue;
                        int sc = make_sq(nf, fr_r);
                        if (pos.has_piece(sc)) continue;
                        for (PieceType vt : VICTIMS) {
                            if (vt == PAWN) continue; // tr is 0 or 7
                            Position prev = pos;
                            prev.put_piece(to, opp, vt);
                            prev.put_piece(sc, mover, PAWN);
                            prev.turn = mover; prev.ep_square = NO_SQ;
                            if (try_prev(prev, sc, false, NO_SQ)) return true;
                        }
                    }
                }
            }
            uint64_t srcs = 0;
            if (pt == KING) srcs = king_attacks(to);
            else if (pt == KNIGHT) srcs = knight_attacks(to);
            else if (pt == BISHOP) srcs = bishop_attacks(to, pos.occ_all);
            else if (pt == ROOK) srcs = rook_attacks(to, pos.occ_all);
            else if (pt == QUEEN) srcs = queen_attacks(to, pos.occ_all);
            srcs &= ~pos.occ_all;
            // If there is another non-sliding checker, moving `to` cannot block it -> skip non-EP!
            if (other_chk) {
                // Only squares that could block all remaining checkers matter; check directly in try_prev (fast enough)
                // Actually skip immediately if any other_chk is non-slider (pawn/knight/king)
                uint64_t non_sl = other_chk & (pos.pieces(mover, PAWN) | pos.pieces(mover, KNIGHT) | pos.pieces(mover, KING));
                if (non_sl) srcs = 0;
            }
            while (srcs) {
                int s0 = std::countr_zero(srcs);
                srcs &= srcs - 1;
                Position prev = pos;
                prev.remove_piece(to);
                prev.put_piece(s0, mover, pt);
                prev.turn = mover; prev.ep_square = NO_SQ;
                if (try_prev(prev, s0, false, NO_SQ)) return true;
                for (PieceType vt : VICTIMS) {
                    if (vt == PAWN && (tr == 0 || tr == 7)) continue;
                    Position prevc = pos;
                    prevc.put_piece(to, opp, vt);
                    prevc.put_piece(s0, mover, pt);
                    prevc.turn = mover; prevc.ep_square = NO_SQ;
                    if (try_prev(prevc, s0, false, NO_SQ)) return true;
                }
            }
        }
    }

    // Un-castling (only when castling rights are 0 for mover, which is always true for placement-only)
    int ks = pos.king_square(mover);
    int base = (mover == WHITE) ? 0 : 56;
    if (ks == base + 6 || ks == base + 2) {
        bool kingside = (ks == base + 6);
        int mid = base + (kingside ? 5 : 3);
        int home = base + (kingside ? 7 : 0);
        int e_sq = base + 4;
        bool b_clear = kingside ? true : !pos.has_piece(base + 1);
        if (b_clear && !pos.has_piece(home) && !pos.has_piece(e_sq) &&
            pos.has_piece(mid) && pos.color_at(mid) == mover && pos.piece_type_at(mid) == ROOK) {
            Position prev = pos;
            prev.remove_piece(ks);
            prev.remove_piece(mid);
            prev.put_piece(e_sq, mover, KING);
            prev.put_piece(home, mover, ROOK);
            prev.turn = mover;
            prev.ep_square = NO_SQ;
            uint8_t add_cr = (mover == WHITE) ? (kingside ? CR_WK : CR_WQ) : (kingside ? CR_BK : CR_BQ);
            prev.castling |= add_cr;
            if (!prev.in_check(opp) && prev.is_legal(Move(e_sq, ks))) {
                if (cb(prev, NO_SQ)) return true;
            }
        }
    }
    return false;
}

static bool has_clean_hist(const Position &pos, int depth, int must_ep, bool root) {
    if (!clean_static_ok(pos)) return false;
    if (depth == 0) return true;
    return clean_unmoves(pos, must_ep, root, [&](const Position &prev, int nep) {
        return has_clean_hist(prev, depth - 1, nep, false);
    });
}

static PieceType char_to_pt(char c) {
    switch (std::tolower(static_cast<unsigned char>(c))) {
        case 'p': return PAWN;
        case 'n': return KNIGHT;
        case 'b': return BISHOP;
        case 'r': return ROOK;
        case 'q': return QUEEN;
        default: throw std::invalid_argument("bad piece char");
    }
}

static uint64_t empty_attack_from_bk(PieceType pt, Color c, int bk) {
    // Squares from which piece (c, pt) can attack bk on an empty board
    if (pt == PAWN) return pawn_attacks(!c, bk) & ~(BB_RANK_1 | BB_RANK_8);
    if (pt == KNIGHT) return knight_attacks(bk);
    if (pt == BISHOP) return bishop_attacks(bk, 0);
    if (pt == ROOK) return rook_attacks(bk, 0);
    if (pt == QUEEN) return queen_attacks(bk, 0);
    return 0;
}

static uint64_t piece_atk_occ(PieceType pt, Color c, int sq, uint64_t occ) {
    if (pt == PAWN) return pawn_attacks(c, sq);
    if (pt == KNIGHT) return knight_attacks(sq);
    if (pt == BISHOP) return bishop_attacks(sq, occ);
    if (pt == ROOK) return rook_attacks(sq, occ);
    if (pt == QUEEN) return queen_attacks(sq, occ);
    return 0;
}

struct EnumSpec {
    std::string inv;
    long long exp_geom, exp_st, exp_f1, exp_f2, exp_f3, exp_f4, exp_f5, exp_pass;
    int max_depth; // 5 or 6
};

static void run_clean_enum(const EnumSpec &sp) {
    auto t0 = std::chrono::steady_clock::now();
    Color cols[4];
    PieceType pts[4];
    uint64_t masks[4];
    int nw = 0;
    for (int i = 0; i < 4; ++i) {
        cols[i] = std::isupper(static_cast<unsigned char>(sp.inv[i])) ? WHITE : BLACK;
        pts[i] = char_to_pt(sp.inv[i]);
        masks[i] = (pts[i] == PAWN) ? ~(BB_RANK_1 | BB_RANK_8) : ~0ULL;
        if (cols[i] == WHITE) nw++;
    }
    // Note: White pieces come first in canonical order (nw in {2,3,4}), identical pieces consecutive.
    struct Task { int bk; int s0; };
    std::vector<Task> tasks;
    for (int bk = 0; bk < 64; ++bk) {
        uint64_t m0 = masks[0] & ~bb_sq(bk);
        while (m0) {
            int s0 = std::countr_zero(m0);
            m0 &= m0 - 1;
            tasks.push_back({bk, s0});
        }
    }

    long long geom = 0, st = 0, f1 = 0, f2 = 0, f3 = 0, f4 = 0, f5 = 0, f6 = 0, pass = 0;

    #pragma omp parallel reduction(+:geom,st,f1,f2,f3,f4,f5,f6,pass)
    {
        Position pos = Position::empty();
        pos.turn = BLACK;

        #pragma omp for schedule(dynamic, 8)
        for (size_t ti = 0; ti < tasks.size(); ++ti) {
            int bk = tasks[ti].bk;
            int s0 = tasks[ti].s0;
            uint64_t b_bk = bb_sq(bk), b0 = bb_sq(s0);
            uint64_t chk_m[4];
            for (int i = 0; i < nw; ++i) chk_m[i] = empty_attack_from_bk(pts[i], WHITE, bk);
            bool c0 = (chk_m[0] & b0) != 0;

            uint64_t m1 = masks[1] & ~(b_bk | b0);
            if (cols[0] == cols[1] && pts[0] == pts[1]) m1 &= ~(b0 | (b0 - 1));
            if (nw == 2 && !c0) m1 &= chk_m[1];

            while (m1) {
                int s1 = std::countr_zero(m1); m1 &= m1 - 1;
                uint64_t b1 = bb_sq(s1);
                bool c01 = c0 || (nw > 1 && (chk_m[1] & b1) != 0);

                uint64_t m2 = masks[2] & ~(b_bk | b0 | b1);
                if (cols[1] == cols[2] && pts[1] == pts[2]) m2 &= ~(b1 | (b1 - 1));
                if (nw == 3 && !c01) m2 &= chk_m[2];

                while (m2) {
                    int s2 = std::countr_zero(m2); m2 &= m2 - 1;
                    uint64_t b2 = bb_sq(s2);
                    bool c012 = c01 || (nw > 2 && (chk_m[2] & b2) != 0);

                    uint64_t m3 = masks[3] & ~(b_bk | b0 | b1 | b2);
                    if (cols[2] == cols[3] && pts[2] == pts[3]) m3 &= ~(b2 | (b2 - 1));
                    if (nw == 4 && !c012) m3 &= chk_m[3];

                    while (m3) {
                        int s3 = std::countr_zero(m3); m3 &= m3 - 1;
                        uint64_t b3 = bb_sq(s3);
                        uint64_t occ4 = b0 | b1 | b2 | b3; // WITHOUT bk so White slider rays pass through bk for flight squares!
                        uint64_t occ_b = 0;
                        if (cols[2] == BLACK) occ_b |= b2;
                        if (cols[3] == BLACK) occ_b |= b3;

                        uint64_t watk = piece_atk_occ(pts[0], WHITE, s0, occ4)
                                      | piece_atk_occ(pts[1], WHITE, s1, occ4);
                        if (nw >= 3) watk |= piece_atk_occ(pts[2], WHITE, s2, occ4);
                        if (nw >= 4) watk |= piece_atk_occ(pts[3], WHITE, s3, occ4);
                        if (!(watk & b_bk)) continue;

                        // Sound WK filter: any flight square in king_attacks(bk) not occupied by Black and not attacked by White4 MUST be attacked by WK!
                        uint64_t open = king_attacks(bk) & ~(occ_b | watk);
                        uint64_t wk_cand = ~(occ4 | b_bk | king_attacks(bk));
                        while (open && wk_cand) {
                            int fl = std::countr_zero(open);
                            open &= open - 1;
                            wk_cand &= king_attacks(fl);
                        }
                        if (!wk_cand) continue;

                        pos.clear();
                        pos.turn = BLACK;
                        pos.put_piece(bk, BLACK, KING);
                        pos.put_piece(s0, cols[0], pts[0]);
                        pos.put_piece(s1, cols[1], pts[1]);
                        pos.put_piece(s2, cols[2], pts[2]);
                        pos.put_piece(s3, cols[3], pts[3]);

                        while (wk_cand) {
                            int wk = std::countr_zero(wk_cand);
                            wk_cand &= wk_cand - 1;
                            pos.put_piece(wk, WHITE, KING);
                            if (!pos.in_check(WHITE) && pos.is_checkmate()) {
                                geom++;
                                if (!clean_static_ok(pos)) st++;
                                else if (!has_clean_hist(pos, 1, NO_SQ, true)) f1++;
                                else if (!has_clean_hist(pos, 2, NO_SQ, true)) f2++;
                                else if (!has_clean_hist(pos, 3, NO_SQ, true)) f3++;
                                else if (!has_clean_hist(pos, 4, NO_SQ, true)) f4++;
                                else if (sp.max_depth >= 5 && !has_clean_hist(pos, 5, NO_SQ, true)) f5++;
                                else if (sp.max_depth >= 6 && !has_clean_hist(pos, 6, NO_SQ, true)) f6++;
                                else pass++;
                            }
                            pos.remove_piece(wk);
                        }
                    }
                }
            }
        }
    }

    double secs = std::chrono::duration<double>(std::chrono::steady_clock::now() - t0).count();
    bool exact_match = (geom == sp.exp_geom && st == sp.exp_st && f1 == sp.exp_f1 &&
                        f2 == sp.exp_f2 && f3 == sp.exp_f3 && f4 == sp.exp_f4 &&
                        f5 == sp.exp_f5 && f6 == 0 && pass == sp.exp_pass);
    std::cout << sp.inv << " | geom=" << geom << " st=" << st
              << " f1=" << f1 << " f2=" << f2 << " f3=" << f3 << " f4=" << f4
              << " f5=" << f5 << " f6=" << f6 << " pass=" << pass
              << " | " << (exact_match ? "EXACT 0 DIFF" : "MISMATCH!!!")
              << " (" << std::fixed << std::setprecision(2) << secs << "s)" << std::endl;
    if (!exact_match) {
        std::cout << "  EXPECTED: geom=" << sp.exp_geom << " st=" << sp.exp_st
                  << " f1=" << sp.exp_f1 << " f2=" << sp.exp_f2 << " f3=" << sp.exp_f3
                  << " f4=" << sp.exp_f4 << " f5=" << sp.exp_f5 << " pass=" << sp.exp_pass << std::endl;
    }
}

int main() {
    omp_set_num_threads(4);
    std::vector<EnumSpec> specs = {
        {"PBrr",  114726,    0,   4144,   0,    0,   0,  0,  110582, 5},
        {"PBpq",  257858,    2,   8378,   0,    0,   0,  0,  249478, 5},
        {"PBpp",  345800,    8,  10658,  28,    0,   8,  0,  335098, 5},
        {"PPPB",  419590,   84,  15894,  14,  436,   2,  2,  403158, 6},
        {"PPBr",  430872,    2,  14830,   0,    0,   0,  0,  416040, 5},
        {"PPBp",  689098,   18,  23606, 212,   42,  72,  0,  665148, 5},
        {"PPNB", 1999772,  432,  80578, 130, 1472,   2,  2, 1917156, 6},
        {"PNBp", 2399978,  324,  74472, 216,  210,  60,  0, 2324696, 5},
        {"PBBp", 4415440, 1138, 158734, 416,   98, 102,  0, 4254952, 5},
    };
    long long tot_geom = 0;
    for (const auto &sp : specs) {
        run_clean_enum(sp);
        tot_geom += sp.exp_geom;
    }
    std::cout << "CLEAN-ROOM ENUM COMPLETE across " << specs.size() << " full inventories (" << tot_geom << " geom checkmates)\n";
    return 0;
}
