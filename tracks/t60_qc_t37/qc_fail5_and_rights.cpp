// SA-60 Clean-Room Depth-5 Exclusion Verifier + ALL-18 Retained-Castling-Rights Enumerator
// Uses ONLY /Users/computer/checkmate-work/tracks/t20_cleanroom_qc/clean_chess.hpp (ZERO t37 code!)
#include "/Users/computer/checkmate-work/tracks/t20_cleanroom_qc/clean_chess.hpp"
#include <algorithm>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <set>
#include <sstream>
#include <string>
#include <vector>

using namespace clean_chess;
namespace fs = std::filesystem;

// Independent static_ok (exact bishop trap + bipartite pawn home-file assignment)
static bool match_files_dfs(const std::vector<uint8_t> &masks, size_t idx, uint8_t used) {
    if (idx == masks.size()) return true;
    uint8_t avail = masks[idx] & ~used;
    while (avail) {
        int f = std::countr_zero(avail);
        avail &= avail - 1;
        if (match_files_dfs(masks, idx + 1, used | static_cast<uint8_t>(1u << f))) return true;
    }
    return false;
}

static bool clean_static_ok(const Position &pos) {
    if (pos.pieces(PAWN) & (BB_RANK_1 | BB_RANK_8)) return false;
    // Pawn origins
    for (int ci = 0; ci < 2; ++ci) {
        Color c = (ci == 0) ? WHITE : BLACK;
        uint64_t ps = pos.pieces(c, PAWN);
        if (std::popcount(ps) > 8) return false;
        std::vector<uint8_t> masks;
        while (ps) {
            int sq = std::countr_zero(ps);
            ps &= ps - 1;
            int f = sq_file(sq), r = sq_rank(sq);
            int d = (c == WHITE) ? (r - 1) : (6 - r);
            if (d < 0) return false;
            int lo = std::max(0, f - d), hi = std::min(7, f + d);
            uint8_t m = 0;
            for (int hf = lo; hf <= hi; ++hf) m |= static_cast<uint8_t>(1u << hf);
            masks.push_back(m);
        }
        if (masks.size() >= 2 && !match_files_dfs(masks, 0, 0)) return false;
    }
    // Bishop traps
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

// Completely independent clean_chess retrograde generator
// Generates all predecessor states (prev_pos, prev_must_ep_sq) such that a strictly legal move in prev_pos reaches pos
// (with exact castling rights consistency & strict root EP escape check when root_mate_check==true).
static bool is_locked_by_rights(const Position &pos, int sq) {
    uint8_t cr = pos.castling;
    if (!cr) return false;
    if (sq == E1 && (cr & (CR_WK | CR_WQ))) return true;
    if (sq == H1 && (cr & CR_WK)) return true;
    if (sq == A1 && (cr & CR_WQ)) return true;
    if (sq == E8 && (cr & (CR_BK | CR_BQ))) return true;
    if (sq == H8 && (cr & CR_BK)) return true;
    if (sq == A8 && (cr & CR_BQ)) return true;
    return false;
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

    auto try_prev_with_move = [&](const Position &prev, Move fwd, int next_must_ep) -> bool {
        if (prev.in_check(opp)) return false;
        if (!prev.is_legal(fwd)) return false;
        if (root_mate_check) {
            Position after = prev.make_move_unchecked(fwd);
            if (!after.is_checkmate()) return false;
        }
        return cb(prev, next_must_ep);
    };

    static constexpr PieceType VICTIMS[5] = {KNIGHT, ROOK, BISHOP, QUEEN, PAWN};

    uint64_t own = pos.occ[mover];
    while (own) {
        int to = std::countr_zero(own);
        own &= own - 1;
        if (is_locked_by_rights(pos, to)) continue;
        PieceType pt = pos.piece_type_at(to);
        int tf = sq_file(to), tr = sq_rank(to);

        struct Cand { int from; bool was_promo; bool cap_only; bool quiet_only; bool is_ep; };
        std::vector<Cand> cands;
        if (pt == PAWN) {
            int dr = (mover == WHITE) ? -1 : 1;
            if (tr + dr >= 1 && tr + dr <= 6) {
                int s1 = make_sq(tf, tr + dr);
                if (!pos.has_piece(s1)) {
                    cands.push_back({s1, false, false, true, false});
                    if ((mover == WHITE && tr == 3) || (mover == BLACK && tr == 4)) {
                        int s2 = make_sq(tf, tr + 2 * dr);
                        if (!pos.has_piece(s2)) cands.push_back({s2, false, false, true, false});
                    }
                }
            }
            for (int df : {-1, 1}) {
                int nf = tf + df, nr = tr + dr;
                if (nf >= 0 && nf < 8 && nr >= 1 && nr <= 6) {
                    int sc = make_sq(nf, nr);
                    if (!pos.has_piece(sc)) {
                        cands.push_back({sc, false, true, false, false});
                        if ((mover == WHITE && tr == 5) || (mover == BLACK && tr == 2)) {
                            int vic_sq = make_sq(tf, tr + dr);
                            int home_sq = make_sq(tf, tr - dr);
                            if (!pos.has_piece(vic_sq) && !pos.has_piece(home_sq)) {
                                cands.push_back({sc, false, false, false, true});
                            }
                        }
                    }
                }
            }
        } else {
            if (pt >= KNIGHT && pt <= QUEEN) {
                int pr_r = (mover == WHITE) ? 7 : 0;
                int fr_r = (mover == WHITE) ? 6 : 1;
                if (tr == pr_r) {
                    int s0 = make_sq(tf, fr_r);
                    if (!pos.has_piece(s0)) cands.push_back({s0, true, false, true, false});
                    for (int df : {-1, 1}) {
                        int nf = tf + df;
                        if (nf >= 0 && nf < 8) {
                            int sc = make_sq(nf, fr_r);
                            if (!pos.has_piece(sc)) cands.push_back({sc, true, true, false, false});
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
            while (srcs) {
                int s0 = std::countr_zero(srcs);
                srcs &= srcs - 1;
                cands.push_back({s0, false, false, false, false});
            }
        }

        for (const auto &cd : cands) {
            if (is_locked_by_rights(pos, cd.from)) continue;
            if (cd.is_ep) {
                int vic_sq = make_sq(tf, tr + ((mover == WHITE) ? -1 : 1));
                Position prev = pos;
                prev.remove_piece(to);
                prev.put_piece(cd.from, mover, PAWN);
                prev.put_piece(vic_sq, opp, PAWN);
                prev.turn = mover;
                prev.ep_square = static_cast<int8_t>(to);
                if (try_prev_with_move(prev, Move(cd.from, to), vic_sq)) return true;
                continue;
            }
            PieceType prev_pt = cd.was_promo ? PAWN : pt;
            Move fwd(cd.from, to, cd.was_promo ? pt : NONE);
            if (!cd.cap_only) {
                Position prev = pos;
                prev.remove_piece(to);
                prev.put_piece(cd.from, mover, prev_pt);
                prev.turn = mover;
                prev.ep_square = NO_SQ;
                if (try_prev_with_move(prev, fwd, NO_SQ)) return true;
            }
            if (!cd.quiet_only) {
                for (PieceType vt : VICTIMS) {
                    if (vt == PAWN && (tr == 0 || tr == 7)) continue;
                    Position prev = pos;
                    prev.put_piece(to, opp, vt);
                    prev.put_piece(cd.from, mover, prev_pt);
                    prev.turn = mover;
                    prev.ep_square = NO_SQ;
                    if (try_prev_with_move(prev, fwd, NO_SQ)) return true;
                }
            }
        }
    }

    // Un-castling
    uint8_t my_mask = (mover == WHITE) ? (CR_WK | CR_WQ) : (CR_BK | CR_BQ);
    if ((pos.castling & my_mask) == 0) {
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
                if (try_prev_with_move(prev, Move(e_sq, ks), NO_SQ)) return true;
            }
        }
    }
    return false;
}

static bool has_clean_hist(const Position &pos, int depth, int must_ep, bool use_static, bool root) {
    if (use_static && !clean_static_ok(pos)) return false;
    if (depth == 0) return true;
    return clean_unmoves(pos, must_ep, root, [&](const Position &prev, int nep) {
        return has_clean_hist(prev, depth - 1, nep, use_static, false);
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

struct RightsEnumRes {
    std::string inv;
    long long geom_rights = 0; // sum over h in {k, q, kq} (excluding h=0)
    long long fail_static = 0;
    long long f1 = 0, f2 = 0, f3 = 0, f4 = 0, f5 = 0;
    long long pass5 = 0;
    std::string sample_fen;
};

static RightsEnumRes enumerate_black_rights(const std::string &inv) {
    // inv has 4 chars: pieces other than K, k. At least one 'r' must exist.
    RightsEnumRes res;
    res.inv = inv;
    std::vector<std::pair<Color, PieceType>> pcs;
    for (char ch : inv) {
        Color c = std::isupper(static_cast<unsigned char>(ch)) ? WHITE : BLACK;
        pcs.push_back({c, char_to_pt(ch)});
    }
    // Canonical order: identical consecutive pieces must satisfy s_i < s_{i+1}
    auto sq_lo = [&](int idx) { return pcs[idx].second == PAWN ? 8 : 0; };
    auto sq_hi = [&](int idx) { return pcs[idx].second == PAWN ? 56 : 64; };

    int bk = E8; // Black king MUST be on e8 for Black castling rights!
    std::vector<int> r_idxs;
    for (int i = 0; i < 4; ++i) if (pcs[i].first == BLACK && pcs[i].second == ROOK) r_idxs.push_back(i);

    int sqs[4];
    Position pos = Position::empty();
    pos.turn = BLACK;
    pos.put_piece(bk, BLACK, KING);

    // Recursive placement of the 4 non-king pieces (fast because bk=E8 and at least one r in {A8, H8})
    auto rec = [&](auto &self, int idx, uint64_t occ) -> void {
        if (idx == 4) {
            // Must have at least one black rook on A8 or H8
            uint8_t poss = 0;
            for (int ri : r_idxs) {
                if (sqs[ri] == A8) poss |= CR_BQ;
                if (sqs[ri] == H8) poss |= CR_BK;
            }
            if (!poss) return;

            // Must check Black king on e8 (only White pieces can check e8)
            uint64_t atk_e8 = pos.attackers_to(bk, occ, WHITE);
            if (!atk_e8) return;

            // Place White king on any empty non-adjacent square to e8
            uint64_t wk_cand = ~(occ | king_attacks(bk));
            while (wk_cand) {
                int wk = std::countr_zero(wk_cand);
                wk_cand &= wk_cand - 1;
                pos.put_piece(wk, WHITE, KING);
                if (!pos.in_check(WHITE) && pos.is_checkmate()) {
                    for (uint8_t cr = 1; cr <= 15; ++cr) {
                        if ((cr & poss) != cr) continue;
                        pos.castling = cr;
                        res.geom_rights++;
                        if (!clean_static_ok(pos)) res.fail_static++;
                        else if (!has_clean_hist(pos, 1, NO_SQ, true, true)) res.f1++;
                        else if (!has_clean_hist(pos, 2, NO_SQ, true, true)) res.f2++;
                        else if (!has_clean_hist(pos, 3, NO_SQ, true, true)) res.f3++;
                        else if (!has_clean_hist(pos, 4, NO_SQ, true, true)) res.f4++;
                        else if (!has_clean_hist(pos, 5, NO_SQ, true, true)) res.f5++;
                        else {
                            res.pass5++;
                            if (res.sample_fen.empty()) res.sample_fen = pos.fen();
                        }
                    }
                    pos.castling = CR_NONE;
                }
                pos.remove_piece(wk);
            }
            return;
        }
        int lo = sq_lo(idx), hi = sq_hi(idx);
        if (idx > 0 && pcs[idx] == pcs[idx - 1]) lo = sqs[idx - 1] + 1;
        // Optimization: if this is the LAST black rook and no previous rook is on A8 or H8, restrict to {A8, H8}!
        bool force_corner = false;
        if (pcs[idx].first == BLACK && pcs[idx].second == ROOK && idx == r_idxs.back()) {
            bool prev_corner = false;
            for (int ri : r_idxs) if (ri < idx && (sqs[ri] == A8 || sqs[ri] == H8)) prev_corner = true;
            if (!prev_corner) force_corner = true;
        }
        if (force_corner) {
            for (int s : {A8, H8}) {
                if (s < lo || s >= hi || (occ & bb_sq(s))) continue;
                sqs[idx] = s;
                pos.put_piece(s, pcs[idx].first, pcs[idx].second);
                self(self, idx + 1, occ | bb_sq(s));
                pos.remove_piece(s);
            }
        } else {
            for (int s = lo; s < hi; ++s) {
                if (occ & bb_sq(s)) continue;
                sqs[idx] = s;
                pos.put_piece(s, pcs[idx].first, pcs[idx].second);
                self(self, idx + 1, occ | bb_sq(s));
                pos.remove_piece(s);
            }
        }
    };
    rec(rec, 0, bb_sq(bk));
    return res;
}

int main() {
    const std::string t37 = "/Users/computer/checkmate-work/tracks/t37_six_piece_kb2/";
    const std::string t16 = "/Users/computer/checkmate-work/tracks/t16_six_piece/";

    std::cout << "=== 1. CLEAN-ROOM AUDIT OF ALL 48 DEPTH-5 EXCLUSIONS ===\n";
    std::set<std::pair<std::string, std::string>> f5_t37, f5_t16;
    for (const auto &inv : {"PPPB", "PPNB", "PPBB", "PNBB", "PBBB"}) {
        std::ifstream in(t37 + "ex_kpb21/w4_" + inv + "_f5.tsv");
        std::string line;
        while (std::getline(in, line)) {
            if (line.empty()) continue;
            size_t t = line.find('\t');
            f5_t37.insert({line.substr(0, t), line.substr(t + 1)});
        }
    }
    {
        std::ifstream in(t16 + "bishop_fail5_fens.tsv");
        std::string line;
        while (std::getline(in, line)) {
            if (line.empty()) continue;
            size_t t = line.find('\t');
            f5_t16.insert({line.substr(0, t), line.substr(t + 1)});
        }
    }
    std::cout << "t37 count=" << f5_t37.size() << " t16 count=" << f5_t16.size()
              << " exact_equal=" << (f5_t37 == f5_t16 ? "YES" : "NO") << "\n";

    int fail5_ok = 0, fail5_bad = 0;
    for (const auto &[inv, fen] : f5_t37) {
        Position p = Position::from_fen(fen);
        bool valid_mate = p.is_valid() && p.is_checkmate() && p.turn == BLACK && p.castling == CR_NONE;
        bool ok4_static = has_clean_hist(p, 4, NO_SQ, true, true);
        bool ok5_static = has_clean_hist(p, 5, NO_SQ, true, true);
        bool ok4_pure = has_clean_hist(p, 4, NO_SQ, false, true);
        bool ok5_pure = has_clean_hist(p, 5, NO_SQ, false, true);
        if (valid_mate && ok4_static && !ok5_static && ok4_pure && !ok5_pure) {
            fail5_ok++;
        } else {
            fail5_bad++;
            std::cout << "  FAIL5 MISMATCH [" << inv << "] " << fen
                      << " valid_mate=" << valid_mate
                      << " ok4_s=" << ok4_static << " ok5_s=" << ok5_static
                      << " ok4_p=" << ok4_pure << " ok5_p=" << ok5_pure << "\n";
        }
    }
    std::cout << "CLEAN-ROOM FAIL5 RESULT: verified=" << fail5_ok << "/" << f5_t37.size()
              << " mismatches=" << fail5_bad << "\n";

    std::cout << "\n=== 2. CLEAN-ROOM AUDIT OF exclusions/*.txt (DEEP EXCLUSIONS IN BP/BB/BN) ===\n";
    size_t ex_tot = 0, ex_bad = 0;
    for (const auto &ent : fs::directory_iterator(t37 + "exclusions")) {
        if (ent.path().extension() != ".txt") continue;
        std::ifstream in(ent.path());
        std::string line;
        size_t f_tot = 0, f_bad = 0;
        while (std::getline(in, line)) {
            if (line.empty()) continue;
            size_t sp = line.find(' ');
            int code = std::stoi(line.substr(0, sp));
            std::string fen = line.substr(sp + 1);
            Position p = Position::from_fen(fen);
            bool ok = false;
            if (p.is_valid() && p.is_checkmate()) {
                if (code == 10) ok = !clean_static_ok(p);
                else if (code >= 2 && code <= 4) ok = !has_clean_hist(p, code, NO_SQ, false, true);
                else if (code >= 11 && code <= 14) ok = !has_clean_hist(p, code - 10, NO_SQ, true, true);
                else if (code == 5) ok = !has_clean_hist(p, 5, NO_SQ, true, true);
            }
            f_tot++;
            if (!ok) {
                f_bad++;
                if (f_bad <= 5) std::cout << "  EXCLUSION FALSE-POS in " << ent.path().filename() << ": code=" << code << " fen=" << fen << "\n";
            }
        }
        ex_tot += f_tot;
        ex_bad += f_bad;
        std::cout << "  " << ent.path().filename().string() << ": checked=" << f_tot << " false_excl=" << f_bad << "\n";
    }
    std::cout << "CLEAN-ROOM exclusions/*.txt TOTAL: checked=" << ex_tot << " false_excl=" << ex_bad << "\n";

    std::cout << "\n=== 3. CLEAN-ROOM RETAINED BLACK CASTLING RIGHTS AUDIT (ALL 18 ROOK INVENTORIES!) ===\n";
    struct FamGroup { std::string name; std::vector<std::string> invs; };
    std::vector<FamGroup> groups = {
        {"K+PB vs K+2 (SA-37 claimed 4,500)", {"PBpr", "PBnr", "PBbr", "PBrr", "PBrq"}},
        {"K+P+B+1 vs K+r (SA-37 claimed 0!!)", {"PPBr", "PNBr", "PBBr"}},
        {"K+BB vs K+2 (SA-37 claimed 9,896)", {"BBpr", "BBnr", "BBbr", "BBrr", "BBrq"}},
        {"K+NB vs K+2 (SA-37 claimed 3,495)", {"NBpr", "NBnr", "NBbr", "NBrr", "NBrq"}}
    };
    for (const auto &grp : groups) {
        std::cout << "--- " << grp.name << " ---\n";
        long long sum_geom = 0, sum_pass5 = 0;
        for (const auto &inv : grp.invs) {
            auto r = enumerate_black_rights(inv);
            sum_geom += r.geom_rights;
            sum_pass5 += r.pass5;
            std::cout << "  " << inv << ": geom_rights=" << r.geom_rights
                      << " st=" << r.fail_static << " f1=" << r.f1 << " f2=" << r.f2
                      << " f3=" << r.f3 << " f4=" << r.f4 << " f5=" << r.f5
                      << " PASS5_RIGHTS=" << r.pass5;
            if (!r.sample_fen.empty()) std::cout << "  ex=" << r.sample_fen;
            std::cout << "\n";
        }
        std::cout << "  SUBTOTAL [" << grp.name << "]: geom_rights=" << sum_geom << " PASS5_RIGHTS=" << sum_pass5 << "\n";
    }
    return 0;
}
