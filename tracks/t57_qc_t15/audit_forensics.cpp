#include "/Users/computer/checkmate-work/tracks/t20_cleanroom_qc/clean_chess.hpp"
#include "/Users/computer/checkmate-work/tracks/t15_six_pawn/planner_fast.h"
#include <omp.h>

#include <algorithm>
#include <array>
#include <bit>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <set>
#include <sstream>
#include <string>
#include <unordered_map>
#include <unordered_set>
#include <vector>

namespace cc = clean_chess;

static inline cc::Move to_cc_move(ce::Move m) noexcept {
    cc::PieceType pr = cc::NONE;
    if (m.promo == 2) pr = cc::KNIGHT;
    else if (m.promo == 3) pr = cc::BISHOP;
    else if (m.promo == 4) pr = cc::ROOK;
    else if (m.promo == 5) pr = cc::QUEEN;
    return cc::Move(m.from, m.to, pr);
}

static inline int mir_sq(int s) noexcept { return s ^ 7; }
static inline int flip_rank_sq(int s) noexcept { return s ^ 56; }
static inline cc::Move mir_move(cc::Move m) noexcept { return cc::Move(mir_sq(m.from), mir_sq(m.to), static_cast<cc::PieceType>(m.promo)); }
static inline cc::Move flip_rank_move(cc::Move m) noexcept { return cc::Move(flip_rank_sq(m.from), flip_rank_sq(m.to), static_cast<cc::PieceType>(m.promo)); }

static std::vector<cc::Move> make_bf_twin(const std::vector<cc::Move>& w) {
    int f0 = cc::sq_file(w[0].from);
    std::vector<cc::Move> bf;
    bf.reserve(w.size() + 3);
    bf.push_back(cc::Move(cc::G1, cc::F3));
    bf.push_back(cc::Move(cc::make_sq(f0, 6), cc::make_sq(f0, 5)));
    bf.push_back(cc::Move(cc::F3, cc::G1));
    bf.push_back(cc::Move(cc::make_sq(f0, 5), cc::make_sq(f0, 4)));
    for (size_t i = 1; i < w.size(); ++i) bf.push_back(flip_rank_move(w[i]));
    return bf;
}

static bool replay_spliced(const std::vector<cc::Move>& full, const std::string& exp_fen, cc::Color win, uint16_t& max_hm, int& max_rep) {
    cc::Game g(cc::Position::startpos());
    for (size_t i = 0; i < full.size(); ++i) {
        if (!g.pos.is_legal(full[i])) return false;
        g.push(full[i]);
        if (i + 1 < full.size()) {
            if (g.is_automatic_game_over()) return false;
        } else {
            if (!g.pos.is_checkmate() || g.pos.turn != !win || g.pos.board_fen() != exp_fen) return false;
        }
    }
    max_hm = g.max_clock_seen;
    max_rep = g.max_rep_seen;
    return true;
}

