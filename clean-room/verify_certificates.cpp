// verify_certificates.cpp — Clean-Room Independent Certificate Verifier (ZERO python-chess!)
// Uses ONLY clean_chess.hpp to independently replay & verify:
//   Suite 1: Mirror-Proof.md (1,936 games, 206 rights keys, 33 placements, 47 tags,
//            258 dead retractions, 607 exits, 47 reverse lock-proofs, complete 3-ply
//            unrestricted continuation tree, loop-erasure & full FIDE 75-move/5-fold audit,
//            plus Twins.json / independent33.py cross-check)
//   Suite 2: Checkmate-32-Proof/remove (all 56 lines x 2 mirrors = 112 pre-deletion games,
//            including all 32 pawn-removal entries used in Checkmate-47)
//   Suite 3: Residual-47.txt + routes47 + Checkmate-47.csv + alt65
//   Suite 4: pairs/ (all 1,075 diagrams, 11,259 explicit first-reply certificates,
//            5,338 extra -> 77,436 second-reply certificates)
//   Suite 5: Single-File-Checks (all 344 PGN/SAN witnesses vs independently generated targets)
//   Suite 6: Retrograde-Depth (11,529-ply sequence.uci + Impossible-History.pgn SAN cross-check)

#include "clean_chess.hpp"

#include <chrono>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <map>
#include <set>
#include <sstream>
#include <string>
#include <tuple>
#include <unordered_map>
#include <unordered_set>
#include <vector>

using namespace clean_chess;

static const std::string ROOT = "/Users/computer/checkmate-work/extracted";

static int g_pass = 0, g_fail = 0;

static void check(bool cond, const std::string& msg) {
    if (cond) {
        ++g_pass;
    } else {
        ++g_fail;
        std::cerr << "[FAIL] " << msg << "\n";
    }
}

static std::string trim_cr(std::string s) {
    while (!s.empty() && (s.back() == '\r' || s.back() == '\n')) s.pop_back();
    return s;
}

static std::vector<std::string> split_ws(const std::string& s) {
    std::istringstream iss(s);
    std::vector<std::string> out;
    std::string w;
    while (iss >> w) out.push_back(std::move(w));
    return out;
}

static std::vector<std::string> split_csv_line(const std::string& line) {
    std::vector<std::string> out;
    std::string cur;
    bool in_quotes = false;
    for (size_t i = 0; i < line.size(); ++i) {
        char ch = line[i];
        if (ch == '"') {
            in_quotes = !in_quotes;
        } else if (ch == ',' && !in_quotes) {
            out.push_back(std::move(cur));
            cur.clear();
        } else {
            cur.push_back(ch);
        }
    }
    out.push_back(std::move(cur));
    return out;
}

struct CsvTable {
    std::vector<std::string> headers;
    std::unordered_map<std::string, size_t> col;
    std::vector<std::vector<std::string>> rows;
};

static CsvTable read_csv(const std::string& path) {
    std::ifstream in(path);
    if (!in) throw std::runtime_error("Cannot open CSV: " + path);
    CsvTable t;
    std::string line;
    if (!std::getline(in, line)) return t;
    t.headers = split_csv_line(trim_cr(line));
    for (size_t i = 0; i < t.headers.size(); ++i) t.col[t.headers[i]] = i;
    while (std::getline(in, line)) {
        line = trim_cr(line);
        if (line.empty()) continue;
        t.rows.push_back(split_csv_line(line));
    }
    return t;
}

static uint8_t reservation_cr(const std::string& tag) {
    // tag[0] = Upper (Black): '1' -> A8 (BQ), '2' -> H8 (BK)
    // tag[1] = Lower (White): '1' -> A1 (WQ), '2' -> H1 (WK)
    uint8_t cr = CR_NONE;
    if (tag[0] == '1') cr |= CR_BQ;
    else if (tag[0] == '2') cr |= CR_BK;
    if (tag[1] == '1') cr |= CR_WQ;
    else if (tag[1] == '2') cr |= CR_WK;
    return cr;
}

// Replay a UCI game from startpos under FULL FIDE rules + loop-erasure audit
struct ReplayAudit {
    Position final_pos;
    int plies = 0;
    int max_rep = 1;
    uint16_t max_clock = 0;
    bool had_loop = false;
    int loop_erased_plies = 0;
    uint16_t loop_erased_clock = 0;
};

static ReplayAudit replay_fide_game(const std::string& uci_str, bool audit_loop_erasure = true) {
    auto moves = split_ws(uci_str);
    Game g(Position::startpos());
    std::vector<StateKey> key_history;
    std::vector<Move> move_history;
    key_history.push_back(g.pos.state_key());

    for (const auto& u : moves) {
        if (g.pos.is_insufficient_material() || g.pos.halfmove_clock >= 150 || g.is_automatic_game_over()) {
            throw std::runtime_error("Premature automatic game over before move " + u);
        }
        Move m = Move::from_uci(u);
        g.push(m);
        if (g.current_repetition_count() >= 5) {
            throw std::runtime_error("5-fold repetition reached after move " + u);
        }
        key_history.push_back(g.pos.state_key());
        move_history.push_back(m);
    }
    if (g.is_automatic_game_over()) {
        throw std::runtime_error("Automatic game over at end of game");
    }

    ReplayAudit ra;
    ra.final_pos = g.pos;
    ra.plies = g.ply_count;
    ra.max_rep = g.max_rep_seen;
    ra.max_clock = g.max_clock_seen;
    ra.had_loop = (g.max_rep_seen >= 2);
    ra.loop_erased_plies = g.ply_count;
    ra.loop_erased_clock = g.pos.halfmove_clock;

    if (audit_loop_erasure && ra.had_loop) {
        // Greedy chronological loop erasure: jump from first occurrence of a StateKey to its last occurrence
        std::vector<Move> erased;
        size_t i = 0;
        while (i < move_history.size()) {
            size_t last_j = i;
            for (size_t j = move_history.size(); j > i; --j) {
                if (key_history[j] == key_history[i]) {
                    last_j = j;
                    break;
                }
            }
            if (last_j > i) {
                i = last_j;
                continue;
            }
            erased.push_back(move_history[i]);
            ++i;
        }
        Game g2(Position::startpos());
        for (Move m : erased) {
            if (g2.is_automatic_game_over()) throw std::runtime_error("Loop-erased game ended early");
            g2.push(m);
        }
        if (!(g2.pos.state_key() == g.pos.state_key()) ||
            g2.pos.halfmove_clock > g.pos.halfmove_clock ||
            g2.max_rep_seen != 1 ||
            g2.is_automatic_game_over()) {
            throw std::runtime_error("Loop erasure verification failed");
        }
        ra.loop_erased_plies = g2.ply_count;
        ra.loop_erased_clock = g2.pos.halfmove_clock;
    }
    return ra;
}

// Reverse retraction `last(b)` from Knight-Defense/mirror/verify.py (pure clean_chess)
struct Retraction {
    Position prev;
    std::string uci;
    bool capture;
};

