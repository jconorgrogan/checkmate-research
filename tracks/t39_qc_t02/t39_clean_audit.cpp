/*
 * SA-39 Clean-Room C++20 Adversarial Verifier for Track t02 (13p Interruption e-h)
 *
 * ZERO python-chess dependency! Uses ONLY clean_chess.hpp (SA-20, 627.9M-node perft calibrated).
 * Independently verifies:
 *   1. Full replay from TRUE KQkq startpos of ALL 3,209 witness games
 *      (2,654 in kxp_games.json + 555 in pxn_games.json):
 *      - Every move strictly legal, zero promotions, zero premature game-over / draw / mate,
 *        halfmove_clock < 150 at every ply, repetition count < 5 at every ply,
 *        zero legal en passant at endpoint, exact halfmove_clock, exact castling_corners_bb(),
 *        exact board_fen() and turn after mirror() when starter == 0!
 *   2. Independent clean-room continuation tree verification (Move-Graph AND Full FIDE) on:
 *      - ALL 2,032 tagged branches (4,064 targets) from efgh_branches.json
 *      - ALL 34 pxn boards x all 2^k submasks (214 keys, 428 targets) -> Full FIDE
 *      - ALL 922 non-check kxp boards x all 2^k submasks (4,834 keys, 9,668 targets) -> Full FIDE d0
 *      - ALL 354 in-check kxp boards x all 1,572 single-castle-per-side masks (MG d0)
 *        and x all 843 checked-king-reserved masks (Full FIDE d1)
 *      - ALSO explicitly checks the 729 unreserved-checked-king masks and all 2^k geometric masks!
 */

#include "/Users/computer/checkmate-work/tracks/t20_cleanroom_qc/clean_chess.hpp"

#include <chrono>
#include <cstdint>
#include <fstream>
#include <iostream>
#include <map>
#include <set>
#include <sstream>
#include <stdexcept>
#include <string>
#include <tuple>
#include <unordered_map>
#include <vector>

using namespace clean_chess;

// Minimal strict JSON parser for array of flat objects (strings, ints, bools, nulls)
struct JsonObj {
    std::unordered_map<std::string, std::string> str_val;
    std::unordered_map<std::string, uint64_t> uint_val;
    std::unordered_map<std::string, bool> bool_val;
};

static void skip_ws(const std::string& s, size_t& i) {
    while (i < s.size() && (s[i] == ' ' || s[i] == '\t' || s[i] == '\n' || s[i] == '\r')) ++i;
}

static std::string parse_json_string(const std::string& s, size_t& i) {
    if (i >= s.size() || s[i] != '"') throw std::runtime_error("Expected '\"'");
    ++i;
    std::string out;
    while (i < s.size() && s[i] != '"') {
        if (s[i] == '\\') {
            ++i;
            if (i >= s.size()) throw std::runtime_error("Unterminated escape");
            out.push_back(s[i++]);
        } else {
            out.push_back(s[i++]);
        }
    }
    if (i >= s.size() || s[i] != '"') throw std::runtime_error("Unterminated string");
    ++i;
    return out;
}

static std::vector<JsonObj> parse_json_array(const std::string& path) {
    std::ifstream in(path);
    if (!in) throw std::runtime_error("Cannot open " + path);
    std::ostringstream ss;
    ss << in.rdbuf();
    std::string s = ss.str();

    std::vector<JsonObj> res;
    size_t i = 0;
    skip_ws(s, i);
    if (i >= s.size() || s[i] != '[') throw std::runtime_error("Expected '[' in " + path);
    ++i;
    while (true) {
        skip_ws(s, i);
        if (i >= s.size()) throw std::runtime_error("Unexpected EOF in " + path);
        if (s[i] == ']') { ++i; break; }
        if (s[i] == ',') { ++i; continue; }
        if (s[i] != '{') throw std::runtime_error("Expected '{' in " + path);
        ++i;
        JsonObj obj;
        while (true) {
            skip_ws(s, i);
            if (s[i] == '}') { ++i; break; }
            if (s[i] == ',') { ++i; continue; }
            std::string key = parse_json_string(s, i);
            skip_ws(s, i);
            if (s[i] != ':') throw std::runtime_error("Expected ':'");
            ++i;
            skip_ws(s, i);
            if (s[i] == '"') {
                obj.str_val[key] = parse_json_string(s, i);
            } else if (s.compare(i, 4, "true") == 0) {
                obj.bool_val[key] = true;
                i += 4;
            } else if (s.compare(i, 5, "false") == 0) {
                obj.bool_val[key] = false;
                i += 5;
            } else if (s.compare(i, 4, "null") == 0) {
                obj.str_val[key] = "";
                i += 4;
            } else {
                size_t j = i;
                while (j < s.size() && (std::isdigit(static_cast<unsigned char>(s[j])) || s[j] == '-')) ++j;
                std::string num = s.substr(i, j - i);
                obj.uint_val[key] = std::stoull(num);
                i = j;
            }
        }
        res.push_back(std::move(obj));
    }
    return res;
}

