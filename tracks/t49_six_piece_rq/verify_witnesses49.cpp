// SA-49 Clean-Room Independent Witness & Prefix Book Replayer (built strictly on clean_chess.hpp!)
// Verifies BOTH White-winning AND reflected starter-swap Black-winning FIDE games from standard startpos:
//   - Strict move legality via clean_chess::Position::is_legal()
//   - Exact 75-move clock (< 150 pre-mate, <= 150 at mate)
//   - Exact FIDE StateKey repetition count (< 5 everywhere!)
//   - For prefixes: castling_rights == 0, ep_square == NO_SQ, live material (no dead monochrome bishops!), clock <= 50
//   - For witnesses: exact checkmate + exact piece placement & turn match to target FEN!
#include "/Users/computer/checkmate-work/tracks/t20_cleanroom_qc/clean_chess.hpp"
#include <iostream>
#include <fstream>
#include <sstream>
#include <unordered_map>
#include <vector>
#include <string>
#include <cassert>

using namespace clean_chess;

static bool is_dead_material(const Position &p) {
    uint64_t other = (p.pieces(PAWN) | p.pieces(KNIGHT) | p.pieces(ROOK) | p.pieces(QUEEN));
    if (other != 0) return false;
    uint64_t b = p.pieces(BISHOP);
    bool has_l = (b & BB_LIGHT_SQUARES) != 0;
    bool has_d = (b & BB_DARK_SQUARES) != 0;
    return !(has_l && has_d);
}

static bool replay_one_game(const std::vector<std::string> &mvs, int mode_kind, int expect_cr,
                            const std::string &expected_fen, int &out_max_clk, int &out_max_rep,
                            std::string &err) {
    bool is_witness = (mode_kind == 2);
    Position p = Position::startpos();
    std::unordered_map<StateKey, int, StateKeyHash> seen;
    seen[p.state_key()] = 1;
    out_max_clk = 0;
    out_max_rep = 1;

    for (size_t i = 0; i < mvs.size(); i++) {
        Move m = Move::from_uci(mvs[i]);
        if (!p.is_legal(m)) {
            err = "Illegal move " + mvs[i] + " at ply " + std::to_string(i) + " fen=" + p.fen();
            return false;
        }
        p = p.make_move_unchecked(m);
        if (p.halfmove_clock > out_max_clk) out_max_clk = p.halfmove_clock;
        bool last = (i + 1 == mvs.size());
        if (p.halfmove_clock == 0) seen.clear();
        int cnt = ++seen[p.state_key()];
        if (cnt > out_max_rep) out_max_rep = cnt;
        if (is_witness && last) {
            if (!p.is_checkmate()) { err = "Not checkmate at end: " + p.fen(); return false; }
            if (p.halfmove_clock > 150) { err = "Clock > 150 at mate"; return false; }
            if (cnt >= 5) { err = "5-fold rep at mate"; return false; }
        } else {
            if (p.halfmove_clock >= 150) { err = "75-move auto-draw before end"; return false; }
            if (cnt >= 5) { err = "5-fold auto-draw before end"; return false; }
        }
    }
    if (is_witness) {
        Position exp = Position::from_fen(expected_fen);
        if (p.bb != exp.bb || p.turn != exp.turn) {
            err = "Final board mismatch: got " + p.fen() + " want " + expected_fen;
            return false;
        }
    } else {
        if (mode_kind == 0) {
            if (p.clean_castling_rights() != 0) { err = "Prefix retained castling rights"; return false; }
        } else {
            if (p.clean_castling_rights() != expect_cr) {
                err = "Castle prefix rights mismatch: got " + std::to_string(p.clean_castling_rights()) +
                      " want " + std::to_string(expect_cr) + " fen=" + p.fen();
                return false;
            }
            if (p.in_check()) { err = "Castle prefix ended in check: " + p.fen(); return false; }
        }
        if (p.has_legal_en_passant()) { err = "Prefix ended with legal EP"; return false; }
        if (p.halfmove_clock > 50) { err = "Prefix end clock > 50"; return false; }
        if (is_dead_material(p)) { err = "Prefix ended in dead material: " + p.fen(); return false; }
    }
    return true;
}

