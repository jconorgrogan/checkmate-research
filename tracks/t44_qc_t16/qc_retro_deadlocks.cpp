// SA-44 Clean-Room Adversarial Retrograde & Deadlock Auditor (uses ONLY clean_chess.hpp!)
// Verifies:
//  1. Both infinite-depth KR vs K+3 deadlocks (kr_deadlocks_2.tsv):
//     - Arbitrary finite-depth legal cycle (10x = 40 plies + finish -> exact mate)
//     - Exhaustive 1-ply White retraction enumeration (all moves, captures, promos, EP, castling)
//     - Exhaustive Case-C / Case-B verification of zero entry into I
//  2. All 18 Priority-1 depth-2 exclusions (p1_fail2_fens.tsv):
//     - Legal checkmate, >=1 legal 1-ply retraction (with strict root EP check!), 0 legal 2-ply retractions
//  3. All 48 depth-5 exclusions (bishop_fail5_fens.tsv):
//     - Legal checkmate, ok4 == true (with strict root EP!), ok5 == false (EVEN WITHOUT static_ok!)
#include "/Users/computer/checkmate-work/tracks/t20_cleanroom_qc/clean_chess.hpp"
#include <algorithm>
#include <cassert>
#include <fstream>
#include <iostream>
#include <set>
#include <sstream>
#include <string>
#include <vector>

using namespace clean_chess;

struct Pred {
    Position pos;
    Move move;
    int forced_ep_pawn_sq = NO_SQ; // if this unmove was an EP capture, next unmove MUST undo double step of pawn at this sq
};

// Pure local validity (kings exist, non-adjacent, opponent not in check, no pawns on rank 1/8)
static bool locally_valid(const Position &p) {
    if (std::popcount(p.pieces(WHITE, KING)) != 1) return false;
    if (std::popcount(p.pieces(BLACK, KING)) != 1) return false;
    int wk = p.king_square(WHITE), bk = p.king_square(BLACK);
    if (std::max(std::abs(sq_file(wk) - sq_file(bk)), std::abs(sq_rank(wk) - sq_rank(bk))) <= 1) return false;
    if (p.pieces(PAWN) & (BB_RANK_1 | BB_RANK_8)) return false;
    if (p.in_check(!p.turn)) return false;
    return true;
}

