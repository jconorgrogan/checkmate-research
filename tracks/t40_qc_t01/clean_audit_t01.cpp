/*
 * clean_audit_t01.cpp — SA-40 Pure Clean-Room C++20 Adversarial Auditor for t01
 *
 * Uses ONLY clean_chess.hpp (zero python-chess dependency!).
 *
 * Verification tasks:
 *  1. Replay ALL 9,119 raw White-first games in t01_games.csv from Position::startpos():
 *     - Zero illegal moves, zero premature automatic game-overs (mate/stalemate/insufficient/75m/5fold)
 *     - Exact halfmove_clock, max_clock_seen, max_end_clock, max_rep_seen, n_rep_ge3, n_rep_4, n_clk_ge100, n_end_ep
 *  2. Constructive `eraseAllLoops` (exact Splicing.lean lines 810-847 algorithm) on ALL 9,119 games
 *     (specifically checking all 134 games with max_rep >= 3 AND all games with max_rep == 2):
 *     - Replays every loop-erased game from Position::startpos()
 *     - Asserts exact final StateKey preservation, max_rep == 1 (Nodup!),
 *       erased.halfmove_clock <= orig.halfmove_clock, erased.max_clock <= orig.max_clock < 150,
 *       erased.ply_count <= orig.ply_count
 *  3. Independent clean-room C++20 verification of Stage 3 (ALL 2,159 ABCD branches x 2 starters = 4,318 pairs),
 *     Stage 4 (Flagship (a,b,d) 15 placements x 50 geometric masks x 2 starters = 100 pairs),
 *     Stage 5 (6,270 subsets r <= req_cr and 6,552 geometric masks),
 *     comparing RAW lookup vs LOOP-ERASED (`max_rep == 1`) lookup!
 *  4. CONSTRUCTIVE FULL-GAME REPLAY TO EVERY SINGLE ONE OF THE 19,118 FIDE JOIN LEAVES:
 *     - At every join leaf (including EVERY prev-inherited leaf!), literally constructs the FULL
 *       White-first game from startpos() (prefix + 0..3 continuation moves), replays it from scratch
 *       in clean_chess.hpp (both raw AND loop-erased!), and verifies:
 *         * 100% strictly legal move-by-move
 *         * exact board_fen, turn, effective_ep_square match with tree leaf
 *         * (end.castling & req_cr) == req_cr
 *         * end.halfmove_clock <= leaf.halfmove_clock
 *         * zero premature automatic game-over (checks whether raw prev-extended games EVER hit 5-fold!)
 *         * loop-erased full game ALWAYS has max_rep == 1, max_clock < 150, end.halfmove_clock <= leaf.halfmove_clock!
 */

#include "/Users/computer/checkmate-work/tracks/t20_cleanroom_qc/clean_chess.hpp"

#include <algorithm>
#include <cassert>
#include <chrono>
#include <cstdint>
#include <fstream>
#include <iostream>
#include <map>
#include <set>
#include <sstream>
#include <string>
#include <tuple>
#include <unordered_map>
#include <vector>

using namespace clean_chess;

struct RawGameRecord {
    int csv_row = 0;
    int starter = 0; // 0 or 1
    std::vector<Move> moves;
    std::vector<Move> erased_moves;
    Position end_pos;
    Position norm_end;
    Position erased_end;
    Position erased_norm_end;
    int max_rep = 1;
    uint16_t max_clock = 0;
    int erased_max_rep = 1;
    uint16_t erased_max_clock = 0;
};

// Exact constructive eraseAllLoops matching Splicing.lean lines 810-847:
// Recursively/iteratively removes all repeated-StateKey cycles while preserving start & end StateKey.
// Right-to-left recursion (matching Lean structural recursion on Walk):
//   eraseAllLoops(s :: rest):
//     rest' = eraseAllLoops(rest)
//     if s occurs in rest'.states at index k (unique since rest' is Nodup):
//       drop s..rest'[k-1], return rest'[k..]
//     else:
//       return s :: rest'
static std::vector<Move> erase_all_loops_lean(const Position& start, const std::vector<Move>& moves) {
    // First collect all states[0..n]
    const size_t n = moves.size();
    std::vector<StateKey> states(n + 1);
    Position p = start;
    states[0] = p.state_key();
    for (size_t i = 0; i < n; ++i) {
        p = p.make_move_unchecked(moves[i]);
        states[i + 1] = p.state_key();
    }

    // Build suffix from right to left (exact Lean algorithm!)
    // Store moves of rest' in reverse order in rev_moves, and states of rest' in reverse order in rev_states
    // (rev_states.back() is the head state of rest').
    std::vector<Move> rev_moves;
    std::vector<StateKey> rev_states;
    std::unordered_map<StateKey, size_t, StateKeyHash> idx_in_rev; // state -> index in rev_states

    rev_states.push_back(states[n]);
    idx_in_rev[states[n]] = 0;

    for (size_t i = n; i-- > 0;) {
        const StateKey& s = states[i];
        auto it = idx_in_rev.find(s);
        if (it != idx_in_rev.end()) {
            size_t keep_idx = it->second;
            // Pop everything strictly above keep_idx
            while (rev_states.size() > keep_idx + 1) {
                idx_in_rev.erase(rev_states.back());
                rev_states.pop_back();
                rev_moves.pop_back();
            }
        } else {
            idx_in_rev[s] = rev_states.size();
            rev_states.push_back(s);
            rev_moves.push_back(moves[i]);
        }
    }

    std::reverse(rev_moves.begin(), rev_moves.end());
    return rev_moves;
}