// Convert python-chess 64-bit corner bitmask to clean_chess 4-bit CastlingRight
static uint8_t mask64_to_cr(uint64_t m) {
    uint8_t cr = CR_NONE;
    if (m & bb_sq(H1)) cr |= CR_WK;
    if (m & bb_sq(A1)) cr |= CR_WQ;
    if (m & bb_sq(H8)) cr |= CR_BK;
    if (m & bb_sq(A8)) cr |= CR_BQ;
    // Verify no extraneous bits!
    uint64_t back = 0;
    if (cr & CR_WK) back |= bb_sq(H1);
    if (cr & CR_WQ) back |= bb_sq(A1);
    if (cr & CR_BK) back |= bb_sq(H8);
    if (cr & CR_BQ) back |= bb_sq(A8);
    if (back != m) throw std::runtime_error("Extraneous bits in 64-bit castling mask!");
    return cr;
}

struct CoordKey {
    std::string bfen;
    uint8_t turn;
    bool operator==(const CoordKey& o) const noexcept { return turn == o.turn && bfen == o.bfen; }
    bool operator<(const CoordKey& o) const noexcept {
        if (bfen != o.bfen) return bfen < o.bfen;
        return turn < o.turn;
    }
};

struct CoordKeyHash {
    size_t operator()(const CoordKey& k) const noexcept {
        return std::hash<std::string>{}(k.bfen) ^ (static_cast<size_t>(k.turn) * 0x9e3779b97f4a7c15ULL);
    }
};

using LookupTable = std::unordered_map<CoordKey, std::array<int, 16>, CoordKeyHash>;

struct TreeStats {
    std::map<std::pair<int, std::string>, int> cnt;
};

static int alt_clock(const LookupTable& tbl, const Position& p) {
    if (p.has_legal_en_passant()) {
        throw std::runtime_error("Legal EP encountered in alt_clock at " + p.fen());
    }
    CoordKey ck{p.board_fen(), static_cast<uint8_t>(p.turn)};
    auto it = tbl.find(ck);
    if (it == tbl.end()) return 999;
    const auto& arr = it->second;
    int best = 999;
    uint8_t req = p.castling;
    for (int m = 0; m < 16; ++m) {
        if ((m & req) == req && arr[m] < best) best = arr[m];
    }
    return best;
}

static bool cover_tree(const LookupTable& tbl, const Position& p, int depth, int prev,
                       bool enforce_fide, TreeStats& st, int max_depth = 3) {
    if (p.halfmove_clock > max_depth) {
        throw std::runtime_error("halfmove_clock > max_depth at " + p.fen());
    }
    int d = alt_clock(tbl, p);
    if (prev < 999) {
        d = std::min(d, p.halfmove_clock == 0 ? 0 : prev + 1);
    }
    bool joined = enforce_fide ? (d <= p.halfmove_clock) : (d < 999);
    if (joined) {
        st.cnt[{depth, "joined"}]++;
        return true;
    }
    if (depth >= max_depth) return false;
    if (d != 999 && d >= 140) {
        throw std::runtime_error("d >= 140 at " + p.fen());
    }
    if (p.is_checkmate() || p.is_stalemate()) {
        throw std::runtime_error("Premature terminal at " + p.fen());
    }
    st.cnt[{depth, "expanded"}]++;
    auto moves = p.legal_moves(false);
    std::vector<Position> children;
    for (Move m : moves) {
        if (p.is_castling(m)) {
            throw std::runtime_error("Castling legal at expanded node " + p.fen() + " move " + m.to_uci());
        }
        if (m.promo != NONE) {
            throw std::runtime_error("Promotion legal at expanded node " + p.fen() + " move " + m.to_uci());
        }
        Position q = p.make_move_unchecked(m);
        if (q.castling == p.castling) {
            children.push_back(q);
            if (p.is_capture(m)) st.cnt[{depth, "captures"}]++;
        }
    }
    if (children.empty()) return false;
    for (const Position& q : children) {
        if (!cover_tree(tbl, q, depth + 1, d, enforce_fide, st, max_depth)) return false;
    }
    return true;
}

