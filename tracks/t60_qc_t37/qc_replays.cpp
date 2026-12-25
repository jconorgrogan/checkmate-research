// SA-60 Cold Adversarial Clean-Room Replayer (ZERO python-chess, ZERO t37 code)
// Uses ONLY /Users/computer/checkmate-work/tracks/t20_cleanroom_qc/clean_chess.hpp
#include "/Users/computer/checkmate-work/tracks/t20_cleanroom_qc/clean_chess.hpp"
#include <algorithm>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <map>
#include <set>
#include <sstream>
#include <string>
#include <vector>

using namespace clean_chess;
namespace fs = std::filesystem;

static std::string to_lower(std::string s) {
    for (char &c : s) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
    return s;
}

static std::vector<std::string> split_ws(const std::string &s) {
    std::istringstream iss(s);
    std::vector<std::string> out;
    std::string tok;
    while (iss >> tok) out.push_back(tok);
    return out;
}

static std::vector<std::string> make_mirror_moves(const std::vector<std::string> &w_moves, std::string &err) {
    if (w_moves.empty()) { err = "empty move list"; return {}; }
    std::string m0 = to_lower(w_moves[0]);
    if (m0.size() != 4 || m0[0] < 'a' || m0[0] > 'h' || m0[1] != '2' || m0[2] != m0[0] || m0[3] != '4') {
        err = "first move not X2X4 starter-swap: " + m0;
        return {};
    }
    char f0 = m0[0];
    std::vector<std::string> b_moves;
    b_moves.reserve(w_moves.size() + 3);
    b_moves.push_back("g1f3");
    b_moves.push_back(std::string(1, f0) + "7" + f0 + "6");
    b_moves.push_back("f3g1");
    b_moves.push_back(std::string(1, f0) + "6" + f0 + "5");
    for (size_t i = 1; i < w_moves.size(); ++i) {
        Move mv = Move::from_uci(to_lower(w_moves[i]));
        b_moves.push_back(mv.mirror().to_uci());
    }
    return b_moves;
}

struct PrefixStats {
    size_t lines = 0;
    size_t pass = 0;
    size_t fail = 0;
    size_t dead_mat = 0;
    size_t ep_end = 0;
    size_t clock_gt50 = 0;
    int max_plies = 0;
    int max_hm_any = 0;
    int max_hm_end = 0;
    int max_rep = 0;
    std::vector<std::string> sample_fails;
};

static bool replay_one_prefix_seq(const std::vector<std::string> &moves, Game &g, std::string &err, bool &is_dead) {
    is_dead = false;
    g = Game(Position::startpos());
    for (size_t i = 0; i < moves.size(); ++i) {
        if (g.is_automatic_game_over()) {
            err = "premature game over before ply " + std::to_string(i + 1) + " outcome=" + g.outcome_string();
            return false;
        }
        Move m;
        try { m = Move::from_uci(to_lower(moves[i])); }
        catch (const std::exception &e) { err = e.what(); return false; }
        if (!g.pos.is_legal(m)) {
            err = "illegal move " + moves[i] + " at ply " + std::to_string(i + 1) + " in " + g.pos.fen();
            return false;
        }
        g.push(m);
        if (g.pos.is_insufficient_material()) {
            is_dead = true;
            err = "dead material at ply " + std::to_string(i + 1) + " in " + g.pos.fen();
            return false;
        }
        if (g.pos.halfmove_clock >= 150) {
            err = "75-move clock >= 150 at ply " + std::to_string(i + 1);
            return false;
        }
        if (g.current_repetition_count() >= 5) {
            err = "5-fold rep at ply " + std::to_string(i + 1);
            return false;
        }
        if (g.is_automatic_game_over()) {
            err = "auto game over at ply " + std::to_string(i + 1) + " (" + g.outcome_string() + ") in " + g.pos.fen();
            return false;
        }
    }
    return true;
}

