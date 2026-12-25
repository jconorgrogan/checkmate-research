// SA-44 Clean-Room Independent Enumerator + False-Exclusion Hunter!
// Uses clean_chess.hpp (ZERO bitboard/mating/reverse code from engine.h!) to:
//  1. Independently enumerate FULL geometric checkmate counts for 15 diverse inventories
//     across Priority 1 (KB, KR, KQ) and Priority 2 (w=2, w=3, w=4).
//  2. Cross-check EVERY exclusion (fail_static, fail1, fail2, fail3) produced by engine.h
//     on tricky inventories (Bppp, Bppb, Bpbb, Rqqq, NBpp, NBpb, NNNB, BBBB) against a
//     completely independent clean_chess.hpp retrograde + static-legality checker!
#include "/Users/computer/checkmate-work/tracks/t20_cleanroom_qc/clean_chess.hpp"
#include <algorithm>
#include <atomic>
#include <cassert>
#include <cmath>
#include <cstdint>
#include <iomanip>
#include <iostream>
#include <omp.h>
#include <string>
#include <vector>

using namespace clean_chess;

// Clean-room independent static necessary checks (zero code shared with engine.h)
static bool clean_static_ok(const Position &p) {
    // 1. Promotion supply per color
    for (int ci = 0; ci < 2; ++ci) {
        Color c = static_cast<Color>(ci);
        int np = std::popcount(p.pieces(c, PAWN));
        int nn = std::popcount(p.pieces(c, KNIGHT));
        int nr = std::popcount(p.pieces(c, ROOK));
        int nq = std::popcount(p.pieces(c, QUEEN));
        int nbl = std::popcount(p.pieces(c, BISHOP) & BB_LIGHT_SQUARES);
        int nbd = std::popcount(p.pieces(c, BISHOP) & BB_DARK_SQUARES);
        int promos = std::max(0, nn - 2) + std::max(0, nr - 2) + std::max(0, nq - 1)
                   + std::max(0, nbl - 1) + std::max(0, nbd - 1);
        if (np + promos > 8) return false;
    }
    // 2. Pawn distinct home files (exact maximum bipartite matching via DFS augmenting paths)
    for (int ci = 0; ci < 2; ++ci) {
        Color c = static_cast<Color>(ci);
        uint64_t pb = p.pieces(c, PAWN);
        int np = std::popcount(pb);
        if (np <= 1) continue;
        if (np > 8) return false;
        int L[8], R[8], idx = 0;
        while (pb) {
            int sq = std::countr_zero(pb); pb &= pb - 1;
            int f = sq_file(sq), r = sq_rank(sq);
            int adv = (c == WHITE) ? (r - 1) : (6 - r);
            L[idx] = std::max(0, f - adv);
            R[idx] = std::min(7, f + adv);
            idx++;
        }
        int match_f[8];
        std::fill(match_f, match_f + 8, -1);
        for (int i = 0; i < np; ++i) {
            bool vis[8]{};
            auto aug = [&](auto &&self, int u) -> bool {
                for (int f = L[u]; f <= R[u]; ++f) {
                    if (vis[f]) continue;
                    vis[f] = true;
                    if (match_f[f] == -1 || self(self, match_f[f])) {
                        match_f[f] = u;
                        return true;
                    }
                }
                return false;
            };
            if (!aug(aug, i)) return false;
        }
    }
    // 3. Back-rank bishop traps (own back rank + enemy back rank)
    uint64_t wp2 = p.pieces(WHITE, PAWN) & BB_RANK_2;
    uint64_t bp7 = p.pieces(BLACK, PAWN) & BB_RANK_7;
    for (int ci = 0; ci < 2; ++ci) {
        Color c = static_cast<Color>(ci);
        uint64_t bs = p.pieces(c, BISHOP);
        while (bs) {
            int sq = std::countr_zero(bs); bs &= bs - 1;
            int f = sq_file(sq), r = sq_rank(sq);
            int own_r = (c == WHITE) ? 0 : 7;
            int own_pr = (c == WHITE) ? 1 : 6;
            uint64_t own_hp = (c == WHITE) ? wp2 : bp7;
            if (r == own_r && f != 2 && f != 5) {
                bool blk_l = (f == 0) || (own_hp & bb_sq(make_sq(f - 1, own_pr)));
                bool blk_r = (f == 7) || (own_hp & bb_sq(make_sq(f + 1, own_pr)));
                if (blk_l && blk_r) return false;
            }
            int ene_r = (c == WHITE) ? 7 : 0;
            int ene_pr = (c == WHITE) ? 6 : 1;
            uint64_t ene_hp = (c == WHITE) ? bp7 : wp2;
            if (r == ene_r) {
                bool blk_m = (ene_hp & bb_sq(make_sq(f, ene_pr))) != 0;
                bool blk_l = (f == 0) || (ene_hp & bb_sq(make_sq(f - 1, ene_pr)));
                bool blk_r = (f == 7) || (ene_hp & bb_sq(make_sq(f + 1, ene_pr)));
                if (blk_m && blk_l && blk_r) return false;
            }
        }
    }
    return true;
}