// Exhaustive 1-ply retraction generator directly verified forward by clean_chess::Position::is_legal!
// If `root_mate_ep_check == true`, rejects any double pawn push predecessor that leaves an effective legal EP escape!
static std::vector<Pred> all_retractions(const Position &cur, int forced_ep_pawn_sq = NO_SQ,
                                         bool root_mate_ep_check = false) {
    std::vector<Pred> out;
    const Color mover = !cur.turn;
    const Color opp = cur.turn;

    if (forced_ep_pawn_sq != NO_SQ) {
        // Must undo double pawn step by `mover` onto forced_ep_pawn_sq!
        int step = (mover == WHITE) ? -16 : 16;
        int mid_step = step / 2;
        int from_sq = forced_ep_pawn_sq + step;
        int mid_sq = forced_ep_pawn_sq + mid_step;
        if (from_sq < 0 || from_sq >= 64) return out;
        if (cur.piece_type_at(forced_ep_pawn_sq) != PAWN || cur.color_at(forced_ep_pawn_sq) != mover) return out;
        if (cur.has_piece(from_sq) || cur.has_piece(mid_sq)) return out;
        int expect_from_rank = (mover == WHITE) ? 1 : 6;
        if (sq_rank(from_sq) != expect_from_rank) return out;
        Position pred = cur;
        pred.remove_piece(forced_ep_pawn_sq);
        pred.put_piece(from_sq, mover, PAWN);
        pred.turn = mover;
        pred.castling = CR_NONE;
        pred.ep_square = NO_SQ;
        if (locally_valid(pred)) {
            Move m(from_sq, forced_ep_pawn_sq);
            if (pred.is_legal(m)) {
                Position after = pred.push(m);
                if (after.board_fen() == cur.board_fen()) {
                    out.push_back({pred, m, NO_SQ});
                }
            }
        }
        return out;
    }

    const int promo_rank = (mover == WHITE) ? 7 : 0;
    const int ep_dest_rank = (mover == WHITE) ? 5 : 2;

    // 1. Ordinary, capture, promotion moves
    for (int to_sq = 0; to_sq < 64; ++to_sq) {
        if (!cur.has_piece(to_sq) || cur.color_at(to_sq) != mover) continue;
        PieceType cur_pt = cur.piece_type_at(to_sq);
        std::vector<PieceType> pre_pts = {cur_pt};
        if (cur_pt != KING && cur_pt != PAWN && sq_rank(to_sq) == promo_rank) {
            pre_pts.push_back(PAWN);
        }
        for (PieceType pt : pre_pts) {
            bool is_promo = (pt != cur_pt);
            for (int from_sq = 0; from_sq < 64; ++from_sq) {
                if (from_sq == to_sq || cur.has_piece(from_sq)) continue;
                if (pt == PAWN && (sq_rank(from_sq) == 0 || sq_rank(from_sq) == 7)) continue;
                int df = sq_file(to_sq) - sq_file(from_sq);
                int dr = sq_rank(to_sq) - sq_rank(from_sq);
                // Geometric filter
                if (pt == KNIGHT) {
                    if (std::abs(df * dr) != 2) continue;
                } else if (pt == KING) {
                    if (std::max(std::abs(df), std::abs(dr)) != 1) continue;
                } else if (pt == BISHOP) {
                    if (std::abs(df) != std::abs(dr)) continue;
                } else if (pt == ROOK) {
                    if (df != 0 && dr != 0) continue;
                } else if (pt == QUEEN) {
                    if (df != 0 && dr != 0 && std::abs(df) != std::abs(dr)) continue;
                } else if (pt == PAWN) {
                    int dir = (mover == WHITE) ? 1 : -1;
                    int home = (mover == WHITE) ? 1 : 6;
                    bool ok_push = (df == 0 && (dr == dir || (dr == 2 * dir && sq_rank(from_sq) == home)));
                    bool ok_cap = (std::abs(df) == 1 && dr == dir);
                    if (!ok_push && !ok_cap) continue;
                }

                static const PieceType VICS[6] = {NONE, KNIGHT, BISHOP, ROOK, QUEEN, PAWN};
                for (PieceType vpt : VICS) {
                    if (vpt == PAWN && (sq_rank(to_sq) == 0 || sq_rank(to_sq) == 7)) continue;
                    if (pt == PAWN) {
                        if (vpt == NONE && df != 0) continue;
                        if (vpt != NONE && std::abs(df) != 1) continue;
                    }
                    Position pred = cur;
                    pred.remove_piece(to_sq);
                    pred.put_piece(from_sq, mover, pt);
                    if (vpt != NONE) pred.put_piece(to_sq, opp, vpt);
                    pred.turn = mover;
                    pred.castling = CR_NONE;
                    pred.ep_square = NO_SQ;
                    if (!locally_valid(pred)) continue;
                    Move m(from_sq, to_sq, is_promo ? cur_pt : NONE);
                    if (!pred.is_legal(m)) continue;
                    Position after = pred.push(m);
                    if (after.board_fen() != cur.board_fen()) continue;
                    if (root_mate_ep_check && !after.is_checkmate()) {
                        // This catches double pawn push giving opponent a legal EP escape!
                        continue;
                    }
                    out.push_back({pred, m, NO_SQ});
                }
            }
        }
    }

    // 2. En passant uncapture
    for (int to_sq = 0; to_sq < 64; ++to_sq) {
        if (!cur.has_piece(to_sq) || cur.color_at(to_sq) != mover || cur.piece_type_at(to_sq) != PAWN) continue;
        if (sq_rank(to_sq) != ep_dest_rank) continue;
        int back = (mover == WHITE) ? -8 : 8;
        int cap_sq = to_sq + back;
        int dbl_from = to_sq - back;
        if (cur.has_piece(cap_sq) || cur.has_piece(dbl_from)) continue;
        for (int df : {-1, 1}) {
            int sf = sq_file(to_sq) + df;
            if (sf < 0 || sf > 7) continue;
            int from_sq = make_sq(sf, sq_rank(cap_sq));
            if (cur.has_piece(from_sq)) continue;
            Position pred = cur;
            pred.remove_piece(to_sq);
            pred.put_piece(from_sq, mover, PAWN);
            pred.put_piece(cap_sq, opp, PAWN);
            pred.turn = mover;
            pred.castling = CR_NONE;
            pred.ep_square = static_cast<int8_t>(to_sq);
            if (!locally_valid(pred)) continue;
            Move m(from_sq, to_sq);
            if (!pred.is_legal(m)) continue;
            Position after = pred.push(m);
            if (after.board_fen() != cur.board_fen()) continue;
            if (root_mate_ep_check && !after.is_checkmate()) continue;
            pred.ep_square = NO_SQ; // next retraction is forced to undo cap_sq double push
            out.push_back({pred, m, cap_sq});
        }
    }

    // 3. Castling unmove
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
            if (locally_valid(pred)) {
                Move m(k_home, ks);
                if (pred.is_legal(m)) {
                    Position after = pred.push(m);
                    if (after.board_fen() == cur.board_fen()) {
                        if (!root_mate_ep_check || after.is_checkmate()) {
                            pred.castling = CR_NONE; // minimal rights for deeper retractions
                            out.push_back({pred, m, NO_SQ});
                        }
                    }
                }
            }
        }
    }
    return out;
}