static PrefixStats audit_prefix_file(const std::string &path) {
    PrefixStats st;
    std::ifstream in(path);
    if (!in) {
        st.fail = 1;
        st.sample_fails.push_back("Cannot open " + path);
        return st;
    }
    std::string line;
    size_t lno = 0;
    while (std::getline(in, line)) {
        ++lno;
        auto toks = split_ws(line);
        if (toks.size() < 2) continue;
        ++st.lines;
        std::vector<std::string> w_moves(toks.begin() + 1, toks.end());
        Game gw, gb;
        std::string err;
        bool dead_w = false, dead_b = false;
        bool ok = replay_one_prefix_seq(w_moves, gw, err, dead_w);
        if (dead_w) st.dead_mat++;
        if (ok) {
            if (gw.pos.has_legal_en_passant()) { ok = false; st.ep_end++; err = "legal EP at end: " + gw.pos.fen(); }
            else if (gw.pos.halfmove_clock > 50) { ok = false; st.clock_gt50++; err = "end clock > 50: " + std::to_string(gw.pos.halfmove_clock); }
        }
        if (ok) {
            auto b_moves = make_mirror_moves(w_moves, err);
            if (b_moves.empty()) ok = false;
            else {
                ok = replay_one_prefix_seq(b_moves, gb, err, dead_b);
                if (dead_b) st.dead_mat++;
                if (ok) {
                    Position mir = gb.pos.mirror();
                    if (mir.board_fen() != gw.pos.board_fen() ||
                        mir.turn != gw.pos.turn ||
                        mir.castling != gw.pos.castling ||
                        mir.halfmove_clock != gw.pos.halfmove_clock ||
                        gb.pos.has_legal_en_passant()) {
                        ok = false;
                        err = "mirror mismatch: W=" + gw.pos.fen() + " vs B.mirror=" + mir.fen();
                    }
                }
            }
        }
        if (ok) {
            st.pass++;
            st.max_plies = std::max(st.max_plies, std::max(gw.ply_count, gb.ply_count));
            st.max_hm_any = std::max(st.max_hm_any, (int)std::max(gw.max_clock_seen, gb.max_clock_seen));
            st.max_hm_end = std::max(st.max_hm_end, (int)gw.pos.halfmove_clock);
            st.max_rep = std::max(st.max_rep, std::max(gw.max_rep_seen, gb.max_rep_seen));
        } else {
            st.fail++;
            if (st.sample_fails.size() < 15) {
                st.sample_fails.push_back("L" + std::to_string(lno) + " [" + toks[0] + "]: " + err);
            }
        }
    }
    return st;
}

struct WitStats {
    size_t games = 0;
    size_t pass = 0;
    size_t fail = 0;
    int max_plies = 0;
    int max_hm_any = 0;
    int max_hm_end = 0;
    int max_rep = 0;
    size_t rights_count = 0;
    size_t n0_8_count = 0;
    size_t ep_mate_count = 0;
    size_t promo_mate_count = 0;
    std::set<std::string> invs;
    std::vector<std::string> sample_fails;
};

static bool replay_full_game_seq(const std::vector<std::string> &moves, Game &g, std::string &err,
                                 bool &had_8p_2cap, bool &last_was_ep, bool &last_was_promo) {
    g = Game(Position::startpos());
    had_8p_2cap = false;
    last_was_ep = false;
    last_was_promo = false;
    std::vector<int> pcounts;
    pcounts.reserve(moves.size() + 1);
    pcounts.push_back(g.pos.piece_count());
    for (size_t i = 0; i < moves.size(); ++i) {
        if (g.is_automatic_game_over()) {
            err = "premature game over before ply " + std::to_string(i + 1) + " (" + g.outcome_string() + ")";
            return false;
        }
        Move m;
        try { m = Move::from_uci(to_lower(moves[i])); }
        catch (const std::exception &e) { err = e.what(); return false; }
        if (!g.pos.is_legal(m)) {
            err = "illegal move " + moves[i] + " at ply " + std::to_string(i + 1) + " in " + g.pos.fen();
            return false;
        }
        bool is_last = (i + 1 == moves.size());
        if (is_last) {
            last_was_ep = g.pos.is_en_passant(m);
            last_was_promo = (m.promo != NONE);
        }
        g.push(m);
        pcounts.push_back(g.pos.piece_count());
        if (!is_last) {
            if (g.is_automatic_game_over()) {
                err = "premature auto game over at ply " + std::to_string(i + 1) + " (" + g.outcome_string() + ")";
                return false;
            }
            if (g.pos.halfmove_clock >= 150) { err = "clock >= 150 before mate"; return false; }
            if (g.current_repetition_count() >= 5) { err = "5-fold rep before mate"; return false; }
        }
    }
    if (!g.pos.is_checkmate()) {
        err = "final pos not checkmate: " + g.pos.fen();
        return false;
    }
    if (g.pos.halfmove_clock > 150) {
        err = "final clock > 150: " + std::to_string(g.pos.halfmove_clock);
        return false;
    }
    // Check if the final 3 plies passed through 8 pieces (2 captures to reach 6)
    if (pcounts.size() >= 4 && pcounts.back() == 6 && pcounts[pcounts.size() - 3] == 8) {
        had_8p_2cap = true;
    }
    return true;
}

