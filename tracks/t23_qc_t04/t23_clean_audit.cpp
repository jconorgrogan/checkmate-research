#ifdef NDEBUG
#error "Assertions MUST remain enabled (do not pass -DNDEBUG)!"
#endif

#include "/Users/computer/checkmate-work/tracks/t20_cleanroom_qc/clean_chess.hpp"

#include <algorithm>
#include <array>
#include <cassert>
#include <chrono>
#include <cstdint>
#include <filesystem>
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
#include <omp.h>

using namespace clean_chess;
namespace fs = std::filesystem;

static const fs::path LATE_DIR =
    "/Users/computer/checkmate-work/extracted/Knight-Defense/mirror/Checkmate-47/"
    "Checkmate-31-Equality/Checkmate-Four-Diagonals/wave4/late";
static const fs::path REMOVE_PATH =
    "/Users/computer/checkmate-work/extracted/Knight-Defense/mirror/Checkmate-47/"
    "Checkmate-31-Equality/Checkmate-Four-Diagonals/Checkmate-Three-Steps/"
    "Checkmate-30-Proof/Checkmate-Layers/Checkmate-31-Proof/remove";
static const fs::path CERTS_DIR =
    "/Users/computer/checkmate-work/tracks/t04_home_postD/certs";

static constexpr int H_SQ[4] = {A8, H8, A1, H1}; // 56, 63, 0, 7
static const std::vector<std::string> TAGS = {"01", "02", "10", "11", "12", "20", "21", "22"};

static inline Color py_turn_to_color(int py_turn) {
    // python-chess: 1=True=WHITE, 0=False=BLACK
    assert(py_turn == 0 || py_turn == 1);
    return py_turn == 1 ? WHITE : BLACK;
}

static inline int color_to_py_turn(Color c) {
    return c == WHITE ? 1 : 0;
}

static inline uint64_t reservation_bb(const std::string& tag) {
    assert(tag.size() == 2);
    uint64_t m = 0;
    for (int j = 0; j < 4; ++j) {
        int d = tag[j / 2] - '0';
        if (d == 1 + (j % 2)) m |= bb_sq(H_SQ[j]);
    }
    return m;
}

struct ReplayStats {
    int end_clk = 0;
    int max_mid_clk = 0;
    int max_rep = 0;
    int len = 0;
    std::string last_move;
    bool prev_in_check = false;
    uint8_t prev_castling = 0;
    uint8_t end_castling = 0;
    std::string prev_board_fen;
    Color prev_turn = WHITE;
    int8_t prev_eff_ep = NO_SQ;
};

static ReplayStats replay_game_clean(
    Color first_turn,
    const std::vector<std::string>& uci_moves,
    const std::string& expected_board_fen,
    Color expected_turn,
    uint64_t expected_rights_bb,
    bool verify_j_mirror
) {
    Position start = Position::startpos();
    start.turn = first_turn;
    Game g(start);

    ReplayStats st{};
    st.len = static_cast<int>(uci_moves.size());
    Position prev_pos = g.pos;

    for (size_t idx = 0; idx < uci_moves.size(); ++idx) {
        const std::string& u = uci_moves[idx];
        assert(!g.is_automatic_game_over());
        assert(g.pos.halfmove_clock < 150);
        assert(g.current_repetition_count() < 5);

        Move m = Move::from_uci(u);
        assert(m.promo == NONE); // verify no promotions occur in these opening certs
        assert(g.pos.is_legal(m));
        assert(!g.pos.is_castling(m));

        if (idx + 1 == uci_moves.size()) {
            prev_pos = g.pos;
            st.last_move = u;
        }
        g.push(m);
        if (g.pos.halfmove_clock > st.max_mid_clk) {
            st.max_mid_clk = g.pos.halfmove_clock;
        }
        assert(g.current_repetition_count() < 5);
    }

    assert(!g.is_automatic_game_over());
    assert(g.pos.is_valid());
    assert(g.pos.board_fen() == expected_board_fen);
    assert(g.pos.turn == expected_turn);
    uint64_t end_rights_bb = g.pos.castling_corners_bb();
    assert((end_rights_bb & expected_rights_bb) == expected_rights_bb);
    assert(g.pos.clean_castling_rights() == g.pos.castling);
    assert(!g.pos.has_legal_en_passant());
    assert(g.pos.effective_ep_square() == NO_SQ);

    st.end_clk = g.pos.halfmove_clock;
    st.max_rep = g.max_rep_seen;
    st.end_castling = g.pos.castling;
    st.prev_in_check = prev_pos.in_check();
    st.prev_castling = prev_pos.castling;
    st.prev_board_fen = prev_pos.board_fen();
    st.prev_turn = prev_pos.turn;
    st.prev_eff_ep = prev_pos.effective_ep_square();

    // Independent J-reflection verification for Black-first games:
    // Every Black-first game reflects under J to a standard White-first FIDE game!
    if (verify_j_mirror && first_turn == BLACK) {
        Position jstart = Position::startpos();
        assert(jstart.turn == WHITE);
        Game jg(jstart);
        for (const std::string& u : uci_moves) {
            assert(!jg.is_automatic_game_over());
            assert(jg.pos.halfmove_clock < 150);
            Move m = Move::from_uci(u);
            Move jm = m.mirror();
            assert(jm.promo == NONE);
            assert(jg.pos.is_legal(jm));
            assert(!jg.pos.is_castling(jm));
            jg.push(jm);
            assert(jg.current_repetition_count() < 5);
        }
        assert(!jg.is_automatic_game_over());
        assert(jg.pos.is_valid());
        Position mir = g.pos.mirror();
        assert(jg.pos.board_fen() == mir.board_fen());
        assert(jg.pos.turn == mir.turn);
        assert(jg.pos.castling == mir.castling); // STRICT check omitted in verify_t04.py!
        assert(jg.pos.halfmove_clock == g.pos.halfmove_clock);
        assert(jg.pos.effective_ep_square() == NO_SQ);
        assert(jg.max_rep_seen == g.max_rep_seen);
        assert(jg.max_clock_seen == g.max_clock_seen);
    }

    return st;
}