static bool has_k_ply(const Position &p, int k, int forced_ep = NO_SQ, bool is_root = true) {
    if (k == 0) return true;
    auto preds = all_retractions(p, forced_ep, is_root);
    for (auto &pr : preds) {
        if (has_k_ply(pr.pos, k - 1, pr.forced_ep_pawn_sq, false)) return true;
    }
    return false;
}

static void audit_deadlock(const std::string &fen, bool mirror) {
    Position b = Position::from_fen(fen);
    assert(b.is_checkmate() && b.turn == BLACK);

    // 1. Verify repeating 4-ply legal cycle x10 (40 plies!) + 2-ply finish -> exact mate!
    Position cyc = Position::from_fen(mirror ? "k1K5/pRp5/1pn5/8/8/8/8/8 b - - 0 1"
                                             : "5K1k/5pRp/5np1/8/8/8/8/8 b - - 0 1");
    std::vector<std::string> loop_mvs = mirror ? std::vector<std::string>{"c6e5", "c8d8", "e5c6", "d8c8"}
                                               : std::vector<std::string>{"f6d5", "f8e8", "d5f6", "e8f8"};
    std::vector<std::string> fin_mvs = mirror ? std::vector<std::string>{"c6b8", "b7b8"}
                                              : std::vector<std::string>{"f6g8", "g7g8"};
    Position cur = cyc;
    for (int rep = 0; rep < 10; ++rep) {
        for (auto &u : loop_mvs) cur = cur.push_uci(u);
    }
    assert(cur.board_fen() == cyc.board_fen() && cur.turn == cyc.turn);
    for (auto &u : fin_mvs) cur = cur.push_uci(u);
    assert(cur.is_checkmate() && cur.board_fen() == b.board_fen());

    // 2. Exhaustive Lemma 2: ALL 1-ply predecessors must satisfy invariant I!
    auto preds = all_retractions(b, NO_SQ, true);
    assert(!preds.empty());
    int rg = mirror ? B7 : G7;
    int kh = mirror ? A8 : H8;
    int pf = mirror ? C7 : F7;
    int pg = mirror ? B6 : G6;
    int ph = mirror ? A7 : H7;
    for (auto &pr : preds) {
        assert(pr.pos.piece_type_at(rg) == ROOK && pr.pos.color_at(rg) == WHITE);
        assert(pr.pos.piece_type_at(kh) == KING && pr.pos.color_at(kh) == BLACK);
        assert(pr.pos.piece_type_at(pf) == PAWN && pr.pos.color_at(pf) == BLACK);
        assert(pr.pos.piece_type_at(pg) == PAWN && pr.pos.color_at(pg) == BLACK);
        assert(pr.pos.piece_type_at(ph) == PAWN && pr.pos.color_at(ph) == BLACK);
    }

    // 3. Exhaustive Lemma 3 check: Verify that in I = {Rg7, kh8, pf7, pg6, ph7} (with pf7, pg6, ph7 fixed):
    //    - No White move can place R on g7 from any square on the board while kh8, pf7, pg6, ph7 stand
    //      (even with arbitrary extra pieces — removing blockers only ADDS legal rook origins, so testing
    //       on the MINIMAL board {kh8, pf7, pg6, ph7} + White K anywhere + White R/P anywhere is sufficient!).
    //    - No Black king move into h8 can follow ANY White move W establishing {kg8, Rg7, pf7, pg6, ph7}:
    //      check on minimal board {kg8, pf7, pg6, ph7} + White K anywhere + White R/P anywhere that ZERO
    //      White moves land R on g7!
    int kg = mirror ? B8 : G8;
    // Check Case B (White move places R on rg while kh, pf, pg, ph present):
    for (int wk = 0; wk < 64; ++wk) {
        if (wk == kh || wk == pf || wk == pg || wk == ph || wk == rg) continue;
        // Try every empty square for White R moving to rg (or White P promoting? Pawns can't promote on rank 7!)
        for (int from = 0; from < 64; ++from) {
            if (from == wk || from == kh || from == pf || from == pg || from == ph || from == rg) continue;
            Position p = Position::empty();
            p.put_piece(wk, WHITE, KING);
            p.put_piece(kh, BLACK, KING);
            p.put_piece(pf, BLACK, PAWN);
            p.put_piece(pg, BLACK, PAWN);
            p.put_piece(ph, BLACK, PAWN);
            p.put_piece(from, WHITE, ROOK);
            p.turn = WHITE;
            if (!locally_valid(p)) continue;
            assert(!p.is_legal(Move(from, rg)));
        }
    }
    // Check Case C (Black king must move from kg -> kh, so before that White move W must establish Rg7 with kg on g8/b8):
    // First check kg is the ONLY legal king origin for moving into kh while pf, ph, rg occupied:
    for (int from = 0; from < 64; ++from) {
        if (from == kg || from == kh || from == ph || from == rg || from == pf || from == pg) continue;
        assert(!(king_attacks(kh) & bb_sq(from)));
    }
    // Next check that with kg on g8/b8, ZERO legal White moves can place R on rg!
    for (int wk = 0; wk < 64; ++wk) {
        if (wk == kg || wk == pf || wk == pg || wk == ph || wk == rg) continue;
        for (int from = 0; from < 64; ++from) {
            if (from == wk || from == kg || from == pf || from == pg || from == ph || from == rg) continue;
            Position p = Position::empty();
            p.put_piece(wk, WHITE, KING);
            p.put_piece(kg, BLACK, KING);
            p.put_piece(pf, BLACK, PAWN);
            p.put_piece(pg, BLACK, PAWN);
            p.put_piece(ph, BLACK, PAWN);
            p.put_piece(from, WHITE, ROOK);
            p.turn = WHITE;
            if (!locally_valid(p)) continue;
            assert(!p.is_legal(Move(from, rg)));
        }
    }
    std::cout << "[DEADLOCK OK] " << fen << " (1-ply preds=" << preds.size()
              << ", all force I; 40-ply loop+mate OK; Case B & C exhaustive clean-room ZERO legal entry)\n";
}