struct LookupKey {
    int starter;
    std::string board_fen;
    uint8_t turn;
    int8_t eff_ep;

    bool operator==(const LookupKey& o) const noexcept {
        return starter == o.starter && turn == o.turn && eff_ep == o.eff_ep && board_fen == o.board_fen;
    }
};

struct LookupKeyHash {
    size_t operator()(const LookupKey& k) const noexcept {
        size_t h = std::hash<std::string>{}(k.board_fen);
        h ^= (static_cast<size_t>(k.starter) * 0x9e3779b97f4a7c15ULL) + (h << 6) + (h >> 2);
        h ^= (static_cast<size_t>(k.turn) << 8) ^ static_cast<size_t>(static_cast<uint8_t>(k.eff_ep));
        return h;
    }
};

struct TableEntry {
    int best_clock = 999;
    int game_idx = -1; // index into games vector achieving best_clock
};

using LookupTable = std::unordered_map<LookupKey, std::array<TableEntry, 16>, LookupKeyHash>;

struct Branch {
    int idx;
    int row_idx;
    std::string tag;
    std::string shape;
    std::string board_fen;
    Color turn;
    uint8_t req_cr;
    int8_t ep;
};

static std::vector<Branch> load_branches(const std::string& path) {
    std::ifstream in(path);
    if (!in) throw std::runtime_error("Cannot open " + path);
    std::vector<Branch> out;
    std::string line;
    while (std::getline(in, line)) {
        if (line.empty()) continue;
        std::istringstream iss(line);
        Branch b;
        std::string turn_s, ep_s, fcap, p1, p2;
        int cr_i = 0, ply = 0;
        if (!(iss >> b.idx >> b.row_idx >> b.tag >> b.shape >> b.board_fen >> turn_s >> cr_i >> ep_s >> fcap >> ply >> p1 >> p2)) {
            throw std::runtime_error("Bad TSV line: " + line);
        }
        b.turn = (turn_s == "w") ? WHITE : BLACK;
        b.req_cr = static_cast<uint8_t>(cr_i);
        b.ep = (ep_s == "-") ? static_cast<int8_t>(NO_SQ) : static_cast<int8_t>(parse_square(ep_s));
        out.push_back(std::move(b));
    }
    return out;
}

static std::pair<int, int> query_alt(const LookupTable& tbl, const Position& p, int s) {
    LookupKey k{s, p.board_fen(), static_cast<uint8_t>(p.turn), p.effective_ep_square()};
    auto it = tbl.find(k);
    if (it == tbl.end()) return {999, -1};
    uint8_t req = p.castling;
    int best = 999;
    int best_gid = -1;
    for (int mask = 0; mask < 16; ++mask) {
        if ((mask & req) == req && it->second[mask].best_clock < best) {
            best = it->second[mask].best_clock;
            best_gid = it->second[mask].game_idx;
        }
    }
    return {best, best_gid};
}

struct TreeCounts {
    int joined[4] = {};
    int expanded[4] = {};
    int captures[4] = {};
    int open[4] = {};
    int max_d_used = 0;
};

struct ReplayAuditStats {
    int total_leaves_replayed = 0;
    int direct_leaves = 0;
    int inherited_leaves = 0;
    int raw_extended_rep_ge3 = 0;
    int raw_extended_rep_4 = 0;
    int raw_extended_rep_ge5 = 0;
    int raw_extended_max_rep = 1;
    int raw_extended_max_clk = 0;
    int erased_extended_max_rep = 1;
    int erased_extended_max_clk = 0;
    int ep_leaves = 0;
    int mate_or_stale_leaves = 0;
};