static bool clean_locally_valid(const Position &p) {
    if (std::popcount(p.pieces(WHITE, KING)) != 1) return false;
    if (std::popcount(p.pieces(BLACK, KING)) != 1) return false;
    int wk = p.king_square(WHITE), bk = p.king_square(BLACK);
    if (std::max(std::abs(sq_file(wk) - sq_file(bk)), std::abs(sq_rank(wk) - sq_rank(bk))) <= 1) return false;
    if (p.pieces(PAWN) & (BB_RANK_1 | BB_RANK_8)) return false;
    if (p.in_check(!p.turn)) return false;
    return true;
}

// Clean-room viable(depth) using clean_chess::Position forward legality check!
static bool clean_viable(const Position &cur, int depth, int forced_ep_sq = NO_SQ, bool is_root = true) {
    if (!clean_static_ok(cur)) return false;
    if (depth == 0) return true;

    const Color mover = !cur.turn;
    const Color opp = cur.turn;

    if (forced_ep_sq != NO_SQ) {
        int step = (mover == WHITE) ? -16 : 16;
        int from_sq = forced_ep_sq + step;
        int mid_sq = forced_ep_sq + step / 2;
        if (from_sq < 0 || from_sq >= 64) return false;
        if (cur.has_piece(from_sq) || cur.has_piece(mid_sq)) return false;
        if (sq_rank(from_sq) != (mover == WHITE ? 1 : 6)) return false;
        Position pred = cur;
        pred.remove_piece(forced_ep_sq);
        pred.put_piece(from_sq, mover, PAWN);
        pred.turn = mover;
        pred.castling = CR_NONE;
        pred.ep_square = NO_SQ;
        if (clean_locally_valid(pred) && pred.is_legal(Move(from_sq, forced_ep_sq))) {
            return clean_viable(pred, depth - 1, NO_SQ, false);
        }
        return false;
    }

    const int promo_rank = (mover == WHITE) ? 7 : 0;
    const int ep_dest_rank = (mover == WHITE) ? 5 : 2;
    const int opp_ks = cur.king_square(opp);
    const uint64_t checkers = cur.attackers_to(opp_ks, cur.occ_all, mover);

    // 1. Ordinary / capture / promotion moves
    uint64_t movers_bb = cur.occ[mover];
    while (movers_bb) {
        int to_sq = std::countr_zero(movers_bb);
        movers_bb &= movers_bb - 1;
        PieceType cur_pt = cur.piece_type_at(to_sq);
        // Fast sound check: if there is an attacker of opp_ks other than to_sq, and we're not doing EP,
        // from_sq must block every other checker (only prune when >=2 non-to_sq checkers or non-EP)
        bool could_be_ep = (cur_pt == PAWN && sq_rank(to_sq) == ep_dest_rank);
        uint64_t other_chk = checkers & ~bb_sq(to_sq);

        int n_pre = 1;
        PieceType pre_pts[2] = {cur_pt, PAWN};
        if (cur_pt != KING && cur_pt != PAWN && sq_rank(to_sq) == promo_rank) n_pre = 2;

        for (int pi = 0; pi < n_pre; ++pi) {
            PieceType pt = pre_pts[pi];
            bool is_promo = (pt != cur_pt);
            uint64_t origins = 0;
            uint64_t occ_wo = cur.occ_all ^ bb_sq(to_sq);
            if (pt == KNIGHT) origins = knight_attacks(to_sq);
            else if (pt == KING) origins = king_attacks(to_sq);
            else if (pt == BISHOP) origins = bishop_attacks(to_sq, occ_wo);
            else if (pt == ROOK) origins = rook_attacks(to_sq, occ_wo);
            else if (pt == QUEEN) origins = queen_attacks(to_sq, occ_wo);
            else if (pt == PAWN) {
                // Reverse pushes + captures
                int back = (mover == WHITE) ? -8 : 8;
                int s1 = to_sq + back;
                if (s1 >= 0 && s1 < 64 && !cur.has_piece(s1)) {
                    origins |= bb_sq(s1);
                    int s2 = s1 + back;
                    if (sq_rank(to_sq) == (mover == WHITE ? 3 : 4) && !cur.has_piece(s2)) {
                        origins |= bb_sq(s2);
                    }
                }
                origins |= pawn_attacks(opp, to_sq);
                origins &= ~(BB_RANK_1 | BB_RANK_8);
            }
            origins &= ~cur.occ_all;

            while (origins) {
                int from_sq = std::countr_zero(origins);
                origins &= origins - 1;
                bool same_file = (sq_file(from_sq) == sq_file(to_sq));

                // Quiet
                if (pt != PAWN || same_file) {
                    Position pred = cur;
                    pred.remove_piece(to_sq);
                    pred.put_piece(from_sq, mover, pt);
                    pred.turn = mover;
                    pred.castling = CR_NONE;
                    pred.ep_square = NO_SQ;
                    if (clean_locally_valid(pred)) {
                        Move m(from_sq, to_sq, is_promo ? cur_pt : NONE);
                        if (pred.is_legal(m)) {
                            bool ok_ep = true;
                            if (is_root && pt == PAWN && std::abs(to_sq - from_sq) == 16) {
                                Position after = pred.push(m);
                                if (!after.is_checkmate()) ok_ep = false;
                            }
                            if (ok_ep && clean_viable(pred, depth - 1, NO_SQ, false)) return true;
                        }
                    }
                    if (pt == PAWN) continue;
                }
                // Captures (only if !other_chk or from_sq blocks it — just let clean_locally_valid verify!)
                if (pt == PAWN && same_file) continue;
                static const PieceType VICS[5] = {KNIGHT, ROOK, BISHOP, QUEEN, PAWN};
                for (PieceType vpt : VICS) {
                    if (vpt == PAWN && (sq_rank(to_sq) == 0 || sq_rank(to_sq) == 7)) continue;
                    Position pred = cur;
                    pred.remove_piece(to_sq);
                    pred.put_piece(from_sq, mover, pt);
                    pred.put_piece(to_sq, opp, vpt);
                    pred.turn = mover;
                    pred.castling = CR_NONE;
                    pred.ep_square = NO_SQ;
                    if (!clean_locally_valid(pred)) break; // opp check doesn't depend on vpt!
                    Move m(from_sq, to_sq, is_promo ? cur_pt : NONE);
                    if (pred.is_legal(m)) {
                        if (clean_viable(pred, depth - 1, NO_SQ, false)) return true;
                    }
                }
                // En passant
                if (could_be_ep && pt == PAWN && !same_file) {
                    int back = (mover == WHITE) ? -8 : 8;
                    int cap_sq = to_sq + back;
                    int dbl_from = to_sq - back;
                    if (!cur.has_piece(cap_sq) && !cur.has_piece(dbl_from)) {
                        Position pred = cur;
                        pred.remove_piece(to_sq);
                        pred.put_piece(from_sq, mover, PAWN);
                        pred.put_piece(cap_sq, opp, PAWN);
                        pred.turn = mover;
                        pred.castling = CR_NONE;
                        pred.ep_square = static_cast<int8_t>(to_sq);
                        if (clean_locally_valid(pred) && pred.is_legal(Move(from_sq, to_sq))) {
                            pred.ep_square = NO_SQ;
                            if (clean_viable(pred, depth - 1, cap_sq, false)) return true;
                        }
                    }
                }
            }
        }
    }

    // 2. Castling unmove
    int base = (mover == WHITE) ? 0 : 56;
    int ks = cur.king_square(mover);
    if (ks == base + 6 || ks == base + 2) {
        bool king_side = (ks == base + 6);
        int r_mid = base + (king_side ? 5 : 3);
        int r_home = base + (king_side ? 7 : 0);
        int k_home = base + 4;
        if (cur.has_piece(r_mid) && cur.color_at(r_mid) == mover && cur.piece_type_at(r_mid) == ROOK &&
            !cur.has_piece(k_home) && !cur.has_piece(r_home) &&
            (king_side || !cur.has_piece(base + 1))) {
            Position pred = cur;
            pred.remove_piece(ks);
            pred.remove_piece(r_mid);
            pred.put_piece(k_home, mover, KING);
            pred.put_piece(r_home, mover, ROOK);
            pred.turn = mover;
            pred.ep_square = NO_SQ;
            pred.castling = (mover == WHITE) ? (king_side ? CR_WK : CR_WQ) : (king_side ? CR_BK : CR_BQ);
            if (clean_locally_valid(pred) && pred.is_legal(Move(k_home, ks))) {
                pred.castling = CR_NONE;
                if (clean_viable(pred, depth - 1, NO_SQ, false)) return true;
            }
        }
    }
    return false;
}