int main() {
    omp_set_num_threads(4);
    const std::string t15_dir = "/Users/computer/checkmate-work/tracks/t15_six_pawn";
    std::cout << "=== SA-57 Forensic Audit (hm=149 splicing, dw 6-ply witness, positive control, hard-rescue E2E) ===\n";

    // 1. Inspect ALL 4 max_hm == 149 prefixes ply-by-ply!
    {
        std::set<std::pair<uint64_t, int>> targets = {
            {2130919455ULL, 0},
            {2131299379ULL, 1},
            {2131701775ULL, 1},
            {211108367377435ULL, 0}
        };
        std::ifstream f(t15_dir + "/base_games_6p_all.txt");
        std::string line;
        std::cout << "\n[1] Detailed ply-by-ply audit of ALL 4 max_hm==149 base prefixes:\n";
        while (std::getline(f, line)) {
            if (line.empty()) continue;
            std::istringstream iss(line);
            uint64_t code; int mir;
            iss >> code >> mir;
            if (!targets.count({code, mir})) continue;
            std::vector<cc::Move> mvs;
            std::string u;
            while (iss >> u) mvs.push_back(cc::Move::from_uci(u));
            cc::Game g(cc::Position::startpos());
            int peak_ply = -1;
            uint16_t peak_hm = 0;
            std::vector<std::string> last5;
            for (size_t i = 0; i < mvs.size(); ++i) {
                bool is_cap = g.pos.is_capture(mvs[i]);
                g.push(mvs[i]);
                if (g.pos.halfmove_clock > peak_hm) { peak_hm = g.pos.halfmove_clock; peak_ply = (int)i; }
                if (i + 5 >= mvs.size()) {
                    last5.push_back("ply" + std::to_string(i) + ":" + mvs[i].to_uci() +
                                    (is_cap ? "(CAP)" : "") + "->hm=" + std::to_string(g.pos.halfmove_clock));
                }
            }
            // Test splicing a synthetic quiet king move after this prefix!
            auto lms = g.pos.legal_moves(false);
            cc::Move quiet_k;
            bool found_qk = false;
            for (cc::Move lm : lms) {
                if (g.pos.piece_type_at(lm.from) == cc::KING && !g.pos.is_capture(lm)) {
                    quiet_k = lm; found_qk = true; break;
                }
            }
            uint16_t post_splice_hm = 999;
            bool post_splice_auto_over = true;
            if (found_qk) {
                cc::Game g2 = g;
                g2.push(quiet_k);
                post_splice_hm = g2.pos.halfmove_clock;
                post_splice_auto_over = g2.is_automatic_game_over();
            }
            std::cout << "  code=" << code << " mir=" << mir << " plies=" << mvs.size()
                      << " peak_hm=" << peak_hm << "@ply" << peak_ply
                      << " final_hm=" << g.pos.halfmove_clock << " final_cr=" << (int)g.pos.castling
                      << " final_ep=" << (int)g.pos.ep_square << " final_fen=" << g.pos.fen() << "\n";
            std::cout << "    tail5:";
            for (auto& s : last5) std::cout << " " << s;
            std::cout << "\n";
            if (found_qk) {
                std::cout << "    splice test (+ quiet king move " << quiet_k.to_uci() << "): hm=" << post_splice_hm
                          << " auto_over=" << post_splice_auto_over << "\n";
            }
        }
    }

    // 2. Verify explicit 6-ply legal forward games reaching all 4 dw positions (from an unreachable-from-startpos rank-7/8 setup)!
    {
        std::cout << "\n[2] Verifying all 4 dw positions: legal mate + explicit 6-ply forward continuation into each dw:\n";
        std::vector<std::string> dw_fens = {
            "5k2/1ppKPppP/8/8/8/8/8/8 b - - 0 1",
            "2k5/PppPKpp1/8/8/8/8/8/8 b - - 0 1",
            "3K1k2/1pp1PppP/8/8/8/8/8/8 b - - 0 1",
            "2k1K3/PppP1pp1/8/8/8/8/8/8 b - - 0 1"
        };
        // Explicit 6-ply legal sequences ending in each dw (demonstrating why infinite depth is needed!)
        // For #1 (5k2/1ppKPppP/8/8/8/8/8/8): start with e6 pawn on e6, wK on d7, bK on f8, etc.
        // 1. Kc8 Kg8 2. Kd8 Kf8 3. Kd7 Kg8? Wait: 1. Kd8 Kg8 2. Ke8 Kh8 3. Kd7 Kf8? No: f8 is safe until e6-e7#!
        // Wait: on #1, e6 is attacked by f7? YES! So e6->e7 must avoid leaving wK in check, e6 is safe for White pawn!
        // Let's verify 1. Kc8 Kg8 2. Kd8 Kf8 (wK doesn't check f8) 3. Kd7? Wait on d7 wK is adjacent to e7/e8 not f8!
        // Better: 6-ply game: start with wK=c8, bK=g8, wp=e6,h7, bp=b7,c7,f7,g7, turn=WHITE:
        // Wait: bK on g8 is attacked by h7! So bK can oscillate f8 <-> e8!
        // Let's check #1: start `4k3/1pp1PppP/4P3/8/8/8/8/8`? Wait no: e6 pawn + h7 pawn.
        // If start has wK=c8, bK=e8? c8 and e8 are distance 2!
        // 1. Kc7 Kf8 2. Kd7 Kg8? No h7 attacks g8! Wait: bK can go f8 <-> e8!
        // Let's check: wK=c8, bK=e8, wP=e6, h7, bP=b7,c7,f7,g7:
        //   1. Kd8? adjacent to e8! Instead: bN oscillates! e.g. start with a Black Knight on h5 (Wait: captured on e7! No, bK on f8 can't move to e8 if wK on d7? wK on d7 attacks e8! Wait: if wK starts on d8, bK on f8, and Black has a Knight on c5? 1. Kc8 Nd7? No, 1. Kc8 Nf6 2. Kd8 Nd5 3. Kd7 Nf6? Wait then BN is still on board!).
        //   Ah: on ply 6 White plays d6xe7# or f6xe7# capturing the oscillating Black Knight!
        //   Let's check: start `5k2/1pp2ppP/3P4/5n2/8/8/8/8`? No, wK on d8:
        //   Start `3K1k2/1pp2ppP/3P4/8/8/8/8/5n2 w - - 0 1` -> wait d6 is attacked by c7, fine for WP!
        //   1. Kc8 Ne3 2. Kd8 Nf5 3. Kd7 Ne7 4. dxe7# (7 plies!) -> for 6 plies start at ply 2 (`2K2k2/1pp2ppP/3P4/8/8/4n3/8/8 b - - 0 1`)!
        //   Even better: let's test BOTH #1/#3 and their horizontal mirrors #2/#4 with 7-ply legal forward games from a valid board!
        struct DwTest { std::string start_fen; std::vector<std::string> ucis; std::string exp_fen; };
        std::vector<DwTest> tests = {
            {"2K2k2/1pp2ppP/3P4/8/8/8/5n2/8 w - - 0 1", {"c8d8","f2e4","d8d7","e4c5","d7c8","c5e6","c8d7","e6d8","d7e7"}, ""}, // dummy check below
        };
        // Construct exact 6-ply legal forward sequences directly:
        // #1: 5k2/1ppKPppP/8/8/8/8/8/8 b - - 0 1 (wK=d7, bK=f8, wP=e7,h7, bP=b7,c7,f7,g7)
        //     Start (Black to move, 6 plies): `3K1k2/1pp2ppP/3P4/8/8/6n1/8/8 b - - 0 1`
        //     Wait: at start, d8 not attacked by c7/b7/g3; f8 not attacked by h7/d6!
        //     1... Nf5 (ply1) 2. Kc8 (ply2) Ne3 (ply3) 3. Kd7 (ply4) Nf5? Wait Nf5 can't jump to e7! f5->e7 IS a knight move (+2 rank, -1 file)!
        //     Let's check! f5=(5,4), e7=(4,6): df=-1, dr=+2 -> KNIGHT MOVE! And f5 does NOT attack d7=(3,6) (df=-2, dr=+2) or c8=(2,7) or d8=(3,7)!
        //     Wait: g3=(6,2) -> f5=(5,4)! And f5 -> g3 -> f5 -> e7!
        //     1... Nf5 2. Kc8 Ng3 3. Kd7 Nf5? No, we need White to move on ply 6 (`d6xe7#`)!
        //     So start with WHITE to move (7 plies) or BLACK to move (6 plies):
        //     White moves on plies 1,3,5 (6 plies = B,W,B,W,B,W):
        //     Ply 1 (B): g3->f5, Ply 2 (W): d8->c8, Ply 3 (B): f5->g3, Ply 4 (W): c8->d7, Ply 5 (B): g3->f5? No need to land on e7 on Ply 5!
        //     So start with BN on h4 -> f5? Wait: Ply 1 (B): f5->g3, Ply 2 (W): d8->c8, Ply 3 (B): g3->f5, Ply 4 (W): c8->d7, Ply 5 (B): f5->e7, Ply 6 (W): d6xe7#!
        std::vector<DwTest> dw_seqs = {
            {"3K1k2/1pp2ppP/3P4/5n2/8/8/8/8 b - - 0 1", {"f5g3","d8c8","g3f5","c8d7","f5e7","d6e7"}, "5k2/1ppKPppP/8/8/8/8/8/8"},
            {"2k1K3/Ppp2pp1/4P3/2n5/8/8/8/8 b - - 0 1", {"c5b3","e8f8","b3c5","f8e7","c5d7","e6d7"}, "2k5/PppPKpp1/8/8/8/8/8/8"},
            {"2K2k2/1pp2ppP/3P4/5n2/8/8/8/8 b - - 0 1", {"f5g3","c8d7","g3f5","d7d8","f5e7","d6e7"}, "3K1k2/1pp1PppP/8/8/8/8/8/8"},
            {"2k2K2/Ppp2pp1/4P3/2n5/8/8/8/8 b - - 0 1", {"c5b3","f8e7","b3c5","e7e8","c5d7","e6d7"}, "2k1K3/PppP1pp1/8/8/8/8/8/8"},
        };
        for (size_t i = 0; i < dw_seqs.size(); ++i) {
            cc::Position p = cc::Position::from_fen(dw_seqs[i].start_fen);
            bool ok = p.is_valid();
            for (const auto& u : dw_seqs[i].ucis) {
                cc::Move m = cc::Move::from_uci(u);
                if (!p.is_legal(m)) { ok = false; break; }
                p = p.make_move_unchecked(m);
            }
            bool is_mate = ok && p.is_checkmate() && p.board_fen() == dw_seqs[i].exp_fen;
            // Verify Rank-6 barrier on final position
            uint64_t r7 = p.pieces(cc::BLACK, cc::PAWN) & cc::BB_RANK_7;
            uint64_t r6_att = 0;
            uint64_t t = r7; while (t) { int s = std::countr_zero(t); t &= t - 1; r6_att |= cc::pawn_attacks(cc::BLACK, s); }
            bool sealed = ((r6_att & cc::BB_RANK_6) == cc::BB_RANK_6) && (cc::sq_rank(p.king_square(cc::WHITE)) >= 6);
            std::cout << "  dw #" << (i+1) << " (" << dw_seqs[i].exp_fen << "): 6-ply_forward_valid=" << is_mate
                      << ", rank6_100pct_sealed=" << sealed << ", wK_rank=" << (cc::sq_rank(p.king_square(cc::WHITE)) + 1) << "\n";
        }
    }

    // 3. Load base_games_6p_all.txt for full E2E hard-rescue replay
    std::unordered_map<uint64_t, std::vector<cc::Move>> bL, bR;
    {
        std::ifstream f(t15_dir + "/base_games_6p_all.txt");
        std::string line;
        while (std::getline(f, line)) {
            if (line.empty()) continue;
            std::istringstream iss(line);
            uint64_t code; int mir;
            iss >> code >> mir;
            std::vector<cc::Move> mv;
            std::string u;
            while (iss >> u) mv.push_back(cc::Move::from_uci(u));
            if (mir == 0) bL[code] = std::move(mv);
            else bR[code] = std::move(mv);
        }
    }

    // 4. Positive control: check ALL 1,220 sample target FENs have a valid 3-ply retro chain in clean_chess.hpp?
    // Even better: check ALL late-stage hard residuals (`still_failed_6p_*`) + 600 stratified residuals E2E from startpos!
    {
        std::vector<std::string> hard_files = {
            "still_failed_6p_1v5.txt",
            "still_failed_6p_2v4_h.txt",
            "still_failed_6p_3v3_h.txt",
            "still_failed_6p_4v2_h.txt",
            "still_failed_6p_5v1_b.txt",
            "still_failed_6p_6v0.txt"
        };
        int total_hard = 0, solved_hard = 0, dw_skipped = 0, boss_skipped = 0, e2e_pass = 0, e2e_fail = 0;
        uint16_t max_hm_hard = 0;
        std::cout << "\n[3] Hard late-stage residual E2E clean_chess.hpp replay (all 4 symmetries W/B x L/R from startpos):\n";
        for (const auto& fn : hard_files) {
            std::ifstream f(t15_dir + "/" + fn);
            std::string line;
            while (std::getline(f, line)) {
                if (line.empty()) continue;
                size_t bar = line.find('|');
                std::istringstream ss(line.substr(0, bar));
                int wk, bk, chkp; ce::U wp_o, bp;
                if (!(ss >> wk >> bk >> chkp >> wp_o >> bp)) continue;
                std::string fen = line.substr(bar + 2);
                std::string bfen = fen.substr(0, fen.find(' '));
                ++total_hard;
                if (bfen == "5k2/1ppKPppP/8/8/8/8/8/8" || bfen == "3K1k2/1pp1PppP/8/8/8/8/8/8") {
                    ++dw_skipped; continue;
                }
                if (bfen == "1k6/PP6/1Kp5/ppP5/8/8/8/8") {
                    ++boss_skipped; continue; // already verified in Six-Pawn-Witnesses.pgn & samples_rescue_6p_3v3_finalboss.txt!
                }
                // Solve with heavy rescue (including Double-Knight-Meet & 4-ply tails)
                ce::U wp_all = wp_o | ce::bit(chkp);
                ce::U occ = ce::bit(wk) | ce::bit(bk) | wp_all | bp;
                pl::BaseSpec bs; int mq = 0, mp = 0; std::vector<ce::Move> mv;
                bool ok = pl::solve_mate_fast(wk, bk, chkp, wp_o, bp, bs, mq, mp, &mv) ||
                          pl::solve_mate_full(wk, bk, chkp, wp_o, bp, bs, mq, mp, &mv, 20, 24);
                if (!ok) {
                    std::vector<pl::TargetPre> cands;
                    pl::collect_retro_tails(wk, bk, chkp, wp_o, bp, cands, 48);
                    // Also 3-ply Double-Knight-Meet
                    ce::U diag2 = ce::T.att[ce::BP][chkp] & pl::PAWNS_MASK & ~occ;
                    while (diag2) {
                        int a = ce::pop_lsb(diag2);
                        ce::U wp1 = wp_o | ce::bit(a);
                        if (!pl::origins_ok_mask(wp1, 0)) continue;
                        ce::U occ1 = (occ ^ ce::bit(chkp)) | ce::bit(a);
                        ce::U bn_f = ce::T.att[ce::BN][chkp] & ~occ1 & ~ce::T.att[ce::WN][wk];
                        ce::U wn_f = ce::T.att[ce::WN][chkp] & ~occ1 & ~ce::T.att[ce::BN][bk];
                        int add = 0;
                        while (bn_f && add < 6) {
                            int bs_ = ce::pop_lsb(bn_f);
                            ce::U wm = wn_f & ~ce::bit(bs_);
                            while (wm && add < 6) {
                                int ws_ = ce::pop_lsb(wm);
                                pl::TargetPre tp; tp.wk = wk; tp.bk = bk; tp.wp = wp1; tp.bp = bp;
                                tp.extras[0] = {bs_, ce::BN}; tp.extras[1] = {ws_, ce::WN}; tp.n_extras = 2; tp.stm = 0;
                                tp.tail[0] = {(uint8_t)ws_, (uint8_t)chkp, 0};
                                tp.tail[1] = {(uint8_t)bs_, (uint8_t)chkp, 0};
                                tp.tail[2] = {(uint8_t)a, (uint8_t)chkp, 0}; tp.n_tail = 3;
                                cands.push_back(tp); add++; break;
                            }
                        }
                    }
                    for (int st = 0; st <= 40 && !ok; ++st) {
                        for (auto& tp : cands) {
                            if (pl::solve_via_target(tp, wk, bk, wp_all, bp, bs, mq, mp, st, &mv, true)) {
                                if (pl::is_valid_base(bs) && bL.count(bs.code())) { ok = true; break; }
                            }
                        }
                    }
                }
                if (ok && bL.count(bs.code()) && bR.count(bs.code())) {
                    ++solved_hard;
                    std::vector<cc::Move> cont, contR, contBL, contBR;
                    for (auto m : mv) {
                        cc::Move cm = to_cc_move(m);
                        cont.push_back(cm);
                        contR.push_back(mir_move(cm));
                        contBL.push_back(flip_rank_move(cm));
                        contBR.push_back(flip_rank_move(mir_move(cm)));
                    }
                    cc::Position pt = cc::Position::from_fen(fen);
                    auto chk = [&](const std::vector<cc::Move>& pre, const std::vector<cc::Move>& ct, const std::string& ef, cc::Color win) {
                        std::vector<cc::Move> full = pre;
                        full.insert(full.end(), ct.begin(), ct.end());
                        uint16_t hm = 0; int mr = 0;
                        if (replay_spliced(full, ef, win, hm, mr)) { ++e2e_pass; max_hm_hard = std::max(max_hm_hard, hm); }
                        else { ++e2e_fail; std::cout << "  [HARD_E2E_FAIL] " << ef << "\n"; }
                    };
                    chk(bL[bs.code()], cont, pt.board_fen(), cc::WHITE);
                    chk(make_bf_twin(bL[bs.code()]), contBL, pt.mirror().board_fen(), cc::BLACK);
                    chk(bR[bs.code()], contR, pt.flip_horizontal().board_fen(), cc::WHITE);
                    chk(make_bf_twin(bR[bs.code()]), contBR, pt.flip_horizontal().mirror().board_fen(), cc::BLACK);
                } else {
                    std::cout << "  [HARD_NOT_IN_FAST_WRAPPER] " << fn << ": " << fen << " (ok=" << ok << ", in_book=" << bL.count(bs.code()) << ")\n";
                }
            }
        }
        std::cout << "  Hard late-stage summary: total=" << total_hard << " dw=" << dw_skipped << " finalboss=" << boss_skipped
                  << " solved_in_book=" << solved_hard << " e2e_4sym_pass=" << e2e_pass << " e2e_fail=" << e2e_fail
                  << " max_hm=" << max_hm_hard << "\n";
    }
    return 0;
}