static void verify_concrete_leaf_game(
    const std::vector<RawGameRecord>& games,
    int gid,
    const std::vector<Move>& tail_norm_moves, // moves played in normalized coordinates after gid's endpoint
    const Position& leaf_norm,
    int starter,
    ReplayAuditStats& stats)
{
    assert(gid >= 0 && gid < static_cast<int>(games.size()));
    const RawGameRecord& rec = games[gid];
    assert(rec.starter == starter);

    // Convert normalized tail moves into White-first game coordinates:
    // If starter == 1, norm == actual White-first game.
    // If starter == 0, norm == actual.mirror(), so actual move = m.mirror().
    std::vector<Move> full_raw = rec.moves;
    std::vector<Move> full_erased = rec.erased_moves;
    for (Move m : tail_norm_moves) {
        Move wm = (starter == 1) ? m : m.mirror();
        full_raw.push_back(wm);
        full_erased.push_back(wm);
    }

    // 1. Replay FULL raw game from startpos()
    {
        Game g(Position::startpos());
        for (size_t i = 0; i < full_raw.size(); ++i) {
            if (g.pos.is_checkmate() || g.pos.is_stalemate() || g.pos.is_insufficient_material() || g.pos.halfmove_clock >= 150) {
                throw std::runtime_error("Premature game over in raw extended game at ply " + std::to_string(i));
            }
            if (!g.pos.is_legal(full_raw[i])) {
                throw std::runtime_error("Illegal move in raw extended game!");
            }
            g.push(full_raw[i]);
        }
        Position norm_end = (starter == 1) ? g.pos : g.pos.mirror();
        if (norm_end.board_fen() != leaf_norm.board_fen() ||
            norm_end.turn != leaf_norm.turn ||
            norm_end.effective_ep_square() != leaf_norm.effective_ep_square() ||
            (norm_end.castling & leaf_norm.castling) != leaf_norm.castling ||
            norm_end.halfmove_clock > leaf_norm.halfmove_clock) {
            throw std::runtime_error("Raw extended game endpoint mismatch at leaf!");
        }
        if (g.max_rep_seen >= 3) ++stats.raw_extended_rep_ge3;
        if (g.max_rep_seen == 4) ++stats.raw_extended_rep_4;
        if (g.max_rep_seen >= 5) ++stats.raw_extended_rep_ge5;
        if (g.max_rep_seen > stats.raw_extended_max_rep) stats.raw_extended_max_rep = g.max_rep_seen;
        if (g.max_clock_seen > stats.raw_extended_max_clk) stats.raw_extended_max_clk = g.max_clock_seen;
        if (norm_end.effective_ep_square() != NO_SQ) ++stats.ep_leaves;
        if (norm_end.is_checkmate() || norm_end.is_stalemate()) ++stats.mate_or_stale_leaves;
    }

    // 2. Apply eraseAllLoops to full_erased and replay from startpos()!
    {
        std::vector<Move> simple = erase_all_loops_lean(Position::startpos(), full_erased);
        Game g(Position::startpos());
        for (size_t i = 0; i < simple.size(); ++i) {
            if (g.is_automatic_game_over()) {
                throw std::runtime_error("Premature automatic game over in loop-erased extended game!");
            }
            if (!g.pos.is_legal(simple[i])) {
                throw std::runtime_error("Illegal move in loop-erased extended game!");
            }
            g.push(simple[i]);
        }
        Position norm_end = (starter == 1) ? g.pos : g.pos.mirror();
        if (norm_end.board_fen() != leaf_norm.board_fen() ||
            norm_end.turn != leaf_norm.turn ||
            norm_end.effective_ep_square() != leaf_norm.effective_ep_square() ||
            (norm_end.castling & leaf_norm.castling) != leaf_norm.castling ||
            norm_end.halfmove_clock > leaf_norm.halfmove_clock ||
            g.max_rep_seen != 1 ||
            g.max_clock_seen >= 150) {
            throw std::runtime_error("Loop-erased extended game failed invariant!");
        }
        if (g.max_rep_seen > stats.erased_extended_max_rep) stats.erased_extended_max_rep = g.max_rep_seen;
        if (g.max_clock_seen > stats.erased_extended_max_clk) stats.erased_extended_max_clk = g.max_clock_seen;
    }

    ++stats.total_leaves_replayed;
    if (tail_norm_moves.empty()) ++stats.direct_leaves;
    else ++stats.inherited_leaves;
}

