// SA-44 Clean-Room Adversarial Replay Verifier (uses ONLY clean_chess.hpp, zero t16 code!)
// 1. Replays EVERY prefix game in ALL 21 prefixes_*.txt files (BOTH White-win AND Black-win twin!).
// 2. Replays EVERY witness game in ALL wit_*.tsv files (BOTH White-win AND Black-win twin!).
// 3. Replays EVERY PGN game in witnesses_sample.pgn via clean_chess SAN parser!
#include "/Users/computer/checkmate-work/tracks/t20_cleanroom_qc/clean_chess.hpp"
#include <algorithm>
#include <atomic>
#include <cassert>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <map>
#include <omp.h>
#include <set>
#include <sstream>
#include <string>
#include <vector>

namespace fs = std::filesystem;
using namespace clean_chess;

static std::vector<std::string> split_ws(const std::string &s) {
    std::istringstream iss(s);
    std::vector<std::string> out;
    std::string tok;
    while (iss >> tok) out.push_back(tok);
    return out;
}

static std::string to_lower_str(std::string s) {
    for (char &c : s) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
    return s;
}

static std::string inv_of_pos(const Position &p) {
    // Canonical 4-piece inventory string matching t16: sorted White (P,N,B,R,Q) then Black (p,n,b,r,q)
    static const char WCH[6] = {0, 'P', 'N', 'B', 'R', 'Q'};
    static const char BCH[6] = {0, 'p', 'n', 'b', 'r', 'q'};
    std::string out;
    for (int pt = 1; pt <= 5; ++pt) {
        int c = std::popcount(p.pieces(WHITE, static_cast<PieceType>(pt)));
        for (int i = 0; i < c; ++i) out.push_back(WCH[pt]);
    }
    for (int pt = 1; pt <= 5; ++pt) {
        int c = std::popcount(p.pieces(BLACK, static_cast<PieceType>(pt)));
        for (int i = 0; i < c; ++i) out.push_back(BCH[pt]);
    }
    return out;
}

struct ReplayResult {
    bool ok = true;
    std::string err;
    int plies = 0;
    uint16_t max_clk = 0;
    uint16_t end_clk = 0;
    int max_rep = 0;
    uint8_t end_cr = 0;
    int8_t end_ep = NO_SQ;
    Position end_pos;
};

static ReplayResult verify_sequence(const std::vector<std::string> &moves, bool must_be_mate,
                                    const std::string &expected_board_fen, bool expect_white_win) {
    ReplayResult res;
    if (moves.empty()) { res.ok = false; res.err = "empty move list"; return res; }
    Game g;
    for (size_t i = 0; i < moves.size(); ++i) {
        Move m;
        try {
            m = Move::from_uci(to_lower_str(moves[i]));
            g.push(m);
        } catch (const std::exception &e) {
            res.ok = false;
            res.err = "ply " + std::to_string(i) + " (" + moves[i] + "): " + e.what();
            return res;
        }
        bool is_last = (i + 1 == moves.size());
        if (!is_last) {
            if (g.is_automatic_game_over()) {
                res.ok = false;
                res.err = "premature automatic game over at ply " + std::to_string(i)
                        + " outcome=" + g.outcome_string()
                        + " clk=" + std::to_string(g.pos.halfmove_clock)
                        + " rep=" + std::to_string(g.current_repetition_count())
                        + " insuff=" + std::to_string(g.pos.is_insufficient_material())
                        + " fen=" + g.pos.fen();
                return res;
            }
        } else {
            if (must_be_mate) {
                if (!g.pos.is_checkmate()) {
                    res.ok = false;
                    res.err = "final pos not checkmate: " + g.pos.fen();
                    return res;
                }
                if (expect_white_win && g.pos.turn != BLACK) {
                    res.ok = false; res.err = "expected Black to move (White win)"; return res;
                }
                if (!expect_white_win && g.pos.turn != WHITE) {
                    res.ok = false; res.err = "expected White to move (Black win)"; return res;
                }
                if (g.pos.halfmove_clock > 150) {
                    res.ok = false; res.err = "halfmove_clock > 150 at mate"; return res;
                }
                if (g.max_rep_seen >= 5) {
                    res.ok = false; res.err = "5-fold rep occurred"; return res;
                }
                if (!expected_board_fen.empty() && g.pos.board_fen() != expected_board_fen) {
                    res.ok = false;
                    res.err = "board_fen mismatch: got " + g.pos.board_fen() + " exp " + expected_board_fen;
                    return res;
                }
            } else {
                // Prefix endpoint: must NOT be game over!
                if (g.is_automatic_game_over()) {
                    res.ok = false;
                    res.err = "prefix ends in automatic game over: outcome=" + g.outcome_string()
                            + " clk=" + std::to_string(g.pos.halfmove_clock)
                            + " rep=" + std::to_string(g.current_repetition_count())
                            + " insuff=" + std::to_string(g.pos.is_insufficient_material())
                            + " fen=" + g.pos.fen();
                    return res;
                }
            }
        }
    }
    res.plies = g.ply_count;
    res.max_clk = g.max_clock_seen;
    res.end_clk = g.pos.halfmove_clock;
    res.max_rep = g.max_rep_seen;
    res.end_cr = g.pos.castling;
    res.end_ep = g.pos.effective_ep_square();
    res.end_pos = g.pos;
    return res;
}