static WitStats audit_witness_tsv(const std::string &path) {
    WitStats st;
    std::ifstream in(path);
    if (!in) {
        st.fail = 1;
        st.sample_fails.push_back("Cannot open " + path);
        return st;
    }
    std::string line;
    size_t lno = 0;
    while (std::getline(in, line)) {
        ++lno;
        if (line.empty()) continue;
        size_t t1 = line.find('\t');
        size_t t2 = (t1 == std::string::npos) ? std::string::npos : line.find('\t', t1 + 1);
        if (t1 == std::string::npos || t2 == std::string::npos) {
            st.fail++;
            st.sample_fails.push_back("L" + std::to_string(lno) + ": bad TSV columns");
            continue;
        }
        std::string inv = line.substr(0, t1);
        std::string exp_fen = line.substr(t1 + 1, t2 - t1 - 1);
        auto w_moves = split_ws(line.substr(t2 + 1));
        st.games++;
        st.invs.insert(inv);

        Game gw, gb;
        std::string err;
        bool had8 = false, is_ep = false, is_pr = false;
        bool ok = replay_full_game_seq(w_moves, gw, err, had8, is_ep, is_pr);
        if (ok) {
            Position exp = Position::from_fen(exp_fen);
            if (gw.pos.board_fen() != exp.board_fen() ||
                gw.pos.turn != exp.turn ||
                gw.pos.castling != exp.castling) {
                ok = false;
                err = "FEN mismatch: got " + gw.pos.fen() + " vs exp " + exp_fen;
            }
            if (ok && gw.pos.turn != BLACK) {
                ok = false;
                err = "expected Black to move (White wins), got White to move";
            }
        }
        if (ok) {
            auto b_moves = make_mirror_moves(w_moves, err);
            bool d1 = false, d2 = false, d3 = false;
            if (b_moves.empty()) ok = false;
            else ok = replay_full_game_seq(b_moves, gb, err, d1, d2, d3);
            if (ok) {
                Position mir = gb.pos.mirror();
                if (gb.pos.turn != WHITE ||
                    mir.board_fen() != gw.pos.board_fen() ||
                    mir.castling != gw.pos.castling) {
                    ok = false;
                    err = "Black-win mirror mismatch: " + gb.pos.fen();
                }
            }
        }
        if (ok) {
            st.pass++;
            st.max_plies = std::max(st.max_plies, std::max(gw.ply_count, gb.ply_count));
            st.max_hm_any = std::max(st.max_hm_any, (int)std::max(gw.max_clock_seen, gb.max_clock_seen));
            st.max_hm_end = std::max(st.max_hm_end, (int)gw.pos.halfmove_clock);
            st.max_rep = std::max(st.max_rep, std::max(gw.max_rep_seen, gb.max_rep_seen));
            if (gw.pos.castling != CR_NONE) st.rights_count++;
            if (had8) st.n0_8_count++;
            if (is_ep) st.ep_mate_count++;
            if (is_pr) st.promo_mate_count++;
        } else {
            st.fail++;
            if (st.sample_fails.size() < 15) {
                st.sample_fails.push_back("L" + std::to_string(lno) + " [" + inv + "]: " + err);
            }
        }
    }
    return st;
}