struct PieceSpec { Color c; PieceType pt; };

static PieceSpec parse_ch(char ch) {
    Color c = std::isupper(static_cast<unsigned char>(ch)) ? WHITE : BLACK;
    switch (std::tolower(static_cast<unsigned char>(ch))) {
        case 'p': return {c, PAWN};
        case 'n': return {c, KNIGHT};
        case 'b': return {c, BISHOP};
        case 'r': return {c, ROOK};
        case 'q': return {c, QUEEN};
    }
    assert(false);
    return {WHITE, NONE};
}

struct CleanCounts {
    uint64_t geom = 0, st = 0, f1 = 0, f2 = 0, f3 = 0, f4 = 0, pass4 = 0;
};

// Pure clean_chess.hpp 6-piece enumerator (uses Position::is_checkmate() directly!)
static CleanCounts clean_enum_inv(const std::string &inv, bool do_retro) {
    assert(inv.size() == 4);
    PieceSpec p4[4];
    for (int i = 0; i < 4; ++i) p4[i] = parse_ch(inv[i]);
    // Ensure sorted canonical order (white first, same types adjacent)
    int wcount = 0;
    for (int i = 0; i < 4; ++i) if (p4[i].c == WHITE) wcount++;
    uint64_t mask[4];
    for (int i = 0; i < 4; ++i) {
        mask[i] = (p4[i].pt == PAWN) ? ~(BB_RANK_1 | BB_RANK_8) : ~0ULL;
    }

    // Empty-board attacks helper for sound upper-bound pruning ONLY (never drops a mate!)
    auto empty_att = [](PieceSpec ps, int sq) -> uint64_t {
        switch (ps.pt) {
            case PAWN: return pawn_attacks(ps.c, sq);
            case KNIGHT: return knight_attacks(sq);
            case BISHOP: return bishop_attacks(sq, 0);
            case ROOK: return rook_attacks(sq, 0);
            case QUEEN: return queen_attacks(sq, 0);
            default: return 0;
        }
    };
    auto empty_chk_from = [&](PieceSpec ps, int bk) -> uint64_t {
        if (ps.pt == PAWN) return pawn_attacks(!ps.c, bk);
        return empty_att(ps, bk);
    };

    CleanCounts tot;
    #pragma omp parallel
    {
        CleanCounts loc;
        int sq4[4]{};
        #pragma omp for schedule(dynamic, 1)
        for (int bk = 0; bk < 64; ++bk) {
            uint64_t bk_nbrs = king_attacks(bk);
            uint64_t base_wk = ~(bb_sq(bk) | bk_nbrs);

            auto dfs = [&](auto &&self, int d, uint64_t occ_nonk, uint64_t w_att_hi, bool has_chk) -> void {
                PieceSpec ps = p4[d];
                uint64_t cand = mask[d] & ~(occ_nonk | bb_sq(bk));
                if (d > 0 && p4[d].c == p4[d - 1].c && p4[d].pt == p4[d - 1].pt) {
                    int prev = sq4[d - 1];
                    cand &= ~(bb_sq(prev) | (bb_sq(prev) - 1));
                }
                if (ps.c == WHITE && d == wcount - 1 && !has_chk) {
                    cand &= empty_chk_from(ps, bk);
                }
                if (ps.c == BLACK) {
                    uint64_t uncov = bk_nbrs & ~w_att_hi & ~occ_nonk;
                    int rem_b = 4 - d;
                    if (std::popcount(uncov) > 3 + rem_b) return;
                }
                while (cand) {
                    int sq = std::countr_zero(cand);
                    cand &= cand - 1;
                    sq4[d] = sq;
                    uint64_t nocc = occ_nonk | bb_sq(sq);
                    if (d < 3) {
                        uint64_t nw = w_att_hi;
                        bool nc = has_chk;
                        if (ps.c == WHITE) {
                            uint64_t ea = empty_att(ps, sq);
                            nw |= ea;
                            if (ea & bb_sq(bk)) nc = true;
                        }
                        self(self, d + 1, nocc, nw, nc);
                    } else {
                        // Compute exact attacks of White non-king pieces (ignoring wk for sound superset)
                        uint64_t att = 0;
                        bool chk = false;
                        for (int i = 0; i < wcount; ++i) {
                            uint64_t o_wo = nocc ^ bb_sq(sq4[i]);
                            uint64_t cv = 0;
                            if (p4[i].pt == PAWN) cv = pawn_attacks(WHITE, sq4[i]);
                            else if (p4[i].pt == KNIGHT) cv = knight_attacks(sq4[i]);
                            else if (p4[i].pt == BISHOP) cv = bishop_attacks(sq4[i], o_wo);
                            else if (p4[i].pt == ROOK) cv = rook_attacks(sq4[i], o_wo);
                            else if (p4[i].pt == QUEEN) cv = queen_attacks(sq4[i], o_wo);
                            att |= cv;
                            if (cv & bb_sq(bk)) chk = true;
                        }
                        if (!chk) continue;
                        for (int i = wcount; i < 4; ++i) att |= bb_sq(sq4[i]);
                        uint64_t wks = base_wk & ~nocc;
                        uint64_t open = bk_nbrs & ~att;
                        while (open && wks) {
                            int op = std::countr_zero(open); open &= open - 1;
                            wks &= king_attacks(op);
                        }
                        while (wks) {
                            int wk = std::countr_zero(wks); wks &= wks - 1;
                            Position pos = Position::empty();
                            pos.put_piece(wk, WHITE, KING);
                            pos.put_piece(bk, BLACK, KING);
                            for (int i = 0; i < 4; ++i) pos.put_piece(sq4[i], p4[i].c, p4[i].pt);
                            pos.turn = BLACK;
                            if (pos.in_check(WHITE)) continue;
                            if (!pos.is_checkmate()) continue;
                            loc.geom++;
                            if (do_retro) {
                                if (!clean_static_ok(pos)) { loc.st++; continue; }
                                if (!clean_viable(pos, 4, NO_SQ, true)) {
                                    if (!clean_viable(pos, 1, NO_SQ, true)) loc.f1++;
                                    else if (!clean_viable(pos, 2, NO_SQ, true)) loc.f2++;
                                    else if (!clean_viable(pos, 3, NO_SQ, true)) loc.f3++;
                                    else loc.f4++;
                                } else {
                                    loc.pass4++;
                                }
                            }
                        }
                    }
                }
            };
            dfs(dfs, 0, 0, 0, false);
        }
        #pragma omp critical
        {
            tot.geom += loc.geom; tot.st += loc.st; tot.f1 += loc.f1;
            tot.f2 += loc.f2; tot.f3 += loc.f3; tot.f4 += loc.f4; tot.pass4 += loc.pass4;
        }
    }
    return tot;
}