static std::vector<std::string> build_black_twin(const std::vector<std::string> &w_moves, std::string &err) {
    Move first;
    try {
        first = Move::from_uci(to_lower_str(w_moves[0]));
    } catch (const std::exception &e) {
        err = "bad first move: " + std::string(e.what());
        return {};
    }
    if (sq_rank(first.from) != 1 || sq_rank(first.to) != 3 || sq_file(first.from) != sq_file(first.to)) {
        err = "first move not White 2-step pawn push: " + w_moves[0];
        return {};
    }
    int f0 = sq_file(first.from);
    std::string w1 = (f0 != 5) ? "g1f3" : "b1c3";
    std::string w2 = (f0 != 5) ? "f3g1" : "c3b1";
    std::string bp1 = Move(make_sq(f0, 6), make_sq(f0, 5)).to_uci();
    std::string bp2 = Move(make_sq(f0, 5), make_sq(f0, 4)).to_uci();
    std::vector<std::string> b_moves;
    b_moves.reserve(w_moves.size() + 3);
    b_moves.push_back(w1);
    b_moves.push_back(bp1);
    b_moves.push_back(w2);
    b_moves.push_back(bp2);
    for (size_t i = 1; i < w_moves.size(); ++i) {
        Move m = Move::from_uci(to_lower_str(w_moves[i]));
        b_moves.push_back(m.mirror().to_uci());
    }
    return b_moves;
}