static bool check_cover_clean(
    const LookupTable& tbl,
    const std::vector<RawGameRecord>& games,
    const Position& root,
    int s,
    int max_depth,
    bool require_fide,
    bool stop_on_open,
    bool replay_leaves,
    TreeCounts& tc,
    ReplayAuditStats* replay_stats,
    std::map<std::tuple<int, int, int>, int>* cap_drops = nullptr,
    int* geom_castle_hits = nullptr)
{
    bool has_open = false;

    std::vector<Move> cur_tail;
    auto rec = [&](auto&& self, const Position& p, int depth, int prev_clk, int prev_gid, size_t prev_tail_start) -> void {
        if (stop_on_open && has_open) return;
        assert(p.halfmove_clock <= max_depth);

        auto [d_dir, gid_dir] = query_alt(tbl, p, s);
        int d_inh = (prev_clk < 999) ? (p.halfmove_clock == 0 ? 0 : prev_clk + 1) : 999;

        int d = d_dir;
        int chosen_gid = gid_dir;
        size_t chosen_tail_start = cur_tail.size(); // empty tail if direct!
        if (d_inh < d) {
            d = d_inh;
            chosen_gid = prev_gid;
            chosen_tail_start = prev_tail_start;
        }

        bool joined = require_fide ? (d <= static_cast<int>(p.halfmove_clock)) : (d < 999);
        if (joined) {
            ++tc.joined[depth];
            if (depth > tc.max_d_used) tc.max_d_used = depth;
            if (replay_leaves && replay_stats) {
                std::vector<Move> tail(cur_tail.begin() + static_cast<ptrdiff_t>(chosen_tail_start), cur_tail.end());
                verify_concrete_leaf_game(games, chosen_gid, tail, p, s, *replay_stats);
            }
            return;
        }
        if (depth >= max_depth || (d < 999 && d >= 140) || p.is_checkmate() || p.is_stalemate()) {
            ++tc.open[depth];
            has_open = true;
            return;
        }
        ++tc.expanded[depth];

        if (geom_castle_hits) {
            Position pg = p;
            pg.castling = CR_ALL;
            pg.castling = pg.clean_castling_rights();
            for (Move gm : pg.legal_moves(false)) {
                if (pg.is_castling(gm)) ++(*geom_castle_hits);
            }
        }

        auto moves = p.legal_moves(false);
        std::vector<std::pair<Move, Position>> children;
        children.reserve(moves.size());
        for (Move m : moves) {
            if (p.is_castling(m)) {
                throw std::runtime_error("Castling legal at expanded node: " + p.fen());
            }
            Position q = p.make_move_unchecked(m);
            if (q.castling == p.castling) {
                if (p.is_capture(m)) {
                    ++tc.captures[depth];
                    int pc_before = p.piece_count();
                    int pc_after = q.piece_count();
                    assert(pc_after == pc_before - 1);
                    if (cap_drops) ++((*cap_drops)[{depth, pc_before, pc_after}]);
                } else {
                    assert(q.piece_count() == p.piece_count());
                }
                children.emplace_back(m, q);
            }
        }
        if (children.empty()) {
            throw std::runtime_error("Dead-end node with no tag-preserving legal move: " + p.fen());
        }
        for (const auto& [m, q] : children) {
            cur_tail.push_back(m);
            self(self, q, depth + 1, d, chosen_gid, chosen_tail_start);
            cur_tail.pop_back();
            if (stop_on_open && has_open) return;
        }
    };

    rec(rec, root, 0, 999, -1, 0);
    return !has_open;
}