struct RemKey {
    int z_home;
    int first_py; // 0=Black, 1=White
    int end_py;   // 0=Black, 1=White
    bool operator<(const RemKey& o) const {
        return std::tie(z_home, first_py, end_py) < std::tie(o.z_home, o.first_py, o.end_py);
    }
};

struct CertRemKey {
    std::string fen;
    int turn_py;
    uint64_t rights_bb;
    int z_home;
    bool operator==(const CertRemKey& o) const {
        return turn_py == o.turn_py && rights_bb == o.rights_bb && z_home == o.z_home && fen == o.fen;
    }
};
struct CertRemKeyHash {
    size_t operator()(const CertRemKey& k) const {
        size_t h = std::hash<std::string>{}(k.fen);
        h ^= std::hash<uint64_t>{}(k.rights_bb) + 0x9e3779b9 + (h << 6) + (h >> 2);
        h ^= std::hash<int>{}((k.z_home << 1) | k.turn_py) + 0x9e3779b9 + (h << 6) + (h >> 2);
        return h;
    }
};

struct CertGameKey {
    std::string fen;
    int turn_py;
    uint64_t rights_bb;
    bool operator==(const CertGameKey& o) const {
        return turn_py == o.turn_py && rights_bb == o.rights_bb && fen == o.fen;
    }
};
struct CertGameKeyHash {
    size_t operator()(const CertGameKey& k) const {
        size_t h = std::hash<std::string>{}(k.fen);
        h ^= std::hash<uint64_t>{}(k.rights_bb) + 0x9e3779b9 + (h << 6) + (h >> 2);
        h ^= std::hash<int>{}(k.turn_py) + 0x9e3779b9 + (h << 6) + (h >> 2);
        return h;
    }
};

static std::vector<std::string> read_lines(const fs::path& p) {
    std::ifstream in(p);
    assert(in.good());
    std::vector<std::string> lines;
    std::string s;
    while (std::getline(in, s)) {
        if (!s.empty() && s.back() == '\r') s.pop_back();
        if (!s.empty()) lines.push_back(s);
    }
    return lines;
}

static std::vector<std::string> split_ws(const std::string& line) {
    std::istringstream iss(line);
    std::vector<std::string> toks;
    std::string tok;
    while (iss >> tok) toks.push_back(tok);
    return toks;
}

static Position decode_late_clean(const std::string& tag, int x, int y, int d, int r, uint64_t u, int v) {
    Position p = Position::startpos();
    int s = (d < 32 ? 8 : 48) + (d % 8);
    int p5 = 1;
    for (int j = 0; j < 4; ++j) {
        int h = H_SQ[j];
        // Remove initial knight on h^1 (b8, g8, b1, g1)
        assert(p.piece_type_at(h ^ 1) == KNIGHT);
        p.remove_piece(h ^ 1);
        int a = (r / p5) % 5;
        p5 *= 5;
        if (a >= 2 && (h ^ 8) != s) {
            Color c = p.color_at(h ^ 8);
            PieceType pt = p.piece_type_at(h ^ 8);
            assert(pt == PAWN);
            p.remove_piece(h ^ 8);
            assert(!p.has_piece(h ^ 16));
            p.put_piece(h ^ 16, c, pt);
        }
        if (a == 1 || a == 3) {
            Color c = p.color_at(h);
            PieceType pt = p.piece_type_at(h);
            assert(pt == ROOK);
            p.remove_piece(h);
            assert(!p.has_piece(h ^ 1));
            p.put_piece(h ^ 1, c, pt);
        }
    }
    const int f_pawns[2] = {53, 13};
    for (int i = 0; i < 2; ++i) {
        if (((r / 625) >> i) & 1) {
            int h = f_pawns[i];
            Color c = p.color_at(h);
            PieceType pt = p.piece_type_at(h);
            assert(pt == PAWN);
            p.remove_piece(h);
            assert(!p.has_piece(h ^ 24));
            p.put_piece(h ^ 24, c, pt);
        }
    }
    // Move capturing pawn x -> y
    {
        Color c = p.color_at(x);
        PieceType pt = p.piece_type_at(x);
        assert(c == BLACK && pt == PAWN);
        p.remove_piece(x);
        assert(!p.has_piece(y));
        p.put_piece(y, c, pt);
    }
    // Move pushed pawn s -> d
    {
        Color c = p.color_at(s);
        PieceType pt = p.piece_type_at(s);
        assert(pt == PAWN);
        p.remove_piece(s);
        assert(!p.has_piece(d));
        p.put_piece(d, c, pt);
    }
    // Rook onto vacated edge-pawn square (a == 4)
    p5 = 1;
    for (int j = 0; j < 4; ++j) {
        int h = H_SQ[j];
        int a = (r / p5) % 5;
        p5 *= 5;
        if (a == 4) {
            Color c = p.color_at(h);
            PieceType pt = p.piece_type_at(h);
            assert(pt == ROOK);
            p.remove_piece(h);
            assert(!p.has_piece(h ^ 8));
            p.put_piece(h ^ 8, c, pt);
        }
    }
    // Place two Black knights (u) and one White knight (v)
    assert(std::popcount(u) == 2);
    uint64_t uu = u;
    while (uu) {
        int z = std::countr_zero(uu);
        uu &= uu - 1;
        assert(!p.has_piece(z));
        p.put_piece(z, BLACK, KNIGHT);
    }
    assert(!p.has_piece(v));
    p.put_piece(v, WHITE, KNIGHT);

    p.turn = (d >= 32) ? WHITE : BLACK;
    p.set_castling_corners_bb(reservation_bb(tag));
    p.ep_square = NO_SQ;

    assert(p.piece_count() == 31);
    assert(p.is_valid());
    assert(!p.in_check());
    return p;
}

static std::pair<int, std::array<int, 8>> min_blocked_pawns_clean(const Position& p) {
    int blocked = 0;
    std::array<int, 8> shape{};
    uint64_t wp = p.pieces(WHITE, PAWN);
    uint64_t bp = p.pieces(BLACK, PAWN);
    for (int f = 0; f < 8; ++f) {
        uint64_t fmask = BB_FILE_A << f;
        uint64_t w = wp & fmask;
        uint64_t b = bp & fmask;
        int fb = 0;
        if (w && b) {
            int min_w = sq_rank(std::countr_zero(w));
            int max_b = sq_rank(63 - std::countl_zero(b));
            uint64_t tw = w;
            while (tw) {
                int sq = std::countr_zero(tw); tw &= tw - 1;
                if (sq_rank(sq) < max_b) ++fb;
            }
            uint64_t tb = b;
            while (tb) {
                int sq = std::countr_zero(tb); tb &= tb - 1;
                if (sq_rank(sq) > min_w) ++fb;
            }
        }
        blocked += fb;
        shape[f] = fb;
    }
    std::sort(shape.begin(), shape.end());
    return {blocked, shape};
}

