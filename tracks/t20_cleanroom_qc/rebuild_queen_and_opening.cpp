// rebuild_queen_and_opening.cpp — Clean-Room Independent Rebuilder (C++20 + OpenMP)
// Rebuilds directly from the standard chess starting position using clean_chess.hpp:
//   6. Checkmate-32-Proof/verify.py (465 forced.csv roots, 9,462 replies, 408 bridge gaps /
//      816 startpos games, 3,150 captures -> exact 44 exceptions.csv!)
//   7. Checkmate-31-Proof/queen-left.txt (576 startpos qseed2 games -> 240 queen graphs ->
//      4,536 q2.err misses -> two-jump restoration + doublemoves -> exact 62 queen-left.txt
//      + 1,426 quiet reply closure!)
//   8. br2 (6 Lower g-pawn release graphs from startpos -> g3.log, g4.log & s5/g{0,1,2}.{22,30})
//   9. bsal2 (all 54 slider release graphs from startpos -> verified.log)
//  10. twostep (all 18 double-step graphs from startpos -> verified.log)

#include "clean_chess.hpp"

#include <algorithm>
#include <array>
#include <chrono>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <map>
#include <omp.h>
#include <set>
#include <sstream>
#include <string>
#include <tuple>
#include <unordered_map>
#include <unordered_set>
#include <vector>

using namespace clean_chess;

static const std::string ROOT = "/Users/computer/checkmate-work/extracted";
static const std::string OUT  = "/Users/computer/checkmate-work/tracks/t20_cleanroom_qc";

static int g_pass = 0, g_fail = 0;

static void check(bool cond, const std::string& msg) {
    if (cond) ++g_pass;
    else { ++g_fail; std::cerr << "[FAIL] " << msg << "\n"; }
}