struct Target {
    std::string inv;
    bool retro;
    uint64_t geom, st, f1, f2, f3, f4;
};

int main() {
    std::vector<Target> tests = {
        // Priority 1 (KB, KR, KQ) — including all 4 zero inventories + highest fail_static/fail2/deadlock invs!
        {"Brrr", true,  0,       0,   0,    0,  0, 0},
        {"Brrq", true,  0,       0,   0,    0,  0, 0},
        {"Brqq", true,  0,       0,   0,    0,  0, 0},
        {"Bqqq", true,  0,       0,   0,    0,  0, 0},
        {"Bppp", true,  45630,   0,   1192, 0,  0, 0},
        {"Bppb", true,  217074,  230, 6640, 12, 0, 0},
        {"Bpbb", true,  280148,  190, 9110, 2,  0, 0},
        {"Rqqq", true,  115320,  0,   0,    0,  0, 0},
        {"Qqqq", true,  582308,  0,   0,    0,  0, 0},
        {"Rppp", false, 2783718, 978, 16520,0,  0, 0},
        // Priority 2 (w=2, w=3, w=4) — full geom + full retro on NBpp, NBpb, NNNB; full geom on BBBB!
        {"NBpp", true,  714316,  0,   11886, 2, 14, 0},
        {"NBpb", true,  1681422, 1038,34216,112, 0, 0},
        {"NNNB", true,  3709864, 0,   209012,0,  8, 0},
        {"BBBB", false, 9823288, 0,   1465694,0,12, 0},
    };

    int mismatches = 0;
    for (auto &t : tests) {
        double t0 = omp_get_wtime();
        auto r = clean_enum_inv(t.inv, t.retro);
        double dt = omp_get_wtime() - t0;
        bool ok = (r.geom == t.geom);
        if (t.retro) {
            ok = ok && (r.st == t.st && r.f1 == t.f1 && r.f2 == t.f2 && r.f3 == t.f3 && r.f4 == t.f4);
        }
        std::cout << (ok ? "[EXACT MATCH] " : "[MISMATCH!!] ") << t.inv
                  << " geom=" << r.geom << " (ref=" << t.geom << ")";
        if (t.retro) {
            std::cout << " st=" << r.st << "(" << t.st << ")"
                      << " f1=" << r.f1 << "(" << t.f1 << ")"
                      << " f2=" << r.f2 << "(" << t.f2 << ")"
                      << " f3=" << r.f3 << "(" << t.f3 << ")"
                      << " f4=" << r.f4 << "(" << t.f4 << ")"
                      << " pass4=" << r.pass4;
        }
        std::cout << " [" << std::fixed << std::setprecision(2) << dt << "s]\n" << std::flush;
        if (!ok) mismatches++;
    }
    std::cout << "=== CLEAN-ROOM ENUM + RETRO CROSS-CHECK DONE: MISMATCHES=" << mismatches << " ===\n";
    return mismatches ? 1 : 0;
}