int main() {
    auto t_start = std::chrono::steady_clock::now();

    const std::string csv_path = "/Users/computer/checkmate-work/tracks/t01_extract13/t01_games.csv";
    const std::string tsv_path = "/Users/computer/checkmate-work/tracks/t40_qc_t01/indep_abcd.tsv";

    std::cout << "========================================================================\n";
    std::cout << "CLEAN-ROOM C++20 STAGE 2: Independent replay of t01_games.csv + eraseAllLoops\n";
    std::cout << "========================================================================\n";

    std::ifstream csv_in(csv_path);
    if (!csv_in) {
        std::cerr << "Failed to open " << csv_path << "\n";
        return 1;
    }
    std::string header;
    std::getline(csv_in, header);
    if (!header.empty() && header.back() == '\r') header.pop_back();
    assert(header == "starter,white_first_uci");

    std::vector<RawGameRecord> games;
    games.reserve(9200);
    LookupTable lookup_raw;
    LookupTable lookup_erased;

    int max_plies = 0;
    int max_clock_seen = 0;
    int max_end_clock = 0;
    int max_rep_seen = 1;
    int n_rep_2 = 0, n_rep_3 = 0, n_rep_4 = 0;
    int n_clk_ge100 = 0;
    int n_end_ep = 0;

    // Loop-erasure stats
    int erased_max_plies = 0;
    int erased_max_clock_seen = 0;
    int erased_max_end_clock = 0;
    int erased_max_rep_seen = 1;
    int n_shortened = 0;
    int n_clock_strictly_lowered = 0;
    long long total_plies_removed = 0;
    int n_rep_ge3_strictly_shortened = 0;

    std::string line;
    int row_num = 0;
    while (std::getline(csv_in, line)) {
        if (!line.empty() && line.back() == '\r') line.pop_back();
        if (line.empty()) continue;
        ++row_num;
        size_t comma = line.find(',');
        assert(comma != std::string::npos);
        int starter = std::stoi(line.substr(0, comma));
        assert(starter == 0 || starter == 1);
        std::string uci_str = line.substr(comma + 1);

        std::istringstream iss(uci_str);
        std::string tok;
        RawGameRecord rec;
        rec.csv_row = row_num;
        rec.starter = starter;

        Game g(Position::startpos());
        while (iss >> tok) {
            if (g.is_automatic_game_over()) {
                std::cerr << "FAIL: premature automatic game-over in CSV row " << row_num << " at ply " << g.ply_count << "\n";
                return 2;
            }
            Move m = Move::from_uci(tok);
            if (!g.pos.is_legal(m)) {
                std::cerr << "FAIL: illegal move " << tok << " in CSV row " << row_num << "\n";
                return 2;
            }
            g.push(m);
            rec.moves.push_back(m);
            if (g.pos.halfmove_clock >= 100) ++n_clk_ge100;
            if (g.current_repetition_count() >= 5) {
                std::cerr << "FAIL: 5-fold repetition in CSV row " << row_num << "\n";
                return 2;
            }
        }
        assert(!rec.moves.empty());
        if (g.is_automatic_game_over()) {
            std::cerr << "FAIL: CSV row " << row_num << " ended in automatic game-over!\n";
            return 2;
        }

        rec.end_pos = g.pos;
        rec.norm_end = (starter == 1) ? g.pos : g.pos.mirror();
        rec.max_rep = g.max_rep_seen;
        rec.max_clock = g.max_clock_seen;

        if (static_cast<int>(rec.moves.size()) > max_plies) max_plies = static_cast<int>(rec.moves.size());
        if (rec.max_clock > max_clock_seen) max_clock_seen = rec.max_clock;
        if (rec.end_pos.halfmove_clock > max_end_clock) max_end_clock = rec.end_pos.halfmove_clock;
        if (rec.max_rep > max_rep_seen) max_rep_seen = rec.max_rep;
        if (rec.max_rep == 2) ++n_rep_2;
        else if (rec.max_rep == 3) ++n_rep_3;
        else if (rec.max_rep == 4) ++n_rep_4;
        if (rec.norm_end.effective_ep_square() != NO_SQ) ++n_end_ep;

        // Run constructive Splicing.lean eraseAllLoops and replay from startpos()!
        rec.erased_moves = erase_all_loops_lean(Position::startpos(), rec.moves);
        Game ge(Position::startpos());
        for (Move em : rec.erased_moves) {
            if (ge.is_automatic_game_over()) {
                std::cerr << "FAIL: erased game premature game-over in CSV row " << row_num << "\n";
                return 3;
            }
            if (!ge.pos.is_legal(em)) {
                std::cerr << "FAIL: erased game illegal move in CSV row " << row_num << "\n";
                return 3;
            }
            ge.push(em);
        }
        if (ge.is_automatic_game_over()) {
            std::cerr << "FAIL: erased game ended in game-over in CSV row " << row_num << "\n";
            return 3;
        }
        // Assert exact Splicing.lean invariants
        assert(ge.pos.state_key() == rec.end_pos.state_key());
        assert(ge.max_rep_seen == 1);
        assert(ge.pos.halfmove_clock <= rec.end_pos.halfmove_clock);
        assert(ge.max_clock_seen <= rec.max_clock);
        assert(rec.erased_moves.size() <= rec.moves.size());
        if (rec.max_rep >= 2) {
            assert(rec.erased_moves.size() < rec.moves.size());
            ++n_shortened;
            total_plies_removed += static_cast<long long>(rec.moves.size() - rec.erased_moves.size());
        } else {
            assert(rec.erased_moves.size() == rec.moves.size());
        }
        if (rec.max_rep >= 3 && rec.erased_moves.size() < rec.moves.size()) {
            ++n_rep_ge3_strictly_shortened;
        }
        if (ge.pos.halfmove_clock < rec.end_pos.halfmove_clock) {
            ++n_clock_strictly_lowered;
        }

        rec.erased_end = ge.pos;
        rec.erased_norm_end = (starter == 1) ? ge.pos : ge.pos.mirror();
        rec.erased_max_rep = ge.max_rep_seen;
        rec.erased_max_clock = ge.max_clock_seen;

        if (static_cast<int>(rec.erased_moves.size()) > erased_max_plies)
            erased_max_plies = static_cast<int>(rec.erased_moves.size());
        if (rec.erased_max_clock > erased_max_clock_seen)
            erased_max_clock_seen = rec.erased_max_clock;
        if (rec.erased_end.halfmove_clock > erased_max_end_clock)
            erased_max_end_clock = rec.erased_end.halfmove_clock;
        if (rec.erased_max_rep > erased_max_rep_seen)
            erased_max_rep_seen = rec.erased_max_rep;

        int gid = static_cast<int>(games.size());
        games.push_back(std::move(rec));

        // Insert into RAW lookup
        {
            const auto& g_ref = games[gid];
            LookupKey k{starter, g_ref.norm_end.board_fen(), static_cast<uint8_t>(g_ref.norm_end.turn), g_ref.norm_end.effective_ep_square()};
            auto& arr = lookup_raw[k];
            uint8_t cr = g_ref.norm_end.castling;
            int clk = g_ref.norm_end.halfmove_clock;
            if (clk < arr[cr].best_clock) {
                arr[cr] = TableEntry{clk, gid};
            }
        }
        // Insert into ERASED lookup
        {
            const auto& g_ref = games[gid];
            LookupKey k{starter, g_ref.erased_norm_end.board_fen(), static_cast<uint8_t>(g_ref.erased_norm_end.turn), g_ref.erased_norm_end.effective_ep_square()};
            auto& arr = lookup_erased[k];
            uint8_t cr = g_ref.erased_norm_end.castling;
            int clk = g_ref.erased_norm_end.halfmove_clock;
            if (clk < arr[cr].best_clock) {
                arr[cr] = TableEntry{clk, gid};
            }
        }
    }

    std::cout << "  PASS: Replayed ALL " << games.size() << " raw White-first games in clean_chess.hpp!\n";
    std::cout << "        Distinct normalized endpoints: " << lookup_raw.size() << "\n";
    std::cout << "        RAW: max_plies=" << max_plies << ", max_clock_during_play=" << max_clock_seen
              << ", max_end_clock=" << max_end_clock << ", states_clk>=100=" << n_clk_ge100 << "\n";
    std::cout << "        RAW reps: max_rep=" << max_rep_seen
              << " (rep==2: " << n_rep_2 << ", rep==3: " << n_rep_3 << ", rep==4: " << n_rep_4
              << ", >=3-fold total: " << (n_rep_3 + n_rep_4) << "), end_ep=" << n_end_ep << "\n";
    std::cout << "        ERASED (Splicing.lean eraseAllLoops): max_rep=" << erased_max_rep_seen
              << " (ALL 9,119 Nodup!), max_plies=" << erased_max_plies
              << ", max_clock_during_play=" << erased_max_clock_seen
              << ", max_end_clock=" << erased_max_end_clock << "\n";
    std::cout << "        Shortened games=" << n_shortened << " (including " << n_rep_ge3_strictly_shortened
              << "/" << (n_rep_3 + n_rep_4) << " of >=3-fold games), total plies erased=" << total_plies_removed
              << ", endpoint clocks strictly lowered=" << n_clock_strictly_lowered << "\n";

    assert(games.size() == 9119);
    assert(lookup_raw.size() == 9103);
    assert(lookup_erased.size() == 9103);
    assert(max_plies == 111 && max_clock_seen == 71 && max_end_clock == 27);
    assert(max_rep_seen == 4 && (n_rep_3 + n_rep_4) == 134 && n_clk_ge100 == 0 && n_end_ep == 0);
    assert(erased_max_rep_seen == 1);

    // Load independently extracted 2,159 ABCD branches
    auto branches = load_branches(tsv_path);
    assert(branches.size() == 2159);

    std::cout << "\n========================================================================\n";
    std::cout << "CLEAN-ROOM C++20 STAGE 3: All 2,159 ABCD branches x 2 starters (4,318 pairs)\n";
    std::cout << "  + CONSTRUCTIVE FULL-GAME REPLAY TO EVERY SINGLE FIDE JOIN LEAF!\n";
    std::cout << "========================================================================\n";

    struct ShapeRow {
        int branches = 0, mg = 0, fide = 0;
        int d_hist[4] = {};
        int max_d = 0;
    };
    std::map<std::string, ShapeRow> shape_rows;
    TreeCounts tot_mg{}, tot_fide{}, tot_fide_erased{};
    ReplayAuditStats replay_stats{};
    std::map<std::tuple<int, int, int>, int> cap_drops;
    int geom_castle_hits = 0;

    int tot_mg_closed = 0, tot_fide_closed = 0, tot_fide_erased_closed = 0;
    int d_hist_tot[4] = {};

    for (const auto& br : branches) {
        Position p = Position::from_fen(br.board_fen + (br.turn == WHITE ? " w - - 0 1" : " b - - 0 1"));
        p.castling = br.req_cr;
        assert(p.is_valid() && p.castling == p.clean_castling_rights());
        assert(!p.has_legal_en_passant());
        assert(p.piece_count() == 30);

        auto& sr = shape_rows[br.shape];
        ++sr.branches;

        bool ok_mg = true, ok_fide = true, ok_erased = true;
        int max_df = 0;
        for (int s = 0; s <= 1; ++s) {
            TreeCounts tc_m{}, tc_f{}, tc_e{};
            if (!check_cover_clean(lookup_raw, games, p, s, 3, false, false, false, tc_m, nullptr)) ok_mg = false;
            if (!check_cover_clean(lookup_raw, games, p, s, 3, true, false, true, tc_f, &replay_stats, &cap_drops, &geom_castle_hits)) ok_fide = false;
            if (!check_cover_clean(lookup_erased, games, p, s, 3, true, false, false, tc_e, nullptr)) ok_erased = false;
            for (int d = 0; d < 4; ++d) {
                tot_mg.joined[d] += tc_m.joined[d];
                tot_mg.expanded[d] += tc_m.expanded[d];
                tot_mg.captures[d] += tc_m.captures[d];
                tot_mg.open[d] += tc_m.open[d];

                tot_fide.joined[d] += tc_f.joined[d];
                tot_fide.expanded[d] += tc_f.expanded[d];
                tot_fide.captures[d] += tc_f.captures[d];
                tot_fide.open[d] += tc_f.open[d];

                tot_fide_erased.joined[d] += tc_e.joined[d];
                tot_fide_erased.expanded[d] += tc_e.expanded[d];
                tot_fide_erased.captures[d] += tc_e.captures[d];
                tot_fide_erased.open[d] += tc_e.open[d];
            }
            if (tc_f.max_d_used > max_df) max_df = tc_f.max_d_used;
        }
        if (ok_mg) { ++tot_mg_closed; ++sr.mg; }
        if (ok_fide) {
            ++tot_fide_closed;
            ++sr.fide;
            ++sr.d_hist[max_df];
            ++d_hist_tot[max_df];
            if (max_df > sr.max_d) sr.max_d = max_df;
        }
        if (ok_erased) ++tot_fide_erased_closed;
    }

    assert(tot_mg_closed == 2159);
    assert(tot_fide_closed == 2159);
    assert(tot_fide_erased_closed == 2159);

    for (const auto& [sh, sr] : shape_rows) {
        std::cout << "  (" << sh << "): br=" << sr.branches << " MG=" << sr.mg << " FIDE=" << sr.fide
                  << " D0=" << sr.d_hist[0] << " D1=" << sr.d_hist[1]
                  << " D2=" << sr.d_hist[2] << " D3=" << sr.d_hist[3] << " MaxD=" << sr.max_d << "\n";
    }
    std::cout << "  TOTAL: br=2159 MG=" << tot_mg_closed << " FIDE=" << tot_fide_closed
              << " FIDE(erased_lookup)=" << tot_fide_erased_closed
              << " D0=" << d_hist_tot[0] << " D1=" << d_hist_tot[1]
              << " D2=" << d_hist_tot[2] << " D3=" << d_hist_tot[3] << "\n";

    std::cout << "\n  Clean-room FIDE tree aggregate visits (RAW lookup):\n";
    for (int d = 0; d < 4; ++d) {
        std::cout << "    depth " << d << ": joined=" << tot_fide.joined[d]
                  << ", expanded=" << tot_fide.expanded[d]
                  << ", captures=" << tot_fide.captures[d]
                  << ", open=" << tot_fide.open[d] << "\n";
    }
    std::cout << "  Clean-room FIDE tree aggregate visits (ERASED Nodup lookup):\n";
    for (int d = 0; d < 4; ++d) {
        std::cout << "    depth " << d << ": joined=" << tot_fide_erased.joined[d]
                  << ", expanded=" << tot_fide_erased.expanded[d]
                  << ", captures=" << tot_fide_erased.captures[d]
                  << ", open=" << tot_fide_erased.open[d] << "\n";
    }

    assert(tot_fide.joined[0] == 4165 && tot_fide.expanded[0] == 153 && tot_fide.captures[0] == 571 && tot_fide.open[0] == 0);
    assert(tot_fide.joined[1] == 2180 && tot_fide.expanded[1] == 444 && tot_fide.captures[1] == 1579 && tot_fide.open[1] == 0);
    assert(tot_fide.joined[2] == 9520 && tot_fide.expanded[2] == 365 && tot_fide.captures[2] == 1134 && tot_fide.open[2] == 0);
    assert(tot_fide.joined[3] == 3253 && tot_fide.expanded[3] == 0 && tot_fide.captures[3] == 0 && tot_fide.open[3] == 0);

    std::cout << "\n  Capture piece-count transitions (depth, from_pcs -> to_pcs):\n";
    for (const auto& [k, v] : cap_drops) {
        std::cout << "    depth " << std::get<0>(k) << ": " << std::get<1>(k) << " -> " << std::get<2>(k) << " pcs: " << v << "\n";
    }
    std::cout << "  Legal castling moves at expanded nodes even under FULL geometric rights: " << geom_castle_hits << "\n";

    std::cout << "\n  CONSTRUCTIVE FULL-GAME REPLAY TO ALL " << replay_stats.total_leaves_replayed << " FIDE JOIN LEAVES:\n";
    std::cout << "    Direct leaves=" << replay_stats.direct_leaves << ", prev-inherited leaves=" << replay_stats.inherited_leaves << "\n";
    std::cout << "    RAW extended games: max_rep=" << replay_stats.raw_extended_max_rep
              << " (rep>=3: " << replay_stats.raw_extended_rep_ge3
              << ", rep==4: " << replay_stats.raw_extended_rep_4
              << ", rep>=5: " << replay_stats.raw_extended_rep_ge5
              << "), max_clk=" << replay_stats.raw_extended_max_clk << "\n";
    std::cout << "    ERASED extended games: max_rep=" << replay_stats.erased_extended_max_rep
              << " (100% Nodup!), max_clk=" << replay_stats.erased_extended_max_clk << "\n";
    std::cout << "    Leaves with legal EP=" << replay_stats.ep_leaves
              << ", leaves at checkmate/stalemate=" << replay_stats.mate_or_stale_leaves << "\n";

    assert(replay_stats.total_leaves_replayed == 4165 + 2180 + 9520 + 3253);
    assert(replay_stats.erased_extended_max_rep == 1);
    assert(replay_stats.erased_extended_max_clk < 150);

    std::cout << "\n========================================================================\n";
    std::cout << "CLEAN-ROOM C++20 STAGE 4: Flagship (a,b,d) 15 placements x 50 masks x 2\n";
    std::cout << "========================================================================\n";
    std::set<std::pair<std::string, Color>> abd_placements;
    for (const auto& br : branches) {
        if (br.shape == "a,b,d") abd_placements.insert({br.board_fen, br.turn});
    }
    assert(abd_placements.size() == 15);
    int n_abd_masks = 0, n_abd_pairs = 0;
    for (const auto& [fen, turn] : abd_placements) {
        Position p = Position::from_fen(fen + (turn == WHITE ? " w - - 0 1" : " b - - 0 1"));
        p.castling = CR_ALL;
        uint8_t full_m = p.clean_castling_rights();
        for (int r = 0; r < 16; ++r) {
            if ((r & full_m) != r) continue;
            ++n_abd_masks;
            p.castling = static_cast<uint8_t>(r);
            for (int s = 0; s <= 1; ++s) {
                ++n_abd_pairs;
                auto [clk, gid] = query_alt(lookup_raw, p, s);
                assert(clk == 0 && gid >= 0);
                auto [clke, gide] = query_alt(lookup_erased, p, s);
                assert(clke == 0 && gide >= 0);
            }
        }
    }
    assert(n_abd_masks == 50 && n_abd_pairs == 100);
    std::cout << "  PASS: Flagship (a,b,d): 15/15 placements, 50/50 masks, 100/100 pairs ALL closed at D0 clk==0 (both RAW and ERASED)!\n";

    std::cout << "\n========================================================================\n";
    std::cout << "CLEAN-ROOM C++20 STAGE 5: Unrestricted subsets r <= req_cr & geometric\n";
    std::cout << "========================================================================\n";
    int sub_tot = 0, sub_mg = 0, sub_fide = 0;
    for (const auto& br : branches) {
        Position p = Position::from_fen(br.board_fen + (br.turn == WHITE ? " w - - 0 1" : " b - - 0 1"));
        for (int r = 0; r < 16; ++r) {
            if ((r & br.req_cr) != r) continue;
            ++sub_tot;
            p.castling = static_cast<uint8_t>(r);
            TreeCounts tc0{}, tc1{};
            bool ok_m = check_cover_clean(lookup_raw, games, p, 0, 3, false, true, false, tc0, nullptr) &&
                        check_cover_clean(lookup_raw, games, p, 1, 3, false, true, false, tc1, nullptr);
            TreeCounts tf0{}, tf1{};
            bool ok_f = check_cover_clean(lookup_raw, games, p, 0, 3, true, true, false, tf0, nullptr) &&
                        check_cover_clean(lookup_raw, games, p, 1, 3, true, true, false, tf1, nullptr);
            if (ok_m) ++sub_mg;
            if (ok_f) ++sub_fide;
        }
    }
    std::set<std::pair<std::string, Color>> all_placements;
    for (const auto& br : branches) all_placements.insert({br.board_fen, br.turn});
    int geom_tot = 0, geom_d0 = 0, geom_mg = 0, geom_fide = 0;
    for (const auto& [fen, turn] : all_placements) {
        Position p = Position::from_fen(fen + (turn == WHITE ? " w - - 0 1" : " b - - 0 1"));
        p.castling = CR_ALL;
        uint8_t full_m = p.clean_castling_rights();
        for (int r = 0; r < 16; ++r) {
            if ((r & full_m) != r) continue;
            ++geom_tot;
            p.castling = static_cast<uint8_t>(r);
            if (query_alt(lookup_raw, p, 0).first == 0 && query_alt(lookup_raw, p, 1).first == 0) {
                ++geom_d0; ++geom_mg; ++geom_fide;
            } else {
                TreeCounts tc0{}, tc1{}, tf0{}, tf1{};
                if (check_cover_clean(lookup_raw, games, p, 0, 3, false, true, false, tc0, nullptr) &&
                    check_cover_clean(lookup_raw, games, p, 1, 3, false, true, false, tc1, nullptr)) ++geom_mg;
                if (check_cover_clean(lookup_raw, games, p, 0, 3, true, true, false, tf0, nullptr) &&
                    check_cover_clean(lookup_raw, games, p, 1, 3, true, true, false, tf1, nullptr)) ++geom_fide;
            }
        }
    }
    std::cout << "  Subsets r <= req_cr: MG=" << sub_mg << "/" << sub_tot << ", FIDE=" << sub_fide << "/" << sub_tot << "\n";
    std::cout << "  Geometric masks (" << all_placements.size() << " placements): D0=" << geom_d0
              << "/" << geom_tot << ", MG=" << geom_mg << "/" << geom_tot << ", FIDE=" << geom_fide << "/" << geom_tot << "\n";
    assert(sub_tot == 6270 && sub_mg == 6215 && sub_fide == 6072);
    assert(all_placements.size() == 1690 && geom_tot == 6552 && geom_d0 == 5896 && geom_mg == 6263 && geom_fide == 6130);

    auto elapsed = std::chrono::duration<double>(std::chrono::steady_clock::now() - t_start).count();
    std::cout << "\n========================================================================\n";
    std::cout << "CLEAN-ROOM C++20 AUDIT 100% PASSED IN " << elapsed << "s! ZERO FAILURES.\n";
    std::cout << "========================================================================\n";
    return 0;
}