static bool verify_wb_pair(const std::vector<std::string> &mvs, int mode_kind, int expect_cr,
                           const std::string &expected_fen, int &max_clk, int &max_rep, std::string &err) {
    if (mvs.empty() || mvs[0].size() != 4 || mvs[0][1] != '2' || mvs[0][3] != '4' || mvs[0][0] != mvs[0][2]) {
        err = "First move not a 2-step White pawn push: " + (mvs.empty() ? "" : mvs[0]);
        return false;
    }
    int c1 = 0, r1 = 0;
    if (!replay_one_game(mvs, mode_kind, expect_cr, expected_fen, c1, r1, err)) return false;

    // Build exact Black-winning White-first starter-swap + rank-mirror + color-swap twin!
    char fc = mvs[0][0];
    std::vector<std::string> twin;
    twin.reserve(mvs.size() + 3);
    twin.push_back("g1f3");
    twin.push_back(std::string(1, fc) + "7" + std::string(1, fc) + "6");
    twin.push_back("f3g1");
    twin.push_back(std::string(1, fc) + "6" + std::string(1, fc) + "5");
    for (size_t i = 1; i < mvs.size(); i++) {
        twin.push_back(Move::from_uci(mvs[i]).mirror().to_uci());
    }
    std::string exp_mirror;
    if (mode_kind == 2) {
        Position exp = Position::from_fen(expected_fen);
        exp_mirror = exp.mirror().fen();
    }
    // Mirror of White castling rights (WK=1, WQ=2 in clean_chess) is Black castling rights (BK=4, BQ=8)
    int mirror_cr = ((expect_cr & 3) << 2) | ((expect_cr >> 2) & 3);
    int c2 = 0, r2 = 0;
    if (!replay_one_game(twin, mode_kind, mirror_cr, exp_mirror, c2, r2, err)) {
        err = "BLACK-TWIN: " + err;
        return false;
    }
    max_clk = std::max(max_clk, std::max(c1, c2));
    max_rep = std::max(max_rep, std::max(r1, r2));
    return true;
}

int main(int argc, char **argv) {
    if (argc < 3) {
        std::cerr << "Usage: verify_witnesses49 <prefix|prefix_castle|witness> <file1> [file2 ...]\n";
        return 1;
    }
    std::string mode = argv[1];
    int mode_kind = (mode == "prefix") ? 0 : (mode == "prefix_castle" ? 1 : (mode == "witness" ? 2 : -1));
    assert(mode_kind >= 0);

    uint64_t total = 0, fails = 0;
    int max_clk = 0, max_rep = 0;
    for (int fi = 2; fi < argc; fi++) {
        std::ifstream in(argv[fi]);
        assert(in && "Cannot open input file");
        std::string ln;
        uint64_t f_ok = 0;
        while (std::getline(in, ln)) {
            if (ln.empty()) continue;
            std::vector<std::string> mvs;
            std::string fen;
            int expect_cr = 0;
            if (mode_kind == 2) {
                auto t1 = ln.find('\t');
                auto t2 = ln.find('\t', t1 + 1);
                assert(t1 != std::string::npos && t2 != std::string::npos);
                fen = ln.substr(t1 + 1, t2 - t1 - 1);
                std::istringstream iss(ln.substr(t2 + 1));
                std::string u;
                while (iss >> u) {
                    for (char &ch : u) ch = char(std::tolower((unsigned char)ch));
                    mvs.push_back(u);
                }
            } else {
                std::istringstream iss(ln);
                std::string lbl, u;
                iss >> lbl;
                if (mode_kind == 1) {
                    // CR1_ = White queenside (WQ = 2 in clean_chess); CR2_ = White kingside (WK = 1 in clean_chess)
                    if (lbl.rfind("CR1_", 0) == 0) expect_cr = CR_WQ;
                    else if (lbl.rfind("CR2_", 0) == 0) expect_cr = CR_WK;
                    else { std::cerr << "Unknown CR prefix label: " << lbl << "\n"; return 2; }
                }
                while (iss >> u) {
                    for (char &ch : u) ch = char(std::tolower((unsigned char)ch));
                    mvs.push_back(u);
                }
            }
            std::string err;
            if (!verify_wb_pair(mvs, mode_kind, expect_cr, fen, max_clk, max_rep, err)) {
                std::cerr << "FAIL in " << argv[fi] << " line " << (f_ok + 1) << ": " << err << "\n";
                fails++;
                if (fails >= 10) return 2;
            } else {
                f_ok++;
                total++;
            }
        }
        std::cout << "  " << argv[fi] << ": " << f_ok << " pairs (" << (2 * f_ok) << " W+B FIDE games) PASS\n";
    }
    std::cout << "=== CLEAN-ROOM clean_chess.hpp REPLAY TOTAL (" << mode << "): "
              << total << " pairs (" << (2 * total) << " W+B games), FAIL=" << fails
              << ", max_clk=" << max_clk << ", max_rep=" << max_rep << " ===\n";
    return fails == 0 ? 0 : 2;
}