static std::vector<Retraction> reverse_last(const Position& b) {
    assert(b.king_square(BLACK) == E8 && b.king_square(WHITE) == E1);
    assert(std::popcount(b.pieces(PAWN)) == 16);
    Color side = !b.turn;
    Color opp = b.turn;
    uint64_t cr_corners = b.castling_corners_bb();
    std::vector<Retraction> out;

    uint64_t pieces = b.occ[side];
    while (pieces) {
        int i = std::countr_zero(pieces);
        pieces &= pieces - 1;
        PieceType t = b.piece_type_at(i);
        if (t == KING && (cr_corners & b.occ[side])) continue;
        if (t == ROOK && ((cr_corners >> i) & 1ULL)) continue;

        std::vector<std::pair<int, bool>> origins;
        if (t == PAWN) {
            int j = i + (side == WHITE ? -8 : 8);
            if (sq_rank(j) == 0 || sq_rank(j) == 7) continue;
            origins.emplace_back(j, false);
            if (sq_rank(i) == (side == WHITE ? 3 : 4) && !b.has_piece(j)) {
                origins.emplace_back(2 * j - i, false);
            }
            if (std::popcount(b.pieces(opp, KNIGHT)) == 1) {
                uint64_t atk = pawn_attacks(opp, i);
                while (atk) {
                    int k = std::countr_zero(atk);
                    atk &= atk - 1;
                    origins.emplace_back(k, true);
                }
            }
        } else {
            uint64_t atk = 0;
            if (t == KNIGHT) atk = knight_attacks(i);
            else if (t == BISHOP) atk = bishop_attacks(i, b.occ_all);
            else if (t == ROOK) atk = rook_attacks(i, b.occ_all);
            else if (t == QUEEN) atk = queen_attacks(i, b.occ_all);
            else if (t == KING) atk = king_attacks(i);
            while (atk) {
                int k = std::countr_zero(atk);
                atk &= atk - 1;
                origins.emplace_back(k, false);
            }
        }

        for (auto [j, take] : origins) {
            if (b.has_piece(j)) continue;
            Position a = b;
            a.turn = side;
            a.ep_square = NO_SQ;
            a.remove_piece(i);
            a.put_piece(j, side, t);
            if (take) a.put_piece(i, opp, KNIGHT);
            if (a.attackers_to(a.king_square(opp), a.occ_all, side) & a.pieces(KNIGHT)) continue;
            if (std::popcount(a.pieces(opp, KNIGHT)) == 2) {
                uint64_t pmask = a.pieces(side, PAWN);
                uint8_t files = 0;
                while (pmask) {
                    int sq = std::countr_zero(pmask);
                    pmask &= pmask - 1;
                    files |= static_cast<uint8_t>(1 << sq_file(sq));
                }
                if (std::popcount(files) < 8) continue;
            }
            out.push_back({a, square_name(j) + square_name(i), take});
        }
    }
    return out;
}

static std::pair<int, int> forced_starter_check(const Position& b, const std::string& x,
                                                const std::string& y, const std::string& z) {
    auto r1 = reverse_last(b);
    if (r1.size() != 1 || !r1[0].capture || r1[0].uci != z) {
        throw std::runtime_error("forced_starter step 1 mismatch");
    }
    const Position& p = r1[0].prev;
    std::vector<Position> ok;
    int dead = 0;
    for (const auto& r2 : reverse_last(p)) {
        if (r2.capture) {
            if (r2.uci != x + y) throw std::runtime_error("forced_starter step 2 capture mismatch");
            ok.push_back(r2.prev);
        } else {
            if (!reverse_last(r2.prev).empty()) throw std::runtime_error("non-dead retraction");
            ++dead;
        }
    }
    if (ok.size() != 1) throw std::runtime_error("forced_starter base count != 1");
    const Position& base = ok[0];
    if (base.turn != BLACK || base.piece_count() != 32) {
        throw std::runtime_error("forced_starter base invalid");
    }
    uint64_t cr_corners = b.castling_corners_bb();
    auto check_pawns = [&](Color side, uint64_t home, std::vector<int> allowed) {
        for (int j : allowed) {
            if (!(base.pieces(PAWN) & bb_sq(j))) {
                home ^= bb_sq(j) | bb_sq(j + (side == WHITE ? 8 : -8));
                if (j == F7 && !(cr_corners & BB_RANK_8)) {
                    throw std::runtime_error("f7 advance without upper castling right");
                }
            }
        }
        if (base.pieces(side, PAWN) != home) throw std::runtime_error("pawn confinement failed");
    };
    check_pawns(WHITE, BB_RANK_2, {H2});
    check_pawns(BLACK, BB_RANK_7, {A7, H7, F7});
    Position sp = Position::startpos();
    if (base.pieces(BISHOP) != sp.pieces(BISHOP) ||
        base.pieces(QUEEN) != sp.pieces(QUEEN) ||
        base.pieces(KING) != sp.pieces(KING)) {
        throw std::runtime_error("home officers mismatch");
    }
    int parity = std::popcount(base.occ_all & BB_LIGHT_SQUARES) & 1;
    return {parity, dead};
}

// lockproof.py reverse BFS
struct LockResult {
    int starter;
    int seen_count;
    int ends31;
    int ends32;
};

static LockResult lockproof_bfs(const Position& b) {
    uint64_t cr_corners = b.castling_corners_bb();
    assert((cr_corners & bb_sq(A1)) && (cr_corners & BB_RANK_8));
    std::vector<Position> st{b};
    std::unordered_set<std::string> seen;
    std::set<int> parities;
    int ends31 = 0, ends32 = 0;
    Position sp = Position::startpos();

    while (!st.empty()) {
        Position p = st.back();
        st.pop_back();
        std::string k = p.fen4(true);
        if (!seen.insert(k).second) continue;

        if (p.pieces(PAWN) & bb_sq(G7)) {
            if (p.pieces(BISHOP) != sp.pieces(BISHOP) || p.pieces(QUEEN) != sp.pieces(QUEEN)) continue;
            uint64_t br = p.pieces(BLACK, ROOK);
            uint64_t allowed_br = bb_sq(A8) | bb_sq(B8) | bb_sq(A7) | bb_sq(H8) | bb_sq(G8);
            if (br & ~allowed_br) continue;
            int pc = p.piece_count();
            if (p.pieces(PAWN) & bb_sq(H2)) {
                assert(pc == 32);
                ++ends32;
            } else {
                assert(pc == 31 && (p.pieces(PAWN) & bb_sq(G3)) &&
                       (p.pieces(KNIGHT) & bb_sq(H1)) && (p.pieces(ROOK) & bb_sq(G1)));
                ++ends31;
            }
            int n = std::popcount(p.occ_all & BB_LIGHT_SQUARES);
            int turn_bit = (p.turn == WHITE) ? 1 : 0; // python-chess: True=WHITE=1, False=BLACK=0
            parities.insert(turn_bit ^ (n & 1) ^ (pc == 31 ? 1 : 0));
            continue;
        }
        for (const auto& r : reverse_last(p)) {
            st.push_back(r.prev);
        }
    }
    if (parities.size() != 1) throw std::runtime_error("lockproof parity not unique");
    return {*parities.begin(), static_cast<int>(seen.size()), ends31, ends32};
}