static void audit_pgn(const std::string &path) {
    auto games = parse_pgn_file(path);
    size_t pass = 0, fail = 0, rights = 0;
    int max_plies = 0, max_hm_any = 0, max_hm_end = 0, max_rep = 0;
    std::set<std::string> invs;
    std::vector<std::string> special_verified;
    for (size_t idx = 0; idx < games.size(); ++idx) {
        const auto &pg = games[idx];
        Game g(Position::startpos());
        bool ok = true;
        std::string err;
        for (size_t i = 0; i < pg.san_moves.size(); ++i) {
            if (g.is_automatic_game_over()) { ok = false; err = "early game over at ply " + std::to_string(i + 1); break; }
            try { g.push_san(pg.san_moves[i]); }
            catch (const std::exception &e) { ok = false; err = e.what(); break; }
            if (i + 1 < pg.san_moves.size()) {
                if (g.is_automatic_game_over() || g.pos.halfmove_clock >= 150 || g.current_repetition_count() >= 5) {
                    ok = false; err = "premature auto draw at ply " + std::to_string(i + 1); break;
                }
            }
        }
        if (ok && !g.pos.is_checkmate()) { ok = false; err = "not checkmate: " + g.pos.fen(); }
        if (ok && g.pos.halfmove_clock > 150) { ok = false; err = "clock > 150"; }
        if (ok) {
            auto itf = pg.headers.find("TargetFEN");
            if (itf != pg.headers.end()) {
                Position exp = Position::from_fen(itf->second);
                if (g.pos.board_fen() != exp.board_fen() || g.pos.turn != exp.turn || g.pos.castling != exp.castling) {
                    ok = false; err = "TargetFEN mismatch: got " + g.pos.fen() + " vs " + itf->second;
                }
            }
        }
        if (ok) {
            pass++;
            max_plies = std::max(max_plies, g.ply_count);
            max_hm_any = std::max(max_hm_any, (int)g.max_clock_seen);
            max_hm_end = std::max(max_hm_end, (int)g.pos.halfmove_clock);
            max_rep = std::max(max_rep, g.max_rep_seen);
            if (g.pos.castling != CR_NONE) rights++;
            auto iti = pg.headers.find("Inventory");
            if (iti != pg.headers.end()) invs.insert(iti->second);
            auto ite = pg.headers.find("Event");
            if (ite != pg.headers.end() && ite->second.find("Representative") == std::string::npos) {
                special_verified.push_back("  PGN #" + std::to_string(idx + 1) + ": " + ite->second +
                    " | plies=" + std::to_string(g.ply_count) + " hm_max=" + std::to_string(g.max_clock_seen) +
                    " hm_end=" + std::to_string(g.pos.halfmove_clock) + " rep=" + std::to_string(g.max_rep_seen) +
                    " fen=" + g.pos.fen());
            }
        } else {
            fail++;
            std::cout << "  PGN FAIL #" << (idx + 1) << ": " << err << "\n";
        }
    }
    std::cout << "PGN [" << path << "]: total=" << games.size() << " pass=" << pass << " fail=" << fail
              << " invs=" << invs.size() << " rights_games=" << rights
              << " max_plies=" << max_plies << " max_hm_any=" << max_hm_any
              << " max_hm_end=" << max_hm_end << " max_rep=" << max_rep << "\n";
    for (const auto &s : special_verified) std::cout << s << "\n";
}