static std::string read_file_bytes(const std::string& path) {
    std::ifstream in(path, std::ios::binary);
    if (!in) throw std::runtime_error("Cannot open file: " + path);
    return std::string((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());
}

static void write_file_bytes(const std::string& path, const std::string& data) {
    std::ofstream out(path, std::ios::binary);
    if (!out) throw std::runtime_error("Cannot write file: " + path);
    out.write(data.data(), static_cast<std::streamsize>(data.size()));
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
    bool in_q = false;
    for (char ch : line) {
        if (ch == '"') in_q = !in_q;
        else if (ch == ',' && !in_q) { out.push_back(std::move(cur)); cur.clear(); }
        else cur.push_back(ch);
    }
    out.push_back(std::move(cur));
    return out;
}

static std::vector<std::vector<std::string>> read_csv_rows(const std::string& path) {
    std::ifstream in(path);
    if (!in) throw std::runtime_error("Cannot open CSV: " + path);
    std::vector<std::vector<std::string>> out;
    std::string line;
    while (std::getline(in, line)) {
        line = trim_cr(line);
        if (!line.empty()) out.push_back(split_csv_line(line));
    }
    return out;
}

static uint8_t reservation_cr(const std::string& tag) {
    uint8_t cr = CR_NONE;
    if (tag[0] == '1') cr |= CR_BQ;
    else if (tag[0] == '2') cr |= CR_BK;
    if (tag[1] == '1') cr |= CR_WQ;
    else if (tag[1] == '2') cr |= CR_WK;
    return cr;
}

static std::vector<std::string> to_sorted_lines(const std::string& text) {
    std::vector<std::string> v;
    std::istringstream iss(text);
    std::string ln;
    while (std::getline(iss, ln)) { ln = trim_cr(ln); if (!ln.empty()) v.push_back(ln); }
    std::sort(v.begin(), v.end());
    return v;
}

// =========================================================================
// REBUILD 6: Checkmate-32-Proof foundational verification (465 roots -> 44 exceptions.csv)
// =========================================================================
static void rebuild_checkmate32_exceptions() {
    std::cout << "\n=== REBUILD 6: Checkmate-32-Proof (465 roots, 816 bridge games, 3,150 captures -> 44 exceptions.csv) ===\n";
    const std::string dir32 = ROOT + "/Knight-Defense/prior/Checkmate-32-Proof";
    const std::string dir_cast = dir32 + "/Checkmate-Castling";

    auto forced_all = read_csv_rows(dir_cast + "/forced.csv");
    std::vector<std::vector<std::string>> rows(forced_all.begin() + 1, forced_all.end());
    auto hard_all = read_csv_rows(dir_cast + "/remaining.csv");
    std::vector<std::vector<std::string>> hard(hard_all.begin() + 1, hard_all.end());
    check(rows.size() == 465 && hard.size() == 408, "465 forced roots and 408 hard gaps");

    std::set<std::pair<std::string, std::string>> keys;
    for (const auto& r : rows) keys.emplace(r[0], r[6]);

    auto start_pos = [](int t) {
        Position b = Position::startpos();
        b.turn = (t == 1) ? WHITE : BLACK;
        return b;
    };
    auto root_pos = [&](int i) {
        Position b = Position::from_fen(rows[i][6] + " w - - 0 1");
        b.castling = reservation_cr(rows[i][0]);
        check(b.is_valid() && !b.in_check(), "32-proof root valid");
        return b;
    };
    auto replay_moves = [&](const Position& q, const std::vector<std::string>& g) {
        Position b = q;
        for (const auto& mstr : g) {
            Move m = Move::from_uci(mstr);
            check(b.is_legal(m) && !b.is_castling(m), "32-proof replay legal");
            b = b.make_move_unchecked(m);
        }
        return b;
    };
    auto match_pos = [&](const Position& a, const Position& b) {
        check(a.board_fen() == b.board_fen() && a.turn == b.turn &&
              (a.castling & b.castling) == b.castling &&
              !a.has_legal_en_passant() && !b.has_legal_en_passant(),
              "32-proof match");
    };
    auto legal_filtered = [](const Position& b, bool cap) {
        std::vector<std::string> res;
        for (Move m : b.legal_moves(false)) {
            if (b.is_capture(m) != cap) continue;
            Position a = b.make_move_unchecked(m);
            if (a.castling != b.castling) continue;
            assert(!b.is_castling(m));
            res.push_back(m.to_uci());
        }
        return res;
    };

    // Validate continuations, triangle, next
    std::set<std::pair<int, std::string>> tri, cont_all, one;
    for (const auto& r : read_csv_rows(dir_cast + "/triangle.csv")) {
        tri.emplace(std::stoi(r[0]), r[1]);
    }
    auto cont_rows = read_csv_rows(dir_cast + "/continuations.csv");
    for (size_t k = 1; k < cont_rows.size(); ++k) {
        int id = std::stoi(cont_rows[k][0]);
        const std::string& m = cont_rows[k][1];
        cont_all.emplace(id, m);
        if (cont_rows[k][2].empty() && !tri.count({id, m})) one.emplace(id, m);
    }
    check(cont_all.size() == 9462 && one.size() == 187, "9,462 continuations, 187 outstanding");

    std::set<std::pair<int, std::string>> gen_cont;
    for (int i = 0; i < 465; ++i) {
        for (const auto& m : legal_filtered(root_pos(i), false)) gen_cont.emplace(i, m);
    }
    check(gen_cont == cont_all, "All 9,462 legal quiet replies from 465 roots match");

    std::set<std::tuple<int, std::string, std::string>> gen_next, file_next;
    for (const auto& [i, m] : one) {
        Position p = replay_moves(root_pos(i), {m});
        check(!p.in_check(), "outstanding reply not in check");
        for (const auto& n : legal_filtered(p, false)) gen_next.emplace(i, m, n);
    }
    for (const auto& r : read_csv_rows(dir_cast + "/next.csv")) {
        int i = std::stoi(r[0]);
        if (one.count({i, r[1]})) file_next.emplace(i, r[1], r[2]);
    }
    check(gen_next == file_next, "All second-ply replies from 187 outstanding match");

    // Verify twins (110 games) and bridges (408 gaps -> 816 normalized games)
    std::map<std::pair<int, int>, std::vector<std::string>> T;
    {
        std::ifstream in(dir32 + "/twins");
        std::string line;
        while (std::getline(in, line)) {
            auto toks = split_ws(trim_cr(line));
            if (toks.empty()) continue;
            int i = std::stoi(toks[0]), t = std::stoi(toks[1]);
            std::vector<std::string> g(toks.begin() + 2, toks.end());
            Position b = replay_moves(start_pos(t), g);
            check(b.piece_count() == 32 && b.turn == WHITE &&
                  (b.castling & reservation_cr(rows[i][0])) == reservation_cr(rows[i][0]),
                  "twins startpos valid");
            T[{i, t}] = std::move(g);
        }
    }
    check(T.size() == 110, "110 twin games verified");

    std::set<std::tuple<int, std::string, std::string>> indices, bridge_cases;
    for (const auto& h : hard) indices.emplace(std::stoi(h[0]), h[4], h[5]);
    {
        std::ifstream in(dir32 + "/bridges");
        std::string line;
        while (std::getline(in, line)) {
            auto toks = split_ws(trim_cr(line));
            if (toks.empty()) continue;
            int i = std::stoi(toks[0]);
            std::string xy = toks[1], m = toks[2], n = toks[3], bar = toks[4];
            std::string w = toks[5], n2 = toks[6], v = toks[7], yx = toks[8], m2 = toks[9], zy = toks[10];
            check(bar == "/" && n2 == n && m2 == m && w == v.substr(2) + v.substr(0, 2), "bridge syntax");
            std::string x = xy.substr(0, 2), z = xy.substr(2, 2), y = yx.substr(0, 2);
            Position q = root_pos(i);
            Position dest = replay_moves(q, {m, n});
            int r = parse_square(x), s = parse_square(z);
            check(q.mailbox[r] == -int(KNIGHT) && q.mailbox[parse_square(y)] == -int(KNIGHT) && !q.has_piece(s),
                  "bridge knights");
            q.remove_piece(r); q.put_piece(s, BLACK, KNIGHT);
            for (int t : {0, 1}) {
                const auto& g = T.at({i, t});
                match_pos(replay_moves(start_pos(t), g), q);
                std::vector<std::string> seq = g;
                seq.insert(seq.end(), {w, n, v, yx, m, zy});
                Position b = replay_moves(start_pos(t), seq);
                match_pos(b, dest);
                check(!b.is_checkmate() && !b.is_stalemate(), "bridge end non-terminal");
            }
            bridge_cases.emplace(i, m, n);
        }
    }
    check(bridge_cases == indices && bridge_cases.size() == 408, "408 bridge gaps (816 games) verified");

    // Load freshly rebuilt remove (112 mirrored boards) from REBUILD 1!
    std::map<std::tuple<std::string, int, int>, Position> removed;
    {
        std::ifstream in(OUT + "/rebuilt_remove");
        std::string line;
        while (std::getline(in, line)) {
            auto toks = split_ws(trim_cr(line));
            if (toks.empty()) continue;
            std::string piece = toks[0];
            int s = std::stoi(toks[1]);
            (void)std::stoi(toks[2]);
            std::vector<std::string> g(toks.begin() + 3, toks.end());
            for (int mir : {0, 1}) {
                std::string w = mir ? square_name(parse_square(piece) ^ 56) : piece;
                std::vector<std::string> mg = g;
                if (mir) for (auto& mv : mg) mv = Move::from_uci(mv).mirror().to_uci();
                Position b = replay_moves(start_pos(1 - (s ^ mir)), mg);
                removed[{w, b.turn == WHITE ? 1 : 0, 1 - (s ^ mir)}] = b;
            }
        }
    }
    check(removed.size() == 112, "112 removed boards from freshly rebuilt_remove");

    // Enumerate all 3,150 captures & rebuild exceptions.csv!
    std::set<std::tuple<int, std::string, std::string>> allcaps;
    for (int i = 0; i < 465; ++i) {
        for (const auto& m : legal_filtered(root_pos(i), true)) allcaps.emplace(i, "-", m);
    }
    for (const auto& [i, h] : one) {
        for (const auto& m : legal_filtered(replay_moves(root_pos(i), {h}), true)) allcaps.emplace(i, h, m);
    }
    check(allcaps.size() == 3150, "3,150 total captures");

    auto target_cap = [&](int i, const std::string& h, const std::string& m) {
        if (h == "-") return replay_moves(root_pos(i), {m});
        return replay_moves(root_pos(i), {h, m});
    };

    std::set<std::tuple<int, std::string, std::string>> found;
    {
        std::ifstream in(dir32 + "/capture");
        std::string line;
        while (std::getline(in, line)) {
            auto toks = split_ws(trim_cr(line));
            if (toks.empty()) continue;
            int i = std::stoi(toks[0]);
            std::string h = toks[1], m = toks[2];
            int t = std::stoi(toks[3]);
            std::vector<std::string> g(toks.begin() + 4, toks.end());
            size_t qpos = static_cast<size_t>(std::find(g.begin(), g.end(), "/") - g.begin());
            std::string p = rows[i][0];
            int z = std::stoi(rows[i][1]);
            Position b = start_pos(t);
            for (size_t k = 0; k + 1 < qpos; ++k) {
                Move r = Move::from_uci(g[k]);
                check(b.is_legal(r) && !b.is_capture(r), "capture prefix legal quiet");
                PieceType pt = b.piece_type_at(r.from);
                if (pt == PAWN) {
                    int rf = sq_file(r.from), rr = sq_rank(r.from);
                    check(rr == (b.turn == WHITE ? 1 : 6) && std::abs(int(r.to) - int(r.from)) == 8, "pawn single push");
                    check(rf == 0 || rf == 7 || (rf == 5 && p[b.turn == WHITE ? 1 : 0] != '0'), "allowed pawn file");
                } else {
                    check(pt == KNIGHT || pt == ROOK, "prefix P/N/R only");
                }
                b = b.make_move_unchecked(r);
            }
            check(g[qpos - 1] == square_name(z + 8) + square_name(z), "boundary pawn push");
            b = replay_moves(b, {g[qpos - 1]});
            check(b.turn == WHITE && !keys.count({p, b.board_fen()}) &&
                  (b.castling & reservation_cr(p)) == reservation_cr(p), "paired boundary valid");
            std::vector<std::string> suf(g.begin() + qpos + 1, g.end());
            match_pos(replay_moves(b, suf), target_cap(i, h, m));
            found.emplace(i, h, m);
        }
    }
    check(found.size() == 2928, "2,928 captures via paired pawn boundaries");

    std::map<int, std::vector<std::string>> before_games;
    {
        std::ifstream in(dir32 + "/games");
        std::string line;
        while (std::getline(in, line)) {
            auto toks = split_ws(trim_cr(line));
            if (!toks.empty()) before_games[std::stoi(toks[0])] = std::vector<std::string>(toks.begin() + 1, toks.end());
        }
    }

    auto actual_game = [&](int i) -> std::pair<int, std::vector<std::string>> {
        int s = std::stoi(rows[i][5]);
        auto seq = split_ws(rows[i][7]);
        if (s == 0) for (auto& mv : seq) mv = Move::from_uci(mv).mirror().to_uci();
        return {s, seq};
    };

    std::set<std::tuple<int, std::string, std::string>> rest;
    int extra_bishop = 0, extra_slider = 0;
    {
        std::ifstream in(dir32 + "/last");
        std::string line;
        while (std::getline(in, line)) {
            auto toks = split_ws(trim_cr(line));
            if (toks.empty()) continue;
            int i = std::stoi(toks[0]);
            std::string h = toks[1], m = toks[2];
            auto [s, g] = actual_game(i);
            Position d = target_cap(i, h, m);
            std::vector<std::string> full = g;
            if (h != "-") full.push_back(h);
            full.push_back(m);
            match_pos(replay_moves(start_pos(s), full), d);
            if (m == "b6c8" || m == "b3c1") {
                for (int t : {0, 1}) {
                    match_pos(replay_moves(removed.at({m.substr(2), s, t}), full), d);
                }
                ++extra_bishop;
                found.emplace(i, h, m);
            } else if (m == "c2b3" || m == "g2h3") {
                Position b = replay_moves(start_pos(1 - s), before_games.at(i));
                int z = std::stoi(rows[i][1]);
                std::string push = square_name(z + 8) + square_name(z);
                std::vector<std::string> slider = (m == "c2b3")
                    ? std::vector<std::string>{"d1c2","c2c3","c3c4","c4c2","c2d1"}
                    : std::vector<std::string>{"f1g2","g2f3","f3e4","e4g2","g2f1"};
                std::string wait = (z == 41) ? "c8b7" : (z == 42) ? "d8c7" : "f8g7";
                std::string rwait = wait.substr(2) + wait.substr(0, 2);
                std::vector<std::string> moves = {m, push};
                for (size_t j = 0; j < slider.size(); ++j) {
                    if (j > 0) moves.push_back((j % 2 == 1) ? wait : rwait);
                    moves.push_back(slider[j]);
                }
                match_pos(replay_moves(b, moves), d);
                ++extra_slider;
                found.emplace(i, h, m);
            } else {
                rest.emplace(i, h, m);
            }
        }
    }
    check(rest.size() == 44 && found.size() + rest.size() == 3150, "Exact 44 exceptions rebuilt");

    std::ostringstream exc_oss;
    exc_oss << "id,tag,upper_push,lower_capture,intermediate_board\r\n";
    for (const auto& [i, h, m] : rest) {
        exc_oss << i << "," << rows[i][0] << "," << actual_game(i).second.back() << ","
                << m << "," << target_cap(i, h, m).board_fen() << "\r\n";
    }
    std::string rebuilt_exc = exc_oss.str();
    write_file_bytes(OUT + "/rebuilt_exceptions.csv", rebuilt_exc);
    std::string orig_exc = read_file_bytes(dir32 + "/exceptions.csv");
    bool exc_match = (to_sorted_lines(rebuilt_exc) == to_sorted_lines(orig_exc));
    bool exc_exact = (rebuilt_exc == orig_exc);
    check(exc_match, "Rebuilt exceptions.csv matches Checkmate-32-Proof/exceptions.csv");
    std::cout << "  Verified 465 roots, 9,462 quiet replies, 408 bridge gaps (816 games), 3,150 captures "
              << "(2,928 boundary + " << extra_bishop << " bishop + " << extra_slider << " slider + 44 exceptions).\n"
              << "  exceptions.csv diff: " << (exc_exact ? "EXACT BIT-FOR-BIT MATCH" : (exc_match ? "EXACT LINE-FOR-LINE MATCH (CRLF/LF)" : "DIFFERS")) << "\n";
}

// =========================================================================
// REBUILD 7: Checkmate-31-Proof/queen-left.txt (62 rows feeding Checkmate-47/test.cpp!)
// =========================================================================
struct QueenSeed {
    std::string tag;
    int d, m;
    uint64_t u, v;
};

static Position build_queen_pos(const std::string& p, int d, int m, uint64_t u, uint64_t v) {
    Position b = Position::startpos();
    for (int k : {B1, G1, B8, G8, D1}) b.remove_piece(k);
    static constexpr int C[4] = {A8, H8, A1, H1};
    for (int j = 0; j < 4; ++j) {
        if ((m >> j) & 1) {
            Color rc = (j < 2) ? BLACK : WHITE;
            b.remove_piece(C[j]);
            b.put_piece(C[j] ^ 1, rc, ROOK);
        }
    }
    if (m & 16) { b.remove_piece(E1); b.put_piece(D1, WHITE, KING); }
    int s = (d < 32 ? 8 : 48) + (d & 7);
    Color pc = (d < 32) ? WHITE : BLACK;
    b.remove_piece(s);
    b.put_piece(d, pc, PAWN);
    while (u) { int sq = std::countr_zero(u); u &= u - 1; b.put_piece(sq, BLACK, KNIGHT); }
    while (v) { int sq = std::countr_zero(v); v &= v - 1; b.put_piece(sq, WHITE, KNIGHT); }
    b.castling = reservation_cr(p);
    b.turn = (d >= 32) ? WHITE : BLACK;
    return b;
}

struct QueenRunOut {
    std::string log_line;
    std::string err_lines;
    long long legal_checks = 0;
};

static QueenRunOut solve_queen_family(const std::string& tag, int d, const std::vector<QueenSeed>& seeds) {
    const int l = (d < 32) ? 1 : 0;
    const int s = (l ? 8 : 48) + (d & 7);
    const int x = tag[0] - '0', y = tag[1] - '0';
    const int frozen = (x ? (1 << (x - 1)) : 0) | (y ? (1 << (y + 1)) : 0) | (y ? 16 : 0);

    constexpr int K = 666;
    std::array<uint64_t, K> pair_mask{};
    std::array<int, K> pa{}, pb{};
    std::array<std::array<int, 37>, 37> pid{};
    int pc = 0;
    for (int i = 0; i < 37; ++i) {
        for (int j = i + 1; j < 37; ++j) {
            pa[pc] = i; pb[pc] = j;
            pid[i][j] = pid[j][i] = pc;
            pair_mask[pc] = bb_sq(i) | bb_sq(j);
            ++pc;
        }
    }

    // Build exact 37 empty slots for each unfrozen frame m directly from clean_chess::Position!
    std::array<std::array<int, 37>, 32> sq{};
    std::array<std::array<int, 64>, 32> slot{};
    std::array<std::array<uint64_t, 37>, 32> adj{};
    std::array<std::array<uint64_t, 2>, 32> safe{};
    std::array<uint64_t, 32> empty_bbs{};
    long long legal_checks = 0;

    for (int m = 0; m < 32; ++m) {
        slot[m].fill(-1);
        if (m & frozen) continue;
        Position base = build_queen_pos(tag, d, m, 0, 0);
        uint64_t emp = ~base.occ_all;
        assert(std::popcount(emp) == 37);
        empty_bbs[m] = emp;
        int idx = 0;
        uint64_t tmp = emp;
        while (tmp) {
            int q = std::countr_zero(tmp);
            tmp &= tmp - 1;
            sq[m][idx] = q;
            slot[m][q] = idx;
            ++idx;
        }
        int wk = (m & 16) ? D1 : E1;
        uint64_t atk_wk = knight_attacks(wk);
        uint64_t atk_bk = knight_attacks(E8);
        for (int i = 0; i < 37; ++i) {
            int q = sq[m][i];
            if (!(atk_wk & bb_sq(q))) safe[m][0] |= bb_sq(i);
            if (!(atk_bk & bb_sq(q))) safe[m][1] |= bb_sq(i);
            uint64_t ka = knight_attacks(q) & emp;
            while (ka) {
                int ns = std::countr_zero(ka);
                ka &= ka - 1;
                adj[m][i] |= bb_sq(slot[m][ns]);
            }
        }
        // Verify rook shifts & king shift against clean_chess::is_legal!
        static constexpr int C[4] = {A8, H8, A1, H1};
        for (int i = 0; i < 4; ++i) {
            if (frozen & (1 << i)) continue;
            Position bp = base;
            bp.turn = (i < 2) ? BLACK : WHITE;
            int from_sq = ((m >> i) & 1) ? (C[i] ^ 1) : C[i];
            int to_sq   = ((m >> i) & 1) ? C[i] : (C[i] ^ 1);
            Move mv(from_sq, to_sq);
            assert(bp.is_legal(mv) && !bp.is_capture(mv));
            Position after = bp.make_move_unchecked(mv);
            assert(after.castling == bp.castling);
            ++legal_checks;
        }
        if (y == 0) {
            Position bp = base;
            bp.turn = WHITE;
            Move mv((m & 16) ? D1 : E1, (m & 16) ? E1 : D1);
            assert(bp.is_legal(mv) && !bp.is_capture(mv));
            ++legal_checks;
        }
    }

    // Precompute slot remapping for rook/king flips (m -> m ^ (1<<bit))
    // When bit i in 0..3 flips, rook swaps C[i] <-> C[i]^1, so required empty square is dest_sq,
    // and all other 36 empty squares stay identical!
    static constexpr int C[4] = {A8, H8, A1, H1};
    struct FlipMap {
        int dst_m;
        int req_slot;
        std::array<int, 37> smap;
    };
    std::array<std::vector<FlipMap>, 32> rook_maps[2];
    std::array<FlipMap, 32> king_map{};

    for (int m = 0; m < 32; ++m) {
        if (m & frozen) continue;
        for (int i = 0; i < 4; ++i) {
            if (frozen & (1 << i)) continue;
            int side = i / 2;
            int to_sq = ((m >> i) & 1) ? C[i] : (C[i] ^ 1);
            int dm = m ^ (1 << i);
            FlipMap fm;
            fm.dst_m = dm;
            fm.req_slot = slot[m][to_sq];
            fm.smap.fill(-1);
            for (int k = 0; k < 37; ++k) {
                if (k == fm.req_slot) continue;
                fm.smap[k] = slot[dm][sq[m][k]];
            }
            rook_maps[side][m].push_back(fm);
        }
        if (y == 0) {
            int to_sq = (m & 16) ? E1 : D1;
            int dm = m ^ 16;
            FlipMap fm;
            fm.dst_m = dm;
            fm.req_slot = slot[m][to_sq];
            fm.smap.fill(-1);
            for (int k = 0; k < 37; ++k) {
                if (k == fm.req_slot) continue;
                fm.smap[k] = slot[dm][sq[m][k]];
            }
            king_map[m] = fm;
        }
    }

    auto state_key = [](int m, int t, int u, int v) -> int {
        return ((m * 2 + t) * K + u) * K + v;
    };
    std::vector<uint8_t> seen(32 * 2 * K * K, 0);
    std::vector<int> q;
    q.reserve(10000000);

    auto add = [&](int m, int t, int u, int v) {
        int k = state_key(m, t, u, v);
        if (!seen[k]) { seen[k] = 1; q.push_back(k); }
    };

    for (const auto& sd : seeds) {
        if (sd.tag != tag || sd.d != d) continue;
        assert(!(sd.m & frozen) && !(sd.u & sd.v));
        int u1 = std::countr_zero(sd.u), u2 = std::countr_zero(sd.u & (sd.u - 1));
        int v1 = std::countr_zero(sd.v), v2 = std::countr_zero(sd.v & (sd.v - 1));
        int u = pid[slot[sd.m][u1]][slot[sd.m][u2]];
        int v = pid[slot[sd.m][v1]][slot[sd.m][v2]];
        add(sd.m, 1, u, v);
    }
    assert(!q.empty());

    for (size_t qi = 0; qi < q.size(); ++qi) {
        int w = q[qi];
        int v = w % K;
        int u = (w / K) % K;
        int t = (w / (K * K)) % 2;
        int m = w / (2 * K * K);
        uint64_t occ = pair_mask[u] | pair_mask[v];

        int n = t ? v : u;
        for (int j : {pa[n], pb[n]}) {
            int other = pa[n] ^ pb[n] ^ j;
            uint64_t moves = adj[m][j] & safe[m][t] & ~occ;
            while (moves) {
                int nj = std::countr_zero(moves);
                moves &= moves - 1;
                int nn = pid[nj][other];
                add(m, 1 - t, t ? u : nn, t ? nn : v);
            }
        }
        for (const auto& fm : rook_maps[t][m]) {
            if (occ & bb_sq(fm.req_slot)) continue;
            int nu = pid[fm.smap[pa[u]]][fm.smap[pb[u]]];
            int nv = pid[fm.smap[pa[v]]][fm.smap[pb[v]]];
            add(fm.dst_m, 1 - t, nu, nv);
        }
        if (t == 1 && y == 0) {
            const auto& fm = king_map[m];
            if (!(occ & bb_sq(fm.req_slot))) {
                int nu = pid[fm.smap[pa[u]]][fm.smap[pb[u]]];
                int nv = pid[fm.smap[pa[v]]][fm.smap[pb[v]]];
                if (!(pair_mask[nu] & ~safe[fm.dst_m][0])) {
                    add(fm.dst_m, 0, nu, nv);
                }
            }
        }
    }

    long long count = 0, miss = 0;
    uint64_t excl_board = bb_sq(s) | (std::abs(d - s) == 16 ? bb_sq((s + d) / 2) : 0ULL);
    std::ostringstream err_oss;
    for (int m = 0; m < 32; ++m) {
        if (m & frozen) continue;
        uint64_t excl_slot = 0;
        for (int i = 0; i < 37; ++i) if (excl_board & bb_sq(sq[m][i])) excl_slot |= bb_sq(i);
        for (int u = 0; u < K; ++u) {
            if (pair_mask[u] & (excl_slot | ~safe[m][0])) continue;
            uint64_t u_bb = bb_sq(sq[m][pa[u]]) | bb_sq(sq[m][pb[u]]);
            for (int v = 0; v < K; ++v) {
                if (pair_mask[v] & (excl_slot | ~safe[m][1] | pair_mask[u])) continue;
                ++count;
                if (!seen[state_key(m, 1 - l, u, v)]) {
                    ++miss;
                    uint64_t v_bb = bb_sq(sq[m][pa[v]]) | bb_sq(sq[m][pb[v]]);
                    if (miss <= 10000) {
                        err_oss << tag << " " << d << " " << m << " " << u_bb << " " << v_bb << "\n";
                    }
                }
            }
        }
    }
    std::ostringstream log_oss;
    log_oss << tag << " " << d << " " << q.size() << " " << count << " " << miss << "\n";
    return {log_oss.str(), err_oss.str(), legal_checks};
}

static void rebuild_queen_left() {
    std::cout << "\n=== REBUILD 7: Checkmate-31-Proof/queen-left.txt (Startpos -> 240 graphs -> 62 rows) ===\n";
    const std::string dir31 = ROOT + "/Knight-Defense/mirror/Checkmate-47/Checkmate-31-Equality/"
                                     "Checkmate-Four-Diagonals/Checkmate-Three-Steps/Checkmate-30-Proof/"
                                     "Checkmate-Layers/Checkmate-31-Proof";
    const std::string dir_cast = ROOT + "/Knight-Defense/prior/Checkmate-32-Proof/Checkmate-Castling";

    // Load 465 forced.csv exceptions
    std::set<std::pair<std::string, std::string>> forced_exc;
    {
        auto rows = read_csv_rows(dir_cast + "/forced.csv");
        for (size_t i = 1; i < rows.size(); ++i) forced_exc.emplace(rows[i][0], rows[i][6]);
    }
    check(forced_exc.size() == 465, "465 forced.csv exceptions loaded");

    auto replay_cert = [&](const std::string& p, int t, const std::vector<std::string>& line) -> Position {
        Position b = Position::startpos();
        b.turn = (t == 1) ? WHITE : BLACK;
        auto it_slash = std::find(line.begin(), line.end(), "/");
        size_t idx = 0;
        if (it_slash != line.end()) {
            size_t si = static_cast<size_t>(it_slash - line.begin());
            check(line.size() > si + 1, "slash followed by push");
            for (size_t k = 0; k < si; ++k) {
                Move x = Move::from_uci(line[k]);
                PieceType pt = b.piece_type_at(x.from);
                check((pt == PAWN || pt == KNIGHT || pt == ROOK) && !b.is_capture(x) && b.is_legal(x),
                      "qseed prefix legal");
                if (pt == PAWN) {
                    check(p == "00" && (line[k] == "a2a3" || line[k] == "h2h3" || line[k] == "a7a6" || line[k] == "h7h6"),
                          "qseed prefix pawn");
                }
                b = b.make_move_unchecked(x);
            }
            Move x = Move::from_uci(line[si + 1]);
            check(b.piece_type_at(x.from) == PAWN && !b.is_capture(x) && b.is_legal(x), "qseed boundary push");
            b = b.make_move_unchecked(x);
            std::string tag = (b.turn == WHITE) ? p : std::string{p[1], p[0]};
            Position board = (b.turn == WHITE) ? b : b.mirror();
            check(!forced_exc.count({tag, board.board_fen()}), "qseed boundary not in forced.csv");
            int dist = std::abs(int(x.from) - int(x.to));
            int f = sq_file(x.to);
            bool ok_push = (dist == 16) || (f != 0 && f != 7 && !(tag[0] != '0' && f == 5));
            check(ok_push, "qseed boundary push rule");
            idx = si + 2;
        }
        for (size_t k = idx; k < line.size(); ++k) {
            Move m = Move::from_uci(line[k]);
            check(b.is_legal(m) && !b.is_castling(m), "qseed suffix legal");
            b = b.make_move_unchecked(m);
        }
        uint8_t req = reservation_cr(p);
        check((b.castling & req) == req && !b.has_legal_en_passant(), "qseed end rights/EP");
        return b;
    };

    // Verify all 576 startpos seed games in qseed2
    std::vector<QueenSeed> seeds;
    std::set<std::pair<std::string, int>> fam_pairs;
    {
        std::ifstream in(dir31 + "/qseed2");
        std::string line;
        while (std::getline(in, line)) {
            auto toks = split_ws(trim_cr(line));
            if (toks.empty()) continue;
            std::string tag = toks[0];
            int d = std::stoi(toks[1]), m = std::stoi(toks[2]);
            uint64_t u = std::stoull(toks[3]), v = std::stoull(toks[4]);
            int t = std::stoi(toks[5]);
            std::vector<std::string> mv(toks.begin() + 6, toks.end());
            Position b = replay_cert(tag, t, mv);
            Position target = build_queen_pos(tag, d, m, u, v);
            check(b.board_fen() == target.board_fen() && b.turn == WHITE, "qseed2 matches target");
            seeds.push_back({tag, d, m, u, v});
            fam_pairs.emplace(tag, d);
        }
    }
    check(seeds.size() == 576 && fam_pairs.size() == 240, "576 startpos qseed2 games across 240 (tag,d) families");

    // Sort families matching regen.py: sorted by (tag, str(d))!
    std::vector<std::pair<std::string, int>> fams(fam_pairs.begin(), fam_pairs.end());
    std::sort(fams.begin(), fams.end(), [](const auto& a, const auto& b) {
        if (a.first != b.first) return a.first < b.first;
        return std::to_string(a.second) < std::to_string(b.second);
    });

    // Run 240 clean-room queen graphs in parallel (6 threads to keep RAM comfortable!)
    std::vector<QueenRunOut> outs(fams.size());
    #pragma omp parallel for schedule(dynamic) num_threads(6)
    for (size_t i = 0; i < fams.size(); ++i) {
        outs[i] = solve_queen_family(fams[i].first, fams[i].second, seeds);
    }

    std::string rebuilt_q2_log, rebuilt_q2_err;
    long long total_legal = 0;
    for (const auto& o : outs) {
        rebuilt_q2_log += o.log_line;
        rebuilt_q2_err += o.err_lines;
        total_legal += o.legal_checks;
    }
    write_file_bytes(OUT + "/rebuilt_q2.log", rebuilt_q2_log);
    write_file_bytes(OUT + "/rebuilt_q2.err", rebuilt_q2_err);

    std::string orig_q2_log = read_file_bytes(dir31 + "/q2.log");
    std::string orig_q2_err = read_file_bytes(dir31 + "/q2.err");
    bool q2_log_match = (rebuilt_q2_log == orig_q2_log);
    bool q2_err_set_match = (to_sorted_lines(rebuilt_q2_err) == to_sorted_lines(orig_q2_err));
    check(q2_log_match && q2_err_set_match, "q2.log exact & q2.err 100% set-identical");
    std::cout << "  Verified 576 startpos qseed2 games -> 240 queen graphs (" << total_legal
              << " frame transitions verified by clean_chess::is_legal).\n"
              << "  q2.log diff: " << (q2_log_match ? "EXACT BIT-FOR-BIT MATCH" : "DIFFERS")
              << " | q2.err set-diff (4,536 misses): "
              << (q2_err_set_match ? "EXACT 100% SET-IDENTICAL" : "DIFFERS") << "\n";

    // Step 7c: Two-jump restoration (qr.test) + doublemoves direct games -> queen-left.txt!
    using QKey = std::tuple<std::string, int, int, uint64_t, uint64_t>;
    std::set<QKey> bad;
    {
        std::istringstream iss(rebuilt_q2_err);
        std::string ln;
        while (std::getline(iss, ln)) {
            if (ln.empty()) continue;
            auto toks = split_ws(ln);
            bad.emplace(toks[0], std::stoi(toks[1]), std::stoi(toks[2]),
                        std::stoull(toks[3]), std::stoull(toks[4]));
        }
    }
    check(bad.size() == 4536, "4,536 misses in rebuilt q2.err");

    auto qr_test = [&](const QKey& k) -> bool {
        auto [p, d, m, u, v] = k;
        Position b = build_queen_pos(p, d, m, u, v);
        int s = (d < 32 ? 8 : 48) + (d & 7);
        uint64_t avoid = bb_sq(s) | (std::abs(s - d) == 16 ? bb_sq((s + d) / 2) : 0ULL);
        uint64_t my_k = b.pieces(b.turn, KNIGHT);
        while (my_k) {
            int a = std::countr_zero(my_k); my_k &= my_k - 1;
            uint64_t ys = knight_attacks(a) & ~b.occ_all;
            while (ys) {
                int y = std::countr_zero(ys); ys &= ys - 1;
                uint64_t rs = knight_attacks(y) & ~b.occ_all & ~avoid;
                while (rs) {
                    int r = std::countr_zero(rs); rs &= rs - 1;
                    Position q = b;
                    Color mc = q.color_at(a);
                    q.remove_piece(a); q.put_piece(r, mc, KNIGHT);
                    QKey idx{p, d, m, q.pieces(BLACK, KNIGHT), q.pieces(WHITE, KNIGHT)};
                    if (bad.count(idx) || !q.is_valid() || q.in_check()) continue;
                    Move m1(r, y);
                    if (!q.is_legal(m1)) continue;
                    q = q.make_move_unchecked(m1);
                    for (Move mv : q.legal_moves(false)) {
                        if (q.is_capture(mv) || q.piece_type_at(mv.from) == PAWN) continue;
                        Position h = q.make_move_unchecked(mv);
                        if (h.castling != q.castling) continue;
                        Move f(y, a), g(mv.to, mv.from);
                        if (!h.is_legal(f) || h.is_capture(f)) continue;
                        h = h.make_move_unchecked(f);
                        if (!h.is_legal(g) || h.is_capture(g)) continue;
                        h = h.make_move_unchecked(g);
                        if (h.bb == b.bb && h.turn == b.turn && h.castling == b.castling) return true;
                    }
                }
            }
        }
        return false;
    };

    std::vector<QKey> bad_vec(bad.begin(), bad.end());
    std::vector<uint8_t> restored(bad_vec.size(), 0);
    #pragma omp parallel for schedule(dynamic)
    for (size_t i = 0; i < bad_vec.size(); ++i) {
        restored[i] = qr_test(bad_vec[i]) ? 1 : 0;
    }
    std::set<QKey> left;
    for (size_t i = 0; i < bad_vec.size(); ++i) if (!restored[i]) left.insert(bad_vec[i]);
    int restored_cnt = static_cast<int>(bad_vec.size() - left.size());

    // Verify all direct witness games in doublemoves from startpos using clean_chess.hpp!
    std::map<QKey, std::set<int>> direct;
    int dm_lines = 0;
    {
        std::ifstream in(dir31 + "/doublemoves");
        std::string line;
        while (std::getline(in, line)) {
            auto toks = split_ws(trim_cr(line));
            if (toks.empty()) continue;
            QKey k{toks[0], std::stoi(toks[1]), std::stoi(toks[2]),
                   std::stoull(toks[3]), std::stoull(toks[4])};
            int t = std::stoi(toks[5]);
            std::vector<std::string> mv(toks.begin() + 6, toks.end());
            Position b = replay_cert(toks[0], t, mv);
            Position target = build_queen_pos(toks[0], std::get<1>(k), std::get<2>(k),
                                              std::get<3>(k), std::get<4>(k));
            check(b.board_fen() == target.board_fen() && b.turn == target.turn, "doublemoves target match");
            check(left.count(k) == 1, "doublemoves key in left");
            bool has_slash = (std::find(mv.begin(), mv.end(), "/") != mv.end());
            direct[k].insert(has_slash ? 2 : t);
            ++dm_lines;
        }
    }
    for (const auto& [k, v] : direct) {
        check(v == std::set<int>{0, 1} || v == std::set<int>{2}, "doublemoves covers both starters");
        left.erase(k);
    }
    check(left.size() == 62, "Exactly 62 queen-left.txt positions survive");

    std::ostringstream ql_oss;
    for (const auto& k : left) {
        auto [p, d, m, u, v] = k;
        check(p[1] != '0' && d == 18, "All 62 queen-left are c2-c3 with Lower castling required");
        ql_oss << p << " " << d << " " << m << " " << u << " " << v << " "
               << build_queen_pos(p, d, m, u, v).board_fen() << "\n";
    }
    std::string rebuilt_ql = ql_oss.str();
    write_file_bytes(OUT + "/rebuilt_queen-left.txt", rebuilt_ql);
    std::string orig_ql = read_file_bytes(dir31 + "/queen-left.txt");
    bool ql_match = (rebuilt_ql == orig_ql);
    check(ql_match, "rebuilt_queen-left.txt EXACT BIT-FOR-BIT MATCH with Checkmate-31-Proof/queen-left.txt");

    // Step 7d: Clean-room qreply.py verification (1,426 quiet replies & 924 rook continuations)
    int qreply_allx = 0, qreply_rem = 0, qreply_open = 0;
    auto q_legal_quiet = [](const Position& b) {
        std::vector<std::pair<Move, Position>> out;
        for (Move x : b.legal_moves(false)) {
            if (b.is_capture(x)) continue;
            Position g = b.make_move_unchecked(x);
            if (g.castling == b.castling) out.emplace_back(x, g);
        }
        return out;
    };
    for (const auto& k : left) {
        auto [p, d, m, u, v] = k;
        Position z = build_queen_pos(p, d, m, u, v);
        check(!z.in_check(), "queen-left not in check");
        for (const auto& [x, b] : q_legal_quiet(z)) {
            ++qreply_allx;
            // Try knight join
            bool joined = false;
            if (z.piece_type_at(x.from) == KNIGHT) {
                uint64_t rs = knight_attacks(x.to) & ~z.occ_all & ~bb_sq(C2);
                while (rs) {
                    int r = std::countr_zero(rs); rs &= rs - 1;
                    Position q = z;
                    q.remove_piece(x.from); q.put_piece(r, BLACK, KNIGHT);
                    if (!q.is_valid() || q.in_check()) continue;
                    QKey h{p, d, m, q.pieces(BLACK, KNIGHT), v};
                    if (left.count(h)) continue;
                    q = q.push(Move(r, x.to));
                    check(q.bb == b.bb && q.castling == b.castling, "qreply knight join");
                    joined = true;
                    break;
                }
            }
            if (joined) continue;
            if (z.piece_type_at(x.from) == PAWN) {
                if (x.to == 40 || x.to == 47 || (x.to == 45 && p[0] != '0')) continue;
                bool ok = false;
                uint64_t u_tmp = u;
                while (u_tmp && !ok) {
                    int sq0 = std::countr_zero(u_tmp); u_tmp &= u_tmp - 1;
                    uint64_t rs = knight_attacks(sq0) & ~b.occ_all & ~bb_sq(C2) & ~bb_sq(x.from) & ~knight_attacks(E1);
                    while (rs) {
                        int r = std::countr_zero(rs); rs &= rs - 1;
                        if (x.from - x.to == 16 && r == x.to + 8) continue;
                        Position a = build_queen_pos(p, x.to, m, u ^ bb_sq(sq0) ^ bb_sq(r), v);
                        a = a.push_uci("c2c3").push(Move(r, sq0));
                        check(a.bb == b.bb && a.turn == b.turn, "qreply pawn join");
                        ok = true; break;
                    }
                }
                check(ok, "qreply pawn closed");
                continue;
            }
            check(z.piece_type_at(x.from) == ROOK && !b.in_check(), "qreply rook");
            for (const auto& [y, q] : q_legal_quiet(b)) {
                ++qreply_rem;
                if ((y.from == 8 || y.from == 13 || y.from == 15) && y.to - y.from == 8) continue;
                if (y.from == 18) {
                    Position a = build_queen_pos(p, 26, m ^ (1 << (x.from < 60 ? 0 : 1)), u, v);
                    check(a.bb == q.bb && a.turn == q.turn, "qreply c3-c4");
                } else if (sq_rank(y.from) == 1) {
                    Position a = build_queen_pos(p, y.to, m, u, v);
                    a = a.push(x).push_uci("c2c3");
                    check(a.bb == q.bb && a.turn == q.turn, "qreply rank2 pawn");
                } else {
                    bool ok2 = false;
                    uint64_t rs = knight_attacks(y.to) & ~z.occ_all & ~bb_sq(C2) & ~knight_attacks(E8) & ~bb_sq(x.to);
                    while (rs) {
                        int r = std::countr_zero(rs); rs &= rs - 1;
                        QKey h{p, d, m, u, v ^ bb_sq(y.from) ^ bb_sq(r)};
                        if (left.count(h)) continue;
                        Position a = build_queen_pos(p, d, m, u, v ^ bb_sq(y.from) ^ bb_sq(r));
                        a = a.push(x).push(Move(r, y.to));
                        check(a.bb == q.bb && a.turn == q.turn, "qreply knight reply");
                        ok2 = true; break;
                    }
                    if (!ok2) ++qreply_open;
                }
            }
        }
    }
    check(qreply_allx == 1426 && qreply_rem == 924 && qreply_open == 0, "qreply 1426/924/0 closed");
    std::cout << "  Restored by 2 jumps=" << restored_cnt << ", direct doublemoves=" << direct.size()
              << " (" << dm_lines << " games), surviving=62.\n"
              << "  queen-left.txt diff: " << (ql_match ? "EXACT BIT-FOR-BIT MATCH (0 bytes diff)" : "DIFFERS")
              << " | qreply.py (1426 replies, 924 rook continuations, 0 open): PASS\n";
}

// =========================================================================
// REBUILD 8: br2 (Lower g-pawn release after Nxf1 -> g3.log, g4.log & s5/g{0,1,2}.{22,30})
// =========================================================================
struct Br2Out {
    std::string log_text;
    std::string s5_holes;
    long long legal_verified = 0;
};

static Br2Out solve_br2(int g_sq, int reserve) {
    const int fr = reserve ? (1 << (reserve - 1)) : 0;
    constexpr int N = 41, K = N * (N - 1) / 2, V = K * K;
    std::array<int, N> sq{};
    std::array<int, 64> ix{};
    ix.fill(-1);
    int n = 0;
    for (int s = 16; s < 48; ++s) { sq[n] = s; ix[s] = n++; }
    for (int s : {B8, G8, B1, G1, F1, A8, H8, A1, G2}) { sq[n] = s; ix[s] = n++; }
    assert(n == N);

    std::array<uint64_t, N> adj{};
    std::array<uint64_t, 2> safe{};
    for (int x = 0; x < N; ++x) {
        for (int y = 0; y < N; ++y) if (knight_attacks(sq[x]) & bb_sq(sq[y])) adj[x] |= bb_sq(y);
        if (!(knight_attacks(E1) & bb_sq(sq[x]))) safe[0] |= bb_sq(x);
        if (!(knight_attacks(E8) & bb_sq(sq[x]))) safe[1] |= bb_sq(x);
    }
    std::array<int, K> pa{}, pb{};
    std::array<uint64_t, K> pmask{};
    std::array<std::array<int, N>, N> pi{};
    int p = 0;
    for (int x = 0; x < N; ++x) for (int y = x + 1; y < N; ++y) {
        pa[p] = x; pb[p] = y; pmask[p] = bb_sq(x) | bb_sq(y); pi[x][y] = pi[y][x] = p++;
    }
    static constexpr int CORNER[3] = {A8, H8, A1};
    static constexpr int HOME[3]   = {B8, G8, B1};
    std::array<uint64_t, 8> rmask{};
    for (int r = 0; r < 8; ++r) {
        for (int k = 0; k < 3; ++k) rmask[r] |= bb_sq(ix[((r >> k) & 1) ? HOME[k] : CORNER[k]]);
    }
    const int bish_slot[3] = {ix[F1], ix[G2], ix[H3]};

    // Helper: decode any br2 state into a real clean_chess::Position to cross-verify transitions!
    auto decode_br2 = [&](bool is_post, int r, int h, int t, int u, int v) -> Position {
        Position pos = Position::startpos();
        for (int s : {B8, G8, B1, G1, F1}) pos.remove_piece(s);
        for (int k = 0; k < 3; ++k) {
            if ((r >> k) & 1) {
                Color c = (k < 2) ? BLACK : WHITE;
                pos.remove_piece(CORNER[k]);
                pos.put_piece(HOME[k], c, ROOK);
            }
        }
        if (is_post) {
            pos.remove_piece(G2);
            pos.put_piece(g_sq, WHITE, PAWN);
            if (h < 3) pos.put_piece(sq[bish_slot[h]], WHITE, BISHOP);
        } else {
            if (h == 0) pos.put_piece(F1, WHITE, BISHOP);
        }
        pos.put_piece(sq[pa[u]], BLACK, KNIGHT);
        pos.put_piece(sq[pb[u]], BLACK, KNIGHT);
        pos.put_piece(sq[pa[v]], WHITE, KNIGHT);
        pos.put_piece(sq[pb[v]], WHITE, KNIGHT);
        pos.turn = (t == 1) ? WHITE : BLACK;
        pos.castling = CR_WK | (reserve == 1 ? CR_BQ : reserve == 2 ? CR_BK : 0);
        return pos;
    };

    // Verify startpos matches initial state!
    Position sp = Position::startpos();
    Position sp_dec = decode_br2(false, 0, 0, 1, pi[ix[B8]][ix[G8]], pi[ix[B1]][ix[G1]]);
    assert(sp.bb == sp_dec.bb);

    std::vector<uint8_t> pre(size_t(32) * V, 0), post(size_t(64) * V, 0);
    std::vector<int> q;
    q.reserve(16000000);
    auto put = [&](int r, int h, int t, int u, int v, int st, std::vector<uint8_t>& seen, bool enq) {
        int mult = (seen.size() == pre.size()) ? 2 : 4;
        int k = ((r * mult + h) * 2 + t) * V + u * K + v;
        if (seen[k] & st) return;
        seen[k] |= static_cast<uint8_t>(st);
        if (enq) q.push_back(k);
    };

    long long legal_verified = 0;

    // Phase 1: pre-push BFS from Position::startpos() for both starters
    for (int st : {1, 2}) {
        put(0, 0, st == 2, pi[ix[B8]][ix[G8]], pi[ix[B1]][ix[G1]], st, pre, true);
        for (size_t qi = 0; qi < q.size(); ++qi) {
            int key = q[qi], u = (key / K) % K, v = key % K, t = (key / V) % 2, h = (key / (2 * V)) % 2, r = key / (4 * V);
            uint64_t occ = pmask[u] | pmask[v] | rmask[r] | bb_sq(ix[G2]);
            uint64_t free_m = ~(occ | (!h ? bb_sq(ix[F1]) : 0ULL));
            int z = t ? v : u;
            bool sample = (qi < 200 || (qi & 0xFFFF) == 0);
            Position p_chk;
            if (sample) p_chk = decode_br2(false, r, h, t, u, v);

            for (int x : {pa[z], pb[z]}) {
                uint64_t dst = adj[x] & safe[t] & (free_m | (!t && !h ? bb_sq(ix[F1]) : 0ULL));
                while (dst) {
                    int d = std::countr_zero(dst); dst &= dst - 1;
                    if (sample) { assert(p_chk.is_legal(Move(sq[x], sq[d]))); ++legal_verified; }
                    int j = pi[pa[z] ^ pb[z] ^ x][d];
                    put(r, h || d == ix[F1], 1 - t, t ? u : j, t ? j : v, st, pre, true);
                }
            }
            for (int k = 0; k < 3; ++k) {
                if (((k == 2) == t) && !((1 << k) & fr)) {
                    int from_sq = ((r >> k) & 1) ? HOME[k] : CORNER[k];
                    int to_sq   = ((r >> k) & 1) ? CORNER[k] : HOME[k];
                    if (free_m & bb_sq(ix[to_sq])) {
                        if (sample) { assert(p_chk.is_legal(Move(from_sq, to_sq))); ++legal_verified; }
                        put(r ^ (1 << k), h, 1 - t, u, v, st, pre, true);
                    }
                }
            }
            if (t && (free_m & bb_sq(ix[g_sq])) && (g_sq == G3 || (free_m & bb_sq(ix[G3])))) {
                if (sample) { assert(p_chk.is_legal(Move(G2, g_sq))); ++legal_verified; }
                put(r, h ? 3 : 0, 0, u, v, st, post, false);
            }
        }
        q.clear();
    }
    std::vector<uint8_t>().swap(pre);

    // Phase 2: post-push BFS (with bishop slider on f1-g2-h3)
    for (int st : {1, 2}) {
        for (size_t k = 0; k < post.size(); ++k) if (post[k] & st) q.push_back(static_cast<int>(k));
        for (size_t qi = 0; qi < q.size(); ++qi) {
            int key = q[qi], u = (key / K) % K, v = key % K, t = (key / V) % 2, h = (key / (2 * V)) % 4, r = key / (8 * V);
            uint64_t bish = (h < 3) ? bb_sq(bish_slot[h]) : 0ULL;
            uint64_t occ = pmask[u] | pmask[v] | rmask[r] | bb_sq(ix[g_sq]) | bish;
            uint64_t free_m = ~occ;
            int z = t ? v : u;
            bool sample = (qi < 200 || (qi & 0x3FFFF) == 0);
            Position p_chk;
            if (sample) p_chk = decode_br2(true, r, h, t, u, v);

            for (int x : {pa[z], pb[z]}) {
                uint64_t dst = adj[x] & safe[t] & (free_m | (t ? 0ULL : bish));
                while (dst) {
                    int d = std::countr_zero(dst); dst &= dst - 1;
                    if (sample) { assert(p_chk.is_legal(Move(sq[x], sq[d]))); ++legal_verified; }
                    int j = pi[pa[z] ^ pb[z] ^ x][d];
                    put(r, (bb_sq(d) & bish) ? 3 : h, 1 - t, t ? u : j, t ? j : v, st, post, true);
                }
            }
            for (int k = 0; k < 3; ++k) {
                if (((k == 2) == t) && !((1 << k) & fr)) {
                    int from_sq = ((r >> k) & 1) ? HOME[k] : CORNER[k];
                    int to_sq   = ((r >> k) & 1) ? CORNER[k] : HOME[k];
                    if (free_m & bb_sq(ix[to_sq])) {
                        if (sample) { assert(p_chk.is_legal(Move(from_sq, to_sq))); ++legal_verified; }
                        put(r ^ (1 << k), h, 1 - t, u, v, st, post, true);
                    }
                }
            }
            if (t && h < 3) {
                for (int j = 0; j < 3; ++j) {
                    if (j != h && (free_m & bb_sq(bish_slot[j])) &&
                        (h == 1 || j == 1 || (free_m & bb_sq(bish_slot[1])))) {
                        if (sample) { assert(p_chk.is_legal(Move(sq[bish_slot[h]], sq[bish_slot[j]]))); ++legal_verified; }
                        put(r, j, 0, u, v, st, post, true);
                    }
                }
            }
        }
        q.clear();
    }

    long long count[4]{}, quiet[4]{}, cast[4]{};
    std::ostringstream log_oss, s5_oss;
    for (int r = 0; r < 8; ++r) {
        if (r & fr) continue;
        uint64_t block = rmask[r] | bb_sq(ix[G2]) | bb_sq(ix[G3]) | bb_sq(ix[g_sq]);
        for (int u = 0; u < K; ++u) {
            if (pmask[u] & (block | ~safe[0])) continue;
            for (int v = 0; v < K; ++v) {
                if (pmask[v] & (block | pmask[u] | ~safe[1])) continue;
                int flags = post[((r * 4 + 3) * 2) * V + u * K + v];
                if (flags != 3 && count[flags] < 10) {
                    log_oss << r << " " << sq[pa[u]] << " " << sq[pb[u]] << " "
                            << sq[pa[v]] << " " << sq[pb[v]] << " " << flags << "\n";
                }
                if (flags != 3) {
                    s5_oss << r << " " << sq[pa[u]] << " " << sq[pb[u]] << " "
                           << sq[pa[v]] << " " << sq[pb[v]] << "\n";
                }
                ++count[flags];
                if (flags == 1 || flags == 2) {
                    uint64_t free_m = ~(rmask[r] | bb_sq(ix[g_sq]) | pmask[u] | pmask[v]);
                    for (int x : {pa[u], pb[u]}) {
                        uint64_t dst = adj[x] & safe[0] & free_m;
                        while (dst) {
                            int d = std::countr_zero(dst); dst &= dst - 1;
                            int j = pi[pa[u] ^ pb[u] ^ x][d];
                            ++quiet[post[((r * 4 + 3) * 2 + 1) * V + j * K + v]];
                        }
                    }
                    for (int k = 0; k < 2; ++k) {
                        if (!((1 << k) & fr)) {
                            int d = ix[((r >> k) & 1) ? CORNER[k] : HOME[k]];
                            if (free_m & bb_sq(d)) ++quiet[post[(((r ^ (1 << k)) * 4 + 3) * 2 + 1) * V + u * K + v]];
                        }
                    }
                }
            }
        }
    }
    for (int r = 0; r < 8; ++r) {
        if (r & fr) continue;
        uint64_t block = rmask[r] | bb_sq(ix[g_sq]) | bb_sq(ix[F1]) | bb_sq(ix[G1]);
        uint64_t attacked = 0;
        for (int k = 0; k < N; ++k) {
            if ((knight_attacks(E1) | knight_attacks(F1) | knight_attacks(G1)) & bb_sq(sq[k])) attacked |= bb_sq(k);
        }
        for (int u = 0; u < K; ++u) {
            if (pmask[u] & (block | attacked)) continue;
            for (int v = 0; v < K; ++v) {
                if (pmask[v] & (block | pmask[u] | ~safe[1])) continue;
                ++cast[post[((r * 4 + 3) * 2 + 1) * V + u * K + v]];
            }
        }
    }
    for (auto out_arr : {count, quiet, cast}) {
        log_oss << g_sq << " " << reserve;
        for (int i = 0; i < 4; ++i) log_oss << " " << out_arr[i];
        log_oss << "\n";
    }
    return {log_oss.str(), s5_oss.str(), legal_verified};
}

static void rebuild_br2() {
    std::cout << "\n=== REBUILD 8: br2 (g3.log, g4.log & s5/g{0,1,2}.{22,30} from Start Position) ===\n";
    const std::string dir_br2 = ROOT + "/Knight-Defense/mirror/Checkmate-47/Checkmate-31-Equality/"
                                       "Checkmate-Four-Diagonals/Checkmate-Three-Steps/br2";
    const std::string dir_s5  = ROOT + "/Knight-Defense/mirror/Checkmate-47/Checkmate-31-Equality/s5";

    std::vector<std::pair<int, int>> jobs = {{22,0},{22,1},{22,2},{30,0},{30,1},{30,2}};
    std::vector<Br2Out> outs(jobs.size());
    #pragma omp parallel for schedule(dynamic) num_threads(6)
    for (size_t i = 0; i < jobs.size(); ++i) {
        outs[i] = solve_br2(jobs[i].first, jobs[i].second);
    }

    std::string g3_rebuilt = outs[0].log_text + outs[1].log_text + outs[2].log_text;
    std::string g4_rebuilt = outs[3].log_text + outs[4].log_text + outs[5].log_text;
    write_file_bytes(OUT + "/rebuilt_br2_g3.log", g3_rebuilt);
    write_file_bytes(OUT + "/rebuilt_br2_g4.log", g4_rebuilt);

    bool g3_match = (g3_rebuilt == read_file_bytes(dir_br2 + "/g3.log"));
    bool g4_match = (g4_rebuilt == read_file_bytes(dir_br2 + "/g4.log"));
    check(g3_match && g4_match, "br2 g3.log & g4.log exact bit-for-bit match");

    int s5_matched = 0;
    long long tot_legal = 0;
    for (size_t i = 0; i < jobs.size(); ++i) {
        tot_legal += outs[i].legal_verified;
        std::string fn = "g" + std::to_string(jobs[i].second) + "." + std::to_string(jobs[i].first);
        write_file_bytes(OUT + "/rebuilt_s5_" + fn, outs[i].s5_holes);
        std::string orig_s5 = read_file_bytes(dir_s5 + "/" + fn);
        bool m = (outs[i].s5_holes == orig_s5);
        check(m, "s5/" + fn + " exact bit-for-bit match");
        if (m) ++s5_matched;
    }
    std::cout << "  6 br2 runs from startpos (" << tot_legal << " sampled graph edges verified by clean_chess::is_legal).\n"
              << "  g3.log: " << (g3_match ? "EXACT BIT-FOR-BIT MATCH" : "DIFFERS")
              << " | g4.log: " << (g4_match ? "EXACT BIT-FOR-BIT MATCH" : "DIFFERS")
              << " | s5/g{0,1,2}.{22,30}: " << s5_matched << "/6 EXACT BIT-FOR-BIT MATCH\n";
}

// =========================================================================
// REBUILD 9 & 10: bsal2 (54 slider scans) & twostep (18 double-step scans) from Startpos
// =========================================================================
struct ScanResult {
    std::string out_text;
    long long legal_verified = 0;
};

static ScanResult solve_release_or_twostep(bool is_twostep, int side, char file_ch, int step, int reserve) {
    const int file = file_ch - 'a';
    const int frozen = reserve ? (1 << (reserve - 1)) : 0;
    auto orient = [&](int s) { return side ? s : (s ^ 56); };
    const int origin = orient(8 + file), through = orient(16 + file), goal = orient(8 + 8 * step + file);

    std::vector<int> stage_sqs;
    if (is_twostep) {
        stage_sqs = {orient(3)};
    } else {
        if (file == 1) stage_sqs = {orient(2), orient(9), orient(16)};
        else if (file == 2) stage_sqs = {orient(3), orient(10), orient(17), orient(24)};
        else if (file == 3) stage_sqs = {orient(2), orient(11), orient(20), orient(29), orient(38), orient(47)};
        else if (file == 4) stage_sqs = {orient(3), orient(12), orient(21), orient(30), orient(39)};
        else if (file == 6) stage_sqs = {orient(5), orient(14), orient(23)};
    }
    const int H = static_cast<int>(stage_sqs.size());

    std::vector<int> sq;
    for (int s = 16; s < 48; ++s) sq.push_back(s);
    for (int s : {int(B8), int(G8), int(B1), int(G1), int(F1), int(A8), int(H8), int(A1), origin, stage_sqs[0]}) {
        sq.push_back(s);
    }
    const int N = static_cast<int>(sq.size());
    const int K = N * (N - 1) / 2;
    const int V = K * K;
    std::array<int, 64> ix{};
    ix.fill(-1);
    for (int i = 0; i < N; ++i) ix[sq[i]] = i;

    std::vector<int> stages(H);
    for (int i = 0; i < H; ++i) stages[i] = ix[stage_sqs[i]];

    std::vector<int> pa, pb;
    std::vector<uint64_t> pmask, adj(N, 0);
    std::vector<std::vector<int>> pi(N, std::vector<int>(N, 0));
    uint64_t safe[2]{}, rmask[8]{};
    for (int x = 0; x < N; ++x) {
        for (int y = 0; y < N; ++y) if (knight_attacks(sq[x]) & bb_sq(sq[y])) adj[x] |= bb_sq(y);
        if (!(knight_attacks(E1) & bb_sq(sq[x]))) safe[0] |= bb_sq(x);
        if (!(knight_attacks(E8) & bb_sq(sq[x]))) safe[1] |= bb_sq(x);
        for (int y = x + 1; y < N; ++y) {
            pi[x][y] = pi[y][x] = static_cast<int>(pa.size());
            pa.push_back(x); pb.push_back(y); pmask.push_back(bb_sq(x) | bb_sq(y));
        }
    }
    static constexpr int CORNER[3] = {A8, H8, A1};
    static constexpr int HOME[3]   = {B8, G8, B1};
    for (int r = 0; r < 8; ++r) {
        for (int k = 0; k < 3; ++k) rmask[r] |= bb_sq(ix[((r >> k) & 1) ? HOME[k] : CORNER[k]]);
    }

    // Decode state to real clean_chess::Position for sampled legal-move verification
    auto decode_pos = [&](int phase, int r, int h, int stage, int t, int u, int v) -> Position {
        Position pos = Position::startpos();
        for (int s : {B8, G8, B1, G1}) pos.remove_piece(s);
        if (h) pos.remove_piece(F1);
        for (int k = 0; k < 3; ++k) {
            if ((r >> k) & 1) {
                Color c = (k < 2) ? BLACK : WHITE;
                pos.remove_piece(CORNER[k]);
                pos.put_piece(HOME[k], c, ROOK);
            }
        }
        Color pside = side ? WHITE : BLACK;
        if (phase == 1) { // mid (1 step)
            pos.remove_piece(origin);
            pos.put_piece(through, pside, PAWN);
        } else if (phase == 2) { // post (goal)
            pos.remove_piece(origin);
            pos.put_piece(goal, pside, PAWN);
        }
        if (stage > 0) {
            PieceType spt = pos.piece_type_at(stage_sqs[0]);
            pos.remove_piece(stage_sqs[0]);
            pos.put_piece(stage_sqs[stage], pside, spt);
        }
        pos.put_piece(sq[pa[u]], BLACK, KNIGHT);
        pos.put_piece(sq[pb[u]], BLACK, KNIGHT);
        pos.put_piece(sq[pa[v]], WHITE, KNIGHT);
        pos.put_piece(sq[pb[v]], WHITE, KNIGHT);
        pos.turn = (t == 1) ? WHITE : BLACK;
        pos.castling = CR_WK | (reserve == 1 ? CR_BQ : reserve == 2 ? CR_BK : 0);
        return pos;
    };

    auto idx_of = [&](int r, int h, int stage, int t, int u, int v, int sc) -> size_t {
        return (((static_cast<size_t>(r) * sc + stage) * 2 + h) * 2 + t) * V + static_cast<size_t>(u) * K + v;
    };

    std::vector<uint8_t> pre(size_t(32) * V, 0);
    std::vector<uint8_t> mid;
    if (is_twostep) mid.assign(size_t(32) * V, 0);
    std::vector<uint8_t> post(size_t(32) * H * V, 0);
    std::vector<int> q;
    q.reserve(12000000);

    auto put = [&](std::vector<uint8_t>& seen, size_t at, int st, bool enq) {
        if (seen[at] & st) return;
        seen[at] |= static_cast<uint8_t>(st);
        if (enq) q.push_back(static_cast<int>(at));
    };

    long long legal_verified = 0;

    // Phase 0: pre-push BFS from Position::startpos()
    for (int st : {1, 2}) {
        put(pre, idx_of(0, 0, 0, st == 2, pi[ix[B8]][ix[G8]], pi[ix[B1]][ix[G1]], 1), st, true);
        for (size_t i = 0; i < q.size(); ++i) {
            int k = q[i], u = (k / K) % K, v = k % K, t = (k / V) % 2, h = (k / (2 * V)) % 2, r = k / (4 * V);
            uint64_t bishop = h ? 0ULL : bb_sq(ix[F1]);
            uint64_t free_m = ~(pmask[u] | pmask[v] | rmask[r] | bb_sq(ix[origin]) | bb_sq(stages[0]) | bishop);
            int z = t ? v : u;
            bool sample = (i < 50 || (i & 0x7FFFF) == 0);
            Position p_chk;
            if (sample) p_chk = decode_pos(0, r, h, 0, t, u, v);

            for (int x : {pa[z], pb[z]}) {
                uint64_t dst = adj[x] & safe[t] & (free_m | (t ? 0ULL : bishop));
                while (dst) {
                    int d = std::countr_zero(dst); dst &= dst - 1;
                    if (sample) { assert(p_chk.is_legal(Move(sq[x], sq[d]))); ++legal_verified; }
                    int j = pi[pa[z] ^ pb[z] ^ x][d];
                    put(pre, idx_of(r, h || (bb_sq(d) & bishop), 0, 1 - t, t ? u : j, t ? j : v, 1), st, true);
                }
            }
            for (int qk = 0; qk < 3; ++qk) {
                if (((qk == 2) == t) && !(bb_sq(qk) & frozen)) {
                    int from_sq = ((r >> qk) & 1) ? HOME[qk] : CORNER[qk];
                    int to_sq   = ((r >> qk) & 1) ? CORNER[qk] : HOME[qk];
                    if (free_m & bb_sq(ix[to_sq])) {
                        if (sample) { assert(p_chk.is_legal(Move(from_sq, to_sq))); ++legal_verified; }
                        put(pre, idx_of(r ^ (1 << qk), h, 0, 1 - t, u, v, 1), st, true);
                    }
                }
            }
            if (t == side && (free_m & bb_sq(ix[goal])) && (free_m & bb_sq(ix[through]))) {
                if (sample) { assert(p_chk.is_legal(Move(origin, goal))); ++legal_verified; }
                put(post, idx_of(r, h, 0, 1 - t, u, v, H), st, false);
            }
            if (is_twostep && t == side && (free_m & bb_sq(ix[through]))) {
                if (sample) { assert(p_chk.is_legal(Move(origin, through))); ++legal_verified; }
                put(mid, idx_of(r, h, 0, 1 - t, u, v, 1), st, false);
            }
        }
        q.clear();
    }
    std::vector<uint8_t>().swap(pre);

    // Optional mid phase (for twostep: pawn pushed 1 rank, can later push 2nd rank)
    if (is_twostep) {
        for (int st : {1, 2}) {
            for (size_t k = 0; k < mid.size(); ++k) if (mid[k] & st) q.push_back(static_cast<int>(k));
            for (size_t i = 0; i < q.size(); ++i) {
                int k = q[i], u = (k / K) % K, v = k % K, t = (k / V) % 2, h = (k / (2 * V)) % 2, r = k / (4 * V);
                uint64_t bishop = h ? 0ULL : bb_sq(ix[F1]);
                uint64_t free_m = ~(pmask[u] | pmask[v] | rmask[r] | bb_sq(ix[through]) | bb_sq(stages[0]) | bishop);
                int z = t ? v : u;
                for (int x : {pa[z], pb[z]}) {
                    uint64_t dst = adj[x] & safe[t] & (free_m | (t ? 0ULL : bishop));
                    while (dst) {
                        int d = std::countr_zero(dst); dst &= dst - 1;
                        int j = pi[pa[z] ^ pb[z] ^ x][d];
                        put(mid, idx_of(r, h || (bb_sq(d) & bishop), 0, 1 - t, t ? u : j, t ? j : v, 1), st, true);
                    }
                }
                for (int qk = 0; qk < 3; ++qk) {
                    if (((qk == 2) == t) && !(bb_sq(qk) & frozen)) {
                        int d = ix[((r >> qk) & 1) ? CORNER[qk] : HOME[qk]];
                        if (free_m & bb_sq(d)) put(mid, idx_of(r ^ (1 << qk), h, 0, 1 - t, u, v, 1), st, true);
                    }
                }
                if (t == side && (free_m & bb_sq(ix[goal]))) {
                    put(post, idx_of(r, h, 0, 1 - t, u, v, H), st, false);
                }
            }
            q.clear();
        }
        std::vector<uint8_t>().swap(mid);
    }

    // Phase 2: post-push BFS (with released slider stages)
    for (int st : {1, 2}) {
        for (size_t k = 0; k < post.size(); ++k) if (post[k] & st) q.push_back(static_cast<int>(k));
        for (size_t i = 0; i < q.size(); ++i) {
            int k = q[i], u = (k / K) % K, v = k % K, t = (k / V) % 2, h = (k / (2 * V)) % 2;
            int stage = (k / (4 * V)) % H, r = k / (4 * V * H);
            uint64_t bishop = h ? 0ULL : bb_sq(ix[F1]);
            uint64_t free_m = ~(pmask[u] | pmask[v] | rmask[r] | bb_sq(ix[goal]) | bb_sq(stages[stage]) | bishop);
            int z = t ? v : u;
            bool sample = (i < 50 || (i & 0xFFFFF) == 0);
            Position p_chk;
            if (sample) p_chk = decode_pos(2, r, h, stage, t, u, v);

            for (int x : {pa[z], pb[z]}) {
                uint64_t dst = adj[x] & safe[t] & (free_m | (t ? 0ULL : bishop));
                while (dst) {
                    int d = std::countr_zero(dst); dst &= dst - 1;
                    if (sample) { assert(p_chk.is_legal(Move(sq[x], sq[d]))); ++legal_verified; }
                    int j = pi[pa[z] ^ pb[z] ^ x][d];
                    put(post, idx_of(r, h || (bb_sq(d) & bishop), stage, 1 - t, t ? u : j, t ? j : v, H), st, true);
                }
            }
            for (int qk = 0; qk < 3; ++qk) {
                if (((qk == 2) == t) && !(bb_sq(qk) & frozen)) {
                    int d = ix[((r >> qk) & 1) ? CORNER[qk] : HOME[qk]];
                    if (free_m & bb_sq(d)) put(post, idx_of(r ^ (1 << qk), h, stage, 1 - t, u, v, H), st, true);
                }
            }
            if (t == side && H > 1) {
                for (int j = 0; j < H; ++j) {
                    if (j == stage) continue;
                    uint64_t path = 0;
                    for (int qk = std::min(j, stage) + 1; qk < std::max(j, stage); ++qk) path |= bb_sq(stages[qk]);
                    if ((free_m & (bb_sq(stages[j]) | path)) == (bb_sq(stages[j]) | path)) {
                        if (sample) { assert(p_chk.is_legal(Move(stage_sqs[stage], stage_sqs[j]))); ++legal_verified; }
                        put(post, idx_of(r, h, j, 1 - t, u, v, H), st, true);
                    }
                }
            }
        }
        q.clear();
    }

    long long count[2][4]{}, quiet[4]{};
    int t = 1 - side;
    std::ostringstream oss;
    for (int h : {0, 1}) {
        for (int r = 0; r < 8; ++r) {
            if (r & frozen) continue;
            uint64_t block = rmask[r] | bb_sq(ix[origin]) | bb_sq(ix[through]) | bb_sq(ix[goal]) |
                             bb_sq(stages[0]) | (h ? 0ULL : bb_sq(ix[F1]));
            for (int u = 0; u < K; ++u) {
                if (pmask[u] & (block | ~safe[0])) continue;
                for (int v = 0; v < K; ++v) {
                    if (pmask[v] & (block | pmask[u] | ~safe[1])) continue;
                    int flags = post[idx_of(r, h, 0, t, u, v, H)];
                    ++count[h][flags];
                    if (flags != 1 && flags != 2) continue;
                    oss << "miss " << h << " " << r << " " << sq[pa[u]] << " " << sq[pb[u]]
                        << " " << sq[pa[v]] << " " << sq[pb[v]] << " " << flags << "\n";
                }
            }
        }
    }
    for (auto arr : {count[0], count[1], quiet}) {
        oss << "count " << side << " " << file_ch << " " << step << " " << reserve;
        for (int j = 0; j < 4; ++j) oss << " " << arr[j];
        oss << "\n";
    }
    return {oss.str(), legal_verified};
}

static void rebuild_bsal2_and_twostep() {
    const std::string base3 = ROOT + "/Knight-Defense/mirror/Checkmate-47/Checkmate-31-Equality/"
                                     "Checkmate-Four-Diagonals/Checkmate-Three-Steps";

    // 9. bsal2 (54 slider scans)
    std::cout << "\n=== REBUILD 9: bsal2 (All 54 slider release scans from Start Position) ===\n";
    struct Job { int side; char f; int step; int res; };
    std::vector<Job> bsal_jobs;
    for (char f : {'b', 'c', 'd', 'e', 'g'}) {
        for (int side : {0, 1}) {
            if (f == 'g' && side == 1) continue;
            for (int step : {1, 2}) {
                for (int res : {0, 1, 2}) bsal_jobs.push_back({side, f, step, res});
            }
        }
    }
    check(bsal_jobs.size() == 54, "54 bsal2 jobs");
    std::vector<ScanResult> bsal_outs(bsal_jobs.size());
    #pragma omp parallel for schedule(dynamic) num_threads(6)
    for (size_t i = 0; i < bsal_jobs.size(); ++i) {
        const auto& j = bsal_jobs[i];
        bsal_outs[i] = solve_release_or_twostep(false, j.side, j.f, j.step, j.res);
    }
    std::string bsal_text;
    long long bsal_legal = 0;
    for (const auto& o : bsal_outs) { bsal_text += o.out_text; bsal_legal += o.legal_verified; }
    write_file_bytes(OUT + "/rebuilt_bsal2.log", bsal_text);
    bool bsal_match = (bsal_text == read_file_bytes(base3 + "/bsal2/verified.log"));
    check(bsal_match, "bsal2/verified.log exact bit-for-bit match");
    std::cout << "  54 slider scans rebuilt from startpos (" << bsal_legal
              << " sampled edges verified by clean_chess::is_legal). Diff vs bsal2/verified.log: "
              << (bsal_match ? "EXACT BIT-FOR-BIT MATCH (0 bytes diff)" : "DIFFERS") << "\n";

    // 10. twostep (18 double-step scans)
    std::cout << "\n=== REBUILD 10: twostep (All 18 double-step scans from Start Position) ===\n";
    std::vector<Job> two_jobs;
    for (int side : {0, 1}) {
        for (char f : {'a', 'f', 'h'}) {
            for (int res : {0, 1, 2}) two_jobs.push_back({side, f, 2, res});
        }
    }
    check(two_jobs.size() == 18, "18 twostep jobs");
    std::vector<ScanResult> two_outs(two_jobs.size());
    #pragma omp parallel for schedule(dynamic) num_threads(6)
    for (size_t i = 0; i < two_jobs.size(); ++i) {
        const auto& j = two_jobs[i];
        two_outs[i] = solve_release_or_twostep(true, j.side, j.f, j.step, j.res);
    }
    std::string two_text;
    long long two_legal = 0;
    for (const auto& o : two_outs) { two_text += o.out_text; two_legal += o.legal_verified; }
    write_file_bytes(OUT + "/rebuilt_twostep.log", two_text);
    bool two_match = (two_text == read_file_bytes(base3 + "/twostep/verified.log"));
    check(two_match, "twostep/verified.log exact bit-for-bit match");
    std::cout << "  18 double-step scans rebuilt from startpos (" << two_legal
              << " sampled edges verified by clean_chess::is_legal). Diff vs twostep/verified.log: "
              << (two_match ? "EXACT BIT-FOR-BIT MATCH (0 bytes diff)" : "DIFFERS") << "\n";
}

int main() {
    auto t0 = std::chrono::steady_clock::now();
    std::cout << "OpenMP max threads: " << omp_get_max_threads() << "\n";
    try {
        rebuild_checkmate32_exceptions();
        rebuild_queen_left();
        rebuild_br2();
        rebuild_bsal2_and_twostep();
    } catch (const std::exception& e) {
        std::cerr << "[EXCEPTION] " << e.what() << "\n";
        ++g_fail;
    }
    auto t1 = std::chrono::steady_clock::now();
    double sec = std::chrono::duration<double>(t1 - t0).count();
    std::cout << "\n=== REBUILD PART 2 SUMMARY ===\n"
              << "Assertions Passed: " << g_pass << "  Failed: " << g_fail
              << "  Elapsed: " << std::fixed << std::setprecision(3) << sec << " s\n";
    return g_fail == 0 ? 0 : 1;
}