int main() {
    const fs::path root = "/Users/computer/checkmate-work/tracks/t16_six_piece";

    // =========================================================================
    // PART 1: Verify ALL prefixes_*.txt files (BOTH W and B twins!)
    // =========================================================================
    std::vector<fs::path> prefix_files;
    for (auto &ent : fs::directory_iterator(root)) {
        std::string nm = ent.path().filename().string();
        if (nm.rfind("prefixes_", 0) == 0 && nm.ends_with(".txt")) {
            prefix_files.push_back(ent.path());
        }
    }
    std::sort(prefix_files.begin(), prefix_files.end());

    struct PrefixEntry { std::string file; int line_no; std::string line; };
    std::vector<PrefixEntry> all_prefixes;
    for (auto &pf : prefix_files) {
        std::ifstream in(pf);
        std::string ln;
        int lno = 0;
        while (std::getline(in, ln)) {
            ++lno;
            if (ln.find_first_not_of(" \t\r\n") == std::string::npos) continue;
            all_prefixes.push_back({pf.filename().string(), lno, ln});
        }
    }
    std::cout << "[PART 1] Verifying ALL " << all_prefixes.size() << " prefix lines across "
              << prefix_files.size() << " prefix files (W + B twins) in clean_chess.hpp...\n" << std::flush;

    std::atomic<int> pref_fail{0};
    std::atomic<int> pref_ep_nonzero{0};
    std::atomic<int> pref_cr_nonzero{0};
    std::atomic<int> pref_clk_gt50{0};
    int pref_max_clk = 0, pref_max_end_clk = 0, pref_max_rep = 0;
    std::vector<std::string> pref_errors;

    #pragma omp parallel
    {
        int l_mclk = 0, l_eclk = 0, l_mrep = 0;
        std::vector<std::string> l_errs;
        #pragma omp for schedule(dynamic, 128)
        for (size_t i = 0; i < all_prefixes.size(); ++i) {
            auto toks = split_ws(all_prefixes[i].line);
            if (toks.size() < 2) {
                pref_fail++;
                if (l_errs.size() < 10) l_errs.push_back(all_prefixes[i].file + ":" + std::to_string(all_prefixes[i].line_no) + " too short");
                continue;
            }
            // Format: <label> <mv1> <mv2> ...
            std::vector<std::string> w_mvs(toks.begin() + 1, toks.end());
            auto rw = verify_sequence(w_mvs, false, "", true);
            if (!rw.ok) {
                pref_fail++;
                if (l_errs.size() < 10) l_errs.push_back("W " + all_prefixes[i].file + ":" + std::to_string(all_prefixes[i].line_no) + " -> " + rw.err);
                continue;
            }
            std::string berr;
            auto b_mvs = build_black_twin(w_mvs, berr);
            if (!berr.empty()) {
                pref_fail++;
                if (l_errs.size() < 10) l_errs.push_back("B-build " + all_prefixes[i].file + ":" + std::to_string(all_prefixes[i].line_no) + " -> " + berr);
                continue;
            }
            auto rb = verify_sequence(b_mvs, false, "", false);
            if (!rb.ok) {
                pref_fail++;
                if (l_errs.size() < 10) l_errs.push_back("B " + all_prefixes[i].file + ":" + std::to_string(all_prefixes[i].line_no) + " -> " + rb.err);
                continue;
            }
            if (rw.end_pos.mirror().board_fen() != rb.end_pos.board_fen() ||
                rw.end_pos.mirror().turn != rb.end_pos.turn ||
                rw.end_pos.mirror().castling != rb.end_pos.castling ||
                rw.end_clk != rb.end_clk) {
                pref_fail++;
                if (l_errs.size() < 10) l_errs.push_back("MIRROR MISMATCH " + all_prefixes[i].file + ":" + std::to_string(all_prefixes[i].line_no));
                continue;
            }
            if (rw.end_ep != NO_SQ) pref_ep_nonzero++;
            if (rw.end_cr != CR_NONE) pref_cr_nonzero++;
            if (rw.end_clk > 50) pref_clk_gt50++;
            l_mclk = std::max(l_mclk, (int)std::max(rw.max_clk, rb.max_clk));
            l_eclk = std::max(l_eclk, (int)rw.end_clk);
            l_mrep = std::max(l_mrep, std::max(rw.max_rep, rb.max_rep));
        }
        #pragma omp critical
        {
            pref_max_clk = std::max(pref_max_clk, l_mclk);
            pref_max_end_clk = std::max(pref_max_end_clk, l_eclk);
            pref_max_rep = std::max(pref_max_rep, l_mrep);
            for (auto &e : l_errs) if (pref_errors.size() < 30) pref_errors.push_back(e);
        }
    }
    std::cout << "[PART 1 RESULT] total_prefixes=" << all_prefixes.size()
              << " (W+B=" << all_prefixes.size() * 2 << ")"
              << " FAIL=" << pref_fail.load()
              << " max_clk=" << pref_max_clk
              << " max_end_clk=" << pref_max_end_clk
              << " max_rep=" << pref_max_rep
              << " end_ep_nonzero=" << pref_ep_nonzero.load()
              << " end_cr_nonzero=" << pref_cr_nonzero.load()
              << " end_clk_gt50=" << pref_clk_gt50.load() << "\n";
    for (auto &e : pref_errors) std::cout << "  PREF_ERR: " << e << "\n";

    // =========================================================================
    // PART 2: Verify ALL wit_*.tsv files (BOTH W and B twins!)
    // =========================================================================
    std::vector<fs::path> wit_files;
    for (auto &ent : fs::directory_iterator(root)) {
        std::string nm = ent.path().filename().string();
        if (nm.rfind("wit_", 0) == 0 && nm.ends_with(".tsv")) {
            wit_files.push_back(ent.path());
        }
    }
    std::sort(wit_files.begin(), wit_files.end());

    struct WitEntry { std::string file; int line_no; std::string inv; std::string fen; std::string uci; };
    std::vector<WitEntry> all_wits;
    for (auto &wf : wit_files) {
        std::ifstream in(wf);
        std::string ln;
        int lno = 0;
        while (std::getline(in, ln)) {
            ++lno;
            if (ln.find_first_not_of(" \t\r\n") == std::string::npos) continue;
            auto t1 = ln.find('\t');
            auto t2 = ln.find('\t', t1 + 1);
            if (t1 == std::string::npos || t2 == std::string::npos) continue;
            all_wits.push_back({wf.filename().string(), lno, ln.substr(0, t1), ln.substr(t1 + 1, t2 - t1 - 1), ln.substr(t2 + 1)});
        }
    }
    std::cout << "\n[PART 2] Verifying ALL " << all_wits.size() << " witness games (" << all_wits.size() * 2
              << " W+B FIDE games) across " << wit_files.size() << " wit_*.tsv files in clean_chess.hpp...\n" << std::flush;

    std::atomic<int> wit_fail{0};
    int wit_max_plies = 0, wit_max_clk = 0, wit_max_rep = 0;
    std::set<std::string> wit_invs;
    std::vector<std::string> wit_errors;

    #pragma omp parallel
    {
        int l_plies = 0, l_clk = 0, l_rep = 0;
        std::set<std::string> l_invs;
        std::vector<std::string> l_errs;
        #pragma omp for schedule(dynamic, 32)
        for (size_t i = 0; i < all_wits.size(); ++i) {
            auto &we = all_wits[i];
            auto w_mvs = split_ws(we.uci);
            Position target = Position::from_fen(we.fen);
            auto rw = verify_sequence(w_mvs, true, target.board_fen(), true);
            if (!rw.ok) {
                wit_fail++;
                if (l_errs.size() < 10) l_errs.push_back("W " + we.file + ":" + std::to_string(we.line_no) + " [" + we.inv + "] -> " + rw.err);
                continue;
            }
            if (inv_of_pos(rw.end_pos) != we.inv) {
                wit_fail++;
                if (l_errs.size() < 10) l_errs.push_back("INV MISMATCH " + we.file + ":" + std::to_string(we.line_no) + " got=" + inv_of_pos(rw.end_pos) + " exp=" + we.inv);
                continue;
            }
            std::string berr;
            auto b_mvs = build_black_twin(w_mvs, berr);
            if (!berr.empty()) {
                wit_fail++;
                if (l_errs.size() < 10) l_errs.push_back("B-build " + we.file + ":" + std::to_string(we.line_no) + " -> " + berr);
                continue;
            }
            auto rb = verify_sequence(b_mvs, true, target.mirror().board_fen(), false);
            if (!rb.ok) {
                wit_fail++;
                if (l_errs.size() < 10) l_errs.push_back("B " + we.file + ":" + std::to_string(we.line_no) + " [" + we.inv + "] -> " + rb.err);
                continue;
            }
            l_invs.insert(we.inv);
            l_plies = std::max(l_plies, rw.plies);
            l_clk = std::max(l_clk, (int)std::max(rw.max_clk, rb.max_clk));
            l_rep = std::max(l_rep, std::max(rw.max_rep, rb.max_rep));
        }
        #pragma omp critical
        {
            wit_max_plies = std::max(wit_max_plies, l_plies);
            wit_max_clk = std::max(wit_max_clk, l_clk);
            wit_max_rep = std::max(wit_max_rep, l_rep);
            for (auto &s : l_invs) wit_invs.insert(s);
            for (auto &e : l_errs) if (wit_errors.size() < 30) wit_errors.push_back(e);
        }
    }
    std::cout << "[PART 2 RESULT] total_wits=" << all_wits.size() << " (W+B=" << all_wits.size() * 2 << ")"
              << " unique_invs=" << wit_invs.size()
              << " FAIL=" << wit_fail.load()
              << " max_plies=" << wit_max_plies
              << " max_clk=" << wit_max_clk
              << " max_rep=" << wit_max_rep << "\n";
    for (auto &e : wit_errors) std::cout << "  WIT_ERR: " << e << "\n";

    // =========================================================================
    // PART 3: Parse & Replay ALL games in witnesses_sample.pgn via clean_chess SAN!
    // =========================================================================
    auto pgns = parse_pgn_file((root / "witnesses_sample.pgn").string());
    std::cout << "\n[PART 3] Verifying ALL " << pgns.size() << " PGN games in witnesses_sample.pgn via clean_chess SAN parser...\n" << std::flush;
    int pgn_fail = 0, pgn_max_clk = 0, pgn_max_rep = 0;
    for (size_t gi = 0; gi < pgns.size(); ++gi) {
        auto &pg = pgns[gi];
        Game g;
        bool ok = true;
        std::string err;
        for (size_t mi = 0; mi < pg.san_moves.size(); ++mi) {
            try {
                g.push_san(pg.san_moves[mi]);
            } catch (const std::exception &e) {
                ok = false; err = "san ply " + std::to_string(mi) + " (" + pg.san_moves[mi] + "): " + e.what(); break;
            }
            if (mi + 1 < pg.san_moves.size() && g.is_automatic_game_over()) {
                ok = false; err = "premature game over at ply " + std::to_string(mi); break;
            }
        }
        if (ok) {
            if (!g.pos.is_checkmate() || g.pos.turn != BLACK) { ok = false; err = "not White checkmate"; }
            else if (g.pos.halfmove_clock > 150) { ok = false; err = "clk > 150"; }
            else if (g.max_rep_seen >= 5) { ok = false; err = "5-fold rep"; }
            else if (pg.headers.count("TargetFEN")) {
                Position tf = Position::from_fen(pg.headers["TargetFEN"]);
                if (g.pos.board_fen() != tf.board_fen()) { ok = false; err = "TargetFEN mismatch"; }
            }
        }
        if (!ok) {
            pgn_fail++;
            std::cout << "  PGN_ERR #" << gi << ": " << err << "\n";
        } else {
            pgn_max_clk = std::max(pgn_max_clk, (int)g.max_clock_seen);
            pgn_max_rep = std::max(pgn_max_rep, g.max_rep_seen);
        }
    }
    std::cout << "[PART 3 RESULT] pgn_games=" << pgns.size()
              << " FAIL=" << pgn_fail
              << " max_clk=" << pgn_max_clk
              << " max_rep=" << pgn_max_rep << "\n";

    return (pref_fail.load() || wit_fail.load() || pgn_fail) ? 1 : 0;
}