int main() {
    auto t0 = std::chrono::steady_clock::now();
    std::cout << "=== SA-39 CLEAN-ROOM C++20 AUDIT (clean_chess.hpp, ZERO python-chess) ===\n";

    // 1. Replay ALL 3,209 witness games from TRUE KQkq startpos
    LookupTable lookup[2];
    const std::vector<std::string> game_files = {
        "/Users/computer/checkmate-work/tracks/t02_interruption13/kxp_games.json",
        "/Users/computer/checkmate-work/tracks/t02_interruption13/pxn_games.json",
    };

    int total_games = 0;
    int max_plies = 0;
    int max_end_clock = 0;
    int max_mid_clock = 0;
    int max_rep = 0;
    int total_promos = 0;
    int total_castles = 0;
    int total_ep_moves = 0;

    for (const auto& path : game_files) {
        auto rows = parse_json_array(path);
        std::cout << "[LOAD] " << path << ": " << rows.size() << " games\n";
        for (size_t idx = 0; idx < rows.size(); ++idx) {
            const auto& r = rows[idx];
            int s = static_cast<int>(r.uint_val.at("starter"));
            if (s != 0 && s != 1) throw std::runtime_error("Invalid starter");
            const std::string& exp_bfen = r.str_val.at("board_fen");
            const std::string& exp_turn = r.str_val.at("turn");
            uint64_t exp_mask64 = r.uint_val.at("mask");
            uint8_t exp_cr = mask64_to_cr(exp_mask64);
            int exp_clock = static_cast<int>(r.uint_val.at("clock"));
            const std::string& uci_str = r.str_val.at("white_first_uci");

            Game g(Position::startpos());
            // Verify startpos has full KQkq
            if (g.pos.castling != CR_ALL || g.pos.piece_count() != 32 || g.pos.turn != WHITE) {
                throw std::runtime_error("Bad startpos");
            }
            std::istringstream iss(uci_str);
            std::string tok;
            int plies = 0;
            while (iss >> tok) {
                if (g.pos.is_insufficient_material())
                    throw std::runtime_error("Premature insufficient material in " + path);
                if (g.pos.halfmove_clock >= 150)
                    throw std::runtime_error("Premature 75-move in " + path);
                if (g.is_automatic_game_over())
                    throw std::runtime_error("Premature automatic game over in " + path);
                Move m = Move::from_uci(tok);
                if (m.promo != NONE) ++total_promos;
                if (!g.pos.is_legal(m))
                    throw std::runtime_error("ILLEGAL MOVE " + tok + " in " + path + " idx=" + std::to_string(idx));
                if (g.pos.is_castling(m)) ++total_castles;
                if (g.pos.is_en_passant(m)) ++total_ep_moves;
                g.push(m);
                ++plies;
                if (g.current_repetition_count() >= 5)
                    throw std::runtime_error("5-fold repetition hit in " + path);
            }
            if (g.is_automatic_game_over())
                throw std::runtime_error("Endpoint is automatic game over in " + path);
            if (g.pos.is_checkmate() || g.pos.is_stalemate())
                throw std::runtime_error("Endpoint is mate/stalemate in " + path);
            if (g.pos.has_legal_en_passant())
                throw std::runtime_error("Endpoint has legal en passant in " + path);

            // Normalized position (rank-mirror + color swap if starter == 0)
            Position nb = (s == 1) ? g.pos : g.pos.mirror();
            if (nb.board_fen() != exp_bfen)
                throw std::runtime_error("board_fen mismatch in " + path + " idx=" + std::to_string(idx));
            if ((nb.turn == WHITE ? "w" : "b") != exp_turn)
                throw std::runtime_error("turn mismatch in " + path + " idx=" + std::to_string(idx));
            if (nb.castling != exp_cr)
                throw std::runtime_error("castling mask mismatch in " + path + " idx=" + std::to_string(idx));
            if (nb.castling_corners_bb() != exp_mask64)
                throw std::runtime_error("castling_corners_bb mismatch!");
            if (static_cast<int>(nb.halfmove_clock) != exp_clock)
                throw std::runtime_error("halfmove_clock mismatch in " + path + " idx=" + std::to_string(idx));
            if (nb.has_legal_en_passant())
                throw std::runtime_error("Mirrored endpoint has legal EP!");

            CoordKey ck{nb.board_fen(), static_cast<uint8_t>(nb.turn)};
            auto it = lookup[s].find(ck);
            if (it == lookup[s].end()) {
                std::array<int, 16> arr;
                arr.fill(999);
                arr[nb.castling] = nb.halfmove_clock;
                lookup[s].emplace(std::move(ck), arr);
            } else {
                it->second[nb.castling] = std::min(it->second[nb.castling], static_cast<int>(nb.halfmove_clock));
            }

            ++total_games;
            max_plies = std::max(max_plies, plies);
            max_end_clock = std::max(max_end_clock, static_cast<int>(nb.halfmove_clock));
            max_mid_clock = std::max(max_mid_clock, static_cast<int>(g.max_clock_seen));
            max_rep = std::max(max_rep, g.max_rep_seen);
        }
    }

    std::cout << "[PASS] Clean-room C++20 replayed ALL " << total_games << " games from TRUE KQkq startpos!\n"
              << "       max_plies=" << max_plies << ", max_end_clock=" << max_end_clock
              << ", max_mid_clock=" << max_mid_clock << ", max_rep=" << max_rep
              << ", promos=" << total_promos << ", castles=" << total_castles
              << ", ep_moves=" << total_ep_moves << "\n";

    if (total_games != 3209 || max_plies != 49 || max_end_clock != 4 || max_rep != 2 || total_promos != 0) {
        throw std::runtime_error("Headline witness stat mismatch!");
    }

    // 2. Load ALL 2,032 tagged branches from efgh_branches.json and verify BOTH Move-Graph and Full FIDE!
    auto branches = parse_json_array("/Users/computer/checkmate-work/tracks/t02_interruption13/efgh_branches.json");
    if (branches.size() != 2032) throw std::runtime_error("Expected 2032 branches");

    TreeStats mg_stats, fide_stats;
    std::map<CoordKey, Position> pxn_boards, kxp_nc_boards, kxp_chk_boards;

    for (size_t i = 0; i < branches.size(); ++i) {
        const auto& r = branches[i];
        std::string fen_str = r.str_val.at("board_fen") + " " + r.str_val.at("turn") + " - - 0 1";
        Position p = Position::from_fen(fen_str);
        uint8_t cr = mask64_to_cr(r.uint_val.at("castling_mask"));
        p.castling = cr;

        if (!p.is_valid()) throw std::runtime_error("Invalid branch pos at idx " + std::to_string(i));
        if (p.piece_count() != 30) throw std::runtime_error("Not 30 pieces at idx " + std::to_string(i));
        if (p.has_legal_en_passant()) throw std::runtime_error("Branch has EP at idx " + std::to_string(i));
        if (p.is_checkmate() || p.is_stalemate()) throw std::runtime_error("Branch is mate/stalemate");
        if (p.in_check() != r.bool_val.at("in_check")) throw std::runtime_error("in_check mismatch!");

        for (int s = 0; s < 2; ++s) {
            if (!cover_tree(lookup[s], p, 0, 999, false, mg_stats, 3))
                throw std::runtime_error("MG FAIL at branch idx=" + std::to_string(i) + " s=" + std::to_string(s));
            if (!cover_tree(lookup[s], p, 0, 999, true, fide_stats, 3))
                throw std::runtime_error("FIDE FAIL at branch idx=" + std::to_string(i) + " s=" + std::to_string(s));
        }

        CoordKey ck{p.board_fen(), static_cast<uint8_t>(p.turn)};
        if (r.str_val.at("cap_piece") == "pawn") {
            pxn_boards[ck] = p;
        } else if (!p.in_check()) {
            kxp_nc_boards[ck] = p;
        } else {
            kxp_chk_boards[ck] = p;
        }
    }

    auto print_stats = [](const std::string& title, const TreeStats& st) {
        std::cout << title << ":";
        for (const auto& [k, v] : st.cnt) {
            std::cout << " d" << k.first << "_" << k.second << "=" << v;
        }
        std::cout << "\n";
    };

    std::cout << "[PASS] Clean-room C++20 2,032/2,032 TAGGED BRANCHES CLOSED (4,064/4,064 targets)!\n";
    print_stats("       MG  ", mg_stats);
    print_stats("       FIDE", fide_stats);

    // Exact assertions matching verified_summary.json!
    if (mg_stats.cnt[{0,"joined"}] != 4019 || mg_stats.cnt[{0,"expanded"}] != 45 ||
        mg_stats.cnt[{0,"captures"}] != 70 || mg_stats.cnt[{1,"joined"}] != 747 ||
        mg_stats.cnt[{1,"expanded"}] != 0) {
        throw std::runtime_error("MG stats mismatch with verified_summary.json!");
    }
    if (fide_stats.cnt[{0,"joined"}] != 3491 || fide_stats.cnt[{0,"expanded"}] != 573 ||
        fide_stats.cnt[{0,"captures"}] != 711 || fide_stats.cnt[{1,"joined"}] != 1216 ||
        fide_stats.cnt[{1,"expanded"}] != 201 || fide_stats.cnt[{1,"captures"}] != 645 ||
        fide_stats.cnt[{2,"joined"}] != 3292 || fide_stats.cnt[{2,"expanded"}] != 7 ||
        fide_stats.cnt[{2,"captures"}] != 7 || fide_stats.cnt[{3,"joined"}] != 7 ||
        fide_stats.cnt[{3,"expanded"}] != 0) {
        throw std::runtime_error("FIDE stats mismatch with verified_summary.json!");
    }

    // 3. All-submask theorems (exact clean-room verification)
    if (pxn_boards.size() != 34 || kxp_nc_boards.size() != 922 || kxp_chk_boards.size() != 354) {
        throw std::runtime_error("Board category count mismatch!");
    }

    auto geom_cr_mask = [](const Position& p) -> uint8_t {
        uint8_t m = 0;
        if (p.mailbox[E1] == int(KING) && p.mailbox[H1] == int(ROOK)) m |= CR_WK;
        if (p.mailbox[E1] == int(KING) && p.mailbox[A1] == int(ROOK)) m |= CR_WQ;
        if (p.mailbox[E8] == -int(KING) && p.mailbox[H8] == -int(ROOK)) m |= CR_BK;
        if (p.mailbox[E8] == -int(KING) && p.mailbox[A8] == -int(ROOK)) m |= CR_BQ;
        return m;
    };

    TreeStats pxn_st;
    int pxn_keys = 0;
    for (const auto& [ck, p0] : pxn_boards) {
        uint8_t maxm = geom_cr_mask(p0);
        for (int r = 0; r < 16; ++r) {
            if ((r & ~maxm) != 0) continue;
            Position p = p0;
            p.castling = static_cast<uint8_t>(r);
            if (!p.is_valid()) throw std::runtime_error("Invalid pxn submask");
            for (int s = 0; s < 2; ++s) {
                if (!cover_tree(lookup[s], p, 0, 999, true, pxn_st, 3))
                    throw std::runtime_error("PXN ALL-SUBMASK FIDE FAIL!");
            }
            ++pxn_keys;
        }
    }
    std::cout << "[PASS] Clean-room ALL-SUBMASK PXN FIDE: " << pxn_keys << " keys (" << 2*pxn_keys << " targets)\n";
    print_stats("       PXN ", pxn_st);
    if (pxn_keys != 214 || pxn_st.cnt[{0,"joined"}] != 371 || pxn_st.cnt[{0,"expanded"}] != 57 ||
        pxn_st.cnt[{1,"joined"}] != 712 || pxn_st.cnt[{1,"expanded"}] != 221 ||
        pxn_st.cnt[{2,"joined"}] != 3591 || pxn_st.cnt[{2,"expanded"}] != 7 ||
        pxn_st.cnt[{3,"joined"}] != 7 || pxn_st.cnt[{3,"expanded"}] != 0) {
        throw std::runtime_error("PXN stats mismatch!");
    }

    TreeStats kxp_nc_st;
    int kxp_nc_keys = 0;
    for (const auto& [ck, p0] : kxp_nc_boards) {
        uint8_t maxm = geom_cr_mask(p0);
        for (int r = 0; r < 16; ++r) {
            if ((r & ~maxm) != 0) continue;
            Position p = p0;
            p.castling = static_cast<uint8_t>(r);
            for (int s = 0; s < 2; ++s) {
                if (!cover_tree(lookup[s], p, 0, 999, true, kxp_nc_st, 3))
                    throw std::runtime_error("KXP NON-CHECK ALL-SUBMASK FIDE FAIL!");
            }
            ++kxp_nc_keys;
        }
    }
    if (kxp_nc_keys != 4834 || kxp_nc_st.cnt[{0,"expanded"}] != 0) {
        throw std::runtime_error("KXP non-check mismatch!");
    }
    std::cout << "[PASS] Clean-room ALL-SUBMASK KXP NON-CHECK FIDE d0: " << kxp_nc_keys << " keys (" << 2*kxp_nc_keys << " targets)\n";

    TreeStats chk_mg_st, chk_kr_fide_st;
    int chk_real_keys = 0, chk_kr_keys = 0;
    int chk_unres_keys = 0, chk_unres_fide_pass = 0, chk_unres_fide_fail = 0;
    int chk_geom_total = 0, chk_geom_mg_pass = 0, chk_geom_mg_fail = 0;
    for (const auto& [ck, p0] : kxp_chk_boards) {
        uint8_t maxm = geom_cr_mask(p0);
        // Check all 2^k geometric submasks
        for (int r = 0; r < 16; ++r) {
            if ((r & ~maxm) != 0) continue;
            ++chk_geom_total;
            Position p = p0; p.castling = static_cast<uint8_t>(r);
            if (alt_clock(lookup[0], p) < 999 && alt_clock(lookup[1], p) < 999) ++chk_geom_mg_pass;
            else ++chk_geom_mg_fail;
        }

        // Check single-castle-per-side masks (1,572)
        std::vector<uint8_t> w_opts = {0};
        if (maxm & CR_WQ) w_opts.push_back(CR_WQ);
        if (maxm & CR_WK) w_opts.push_back(CR_WK);
        std::vector<uint8_t> b_opts = {0};
        if (maxm & CR_BQ) b_opts.push_back(CR_BQ);
        if (maxm & CR_BK) b_opts.push_back(CR_BK);
        uint8_t chk_king_bits = (p0.turn == WHITE) ? (CR_WK | CR_WQ) : (CR_BK | CR_BQ);

        for (uint8_t w : w_opts) {
            for (uint8_t bk : b_opts) {
                uint8_t r = w | bk;
                Position p = p0; p.castling = r;
                for (int s = 0; s < 2; ++s) {
                    if (!cover_tree(lookup[s], p, 0, 999, false, chk_mg_st, 3))
                        throw std::runtime_error("In-check MG FAIL!");
                }
                ++chk_real_keys;
                if (r & chk_king_bits) {
                    for (int s = 0; s < 2; ++s) {
                        if (!cover_tree(lookup[s], p, 0, 999, true, chk_kr_fide_st, 3))
                            throw std::runtime_error("In-check KR FIDE FAIL!");
                    }
                    ++chk_kr_keys;
                } else {
                    ++chk_unres_keys;
                    TreeStats dummy;
                    bool ok0 = cover_tree(lookup[0], p, 0, 999, true, dummy, 3);
                    bool ok1 = cover_tree(lookup[1], p, 0, 999, true, dummy, 3);
                    if (ok0 && ok1) ++chk_unres_fide_pass;
                    else ++chk_unres_fide_fail;
                }
            }
        }
    }
    if (chk_real_keys != 1572 || chk_kr_keys != 843 || chk_mg_st.cnt[{0,"expanded"}] != 0 || chk_kr_fide_st.cnt[{1,"expanded"}] != 0) {
        throw std::runtime_error("In-check count mismatch!");
    }
    std::cout << "[PASS] Clean-room IN-CHECK KXP 1,572 single-castle MG d0 & 843 king-reserved FIDE d1!\n";
    std::cout << "[INFO] In-check 2^k geometric submasks: total=" << chk_geom_total
              << ", MG_d0_pass=" << chk_geom_mg_pass << ", MG_d0_fail=" << chk_geom_mg_fail << "\n";
    std::cout << "[INFO] In-check 729 unreserved-checked-king masks under Full FIDE (d<=3): total="
              << chk_unres_keys << ", pass=" << chk_unres_fide_pass << ", FAIL=" << chk_unres_fide_fail << "\n";

    auto t1 = std::chrono::steady_clock::now();
    double secs = std::chrono::duration<double>(t1 - t0).count();
    std::cout << "\nALL CLEAN-ROOM C++20 ASSERTIONS PASSED in " << secs << "s!\n";
    return 0;
}