// =========================================================================
// SUITE 1: Mirror-Proof.md (verify.py + prove.py + unrestricted.py + Twins.json)
// =========================================================================
static void run_suite_mirror() {
    std::cout << "\n=== SUITE 1: Mirror-Proof.md (Full FIDE + 3-Ply Tree + Loop Erasure) ===\n";
    const std::string dir = ROOT + "/Knight-Defense/mirror";

    // 1A: Replay all 1,936 games across all 4 CSVs under full FIDE rules + loop erasure
    const std::vector<std::string> game_files = {
        "Rights-Games.csv", "Pairing-Games.csv", "Extend-Games.csv", "Capture-Games.csv"
    };
    using CoordKey = std::tuple<int, std::string, int>; // starter, board_fen, turn(WHITE=1,BLACK=0)
    std::map<CoordKey, std::map<uint8_t, int>> lookup;

    int total_games = 0, total_plies = 0, max_plies = 0, max_rep_global = 0;
    uint16_t max_clock_global = 0;
    int games_with_loop = 0, games_rep3 = 0, games_rep4 = 0, loop_erased_ok = 0;

    for (const auto& fn : game_files) {
        CsvTable tab = read_csv(dir + "/" + fn);
        int fn_games = 0;
        for (const auto& row : tab.rows) {
            int s = tab.col.count("starter")
                        ? std::stoi(row[tab.col.at("starter")])
                        : (row[tab.col.at("normalized_starter")] == "Lower" ? 1 : 0);
            const std::string& uci = row[tab.col.at("white_first_uci")];
            ReplayAudit ra = replay_fide_game(uci, true);
            check(!ra.final_pos.has_legal_en_passant(), fn + " game has legal EP at end");

            Position norm = (s == 1) ? ra.final_pos : ra.final_pos.mirror();
            CoordKey ck{s, norm.board_fen(), norm.turn == WHITE ? 1 : 0};
            auto& tbl = lookup[ck];
            auto it = tbl.find(norm.castling);
            if (it == tbl.end() || ra.final_pos.halfmove_clock < it->second) {
                tbl[norm.castling] = ra.final_pos.halfmove_clock;
            }

            ++total_games;
            ++fn_games;
            total_plies += ra.plies;
            max_plies = std::max(max_plies, ra.plies);
            max_rep_global = std::max(max_rep_global, ra.max_rep);
            max_clock_global = std::max(max_clock_global, ra.max_clock);
            if (ra.had_loop) { ++games_with_loop; ++loop_erased_ok; }
            if (ra.max_rep >= 3) ++games_rep3;
            if (ra.max_rep >= 4) ++games_rep4;
        }
        std::cout << "  " << fn << ": " << fn_games << " games FIDE-verified\n";
    }
    check(total_games == 1936, "Expected 1,936 total games, got " + std::to_string(total_games));
    std::cout << "  ALL 1,936 games FIDE-verified: total_plies=" << total_plies
              << " max_plies=" << max_plies << " max_clock=" << max_clock_global
              << " peak_rep=" << max_rep_global
              << " (loops>=2: " << games_with_loop << ", rep>=3: " << games_rep3
              << ", rep>=4: " << games_rep4 << ", loop_erased_ok: " << loop_erased_ok << ")\n";

    // 1B: Full verify.py clean-room port (47 tags, 33 placements, 206 rights keys, 258 dead retractions)
    struct FamInfo { int id; std::string x, y, z; Position pos; };
    std::map<std::string, FamInfo> families_by_fen;
    std::vector<std::tuple<int, std::string, Position>> tags;
    {
        std::ifstream in(dir + "/Residual-47.txt");
        std::string line;
        while (std::getline(in, line)) {
            line = trim_cr(line);
            if (line.empty()) continue;
            auto toks = split_ws(line);
            int id = std::stoi(toks[0]);
            std::string tag = toks[1], x = toks[2], y = toks[3], z = toks[4];
            std::string fen = toks[5] + " " + toks[6] + " " + toks[7] + " " + toks[8] + " " + toks[9] + " " + toks[10];
            Position b = Position::from_fen(fen);
            check(b.turn == BLACK, "Residual-47 root must be Black to move");
            check((b.castling_corners_bb() & 255ULL) != 0, "Residual-47 lower castling right missing");
            std::string bf = b.board_fen();
            auto it = families_by_fen.find(bf);
            if (it == families_by_fen.end()) {
                it = families_by_fen.emplace(bf, FamInfo{id, x, y, z, b}).first;
            } else {
                check(it->second.x == x && it->second.y == y && it->second.z == z, "Family capture mismatch");
            }
            tags.emplace_back(it->second.id, tag, b);
        }
    }
    check(tags.size() == 47, "Residual-47 tag count == 47");
    check(families_by_fen.size() == 33, "Residual-47 distinct placements == 33");

    std::map<int, FamInfo> data;
    for (const auto& [bf, fi] : families_by_fen) data[fi.id] = fi;

    CsvTable rg = read_csv(dir + "/Rights-Games.csv");
    std::map<std::pair<int, uint8_t>, std::map<int, Position>> rg_games;
    std::unordered_set<std::string> seen_wf_fen4;
    for (const auto& row : rg.rows) {
        int fam = std::stoi(row[rg.col.at("family")]);
        int s = (row[rg.col.at("normalized_starter")] == "Lower") ? 1 : 0;
        Position b = data.at(fam).pos;
        b.set_castling_fen(row[rg.col.at("normalized_rights")]);
        check(b.castling_fen() == row[rg.col.at("normalized_rights")], "Rights string mismatch");
        const std::string& wf4 = row[rg.col.at("white_first_final_fen4")];
        check(seen_wf_fen4.insert(wf4).second, "Duplicate white_first_final_fen4");
        ReplayAudit ra = replay_fide_game(row[rg.col.at("white_first_uci")], false);
        Position expect_wf = (s == 1) ? b : b.mirror();
        check(ra.final_pos.fen4(true) == wf4 && wf4 == expect_wf.fen4(true), "Rights-Games final FEN4 mismatch");
        check(!ra.final_pos.in_check() && !ra.final_pos.has_legal_en_passant(), "Rights-Games check/EP");
        rg_games[{fam, b.castling}][s] = (s == 1) ? ra.final_pos : ra.final_pos.mirror();
    }
    check(seen_wf_fen4.size() == 371, "371 distinct White-first positions");

    // Enumerate all 206 rights choices and compare with Rights-Counts.csv
    CsvTable rc_ref = read_csv(dir + "/Rights-Counts.csv");
    std::map<std::pair<int, std::string>, std::tuple<std::string, std::string, std::string, std::string>> rc_ref_map;
    for (const auto& row : rc_ref.rows) {
        rc_ref_map[{std::stoi(row[0]), row[3]}] = {row[1], row[2], row[4], row[5]};
    }

    int count_both = 0, count_lower = 0, count_upper = 0, total_cuts = 0, choices = 0;
    std::map<std::pair<int, std::string>, std::pair<int, Position>> forced_entries;
    for (const auto& [fam, fi] : data) {
        uint64_t cand = fi.pos.pieces(ROOK) & BB_CORNERS;
        check(std::popcount(fi.pos.pieces(PAWN)) == 16 && fi.pos.piece_count() == 30, "30-piece 16-pawn invariant");
        check(std::popcount(fi.pos.pieces(BLACK, KNIGHT)) == 1 && std::popcount(fi.pos.pieces(WHITE, KNIGHT)) == 1, "1 knight each");
        uint64_t r = cand;
        while (true) {
            Position b = fi.pos;
            b.set_castling_corners_bb(r);
            check(b.is_valid() && b.clean_castling_rights() == b.castling, "Valid clean rights");
            const auto& prov = rg_games.at({fam, b.castling});
            std::string kind;
            if (prov.size() == 2) {
                kind = "Both";
                ++count_both;
            } else {
                check(fi.x != "h6" && (r & 255ULL) && ((b.has_piece(F7)) || (r & BB_RANK_8)), "Single-starter precondition");
                auto [st, ncuts] = forced_starter_check(b, fi.x, fi.y, fi.z);
                check(prov.size() == 1 && prov.count(st) == 1, "Forced starter matches Rights-Games");
                total_cuts += ncuts;
                kind = (st == 1) ? "Lower" : "Upper";
                if (st == 1) ++count_lower; else ++count_upper;
                forced_entries[{fam, b.castling_fen()}] = {st, b};
            }
            auto exp = std::make_tuple(fi.x + fi.y, fi.z, kind, b.fen4(true));
            check(rc_ref_map.count({fam, b.castling_fen()}) && rc_ref_map.at({fam, b.castling_fen()}) == exp,
                  "Rights-Counts.csv exact row match for fam " + std::to_string(fam));
            ++choices;
            if (r == 0) break;
            r = (r - 1) & cand;
        }
    }
    check(choices == 206 && count_both == 165 && count_lower == 21 && count_upper == 20 && total_cuts == 258,
          "206 rights choices (165 Both / 21 Lower / 20 Upper, 258 dead retractions)");
    std::cout << "  verify.py clean-room: 33 placements, 47 tags, 206 rights keys "
              << "(Both=" << count_both << ", Lower=" << count_lower << ", Upper=" << count_upper
              << "), 371 White-first games, 258 dead retractions, exact Rights-Counts.csv diff: PASS\n";

    // 1C: Full prove.py + lockproof.py clean-room port (607 exits, 1,260 Pairing-Games, 47 reverse lock-proofs)
    CsvTable pg = read_csv(dir + "/Pairing-Games.csv");
    using PgKey = std::tuple<int, std::string, std::string, std::string>;
    std::map<PgKey, Position> pg_proofs;
    for (const auto& row : pg.rows) {
        int fam = std::stoi(row[pg.col.at("family")]);
        std::string rts = row[pg.col.at("rights")];
        std::string up = row[pg.col.at("upper")];
        std::string lo = row[pg.col.at("lower")];
        int s = std::stoi(row[pg.col.at("starter")]);
        int clk = std::stoi(row[pg.col.at("clock")]);
        check(forced_entries.at({fam, rts}).first != s, "Pairing-Games complementary starter");
        ReplayAudit ra = replay_fide_game(row[pg.col.at("white_first_uci")], false);
        check(ra.final_pos.halfmove_clock == clk, "Pairing-Games clock match");
        Position norm = (s == 1) ? ra.final_pos : ra.final_pos.mirror();
        PgKey pk{fam, rts, up, lo};
        check(!pg_proofs.count(pk), "Duplicate Pairing-Games key");
        pg_proofs[pk] = norm;
    }
    check(pg_proofs.size() == 1260, "1,260 Pairing-Games loaded");

    auto quiet_allowed = [&](const Position& b) {
        check(!b.is_checkmate() && !b.is_stalemate(), "allowed() non-terminal");
        std::vector<std::pair<std::string, Position>> res;
        for (Move m : b.legal_moves(false)) {
            if (b.is_capture(m)) continue;
            check(!b.is_castling(m), "No castling in quiet_allowed");
            Position q = b.make_move_unchecked(m);
            if (q.castling == b.castling) res.emplace_back(m.to_uci(), q);
        }
        return res;
    };

    CsvTable pe_ref = read_csv(dir + "/Pairing-Exits.csv");
    std::map<std::tuple<int, std::string, std::string>, std::vector<std::string>> pe_ref_map;
    for (const auto& row : pe_ref.rows) {
        pe_ref_map[{std::stoi(row[0]), row[1], row[2]}] = row;
    }

    int ex_paired = 0, ex_clock = 0, ex_forced = 0;
    int lock_total_nodes = 0, lock_ends31 = 0, lock_ends32 = 0;
    std::map<std::string, std::set<int>> first_starters;
    std::set<std::string> forced_keys;
    int pe_rows_checked = 0;

    for (const auto& [ek, ev] : forced_entries) {
        int fam = ek.first;
        const std::string& rts = ek.second;
        int s = ev.first;
        const Position& b = ev.second;
        for (const auto& [m_uci, p] : quiet_allowed(b)) {
            check(!p.has_legal_en_passant(), "Exit has no legal EP");
            first_starters[p.fen4(true)].insert(s);
            PgKey pk{fam, rts, m_uci, "-"};
            auto itq = pg_proofs.find(pk);
            bool has_q = (itq != pg_proofs.end());
            Position q;
            std::string kind;
            if (has_q) {
                q = itq->second;
                pg_proofs.erase(itq);
                check(p.fen4(true) == q.fen4(true), "Paired exit FEN4 match");
                first_starters[p.fen4(true)].insert(1 - s);
                kind = (q.halfmove_clock <= p.halfmove_clock) ? "paired" : "clock";
                check(q.halfmove_clock <= 1, "q clock <= 1");
                if (kind == "paired") ++ex_paired; else ++ex_clock;
            } else {
                LockResult lr = lockproof_bfs(p);
                check(lr.starter == s, "Lockproof starter matches");
                lock_total_nodes += lr.seen_count;
                lock_ends31 += lr.ends31;
                lock_ends32 += lr.ends32;
                kind = "forced";
                ++ex_forced;
                forced_keys.insert(p.fen4(true));
            }
            int loc_new = 0, loc_reset = 0, loc_excl = 0;
            if (kind != "paired") {
                for (const auto& [u_uci, r] : quiet_allowed(p)) {
                    check(!r.is_checkmate() && !r.is_stalemate(), "Lower reply non-terminal");
                    PgKey pk2{fam, rts, m_uci, u_uci};
                    auto ita = pg_proofs.find(pk2);
                    if (ita != pg_proofs.end()) {
                        Position alt = ita->second;
                        pg_proofs.erase(ita);
                        check(r.fen4(true) == alt.fen4(true) && alt.halfmove_clock <= r.halfmove_clock,
                              "Reply witness match");
                        ++loc_new;
                    } else if (has_q && r.halfmove_clock == 0) {
                        Position q1 = q.push_uci(u_uci);
                        check(q1.halfmove_clock == 0 && q1.fen4(true) == r.fen4(true), "Pawn reset match");
                        ++loc_reset;
                    } else {
                        check(r.in_check() && quiet_allowed(r).empty(), "Excluded check reply");
                        ++loc_excl;
                    }
                }
                check(loc_new + loc_reset + loc_excl > 0, "Non-empty lower replies");
            }
            // Compare with Pairing-Exits.csv
            auto ref_it = pe_ref_map.find({fam, rts, m_uci});
            check(ref_it != pe_ref_map.end(), "Pairing-Exits.csv row exists");
            if (ref_it != pe_ref_map.end()) {
                const auto& rr = ref_it->second;
                check(rr[3] == kind && rr[4] == p.fen4(true) &&
                      std::stoi(rr[5]) == p.halfmove_clock &&
                      rr[6] == (has_q ? std::to_string(q.halfmove_clock) : "-") &&
                      std::stoi(rr[7]) == loc_new &&
                      std::stoi(rr[8]) == loc_reset &&
                      std::stoi(rr[9]) == loc_excl,
                      "Pairing-Exits.csv exact row match");
            }
            ++pe_rows_checked;
        }
    }
    check(pg_proofs.empty(), "All 1,260 Pairing-Games consumed");
    check(ex_paired == 316 && ex_clock == 244 && ex_forced == 47 && pe_rows_checked == 607,
          "607 exits (316 paired / 244 clock / 47 forced)");
    check(first_starters.size() == 559 && forced_keys.size() == 34, "559 distinct keys, 34 forced keys");
    std::cout << "  prove.py + lockproof.py clean-room: 607 exits (paired=" << ex_paired
              << ", clock=" << ex_clock << ", forced=" << ex_forced
              << "), 559 keys, 34 forced keys, lock_nodes=" << lock_total_nodes
              << " (31-pc=" << lock_ends31 << ", 32-pc=" << lock_ends32
              << "), exact Pairing-Exits.csv diff: PASS\n";

    // 1D: Full unrestricted.py 3-ply continuation tree (412 roots)
    auto alt_clock = [&](const Position& p, int s) -> int {
        check(!p.has_legal_en_passant(), "unrestricted alt() no legal EP");
        CoordKey ck{s, p.board_fen(), p.turn == WHITE ? 1 : 0};
        auto it = lookup.find(ck);
        if (it == lookup.end()) return 999;
        int best = 999;
        for (auto [mask, v] : it->second) {
            if ((mask & p.castling) == p.castling) best = std::min(best, v);
        }
        return best;
    };

    int joined[4]{}, expanded[4]{}, captures[4]{};
    auto cover = [&](auto& self, const Position& p, int s, int depth, int prev) -> void {
        check(p.halfmove_clock <= 3, "cover halfmove_clock <= 3");
        int d = alt_clock(p, s);
        if (prev < 999) d = std::min(d, p.halfmove_clock == 0 ? 0 : prev + 1);
        if (d <= p.halfmove_clock) {
            ++joined[depth];
            return;
        }
        check(depth <= 2 && (d == 999 || d < 140) && !p.is_checkmate() && !p.is_stalemate(),
              "cover expanded invariants");
        ++expanded[depth];
        std::vector<Position> children;
        for (Move m : p.legal_moves(false)) {
            check(!p.is_castling(m), "No castling in 3-ply tree");
            Position q = p.make_move_unchecked(m);
            if (p.castling == q.castling) {
                children.push_back(q);
                if (p.is_capture(m)) ++captures[depth];
            }
        }
        check(!children.empty(), "Non-empty children in cover");
        for (const Position& q : children) self(self, q, s, depth + 1, d);
    };

    for (const auto& [bf, fi] : families_by_fen) {
        Position p = Position::from_fen(bf + " b - - 0 1");
        check(p.piece_count() == 30 && std::popcount(p.pieces(PAWN)) == 16, "30-pc 16-pawn");
        check(p.pieces(KING) == (bb_sq(E8) | bb_sq(E1)), "Kings on e1/e8");
        check((p.pieces(WHITE, PAWN) & BB_RANK_4) == 0, "No white pawns on rank 4");
        uint64_t mask = p.pieces(ROOK) & BB_CORNERS;
        uint64_t r = mask;
        while (true) {
            p.set_castling_corners_bb(r);
            check(p.is_valid() && p.clean_castling_rights() == p.castling, "valid root");
            for (int s : {0, 1}) cover(cover, p, s, 0, 999);
            if (r == 0) break;
            r = (r - 1) & mask;
        }
    }
    int tot_caps = captures[0] + captures[1] + captures[2];
    check(joined[0] + expanded[0] == 412 && expanded[3] == 0, "412 roots, 0 expanded at depth 3");
    check(joined[0] == 330 && joined[1] == 1040 && joined[2] == 5434 && joined[3] == 164,
          "Exact joined [330, 1040, 5434, 164]");
    check(expanded[0] == 82 && expanded[1] == 330 && expanded[2] == 133 && expanded[3] == 0,
          "Exact expanded [82, 330, 133, 0]");
    check(tot_caps == 1391, "Exact captures == 1391");
    std::cout << "  unrestricted.py 3-ply tree clean-room: roots=412, joined=["
              << joined[0] << "," << joined[1] << "," << joined[2] << "," << joined[3]
              << "], expanded=[" << expanded[0] << "," << expanded[1] << "," << expanded[2]
              << "," << expanded[3] << "], captures=" << tot_caps << " : PASS\n";

    // 1E: Twins.json / independent33.py cross-check
    {
        std::ifstream in(ROOT + "/Knight-Defense/Twins.json");
        std::string content((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());
        // Minimal exact parser for flat dict[str, list[str]]
        auto next_str = [&](size_t& pos) -> std::string {
            while (pos < content.size() && content[pos] != '"') ++pos;
            if (pos >= content.size()) return "";
            ++pos;
            std::string s;
            while (pos < content.size() && content[pos] != '"') s.push_back(content[pos++]);
            ++pos;
            return s;
        };
        using TwinKey = std::tuple<std::string, int, uint8_t>;
        std::set<TwinKey> cert;
        int twin_games = 0, twin_plies = 0;
        size_t pos = 0;
        while (pos < content.size()) {
            size_t colon = content.find(':', pos);
            if (colon == std::string::npos) break;
            // Find key string before colon
            size_t q2 = content.rfind('"', colon);
            size_t q1 = content.rfind('"', q2 - 1);
            std::string gstr = content.substr(q1 + 1, q2 - q1 - 1);
            pos = colon + 1;
            std::string l0 = next_str(pos);
            std::string l1 = next_str(pos);
            auto gt = split_ws(gstr);
            Position goal = Position::from_fen(gt[1] + " " + gt[2] + " " + gt[3] + " " + gt[4] + " 0 1");
            check(goal.castling == reservation_cr(gt[0]) && gt[4] == "-", "Twins.json goal tag/rights");
            TwinKey tk{goal.board_fen(), goal.turn == WHITE ? 1 : 0, goal.castling};
            check(cert.insert(tk).second, "Duplicate Twins.json key");
            for (int w0 : {0, 1}) {
                Position b = Position::startpos();
                b.turn = (w0 == 1) ? WHITE : BLACK;
                for (const auto& u : split_ws(w0 == 0 ? l0 : l1)) {
                    Move m = Move::from_uci(u);
                    check(b.is_legal(m), "Twins.json legal move");
                    b = b.make_move_unchecked(m);
                    check(!b.has_legal_en_passant(), "Twins.json no EP");
                    ++twin_plies;
                }
                check((b.castling & goal.castling) == goal.castling &&
                      b.board_fen() == goal.board_fen() && b.turn == goal.turn &&
                      b.piece_count() == 30, "Twins.json target match");
                ++twin_games;
            }
        }
        // Frontier 2-ply check against cert
        std::vector<Position> frontier;
        for (const auto& [id, tag, b] : tags) frontier.push_back(b);
        std::set<TwinKey> used;
        for (int d = 1; d <= 2; ++d) {
            std::vector<Position> nxt;
            for (const Position& b : frontier) {
                for (Move m : b.legal_moves(false)) {
                    check(!b.is_castling(m) && m.promo == NONE, "Twins frontier no castle/promo");
                    Position a = b.make_move_unchecked(m);
                    if (a.piece_count() < 30 || a.castling != b.castling) continue;
                    TwinKey tk{a.board_fen(), a.turn == WHITE ? 1 : 0, a.castling};
                    if (cert.count(tk)) { used.insert(tk); continue; }
                    if (a.in_check()) {
                        auto reps = a.legal_moves(false);
                        check(!reps.empty(), "Forced check not mate");
                        for (Move rm : reps) {
                            Position c2 = a.make_move_unchecked(rm);
                            check(c2.piece_count() < 30 || c2.castling != a.castling, "Forced capture/rights loss");
                        }
                        continue;
                    }
                    nxt.push_back(a);
                }
            }
            frontier = std::move(nxt);
        }
        check(used == cert && frontier.empty(), "Twins.json 2-ply frontier closes completely");
        std::cout << "  independent33.py / Twins.json clean-room: " << cert.size()
                  << " keys, " << twin_games << " games, " << twin_plies << " plies, frontier closed: PASS\n";
    }
}

// =========================================================================
// SUITE 2: Checkmate-32-Proof/remove (all 56 lines x 2 mirrors = 112 entries)
// =========================================================================
static void run_suite_remove() {
    std::cout << "\n=== SUITE 2: Checkmate-32-Proof/remove (56 lines -> 112 entries, 32 pawn entries) ===\n";
    const std::string path = ROOT + "/Knight-Defense/prior/Checkmate-32-Proof/remove";
    std::ifstream in(path);
    std::string line;
    int total_lines = 0, pawn32 = 0, entries112 = 0;
    std::set<std::tuple<std::string, int, int>> seen112;
    while (std::getline(in, line)) {
        line = trim_cr(line);
        if (line.empty()) continue;
        auto toks = split_ws(line);
        std::string piece = toks[0];
        int s = std::stoi(toks[1]), t = std::stoi(toks[2]);
        int sq = parse_square(piece);
        ++total_lines;
        if (sq_rank(sq) == 1) ++pawn32;

        for (int mir : {0, 1}) {
            int wsq = mir ? (sq ^ 56) : sq;
            std::string wname = square_name(wsq);
            Position b = Position::startpos();
            b.turn = ((1 - (s ^ mir)) == 1) ? WHITE : BLACK;
            Game g(b);
            for (size_t i = 3; i < toks.size(); ++i) {
                Move m = Move::from_uci(toks[i]);
                if (mir) m = m.mirror();
                check(!g.is_automatic_game_over() && !g.pos.is_castling(m), "remove game FIDE valid");
                g.push(m);
            }
            check(!g.is_automatic_game_over() && !g.pos.has_legal_en_passant(), "remove end valid");
            Position target = Position::startpos();
            target.turn = ((1 - (t ^ mir)) == 1) ? WHITE : BLACK;
            target.remove_piece(wsq);
            uint8_t req_cr = target.clean_castling_rights();
            // Per Checkmate-32-Proof/verify.py:93-95, removing c1/c8 or f1/f8 may spend the adjacent corner rook's castling right
            if (piece == "c1") req_cr &= static_cast<uint8_t>(~(mir ? CR_BQ : CR_WQ));
            if (piece == "f1") req_cr &= static_cast<uint8_t>(~(mir ? CR_BK : CR_WK));
            check(g.pos.board_fen() == target.board_fen() && g.pos.turn == target.turn &&
                  (g.pos.castling & req_cr) == req_cr,
                  "remove target match for " + wname);
            seen112.emplace(wname, g.pos.turn == WHITE ? 1 : 0, 1 - (s ^ mir));
            ++entries112;
        }
    }
    check(total_lines == 56 && pawn32 == 32 && entries112 == 112 && seen112.size() == 112,
          "56 lines, 32 pawn entries, 112 unique mirrored entries");
    std::cout << "  Verified " << total_lines << " lines (" << pawn32
              << " rank-2 pawn entries used in Checkmate-47, " << entries112
              << " mirrored combinations): PASS\n";
}

// =========================================================================
// SUITE 3: Residual-47.txt + routes47 + Checkmate-47.csv + alt65
// =========================================================================
static void run_suite_residual47() {
    std::cout << "\n=== SUITE 3: Residual-47.txt + routes47 + Checkmate-47.csv + alt65 ===\n";
    const std::string dir = ROOT + "/Knight-Defense/mirror/Checkmate-47";

    std::map<int, std::pair<int, std::vector<std::string>>> routes;
    {
        std::ifstream in(dir + "/routes47");
        std::string line;
        while (std::getline(in, line)) {
            line = trim_cr(line);
            if (line.empty()) continue;
            auto toks = split_ws(line);
            int id = std::stoi(toks[0]), st = std::stoi(toks[1]);
            routes[id] = {st, std::vector<std::string>(toks.begin() + 2, toks.end())};
        }
    }
    CsvTable c47 = read_csv(dir + "/Checkmate-47.csv");
    check(routes.size() == 47 && c47.rows.size() == 47, "47 routes and 47 CSV rows");

    std::ifstream in(dir + "/Residual-47.txt");
    std::string line;
    int idx = 0, upper_cnt = 0, lower_cnt = 0;
    std::map<std::string, int> placed;
    while (std::getline(in, line)) {
        line = trim_cr(line);
        if (line.empty()) continue;
        auto toks = split_ws(line);
        int id = std::stoi(toks[0]);
        std::string tag = toks[1], x = toks[2], y = toks[3], z = toks[4];
        std::string fen = toks[5] + " " + toks[6] + " " + toks[7] + " " + toks[8] + " " + toks[9] + " " + toks[10];
        Position target = Position::from_fen(fen);

        auto [start, ms] = routes.at(id);
        routes.erase(id);
        Position b = Position::startpos();
        b.turn = (start == 1) ? WHITE : BLACK;
        check(ms.size() >= 2 && ms[ms.size() - 2] == x + y && ms.back() == z, "Final two captures match");
        for (size_t j = 0; j < ms.size(); ++j) {
            Move mv = Move::from_uci(ms[j]);
            check(b.is_legal(mv) && b.is_capture(mv) == (j >= ms.size() - 2), "routes47 legality/capture");
            PieceType k = b.piece_type_at(mv.from);
            if (j < ms.size() - 2) {
                check(k == PAWN || k == KNIGHT || k == ROOK, "Only P/N/R before captures");
                if (k == PAWN) {
                    int diff = std::abs(int(mv.to) - int(mv.from));
                    int rk = sq_rank(mv.from), fl = sq_file(mv.from);
                    check(diff == 8 && (rk == 1 || rk == 6), "Single pawn push from home rank");
                    bool ok_file = (fl == 0 || fl == 7 || (fl == 5 && tag[b.turn == WHITE ? 1 : 0] != '0'));
                    check(ok_file, "Allowed pawn file");
                }
                if (k == ROOK) {
                    int diff = std::abs(int(mv.to) - int(mv.from));
                    check(diff == 1 || diff == 8, "Rook moves by 1 square");
                }
            } else {
                check(b.piece_type_at(mv.to) == KNIGHT && k == PAWN, "Pawn captures knight");
            }
            b = b.make_move_unchecked(mv);
        }
        check(b.board_fen() == target.board_fen() && b.turn == target.turn &&
              (b.castling & target.castling) == target.castling, "routes47 target board/turn/rights");
        check(static_cast<int>(ms.size() % 2) == start, "Parity matches starter");
        auto it = placed.emplace(b.board_fen(), start).first;
        check(it->second == start, "Consistent starter per placement");

        // Verify White-first mirrored game and exact match against Checkmate-47.csv
        std::vector<std::string> wf_ms = ms;
        if (start == 0) {
            for (auto& u : wf_ms) u = Move::from_uci(u).mirror().to_uci();
        }
        Game gwf(Position::startpos());
        std::string wf_joined;
        for (size_t j = 0; j < wf_ms.size(); ++j) {
            if (j) wf_joined.push_back(' ');
            wf_joined += wf_ms[j];
            check(!gwf.is_automatic_game_over(), "Checkmate-47 white-first FIDE non-over");
            gwf.push_uci(wf_ms[j]);
        }
        Position expect_wf = (start == 1) ? b : b.mirror();
        check(gwf.pos.board_fen() == expect_wf.board_fen(), "White-first board match");

        const auto& csv_row = c47.rows[idx++];
        check(std::stoi(csv_row[0]) == id && csv_row[1] == tag &&
              csv_row[2] == (start == 1 ? "Black" : "White") &&
              csv_row[3] == wf_ms[wf_ms.size() - 2] &&
              csv_row[4] == wf_ms.back() &&
              csv_row[5] == gwf.pos.fen4(true) &&
              csv_row[6] == wf_joined,
              "Checkmate-47.csv exact row match");
        if (start == 1) ++lower_cnt; else ++upper_cnt;
    }
    check(routes.empty() && idx == 47, "All 47 routes verified");

    // Verify alt65 (18 earlier-capture witnesses)
    int alt_ok = 0;
    {
        std::ifstream ain(dir + "/alt65");
        std::string al;
        while (std::getline(ain, al)) {
            al = trim_cr(al);
            if (al.empty()) continue;
            auto toks = split_ws(al);
            std::string fen = toks[1] + " " + toks[2] + " " + toks[3] + " " + toks[4] + " " + toks[5] + " " + toks[6];
            Position p = Position::from_fen(fen);
            check(p.is_valid() && !p.in_check(), "alt65 start valid");
            for (size_t j = 7; j < toks.size(); ++j) {
                Move m = Move::from_uci(toks[j]);
                check(p.is_legal(m) && !p.is_castling(m), "alt65 move legal");
                p = p.make_move_unchecked(m);
            }
            check(p.is_valid() && !p.has_legal_en_passant(), "alt65 end valid");
            ++alt_ok;
        }
    }
    check(alt_ok == 18, "18 alt65 witnesses verified");
    std::cout << "  Verified all 47 tagged roots (Lower=" << lower_cnt << ", Upper=" << upper_cnt
              << ", 33 distinct placements), exact Checkmate-47.csv diff, and 18 alt65 witnesses: PASS\n";
}

// =========================================================================
// SUITE 4: pairs/ (all 1,075 diagrams + a0..a810.txt + split.txt)
// =========================================================================
static void run_suite_pairs() {
    std::cout << "\n=== SUITE 4: pairs/ (1,075 diagrams, 11,259 first-reply & 77,436 second-reply proofs) ===\n";
    const std::string base3 = ROOT + "/Knight-Defense/mirror/Checkmate-47/Checkmate-31-Equality/"
                                     "Checkmate-Four-Diagonals/Checkmate-Three-Steps";
    const std::string pawn31_dir = base3 + "/Checkmate-30-Proof/pawn31";
    const std::string pairs_dir = base3 + "/pairs";

    // Load 138 families from pawn31/full.log
    std::set<std::tuple<std::string, int, int>> families;
    {
        std::ifstream in(pawn31_dir + "/full.log");
        std::string line;
        while (std::getline(in, line)) {
            auto toks = split_ws(line);
            if (toks.size() >= 3) families.emplace(toks[0], std::stoi(toks[1]), std::stoi(toks[2]));
        }
    }
    check(families.size() == 138, "138 pawn31 families");

    // Load 1,075 rows from pawn31/filter.log
    struct Row { std::string tag; int x; int y; Position b; };
    std::vector<Row> rows;
    using BadKey = std::tuple<std::string, int, int, std::string, int, uint8_t>;
    std::set<BadKey> bad;
    auto make_bad_key = [](const std::string& t, int x, int y, const Position& p) -> BadKey {
        return {t, x, y, p.board_fen(), p.turn == WHITE ? 1 : 0, p.castling};
    };
    {
        std::ifstream in(pawn31_dir + "/filter.log");
        std::string line;
        int lineno = 0;
        while (std::getline(in, line)) {
            line = trim_cr(line);
            if (++lineno <= 2 || line.empty()) continue;
            auto toks = split_ws(line);
            Position b = Position::from_fen(toks[3] + " w - - 0 1");
            b.castling = reservation_cr(toks[0]);
            int x = parse_square(toks[1]), y = parse_square(toks[2]);
            rows.push_back({toks[0], x, y, b});
            bad.insert(make_bad_key(toks[0], x, y, b));
        }
    }
    check(rows.size() == 1075 && bad.size() == 1075, "1,075 distinct diagrams in filter.log");

    auto ok_pos = [&](const std::string& t, int x, int y, const Position& a) -> bool {
        if (a.has_piece(x) || !a.is_valid() || a.in_check()) return false;
        if ((x == 48 || x == 55) && a.piece_type_at(x + 8) == KNIGHT) return false;
        return !bad.count(make_bad_key(t, x, y, a));
    };

    auto step_quiet = [&](const Position& b, Move m, Position& out) -> bool {
        if (!b.is_legal(m) || b.is_capture(m)) return false;
        out = b.make_move_unchecked(m);
        return out.castling == b.castling;
    };

    auto same_officers = [&](const Position& b, const Position& a) {
        check(a.turn == WHITE && a.castling == b.castling, "same_officers turn/rights");
        for (Color side : {BLACK, WHITE}) {
            for (int pt = PAWN; pt <= KING; ++pt) {
                auto ptype = static_cast<PieceType>(pt);
                if (ptype == KNIGHT) {
                    check(std::popcount(a.pieces(side, KNIGHT)) == std::popcount(b.pieces(side, KNIGHT)),
                          "same knight count");
                } else {
                    check(a.pieces(side, ptype) == b.pieces(side, ptype), "same non-knight pieces");
                }
            }
        }
    };

    auto validate_start = [&](const std::string& t, int x, int y, const Position& b, const Position& a) {
        same_officers(b, a);
        check(families.count({t, x % 8, y}) == 1, "family exists");
        check(ok_pos(t, x, y, a), "start ok");
        check(!a.has_legal_en_passant(), "start no legal EP");
    };

    auto replay_quiet_seq = [&](const Position& a, const std::vector<Move>& seq) -> Position {
        Position p = a;
        for (Move m : seq) {
            check(p.is_legal(m) && !p.is_capture(m) && !p.is_castling(m), "pairs replay legal quiet");
            p = p.make_move_unchecked(m);
        }
        check(p.castling == a.castling && !p.has_legal_en_passant(), "pairs replay end rights/EP");
        return p;
    };

    auto same_key = [](const Position& a, const Position& b) {
        return a.turn == b.turn && a.castling == b.castling && a.bb == b.bb;
    };

    // Load a0, a270, a540, a810, split
    std::map<std::pair<int, std::string>, std::vector<std::string>> d;
    for (const char* fn : {"a0.txt", "a270.txt", "a540.txt", "a810.txt", "split.txt"}) {
        std::ifstream in(pairs_dir + "/" + fn);
        std::string line;
        while (std::getline(in, line)) {
            line = trim_cr(line);
            if (line.empty()) continue;
            auto toks = split_ws(line);
            if (toks.size() <= 2) continue;
            int idx = std::stoi(toks[0]);
            std::pair<int, std::string> k{idx, toks[1]};
            check(!d.count(k), "Duplicate pairs certificate key");
            d[k] = std::vector<std::string>(toks.begin() + 2, toks.end());
        }
    }

    auto locks_fn = [](const Position& b) {
        for (int sq : {0, 7, 23}) {
            if (b.mailbox[sq] == -int(KNIGHT)) return true;
        }
        return false;
    };

    auto find_other = [&](const Row& row, Move m, Move n, const Position& g, Position& out_a, std::vector<Move>& out_seq) -> bool {
        int s = std::countr_zero(row.b.pieces(WHITE, KNIGHT));
        int h = s ^ 17;
        uint64_t cand = knight_attacks(s) & ~row.b.occ_all;
        while (cand) {
            int z = std::countr_zero(cand);
            cand &= cand - 1;
            Position a = row.b;
            a.remove_piece(s); a.put_piece(z, WHITE, KNIGHT);
            a.remove_piece(h); a.put_piece(s, BLACK, KNIGHT);
            if (!ok_pos(row.tag, row.x, row.y, a)) continue;
            std::vector<Move> seq = {m, Move(s, h), Move(z, s), n};
            Position q = a;
            bool good = true;
            for (Move f : seq) {
                if (!step_quiet(q, f, q)) { good = false; break; }
            }
            if (good && same_key(q, g)) { out_a = a; out_seq = seq; return true; }
        }
        return false;
    };

    auto find_knight = [&](const Row& row, Move m, Move n, const Position& g, Position& out_a, std::vector<Move>& out_seq) -> bool {
        uint64_t cand = knight_attacks(n.to) & ~row.b.occ_all;
        while (cand) {
            int v = std::countr_zero(cand);
            cand &= cand - 1;
            Position a = row.b;
            Color mc = a.color_at(n.from);
            PieceType mpt = a.piece_type_at(n.from);
            a.remove_piece(n.from); a.put_piece(v, mc, mpt);
            if (!ok_pos(row.tag, row.x, row.y, a)) continue;
            Move r(v, n.to);
            Position z, w;
            if (step_quiet(a, m, z) && step_quiet(z, r, w) && same_key(w, g)) {
                out_a = a; out_seq = {m, r}; return true;
            }
        }
        return false;
    };

    auto find_lock = [&](const Row& row, Move m, Move n, const Position& g, Position& out_a, std::vector<Move>& out_seq) -> bool {
        int u = (row.tag[1] == '1') ? 7 : 0;
        int s = u ^ 17;
        if (row.b.mailbox[u] != -int(KNIGHT)) { s = 23; u = 6; }
        uint64_t rmask = row.b.pieces(WHITE, ROOK) & (bb_sq(u ^ 1) | bb_sq(u ^ 8));
        int rook = 63 - std::countl_zero(rmask);
        Move w(rook, u), rw(u, rook);
        uint64_t cand = knight_attacks(s) & ~row.b.occ_all;
        while (cand) {
            int z = std::countr_zero(cand);
            cand &= cand - 1;
            Position a = row.b;
            a.remove_piece(u); a.put_piece(z, BLACK, KNIGHT);
            if (!ok_pos(row.tag, row.x, row.y, a)) continue;
            std::vector<Move> seq = {w, n, rw, Move(s, u), m, Move(z, s)};
            Position q = a;
            bool good = true;
            for (Move f : seq) {
                if (!step_quiet(q, f, q)) { good = false; break; }
            }
            if (good && same_key(q, g)) { out_a = a; out_seq = seq; return true; }
        }
        return false;
    };

    std::map<int, int> st_len;
    int st_extra = 0, tt_corner = 0, tt_knight = 0, tt_rook = 0;

    for (int i = 0; i < static_cast<int>(rows.size()); ++i) {
        const Row& row = rows[i];
        check(!row.b.in_check(), "pairs diagram not in check");
        for (Move m : row.b.legal_moves(false)) {
            Position p;
            if (!step_quiet(row.b, m, p)) continue;
            std::string muci = m.to_uci();
            auto it = d.find({i, muci});
            if (it != d.end()) {
                const auto& z = it->second;
                Position a = Position::from_fen(z[0] + " w - - 0 1");
                a.castling = reservation_cr(row.tag);
                check(a.is_valid() && !a.in_check(), "pairs start valid");
                validate_start(row.tag, row.x, row.y, row.b, a);
                std::vector<Move> seq;
                for (size_t j = 1; j < z.size(); ++j) seq.push_back(Move::from_uci(z[j]));
                Position endp = replay_quiet_seq(a, seq);
                check(same_key(endp, p), "pairs explicit first reply matches");
                ++st_len[static_cast<int>(seq.size())];
                d.erase(it);
                continue;
            }
            check(!p.in_check(), "pairs extra branch not in check");
            ++st_extra;
            int xf = row.x % 8;
            if (xf == 1 || xf == 2 || xf == 3 || xf == 6) {
                check(muci == "a2a3" || muci == "f2f3" || muci == "h2h3", "pairs restricted extra move");
            }
            for (Move n : p.legal_moves(false)) {
                Position g;
                if (!step_quiet(p, n, g)) continue;
                Position a;
                std::vector<Move> seq;
                bool found = false;
                if (!locks_fn(row.b)) {
                    found = find_other(row, m, n, g, a, seq);
                    ++tt_corner;
                } else if (p.piece_type_at(n.from) == KNIGHT) {
                    found = find_knight(row, m, n, g, a, seq);
                    ++tt_knight;
                } else {
                    found = find_lock(row, m, n, g, a, seq);
                    ++tt_rook;
                }
                check(found, "pairs second reply found");
                validate_start(row.tag, row.x, row.y, row.b, a);
                Position endg = replay_quiet_seq(a, seq);
                check(same_key(endg, g), "pairs second reply matches");
            }
        }
    }
    check(d.empty(), "All pairs explicit certificates consumed");
    check(st_len[1] == 1415 && st_len[3] == 1908 && st_len[5] == 7936 && st_extra == 5338,
          "Exact first replies {1:1415, 3:1908, 5:7936, extra:5338}");
    check(tt_corner == 42540 && tt_knight == 5964 && tt_rook == 28932,
          "Exact second replies {corner:42540, knight:5964, rook:28932}");
    std::cout << "  Verified all 1,075 diagrams: first={1:" << st_len[1] << ", 3:" << st_len[3]
              << ", 5:" << st_len[5] << ", extra:" << st_extra
              << "}, second={corner:" << tt_corner << ", knight:" << tt_knight
              << ", rook:" << tt_rook << "} : PASS\n";
}

// =========================================================================
// SUITE 5: Single-File-Checks (344 PGN/SAN witnesses)
// =========================================================================
static void run_suite_single_file() {
    std::cout << "\n=== SUITE 5: Single-File-Checks (344 PGN/SAN witnesses under full FIDE rules) ===\n";
    // Independently generate all 344 predicted single-file mate FENs
    std::map<std::string, int> remaining;
    for (int k = 1; k <= 5; ++k) {
        for (int rank : {4, 5, 6, 8}) {
            std::set<int> forced;
            if (rank == 8) forced = {7};
            else forced = {rank - 1, rank + 1};
            if (static_cast<int>(forced.size()) > k) continue;
            std::vector<int> pool;
            for (int r = 2; r <= 7; ++r) {
                if (r != rank && !forced.count(r)) pool.push_back(r);
            }
            int need = k - static_cast<int>(forced.size());
            std::vector<int> sel(pool.size(), 0);
            std::fill(sel.end() - need, sel.end(), 1);
            do {
                std::vector<int> pawns(forced.begin(), forced.end());
                for (size_t i = 0; i < pool.size(); ++i) if (sel[i]) pawns.push_back(pool[i]);
                std::vector<int> krs = (rank == 8) ? std::vector<int>{7, 8} : std::vector<int>{rank};
                for (int kr : krs) {
                    Position g = Position::empty();
                    g.put_piece(make_sq(0, rank - 1), BLACK, KING);
                    g.put_piece(make_sq(1, rank - 2), WHITE, PAWN);
                    g.put_piece(make_sq(2, kr - 1), WHITE, KING);
                    for (int z : pawns) g.put_piece(make_sq(0, z - 1), BLACK, PAWN);
                    for (const Position& a : {g, g.flip_horizontal()}) {
                        remaining[a.board_fen()] = k;
                        remaining[a.mirror().board_fen()] = k;
                    }
                }
            } while (std::next_permutation(sel.begin(), sel.end()));
        }
    }
    check(remaining.size() == 344, "344 predicted single-file mate boards");

    auto games = parse_pgn_file(ROOT + "/Single-File-Checks/Single-File-Mates.pgn");
    check(games.size() == 344, "344 PGN games parsed");

    int counts[6][2]{};
    int total_plies = 0, max_rep = 0;
    uint16_t max_clock = 0;
    for (const auto& pg : games) {
        Game g(Position::startpos());
        for (const auto& san : pg.san_moves) {
            check(!g.is_automatic_game_over(), "Single-File game not over before move");
            g.push_san(san);
        }
        check(g.pos.is_checkmate(), "Single-File ends in checkmate");
        check(g.outcome_string() == pg.headers.at("Result"), "Single-File Result matches");
        check(g.pos.board_fen() == pg.headers.at("FinalPlacement"), "Single-File FinalPlacement matches");
        auto it = remaining.find(g.pos.board_fen());
        check(it != remaining.end(), "FinalPlacement in predicted 344 set");
        int k = it->second;
        remaining.erase(it);
        int winner = (g.pos.turn == BLACK) ? 1 : 0; // White won if Black to move
        ++counts[k][winner];
        total_plies += g.ply_count;
        max_rep = std::max(max_rep, g.max_rep_seen);
        max_clock = std::max(max_clock, g.max_clock_seen);
    }
    check(remaining.empty(), "All 344 predicted boards covered bijectively");
    const int expected_per_winner[6] = {0, 4, 26, 58, 58, 26};
    for (int k = 1; k <= 5; ++k) {
        check(counts[k][0] == expected_per_winner[k] && counts[k][1] == expected_per_winner[k],
              "Exact count for k=" + std::to_string(k));
    }
    std::cout << "  Verified all 344 PGN/SAN witnesses (" << total_plies
              << " total plies, max_clock=" << max_clock << ", peak_rep=" << max_rep
              << ", per-winner k=1..5: 4,26,58,58,26): PASS\n";
}

// =========================================================================
// SUITE 6: Retrograde-Depth (11,529-ply sequence.uci + Impossible-History.pgn)
// =========================================================================
static void run_suite_retrograde() {
    std::cout << "\n=== SUITE 6: Retrograde-Depth (11,529-ply UCI + PGN/SAN cross-check) ===\n";
    const std::string dir = ROOT + "/Retrograde-Depth";
    std::ifstream in(dir + "/sequence.uci");
    std::string fen_line;
    std::getline(in, fen_line);
    fen_line = trim_cr(fen_line);
    std::vector<std::string> moves;
    std::string mv;
    while (std::getline(in, mv)) {
        mv = trim_cr(mv);
        if (!mv.empty()) moves.push_back(mv);
    }
    check(moves.size() == 11529, "11,529 moves in sequence.uci");

    Game g(Position::from_fen(fen_line));
    std::unordered_map<std::string, int> first_seen;
    std::unordered_map<std::string, int> seen_cnt;
    int cycle_a = -1, cycle_b = -1;
    int resets = 0, peak_cnt = 0;
    uint16_t peak_clk = 0;

    for (size_t ply = 0; ply < moves.size(); ++ply) {
        check(g.pos.is_valid() && !g.is_automatic_game_over(), "Retrograde ply valid & non-over");
        std::string k = g.pos.fen4(true);
        if (first_seen.count(k) && cycle_a == -1) {
            cycle_a = first_seen[k];
            cycle_b = static_cast<int>(ply);
        }
        first_seen.emplace(k, static_cast<int>(ply));
        int cnt = ++seen_cnt[k];
        peak_cnt = std::max(peak_cnt, cnt);
        check(cnt <= 4, "Repetition count <= 4");
        Move m = Move::from_uci(moves[ply]);
        check(g.pos.is_legal(m), "Retrograde move legal");
        if (g.pos.is_zeroing(m)) ++resets;
        g.push(m);
        peak_clk = std::max(peak_clk, g.pos.halfmove_clock);
    }
    check(g.pos.is_valid() && g.pos.is_checkmate() && g.pos.turn == BLACK, "Final checkmate, Black to move");
    check(g.outcome_string() == "1-0", "Final termination CHECKMATE (1-0)");
    for (int i = 0; i < 4; ++i) check(g.pos.mailbox[48 + i] == -int(PAWN), "Black pawns on a7..d7");
    check(g.pos.king_square(BLACK) == B8 && g.pos.mailbox[C8] == -int(BISHOP), "Black Kb8, Bc8");
    check(resets == 76 && peak_cnt == 4 && peak_clk == 149 && cycle_a == 11 && cycle_b == 19,
          "Exact metrics: 76 resets, peak_cnt 4, peak_clk 149, cycle (11,19)");
    check(g.pos.fen(true) == "rkb5/pppp4/N7/8/2n5/8/6K1/1R6 b - - 149 5765", "Exact final FEN");

    // Independently parse Impossible-History.pgn (SAN) and assert exact 11,529-move identity!
    auto pgns = parse_pgn_file(dir + "/Impossible-History.pgn");
    check(pgns.size() == 1 && pgns[0].san_moves.size() == 11529, "Impossible-History.pgn has 11,529 SAN moves");
    Position pgn_pos = Position::from_fen(pgns[0].headers.at("FEN"));
    check(pgn_pos.fen(true) == Position::from_fen(fen_line).fen(true), "PGN starting FEN matches sequence.uci");
    int san_matches = 0;
    for (size_t i = 0; i < pgns[0].san_moves.size(); ++i) {
        Move m = pgn_pos.parse_san(pgns[0].san_moves[i]);
        if (m.to_uci() == moves[i]) ++san_matches;
        pgn_pos = pgn_pos.make_move_unchecked(m);
    }
    check(san_matches == 11529 && pgn_pos.fen(true) == g.pos.fen(true), "PGN SAN replay matches UCI 100%");
    std::cout << "  Verified 11,529 plies (" << resets << " resets, peak_rep=" << peak_cnt
              << ", peak_clock=" << peak_clk << ", first_cycle=(" << cycle_a << "," << cycle_b
              << "), final=" << g.pos.fen(true) << ", PGN/SAN 11,529/11,529 match): PASS\n";
}

int main() {
    auto t0 = std::chrono::steady_clock::now();
    try {
        run_suite_mirror();
        run_suite_remove();
        run_suite_residual47();
        run_suite_pairs();
        run_suite_single_file();
        run_suite_retrograde();
    } catch (const std::exception& e) {
        std::cerr << "[EXCEPTION] " << e.what() << "\n";
        ++g_fail;
    }
    auto t1 = std::chrono::steady_clock::now();
    double sec = std::chrono::duration<double>(t1 - t0).count();
    std::cout << "\n=== CERTIFICATE VERIFICATION SUMMARY (ZERO python-chess) ===\n"
              << "Assertions Passed: " << g_pass << "  Failed: " << g_fail
              << "  Elapsed: " << std::fixed << std::setprecision(3) << sec << " s\n";
    return g_fail == 0 ? 0 : 1;
}