int main() {
    auto t0 = std::chrono::steady_clock::now();
    std::cout << "=== SA-23 CLEAN-ROOM C++20 ADVERSARIAL AUDIT (clean_chess.hpp, assert ON) ===\n";
    std::cout << "OpenMP max threads: " << omp_get_max_threads() << "\n";

    // 0. Check ALL *.vleft and *.pos files in wave4/late
    {
        std::set<std::string> vleft_files, pos_files;
        for (const auto& entry : fs::directory_iterator(LATE_DIR)) {
            std::string name = entry.path().filename().string();
            if (name.ends_with(".vleft")) vleft_files.insert(name);
            if (name.ends_with(".pos")) pos_files.insert(name);
        }
        std::set<std::string> exp_vleft, exp_pos;
        for (const auto& tg : TAGS) {
            exp_vleft.insert(tg + ".vleft");
            exp_pos.insert(tg + ".pos");
        }
        assert(vleft_files == exp_vleft);
        assert(pos_files == exp_pos);
        std::cout << "[0/6] Verified exact wave4/late tag set: 8 *.vleft & 8 *.pos files (no 00.vleft)\n";
    }

    // 1. Load & clean-room verify all 64 `remove` sequences
    std::map<RemKey, std::vector<std::string>> rem;
    {
        auto lines = read_lines(REMOVE_PATH);
        for (const auto& line : lines) {
            auto tok = split_ws(line);
            int h = parse_square(tok[0]);
            if (sq_rank(h) != 1) continue;
            int s = std::stoi(tok[1]);
            int t = std::stoi(tok[2]);
            int first_py = (s == 0) ? 1 : 0;
            int end_py = (t == 0) ? 1 : 0;
            std::vector<std::string> moves(tok.begin() + 3, tok.end());

            Position exp = Position::startpos();
            exp.remove_piece(h);
            exp.turn = py_turn_to_color(end_py);
            replay_game_clean(py_turn_to_color(first_py), moves, exp.board_fen(), exp.turn, exp.castling_corners_bb(), true);
            rem[{h, first_py, end_py}] = moves;

            // Mirrored removal for Upper pawn h^56
            int mh = h ^ 56;
            std::vector<std::string> mmoves;
            mmoves.reserve(moves.size());
            for (const auto& u : moves) mmoves.push_back(Move::from_uci(u).mirror().to_uci());
            int mfirst_py = 1 - first_py;
            int mend_py = 1 - end_py;
            Position mexp = Position::startpos();
            mexp.remove_piece(mh);
            mexp.turn = py_turn_to_color(mend_py);
            replay_game_clean(py_turn_to_color(mfirst_py), mmoves, mexp.board_fen(), mexp.turn, mexp.castling_corners_bb(), true);
            rem[{mh, mfirst_py, mend_py}] = std::move(mmoves);
        }
        assert(rem.size() == 64);
        std::cout << "[1/6] Clean-room verified all 64 `remove` sequences (+ J-mirrors)\n";
    }

    // 2. Clean-room verify ALL 4 certificate files (ALL 62,332 games + 31,166 J-mirrors = 93,498 games!)
    std::unordered_map<CertRemKey, int, CertRemKeyHash> direct_rem_clk;
    std::unordered_map<CertGameKey, std::array<int, 2>, CertGameKeyHash> direct_nxp_clk;
    struct Kf2Info {
        int clk = -1;
        std::string last_mv[2];
        bool prev_check[2] = {false, false};
        uint8_t prev_cr[2] = {0, 0};
        uint8_t end_cr[2] = {0, 0};
        std::string prev_fen[2];
        Color prev_turn[2] = {WHITE, WHITE};
        int8_t prev_ep[2] = {NO_SQ, NO_SQ};
        int max_rep = 0;
    };
    std::unordered_map<CertRemKey, Kf2Info, CertRemKeyHash> direct_kf2_info;
    std::unordered_map<CertGameKey, std::array<int, 2>, CertGameKeyHash> forced_clk;

    // 2a. direct_remove.cert
    {
        auto lines = read_lines(CERTS_DIR / "direct_remove.cert");
        assert(lines.size() == 25915);
        std::vector<CertRemKey> keys(lines.size());
        std::vector<int> clks(lines.size(), -1);
        int max_mc = 0, max_mr = 0, max_ln = 0;

        #pragma omp parallel for schedule(dynamic, 64) reduction(max:max_mc,max_mr,max_ln)
        for (size_t i = 0; i < lines.size(); ++i) {
            auto tok = split_ws(lines[i]);
            std::string fen = tok[0];
            int turn_py = std::stoi(tok[1]);
            uint64_t rights_bb = std::stoull(tok[2]);
            int z_home = std::stoi(tok[3]);
            int s_turn_py = std::stoi(tok[4]);
            std::vector<std::string> tail(tok.begin() + 5, tok.end());

            int c0 = -1, c1 = -1;
            for (int first_py = 0; first_py <= 1; ++first_py) {
                const auto& pref = rem.at({z_home, first_py, s_turn_py});
                std::vector<std::string> full_m = pref;
                full_m.insert(full_m.end(), tail.begin(), tail.end());
                auto st = replay_game_clean(py_turn_to_color(first_py), full_m, fen, py_turn_to_color(turn_py), rights_bb, true);
                if (first_py == 0) c0 = st.end_clk; else c1 = st.end_clk;
                if (st.max_mid_clk > max_mc) max_mc = st.max_mid_clk;
                if (st.max_rep > max_mr) max_mr = st.max_rep;
                if (st.len > max_ln) max_ln = st.len;
            }
            assert(c0 == c1);
            keys[i] = {fen, turn_py, rights_bb, z_home};
            clks[i] = c0;
        }
        direct_rem_clk.reserve(lines.size() * 2);
        for (size_t i = 0; i < lines.size(); ++i) {
            auto [it, ins] = direct_rem_clk.emplace(keys[i], clks[i]);
            assert(ins);
        }
        std::cout << "[2a/6] Clean-room verified direct_remove.cert: " << direct_rem_clk.size()
                  << " targets (" << direct_rem_clk.size() * 2 << " games + J-mirrors) | max_mid_clk="
                  << max_mc << ", max_rep=" << max_mr << ", max_len=" << max_ln << "\n";
    }

    // 2b. direct_nxp_fide.cert
    {
        auto lines = read_lines(CERTS_DIR / "direct_nxp_fide.cert");
        assert(lines.size() == 1252);
        std::vector<CertGameKey> keys(lines.size());
        std::vector<int> wts(lines.size()), clks(lines.size());
        int max_mc = 0, max_mr = 0, max_ln = 0;

        #pragma omp parallel for schedule(dynamic, 16) reduction(max:max_mc,max_mr,max_ln)
        for (size_t i = 0; i < lines.size(); ++i) {
            auto tok = split_ws(lines[i]);
            std::string fen = tok[0];
            int turn_py = std::stoi(tok[1]);
            uint64_t rights_bb = std::stoull(tok[2]);
            int wt = std::stoi(tok[3]);
            std::vector<std::string> moves(tok.begin() + 4, tok.end());
            auto st = replay_game_clean(py_turn_to_color(wt), moves, fen, py_turn_to_color(turn_py), rights_bb, true);
            assert(st.end_clk == 0);
            if (st.max_mid_clk > max_mc) max_mc = st.max_mid_clk;
            if (st.max_rep > max_mr) max_mr = st.max_rep;
            if (st.len > max_ln) max_ln = st.len;
            keys[i] = {fen, turn_py, rights_bb};
            wts[i] = wt;
            clks[i] = st.end_clk;
        }
        for (size_t i = 0; i < lines.size(); ++i) {
            auto it = direct_nxp_clk.find(keys[i]);
            if (it == direct_nxp_clk.end()) {
                it = direct_nxp_clk.emplace(keys[i], std::array<int, 2>{-1, -1}).first;
            }
            assert(it->second[wts[i]] == -1);
            it->second[wts[i]] = clks[i];
        }
        assert(direct_nxp_clk.size() == 626);
        for (const auto& [k, v] : direct_nxp_clk) assert(v[0] == 0 && v[1] == 0);
        std::cout << "[2b/6] Clean-room verified direct_nxp_fide.cert: " << direct_nxp_clk.size()
                  << " targets (" << lines.size() << " games + J-mirrors, ALL clk==0) | max_mid_clk="
                  << max_mc << ", max_rep=" << max_mr << ", max_len=" << max_ln << "\n";
    }

    // 2c. direct_kf2_fide.cert
    {
        auto lines = read_lines(CERTS_DIR / "direct_kf2_fide.cert");
        assert(lines.size() == 626);
        std::vector<CertRemKey> keys(lines.size());
        std::vector<Kf2Info> infos(lines.size());
        int max_mc = 0, max_mr = 0, max_ln = 0;

        #pragma omp parallel for schedule(dynamic, 16) reduction(max:max_mc,max_mr,max_ln)
        for (size_t i = 0; i < lines.size(); ++i) {
            auto tok = split_ws(lines[i]);
            std::string fen = tok[0];
            int turn_py = std::stoi(tok[1]);
            uint64_t rights_bb = std::stoull(tok[2]);
            int z_home = std::stoi(tok[3]);
            int s_turn_py = std::stoi(tok[4]);
            std::vector<std::string> tail(tok.begin() + 5, tok.end());

            Kf2Info info{};
            int c0 = -1, c1 = -1;
            for (int first_py = 0; first_py <= 1; ++first_py) {
                const auto& pref = rem.at({z_home, first_py, s_turn_py});
                std::vector<std::string> full_m = pref;
                full_m.insert(full_m.end(), tail.begin(), tail.end());
                auto st = replay_game_clean(py_turn_to_color(first_py), full_m, fen, py_turn_to_color(turn_py), rights_bb, true);
                if (first_py == 0) c0 = st.end_clk; else c1 = st.end_clk;
                info.last_mv[first_py] = st.last_move;
                info.prev_check[first_py] = st.prev_in_check;
                info.prev_cr[first_py] = st.prev_castling;
                info.end_cr[first_py] = st.end_castling;
                info.prev_fen[first_py] = st.prev_board_fen;
                info.prev_turn[first_py] = st.prev_turn;
                info.prev_ep[first_py] = st.prev_eff_ep;
                if (st.max_rep > info.max_rep) info.max_rep = st.max_rep;
                if (st.max_mid_clk > max_mc) max_mc = st.max_mid_clk;
                if (st.max_rep > max_mr) max_mr = st.max_rep;
                if (st.len > max_ln) max_ln = st.len;
            }
            assert(c0 == c1 && c0 <= 1);
            info.clk = c0;
            keys[i] = {fen, turn_py, rights_bb, z_home};
            infos[i] = std::move(info);
        }
        for (size_t i = 0; i < lines.size(); ++i) {
            auto [it, ins] = direct_kf2_info.emplace(keys[i], std::move(infos[i]));
            assert(ins);
        }
        std::cout << "[2c/6] Clean-room verified direct_kf2_fide.cert: " << direct_kf2_info.size()
                  << " targets (" << lines.size() * 2 << " games + J-mirrors, ALL clk<=1) | max_mid_clk="
                  << max_mc << ", max_rep=" << max_mr << ", max_len=" << max_ln << "\n";
    }

    // 2d. forced13_2cap.cert
    {
        auto lines = read_lines(CERTS_DIR / "forced13_2cap.cert");
        assert(lines.size() == 7998);
        std::vector<CertGameKey> keys(lines.size());
        std::vector<int> wts(lines.size()), clks(lines.size());
        int max_mc = 0, max_mr = 0, max_ln = 0;

        #pragma omp parallel for schedule(dynamic, 32) reduction(max:max_mc,max_mr,max_ln)
        for (size_t i = 0; i < lines.size(); ++i) {
            auto tok = split_ws(lines[i]);
            std::string fen = tok[0];
            int turn_py = std::stoi(tok[1]);
            uint64_t rights_bb = std::stoull(tok[2]);
            int wt = std::stoi(tok[3]);
            std::vector<std::string> moves(tok.begin() + 4, tok.end());
            auto st = replay_game_clean(py_turn_to_color(wt), moves, fen, py_turn_to_color(turn_py), rights_bb, true);
            if (st.max_mid_clk > max_mc) max_mc = st.max_mid_clk;
            if (st.max_rep > max_mr) max_mr = st.max_rep;
            if (st.len > max_ln) max_ln = st.len;
            keys[i] = {fen, turn_py, rights_bb};
            wts[i] = wt;
            clks[i] = st.end_clk;
        }
        for (size_t i = 0; i < lines.size(); ++i) {
            auto it = forced_clk.find(keys[i]);
            if (it == forced_clk.end()) {
                it = forced_clk.emplace(keys[i], std::array<int, 2>{-1, -1}).first;
            }
            assert(it->second[wts[i]] == -1);
            it->second[wts[i]] = clks[i];
        }
        assert(forced_clk.size() == 3999);
        for (const auto& [k, v] : forced_clk) assert(v[0] >= 0 && v[1] >= 0);
        std::cout << "[2d/6] Clean-room verified forced13_2cap.cert: " << forced_clk.size()
                  << " targets (" << lines.size() << " games + J-mirrors) | max_mid_clk="
                  << max_mc << ", max_rep=" << max_mr << ", max_len=" << max_ln << "\n";
    }

    // 3. Exhaustive clean-room enumeration of ALL 28,216 wave4/late/*.vleft parents!
    long long vleft_total = 0, pos_total = 0;
    long long direct_cap_keep = 0, direct_cap_lose = 0;
    long long quiet_keep = 0, quiet_lose = 0;
    long long quiet_check_total = 0, quiet_checkmate = 0, quiet_stalemate = 0;
    long long forced_checks_total = 0, forced_checks_reach = 0;
    long long forced_rep_keep = 0, forced_rep_lose = 0;

    std::map<int, long long> direct_by_minp, direct_by_minp_pos;
    std::map<int, long long> forced_by_minp, forced_by_minp_pos;
    std::map<std::string, long long> direct_13_sub, forced_13_sub;
    std::map<std::string, long long> direct_14_16_detail, forced_14_15_detail;

    // Detailed forced3 & kf2 audits
    long long forced3_total = 0, forced3_reach = 0;
    std::map<std::string, long long> forced3_by_tag;
    std::map<std::string, long long> forced3_reply_types;
    long long forced3_quiet_king_escapes_without_rights = 0;
    long long forced3_quiet_nonking_escapes = 0;
    long long forced3_checkmate_bugs = 0;

    long long kf2_total = 0, kf2_reach = 0;
    std::map<std::string, long long> kf2_by_tag;
    std::map<std::string, long long> kf2_all_replies_breakdown;
    long long kf2_clk0 = 0, kf2_clk1 = 0, kf2_clk1_prev_matches_a = 0, kf2_clk1_prev_same_cr_diff_board = 0;

    long long direct_13_total = 0, direct_13_reach = 0, direct_13_unreach = 0;
    long long direct_13_rem_clk0 = 0, direct_13_nxp_clk0 = 0, direct_13_unreach_clkpos = 0;
    long long forced_13_total = 0, forced_13_reach = 0, forced_13_unreach = 0;
    long long forced_13_clk0 = 0, forced_13_unreach_clk1 = 0;

    std::set<std::string> unreach_fide_direct_parents, unreach_fide_forced_parents;
    std::map<std::string, std::pair<long long, long long>> per_tag_audit;

    const std::array<int, 8> TARGET_SHAPE = {0, 0, 2, 2, 2, 2, 2, 3};

    for (const std::string& tag : TAGS) {
        auto vleft_lines = read_lines(LATE_DIR / (tag + ".vleft"));
        auto pos_lines = read_lines(LATE_DIR / (tag + ".pos"));
        std::unordered_set<std::string> vleft_set(vleft_lines.begin(), vleft_lines.end());
        std::unordered_set<std::string> pos_set(pos_lines.begin(), pos_lines.end());
        assert(vleft_set.size() == vleft_lines.size()); // NO duplicates in *.vleft!
        assert(pos_set.size() == pos_lines.size());     // NO duplicates in *.pos!
        for (const auto& pl : pos_lines) {
            assert(vleft_set.count(pl) == 1);           // STRICT subset check!
        }
        vleft_total += vleft_lines.size();
        pos_total += pos_lines.size();

        long long tag_quiet = 0, tag_forced = 0;
        const uint64_t res_bb = reservation_bb(tag);

        for (const std::string& line : vleft_lines) {
            bool in_pos = (pos_set.count(line) == 1);
            auto tok = split_ws(line);
            assert(tok.size() == 7);
            std::string t = tok[0];
            if (t.size() == 1) t = "0" + t;
            assert(t == tag);
            int x = std::stoi(tok[1]);
            int y = std::stoi(tok[2]);
            int d = std::stoi(tok[3]);
            int r = std::stoi(tok[4]);
            uint64_t u = std::stoull(tok[5]);
            int v = std::stoi(tok[6]);

            // Check valid (x,y)
            assert((x == A7 && y == B6) || (x == H7 && y == G6) ||
                   (x == F7 && y == E6) || (x == F7 && y == G6));
            if (tag[0] == '0') assert(x != F7);

            Position b = decode_late_clean(tag, x, y, d, r, u, v);
            assert(!b.in_check());
            assert(!b.has_legal_en_passant());
            assert(b.castling_corners_bb() == res_bb);

            auto all_moves = b.legal_moves(false);
            for (Move m : all_moves) {
                assert(!b.is_castling(m));
                assert(!b.is_en_passant(m));
                assert(m.promo == NONE);
                bool is_cap = b.is_capture(m);
                Position a = b.make_move_unchecked(m);
                assert(!a.in_check(b.turn));
                bool keeps_rights = (a.castling == b.castling);

                if (is_cap) {
                    if (!keeps_rights) {
                        // Verify it ACTUALLY lost a reserved castling right!
                        assert((a.castling_corners_bb() & res_bb) != res_bb);
                        ++direct_cap_lose;
                        continue;
                    }
                    assert(!a.is_checkmate());
                    assert(!a.has_legal_en_passant());
                    ++direct_cap_keep;

                    PieceType atk = b.piece_type_at(m.from);
                    PieceType vic = b.piece_type_at(m.to);
                    assert(!(atk == PAWN && vic == PAWN));

                    auto [mp, shape] = min_blocked_pawns_clean(a);
                    assert(mp >= 12 && mp <= 16);
                    direct_by_minp[mp]++;
                    if (in_pos) direct_by_minp_pos[mp]++;

                    if (mp >= 14) {
                        // Categorize for exact match to t04_home_postD.md table!
                        std::string cat;
                        if (mp == 14) {
                            if (atk == PAWN && vic != PAWN && (m.to % 8) != (x % 8))
                                cat = (b.turn == BLACK ? "U_PZ_x_O" : "L_PZ_x_O");
                            else
                                cat = "OTHER_14";
                        } else if (mp == 15) {
                            if (atk != PAWN && vic != PAWN) cat = "O_x_O";
                            else if (atk == KNIGHT && vic == PAWN && (m.to % 8) == (x % 8)) cat = "U_N_x_PX";
                            else if (atk == PAWN && vic != PAWN && (m.from % 8) == (y % 8)) cat = "U_origU_Y_x_O";
                            else cat = "OTHER_15";
                        } else {
                            if (atk == PAWN && m.from == y && vic != PAWN)
                                cat = "U_displaced_Y_x_O_to_" + std::string(1, 'a' + (m.to % 8)) + (m.to % 8 == x % 8 ? "(X)" : "(other)");
                            else
                                cat = std::string("OTHER_16_") + (b.turn == BLACK ? "U_" : "L_") +
                                      std::to_string(int(atk)) + "x" + std::to_string(int(vic)) +
                                      "_from" + square_name(m.from) + "_to" + square_name(m.to) +
                                      "_x=" + square_name(x) + "_y=" + square_name(y);
                        }
                        direct_14_16_detail[std::to_string(mp) + ":" + cat]++;
                        continue;
                    }
                    if (mp == 12) {
                        assert(b.turn == BLACK && atk == KNIGHT && vic == PAWN && (m.to % 8) == (y % 8));
                        continue;
                    }

                    // mp == 13!
                    assert(mp == 13 && shape == TARGET_SHAPE);
                    assert(atk == KNIGHT && vic == PAWN);
                    assert((m.to % 8) != (x % 8) && (m.to % 8) != (y % 8));
                    direct_13_total++;
                    if (in_pos) direct_13_reach++; else direct_13_unreach++;

                    std::string mover = (b.turn == WHITE ? "L" : "U");
                    bool is_d = (m.to == d);
                    direct_13_sub[mover + "_rank" + std::to_string(sq_rank(m.to) + 1) + "_isD=" + (is_d ? "True" : "False")]++;

                    // Check forced3 independently with EXTREME hostility!
                    auto replies = a.legal_moves(false);
                    bool any_quiet_keep = false;
                    std::vector<std::pair<Move, Position>> quiet_keep_list;
                    for (Move n : replies) {
                        assert(!a.is_castling(n));
                        Position qa = a.make_move_unchecked(n);
                        if (qa.castling == a.castling && !a.is_capture(n)) {
                            any_quiet_keep = true;
                            quiet_keep_list.emplace_back(n, qa);
                        }
                    }
                    if (a.in_check() && !replies.empty() && !any_quiet_keep) {
                        // Independent deep audit of EVERY reply in this forced3 node!
                        forced3_total++;
                        if (in_pos) forced3_reach++;
                        forced3_by_tag[tag]++;
                        if (a.is_checkmate()) forced3_checkmate_bugs++;
                        for (Move n : replies) {
                            Position qa = a.make_move_unchecked(n);
                            if (a.is_capture(n)) {
                                assert(qa.piece_count() == 29);
                                forced3_reply_types["capture_29p"]++;
                            } else {
                                // MUST be a quiet move that genuinely loses a reserved right!
                                PieceType rpt = a.piece_type_at(n.from);
                                bool side_has_reserved = (a.turn == WHITE) ? (tag[1] != '0') : (tag[0] != '0');
                                if (rpt != KING) forced3_quiet_nonking_escapes++;
                                if (!side_has_reserved) forced3_quiet_king_escapes_without_rights++;
                                assert(rpt == KING);
                                assert(side_has_reserved);
                                assert((qa.castling_corners_bb() & res_bb) != res_bb);
                                forced3_reply_types[std::string("quiet_king_forfeits_") + (a.turn == WHITE ? "W" : "B") + "_tag" + tag]++;
                            }
                        }
                        continue;
                    }

                    // Non-forced3: MUST be in direct_remove.cert!
                    int z_home = (b.turn == BLACK ? 8 : 48) + (m.to % 8);
                    CertRemKey rk{a.board_fen(), color_to_py_turn(a.turn), a.castling_corners_bb(), z_home};
                    auto it_rem = direct_rem_clk.find(rk);
                    assert(it_rem != direct_rem_clk.end());
                    int rem_clk = it_rem->second;

                    CertGameKey fk{a.board_fen(), color_to_py_turn(a.turn), a.castling_corners_bb()};
                    auto it_nxp = direct_nxp_clk.find(fk);

                    if (rem_clk == 0) {
                        direct_13_rem_clk0++;
                    } else if (it_nxp != direct_nxp_clk.end()) {
                        assert(it_nxp->second[0] == 0 && it_nxp->second[1] == 0);
                        direct_13_nxp_clk0++;
                    } else if (a.in_check()) {
                        // Deep audit of direct_kf2_fide.cert branch!
                        kf2_total++;
                        if (in_pos) kf2_reach++;
                        kf2_by_tag[tag]++;
                        assert(!a.is_checkmate());
                        assert(a.turn == WHITE);
                        assert(tag[1] == '0'); // White has NO reserved rights so e1f2 preserves rights!

                        for (Move n : replies) {
                            Position qa = a.make_move_unchecked(n);
                            if (a.is_capture(n)) {
                                assert(qa.piece_count() == 29); // 3rd capture -> 29 pieces!
                                kf2_all_replies_breakdown["capture_29p"]++;
                            } else if (qa.castling != a.castling) {
                                // Should NEVER happen if tag[1]=='0' and a.turn==WHITE!
                                kf2_all_replies_breakdown["quiet_lose_rights_UNEXPECTED"]++;
                            } else {
                                kf2_all_replies_breakdown["quiet_keep:" + n.to_uci()]++;
                            }
                        }
                        assert(quiet_keep_list.size() == 1 && quiet_keep_list[0].first == Move(E1, F2));
                        const Position& qa = quiet_keep_list[0].second;
                        assert(!qa.in_check() && !qa.is_checkmate() && !qa.is_stalemate() && !qa.has_legal_en_passant());

                        CertRemKey qk{qa.board_fen(), color_to_py_turn(qa.turn), qa.castling_corners_bb(), z_home};
                        auto it_kf2 = direct_kf2_info.find(qk);
                        assert(it_kf2 != direct_kf2_info.end());
                        const auto& ki = it_kf2->second;
                        assert(ki.clk <= 1);
                        if (ki.clk == 0) {
                            kf2_clk0++;
                        } else {
                            kf2_clk1++;
                            if (ki.prev_fen[1] == a.board_fen() && ki.prev_turn[1] == a.turn) {
                                kf2_clk1_prev_matches_a++;
                            } else if (ki.prev_cr[1] == ki.end_cr[1] && ki.prev_ep[1] == NO_SQ) {
                                kf2_clk1_prev_same_cr_diff_board++;
                            }
                        }
                    } else {
                        // Must be unreachable!
                        assert(!in_pos);
                        direct_13_unreach_clkpos++;
                        unreach_fide_direct_parents.insert(line);
                    }
                } else {
                    // Quiet move from b
                    if (!keeps_rights) {
                        assert((a.castling_corners_bb() & res_bb) != res_bb);
                        ++quiet_lose;
                        continue;
                    }
                    assert(!a.has_legal_en_passant());
                    ++quiet_keep;
                    ++tag_quiet;

                    if (a.is_checkmate()) ++quiet_checkmate;
                    if (a.is_stalemate()) ++quiet_stalemate;
                    if (a.in_check()) {
                        ++quiet_check_total;
                        auto replies = a.legal_moves(false);
                        bool has_quiet_keep = false;
                        for (Move n : replies) {
                            if (!a.is_capture(n)) {
                                Position qa = a.make_move_unchecked(n);
                                if (qa.castling == a.castling) {
                                    has_quiet_keep = true;
                                    break;
                                }
                            }
                        }
                        if (!replies.empty() && !has_quiet_keep) {
                            // Forcing check!
                            ++tag_forced;
                            ++forced_checks_total;
                            if (in_pos) ++forced_checks_reach;
                            assert(b.piece_type_at(m.from) == KNIGHT);

                            for (Move n : replies) {
                                assert(!a.is_castling(n));
                                assert(!a.is_en_passant(n));
                                assert(n.promo == NONE);
                                Position q = a.make_move_unchecked(n);
                                if (q.castling != a.castling) {
                                    assert((q.castling_corners_bb() & res_bb) != res_bb);
                                    ++forced_rep_lose;
                                    continue;
                                }
                                assert(a.is_capture(n) && n.to == m.to);
                                assert(!q.is_checkmate() && !q.has_legal_en_passant());
                                ++forced_rep_keep;

                                auto [mp, shape] = min_blocked_pawns_clean(q);
                                assert(mp >= 12 && mp <= 15);
                                forced_by_minp[mp]++;
                                if (in_pos) forced_by_minp_pos[mp]++;

                                PieceType ratk = a.piece_type_at(n.from);
                                if (mp >= 14) {
                                    std::string cat;
                                    if (mp == 14) {
                                        assert(ratk == PAWN);
                                        cat = (a.turn == WHITE ? "L_PZ_x_O" : "U_PZ_x_O");
                                    } else {
                                        assert(mp == 15);
                                        if (ratk != PAWN) cat = "O_x_N";
                                        else cat = "U_origU_Y_x_O";
                                    }
                                    forced_14_15_detail[std::to_string(mp) + ":" + cat]++;
                                    continue;
                                }
                                if (mp == 12) {
                                    assert(a.turn == WHITE && ratk == PAWN &&
                                           (n.from % 8) == (y % 8) && (n.to % 8) == (x % 8));
                                    continue;
                                }
                                // mp == 13!
                                assert(mp == 13 && shape == TARGET_SHAPE);
                                assert(a.turn == WHITE && ratk == PAWN);
                                forced_13_total++;
                                if (in_pos) forced_13_reach++; else forced_13_unreach++;

                                std::string cls = ((n.from % 8) == (y % 8)) ? "ClassB_Y->W" : "ClassA_Z->X";
                                forced_13_sub[cls + "_" + square_name(x) + square_name(y) + "_" +
                                              square_name(n.from) + square_name(n.to)]++;

                                CertGameKey fk{q.board_fen(), color_to_py_turn(q.turn), q.castling_corners_bb()};
                                auto it_f = forced_clk.find(fk);
                                assert(it_f != forced_clk.end());
                                if (it_f->second[0] == 0 && it_f->second[1] == 0) {
                                    forced_13_clk0++;
                                } else {
                                    assert(!in_pos);
                                    assert(it_f->second[0] <= 1 && it_f->second[1] <= 1);
                                    forced_13_unreach_clk1++;
                                    unreach_fide_forced_parents.insert(line);
                                }
                            }
                        }
                    }
                }
            }
        }
        per_tag_audit[tag] = {tag_quiet, tag_forced};
    }

    auto elapsed = std::chrono::duration<double>(std::chrono::steady_clock::now() - t0).count();

    std::cout << "\n[3/6] Exhaustive Clean-Room Enumeration Summary (" << std::fixed << std::setprecision(2) << elapsed << "s):\n";
    std::cout << "  vleft_total=" << vleft_total << ", pos_total=" << pos_total << ", unreachable=" << (vleft_total - pos_total) << "\n";
    std::cout << "  direct_cap_keep=" << direct_cap_keep << ", direct_cap_lose=" << direct_cap_lose << "\n";
    std::cout << "  quiet_keep=" << quiet_keep << ", quiet_lose=" << quiet_lose
              << ", quiet_check_total=" << quiet_check_total
              << ", quiet_checkmate=" << quiet_checkmate << ", quiet_stalemate=" << quiet_stalemate << "\n";
    std::cout << "  forced_checks_total=" << forced_checks_total << " (reach=" << forced_checks_reach << ")\n";
    std::cout << "  forced_rep_keep=" << forced_rep_keep << ", forced_rep_lose=" << forced_rep_lose << "\n";

    std::cout << "\n  Per-tag quiet & forced (compare audit.log):\n";
    for (const auto& [tg, pr] : per_tag_audit) {
        std::cout << "    " << tg << ": reply=" << pr.first << ", forced=" << pr.second << "\n";
    }

    std::cout << "\n  Direct captures by min_blocked_pawns (vleft / pos):\n";
    for (const auto& [mp, cnt] : direct_by_minp) {
        std::cout << "    mp=" << mp << ": " << cnt << " / " << direct_by_minp_pos[mp] << "\n";
    }
    std::cout << "  Direct mp>=14 detail:\n";
    for (const auto& [k, v] : direct_14_16_detail) std::cout << "    " << k << ": " << v << "\n";

    std::cout << "\n  Direct 13p subcases (total=" << direct_13_total << ", reach=" << direct_13_reach << ", unreach=" << direct_13_unreach << "):\n";
    for (const auto& [k, v] : direct_13_sub) std::cout << "    " << k << ": " << v << "\n";
    std::cout << "  Direct 13p FIDE breakdown: forced3=" << forced3_total << " (reach=" << forced3_reach << ")"
              << ", rem_clk0=" << direct_13_rem_clk0
              << ", nxp_clk0=" << direct_13_nxp_clk0
              << ", kf2_depth1=" << kf2_total << " (reach=" << kf2_reach << ")"
              << ", unreach_clkpos=" << direct_13_unreach_clkpos << "\n";

    std::cout << "\n[4/6] RUTHLESS forced3 AUDIT (" << forced3_total << " branches):\n";
    std::cout << "  checkmate_bugs=" << forced3_checkmate_bugs
              << ", quiet_nonking_escapes=" << forced3_quiet_nonking_escapes
              << ", quiet_king_escapes_WITHOUT_reserved_rights=" << forced3_quiet_king_escapes_without_rights << "\n";
    std::cout << "  By tag:";
    for (const auto& [tg, cnt] : forced3_by_tag) std::cout << " " << tg << "=" << cnt;
    std::cout << "\n  Reply breakdown across all " << forced3_total << " forced3 positions:\n";
    for (const auto& [k, v] : forced3_reply_types) std::cout << "    " << k << ": " << v << "\n";

    std::cout << "\n[5/6] RUTHLESS direct_kf2_fide AUDIT (" << kf2_total << " branches):\n";
    std::cout << "  By tag:";
    for (const auto& [tg, cnt] : kf2_by_tag) std::cout << " " << tg << "=" << cnt;
    std::cout << "\n  ALL legal replies from the " << kf2_total << " check positions:\n";
    for (const auto& [k, v] : kf2_all_replies_breakdown) std::cout << "    " << k << ": " << v << "\n";
    std::cout << "  FIDE 5-fold splice audit on direct_kf2_fide.cert:\n";
    std::cout << "    clk==0 (100% verbatim splice-safe): " << kf2_clk0 << "\n";
    std::cout << "    clk==1 total: " << kf2_clk1 << "\n";
    std::cout << "      of which prev_pos == a (board+turn match): " << kf2_clk1_prev_matches_a << "\n";
    std::cout << "      of which prev_pos != a AND prev_cr == end_cr AND prev_ep == NO_SQ (needs suffix loop-erasure!): "
              << kf2_clk1_prev_same_cr_diff_board << "\n";

    std::cout << "\n[6/6] Forced-Knight-Check Replies by min_blocked_pawns (vleft / pos):\n";
    for (const auto& [mp, cnt] : forced_by_minp) {
        std::cout << "    mp=" << mp << ": " << cnt << " / " << forced_by_minp_pos[mp] << "\n";
    }
    std::cout << "  Forced mp>=14 detail:\n";
    for (const auto& [k, v] : forced_14_15_detail) std::cout << "    " << k << ": " << v << "\n";
    std::cout << "  Forced 13p subcases (total=" << forced_13_total << ", reach=" << forced_13_reach << ", unreach=" << forced_13_unreach << "):\n";
    for (const auto& [k, v] : forced_13_sub) std::cout << "    " << k << ": " << v << "\n";
    std::cout << "  Forced 13p FIDE breakdown: clk0=" << forced_13_clk0 << ", unreach_clk1=" << forced_13_unreach_clk1 << "\n";
    std::cout << "  Distinct unreachable parents causing FIDE clk>0: direct=" << unreach_fide_direct_parents.size()
              << ", forced=" << unreach_fide_forced_parents.size() << "\n";

    // Hard final assertions matching every single reported total!
    assert(vleft_total == 28216);
    assert(pos_total == 28038);
    assert(direct_cap_keep == 84931);
    assert(direct_cap_lose == 7846);
    assert(quiet_keep == 477555);
    assert(forced_checks_total == 14134);
    assert(forced_checks_reach == 14010);
    assert(forced_rep_keep == 24654);
    assert(forced_rep_lose == 800);
    assert(direct_13_total == 38230);
    assert(direct_13_reach == 37919);
    assert(forced3_total == 9457);
    assert(forced3_reach == 9423);
    assert(forced3_checkmate_bugs == 0);
    assert(forced3_quiet_nonking_escapes == 0);
    assert(forced3_quiet_king_escapes_without_rights == 0);
    assert(kf2_total == 626);
    assert(kf2_reach == 616);
    assert(direct_13_rem_clk0 == 27506);
    assert(direct_13_nxp_clk0 == 626);
    assert(direct_13_unreach_clkpos == 15);
    assert(forced_13_total == 5198);
    assert(forced_13_reach == 5150);
    assert(forced_13_clk0 == 5177);
    assert(forced_13_unreach_clk1 == 21);

    std::cout << "\nALL CLEAN-ROOM C++20 ASSERTIONS PASSED!\n";
    return 0;
}