int main() {
    const std::string root = "/Users/computer/checkmate-work/tracks/t16_six_piece/";

    // 1. Audit both infinite-depth deadlocks
    std::cout << "=== 1. AUDITING 2 INFINITE-DEPTH KR vs K+3 DEADLOCKS ===\n";
    audit_deadlock("5KRk/5p1p/6p1/8/8/8/8/8 b - - 0 1", false);
    audit_deadlock("kRK5/p1p5/1p6/8/8/8/8/8 b - - 0 1", true);

    // 2. Audit all 18 Priority-1 fail2 positions
    std::cout << "\n=== 2. AUDITING ALL 18 PRIORITY-1 DEPTH-2 EXCLUSIONS ===\n";
    {
        std::ifstream in(root + "p1_fail2_fens.tsv");
        assert(in);
        std::string ln;
        int cnt = 0;
        while (std::getline(in, ln)) {
            if (ln.empty()) continue;
            auto tab = ln.find('\t');
            std::string inv = ln.substr(0, tab), fen = ln.substr(tab + 1);
            Position b = Position::from_fen(fen);
            assert(b.is_checkmate() && b.turn == BLACK);
            bool ok1 = has_k_ply(b, 1, NO_SQ, true);
            bool ok2 = has_k_ply(b, 2, NO_SQ, true);
            assert(ok1 && !ok2);
            cnt++;
        }
        assert(cnt == 18);
        std::cout << "ALL " << cnt << "/18 Priority-1 fail2 exclusions CLEAN-ROOM VERIFIED (ok1=true, ok2=false)!\n";
    }

    // 3. Audit all 48 depth-5 exclusions
    std::cout << "\n=== 3. AUDITING ALL 48 BISHOP DEPTH-5 EXCLUSIONS ===\n";
    {
        std::ifstream in(root + "bishop_fail5_fens.tsv");
        assert(in);
        std::string ln;
        int cnt = 0;
        while (std::getline(in, ln)) {
            if (ln.empty()) continue;
            auto tab = ln.find('\t');
            std::string inv = ln.substr(0, tab), fen = ln.substr(tab + 1);
            Position b = Position::from_fen(fen);
            assert(b.is_checkmate() && b.turn == BLACK);
            bool ok4 = has_k_ply(b, 4, NO_SQ, true);
            bool ok5 = has_k_ply(b, 5, NO_SQ, true);
            if (!ok4 || ok5) {
                std::cerr << "FAIL5 MISMATCH on [" << inv << "] " << fen
                          << " ok4=" << ok4 << " ok5=" << ok5 << "\n";
                return 1;
            }
            cnt++;
        }
        assert(cnt == 48);
        std::cout << "ALL " << cnt << "/48 Bishop depth-5 exclusions CLEAN-ROOM VERIFIED (ok4=true, ok5=false, pure local legality)!\n";
    }
    return 0;
}