int main() {
    const std::string base = "/Users/computer/checkmate-work/tracks/t37_six_piece_kb2/";
    std::cout << "=== 1. CLEAN-ROOM PREFIX REPLAYS (W+B) ===\n";
    std::vector<std::string> pfiles = {
        "prefixes_kpb_clean_verified.txt",
        "used_prefixes_clean_chain_all.txt",
        "audit_all_book_prefixes.txt",
        "audit_used_prefixes.txt",
        "unres1/used_prefixes.txt",
        "unres2/used_prefixes.txt",
        "unres3/used_prefixes.txt",
        "unres4/used_prefixes.txt",
        "unres5/used_prefixes.txt",
        "unres_bp_p3/used_prefixes.txt",
        "used_bp_clean_final.txt",
        "used_bp_clean_zero.txt",
        "unres_kpb1/used_prefixes.txt",
        "unres_kpb2/used_prefixes.txt",
        "unres_kpb3/used_prefixes.txt",
        "used_kpb_clean_final.txt",
        "used_kpb_clean_zero.txt"
    };
    for (const auto &rf : pfiles) {
        auto st = audit_prefix_file(base + rf);
        std::cout << "PREFIX [" << rf << "]: lines=" << st.lines << " (W+B=" << (2 * st.lines) << ")"
                  << " pass=" << st.pass << " fail=" << st.fail
                  << " dead_mat=" << st.dead_mat << " ep_end=" << st.ep_end << " clk>50=" << st.clock_gt50
                  << " max_plies=" << st.max_plies << " max_hm_any=" << st.max_hm_any
                  << " max_hm_end=" << st.max_hm_end << " max_rep=" << st.max_rep << "\n";
        for (const auto &f : st.sample_fails) std::cout << "   FAIL: " << f << "\n";
    }

    std::cout << "\n=== 2. CLEAN-ROOM FULL-GAME WITNESS REPLAYS (W+B) ===\n";
    std::vector<std::string> wfiles = {
        "witnesses_all_verified.tsv",
        "wit_clean_consolidated.tsv",
        "wit_bp_clean_final.tsv",
        "wit_bp_clean_zero.tsv",
        "wit_kpb_clean_final.tsv",
        "wit_kpb_clean_zero.tsv",
        "witnesses_pass1.tsv",
        "witnesses_pass2.tsv",
        "witnesses_pass3.tsv",
        "witnesses_pass4.tsv",
        "witnesses_pass5.tsv",
        "witnesses_bp_p3.tsv",
        "witnesses_kpb_p1.tsv",
        "witnesses_kpb_p2.tsv",
        "witnesses_kpb_p3.tsv",
        "witnesses_kpb_astar.tsv"
    };
    for (const auto &rf : wfiles) {
        if (!fs::exists(base + rf)) continue;
        auto st = audit_witness_tsv(base + rf);
        std::cout << "WITNESS [" << rf << "]: games=" << st.games << " (W+B=" << (2 * st.games) << ")"
                  << " pass=" << st.pass << " fail=" << st.fail
                  << " invs=" << st.invs.size() << " rights=" << st.rights_count
                  << " n0_8_2cap=" << st.n0_8_count << " ep_mate=" << st.ep_mate_count
                  << " promo_mate=" << st.promo_mate_count
                  << " max_plies=" << st.max_plies << " max_hm_any=" << st.max_hm_any
                  << " max_hm_end=" << st.max_hm_end << " max_rep=" << st.max_rep << "\n";
        for (const auto &f : st.sample_fails) std::cout << "   FAIL: " << f << "\n";
    }

    std::cout << "\n=== 3. CLEAN-ROOM PGN REPLAY ===\n";
    audit_pgn(base + "sample_witnesses.pgn");

    // Verify specific motif FENs claimed in report exist in witnesses_all_verified.tsv and inspect their ending sequences!
    std::cout << "\n=== 4. SPECIFIC REPORT MOTIF AUDIT ===\n";
    std::vector<std::string> target_fens = {
        "7k/5KPB/5N1p/8/8/8/8/8 b - - 0 1",
        "8/8/8/8/8/8/5KPk/1B3N1b b - - 0 1",
        "8/8/8/8/8/6B1/5KPk/1B5b b - - 0 1",
        "8/8/8/8/8/1B6/kPP5/b1K5 b - - 0 1",
        "kBK5/pPp5/8/8/8/8/8/8 b - - 0 1",
        "5KBk/5pPp/8/8/8/8/8/8 b - - 0 1",
        "2k5/2PP4/1K2B3/2p5/8/8/8/8 b - - 0 1",
        "8/8/4Pk2/7K/8/B6B/8/B7 b - - 0 1",
        "8/2K5/kPN5/8/8/8/6P1/5B2 b - - 0 1",
        "8/2K5/kPN5/8/8/8/6B1/5B2 b - - 0 1",
        "6Bb/5K1k/6p1/6P1/8/8/8/8 b - - 0 1",
        "7B/7B/8/8/8/K6P/7P/k7 b - - 0 1",
        "B7/B7/8/8/8/P6K/P7/7k b - - 0 1"
    };
    std::map<std::string, std::pair<std::string, std::string>> wit_by_fen;
    {
        std::ifstream in(base + "witnesses_all_verified.tsv");
        std::string line;
        while (std::getline(in, line)) {
            size_t t1 = line.find('\t'), t2 = line.find('\t', t1 + 1);
            if (t1 != std::string::npos && t2 != std::string::npos) {
                wit_by_fen[line.substr(t1 + 1, t2 - t1 - 1)] = {line.substr(0, t1), line.substr(t2 + 1)};
            }
        }
    }
    for (const auto &tf : target_fens) {
        Position p = Position::from_fen(tf);
        bool is_m = p.is_valid() && p.is_checkmate();
        auto it = wit_by_fen.find(tf);
        std::cout << "  MOTIF [" << tf << "]: valid_mate=" << is_m;
        if (it != wit_by_fen.end()) {
            auto mvs = split_ws(it->second.second);
            std::cout << " IN_WITNESSES(" << it->second.first << ") plies=" << mvs.size() << " tail=";
            size_t start = mvs.size() > 6 ? mvs.size() - 6 : 0;
            for (size_t i = start; i < mvs.size(); ++i) std::cout << mvs[i] << (i + 1 < mvs.size() ? " " : "");
        } else {
            std::cout << " (not in witnesses_all_verified.tsv)";
        }
        std::cout << "\n";
    }
    return 0;
}
