#include "/Users/computer/checkmate-work/tracks/t20_cleanroom_qc/clean_chess.hpp"
#include <omp.h>

#include <algorithm>
#include <array>
#include <atomic>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <map>
#include <mutex>
#include <set>
#include <sstream>
#include <string>
#include <unordered_map>
#include <unordered_set>
#include <vector>

using namespace clean_chess;
namespace fs = std::filesystem;

static constexpr int OFF_FILE[7] = {1, 6, 3, 0, 7, 2, 5};
static constexpr PieceType OFF_TYP[7] = {KNIGHT, KNIGHT, QUEEN, ROOK, ROOK, BISHOP, BISHOP};

static inline int mir_sq(int s) noexcept { return s ^ 7; }
static inline int flip_rank_sq(int s) noexcept { return s ^ 56; }

static inline Move mir_move(Move m) noexcept {
    return Move(mir_sq(m.from), mir_sq(m.to), static_cast<PieceType>(m.promo));
}

static inline Move flip_rank_move(Move m) noexcept {
    return Move(flip_rank_sq(m.from), flip_rank_sq(m.to), static_cast<PieceType>(m.promo));
}

static inline bool is_valid_base_code(uint64_t code) noexcept {
    uint8_t hw = code & 0xFF;
    uint8_t hb = (code >> 8) & 0xFF;
    uint8_t offW = (code >> 16) & 0xFF;
    uint8_t offB = (code >> 24) & 0xFF;
    uint8_t exW = (code >> 32) & 0xFF;
    uint8_t exB = (code >> 40) & 0xFF;
    uint8_t wp = hw | exW;
    uint8_t bp = hb | exB;
    if (wp == 0xFF || bp == 0xFF) return false;
    if ((offW & 0x64) == 0x64 && (wp & 0x5A) == 0x5A) return false;
    if ((offB & 0x64) == 0x64 && (bp & 0x5A) == 0x5A) return false;
    return true;
}

static Position expected_base_pos(uint64_t code, bool mirrored) {
    uint8_t hw = code & 0xFF;
    uint8_t hb = (code >> 8) & 0xFF;
    uint8_t offW = (code >> 16) & 0xFF;
    uint8_t offB = (code >> 24) & 0xFF;
    uint8_t exW = (code >> 32) & 0xFF;
    uint8_t exB = (code >> 40) & 0xFF;

    Position p = Position::empty();
    auto put = [&](int sq, Color c, PieceType pt) {
        p.put_piece(mirrored ? mir_sq(sq) : sq, c, pt);
    };
    put(E1, WHITE, KING);
    put(E8, BLACK, KING);
    for (int f = 0; f < 8; ++f) {
        if ((hw | exW) & (1u << f)) put(make_sq(f, 1), WHITE, PAWN);
        if ((hb | exB) & (1u << f)) put(make_sq(f, 6), BLACK, PAWN);
    }
    for (int i = 0; i < 7; ++i) {
        if (offW & (1u << i)) put(make_sq(OFF_FILE[i], 0), WHITE, OFF_TYP[i]);
        if (offB & (1u << i)) put(make_sq(OFF_FILE[i], 7), BLACK, OFF_TYP[i]);
    }
    p.turn = WHITE;
    p.castling = CR_NONE;
    p.ep_square = NO_SQ;
    p.halfmove_clock = 0;
    return p;
}

static std::vector<Move> make_black_first_twin(const std::vector<Move>& w_moves) {
    // Move 0 must be White double push f0:2 -> f0:4
    int f0 = sq_file(w_moves[0].from);
    std::vector<Move> bf;
    bf.reserve(w_moves.size() + 3);
    bf.push_back(Move(G1, F3));
    bf.push_back(Move(make_sq(f0, 6), make_sq(f0, 5)));
    bf.push_back(Move(F3, G1));
    bf.push_back(Move(make_sq(f0, 5), make_sq(f0, 4)));
    for (size_t i = 1; i < w_moves.size(); ++i) {
        bf.push_back(flip_rank_move(w_moves[i]));
    }
    return bf;
}

struct FullReplayResult {
    bool ok = false;
    std::string err;
    uint16_t max_hm = 0;
    int max_rep = 1;
    uint16_t splice_hm = 0;
    bool cross_stage_rep = false;
};

static FullReplayResult replay_full_mate_game(
    const std::vector<Move>& moves,
    const std::string& expected_board_fen,
    Color expected_winner,
    size_t splice_ply = 0
) {
    FullReplayResult r;
    Game g(Position::startpos());
    std::unordered_set<StateKey, StateKeyHash> pre_splice_keys;
    if (splice_ply > 0) pre_splice_keys.insert(g.pos.state_key());

    for (size_t i = 0; i < moves.size(); ++i) {
        if (!g.pos.is_legal(moves[i])) {
            r.err = "Illegal move " + moves[i].to_uci() + " at ply " + std::to_string(i) + " in " + g.pos.fen();
            return r;
        }
        g.push(moves[i]);
        bool is_last = (i + 1 == moves.size());
        if (splice_ply > 0) {
            if (i + 1 <= splice_ply) {
                pre_splice_keys.insert(g.pos.state_key());
                if (i + 1 == splice_ply) r.splice_hm = g.pos.halfmove_clock;
            } else {
                if (pre_splice_keys.count(g.pos.state_key())) {
                    r.cross_stage_rep = true;
                }
            }
        }
        if (!is_last) {
            if (g.is_automatic_game_over()) {
                r.err = "Premature automatic game over at ply " + std::to_string(i) +
                        " (hm=" + std::to_string(g.pos.halfmove_clock) +
                        ", rep=" + std::to_string(g.current_repetition_count()) +
                        ", insuff=" + std::to_string(g.pos.is_insufficient_material()) +
                        ", legal=" + std::to_string(g.pos.has_any_legal_move()) + ") in " + g.pos.fen();
                return r;
            }
        } else {
            // FIDE checkmate takes precedence over 75-move/5-fold on mating ply
            if (!g.pos.is_checkmate()) {
                r.err = "Final position is NOT checkmate: " + g.pos.fen();
                return r;
            }
            if (g.pos.turn != !expected_winner) {
                r.err = "Wrong loser turn at final mate: " + g.pos.fen();
                return r;
            }
            if (g.pos.board_fen() != expected_board_fen) {
                r.err = "Final board FEN mismatch: got " + g.pos.board_fen() + " vs expected " + expected_board_fen;
                return r;
            }
        }
    }
    r.ok = true;
    r.max_hm = g.max_clock_seen;
    r.max_rep = g.max_rep_seen;
    return r;
}

int main() {
    omp_set_num_threads(4);
    const std::string t15_dir = "/Users/computer/checkmate-work/tracks/t15_six_pawn";

    std::cout << "=== SA-57 Clean-Room C++20 Replay Audit (clean_chess.hpp, ZERO python-chess) ===\n";

    // 0. Engine sanity perft check
    {
        Position sp = Position::startpos();
        uint64_t p1 = sp.perft(1), p2 = sp.perft(2), p3 = sp.perft(3), p4 = sp.perft(4);
        Position kp = Position::from_fen("r3k2r/p1ppqpb1/bn2pnp1/3PN3/1p2P3/2N2Q1p/PPPBBPPP/R3K2R w KQkq - 0 1");
        uint64_t kp1 = kp.perft(1), kp2 = kp.perft(2);
        std::cout << "[0] clean_chess.hpp perft sanity: startpos=" << p1 << "," << p2 << "," << p3 << "," << p4
                  << " kiwipete=" << kp1 << "," << kp2 << "\n";
        if (p1 != 20 || p2 != 400 || p3 != 8902 || p4 != 197281 || kp1 != 48 || kp2 != 2039) {
            std::cerr << "FATAL: clean_chess.hpp perft mismatch!\n";
            return 1;
        }
    }

    // 1. Load bases_6p_all_valid.txt
    std::unordered_set<uint64_t> valid_codes;
    size_t invalid_in_valid_file = 0;
    {
        std::ifstream f(t15_dir + "/bases_6p_all_valid.txt");
        if (!f) { std::cerr << "Cannot open bases_6p_all_valid.txt\n"; return 1; }
        uint64_t c; int a1, a2, a3, a4, a5, a6;
        while (f >> c >> a1 >> a2 >> a3 >> a4 >> a5 >> a6) {
            valid_codes.insert(c);
            if (!is_valid_base_code(c)) ++invalid_in_valid_file;
        }
    }
    std::cout << "[1] bases_6p_all_valid.txt: " << valid_codes.size()
              << " unique codes, invalid=" << invalid_in_valid_file << "\n" << std::flush;

    // 2. Load ALL 143,930 base prefixes from base_games_6p_all.txt
    struct BaseRec {
        uint64_t code;
        int mir;
        std::vector<Move> moves;
    };
    std::vector<BaseRec> base_recs;
    base_recs.reserve(145000);
    std::unordered_map<uint64_t, size_t> base_idx_L, base_idx_R;
    {
        std::ifstream f(t15_dir + "/base_games_6p_all.txt");
        if (!f) { std::cerr << "Cannot open base_games_6p_all.txt\n"; return 1; }
        std::string line;
        while (std::getline(f, line)) {
            if (line.empty()) continue;
            std::istringstream iss(line);
            uint64_t code; int mir;
            if (!(iss >> code >> mir)) continue;
            BaseRec rec;
            rec.code = code;
            rec.mir = mir;
            std::string u;
            while (iss >> u) rec.moves.push_back(Move::from_uci(u));
            size_t idx = base_recs.size();
            if (mir == 0) base_idx_L[code] = idx;
            else base_idx_R[code] = idx;
            base_recs.push_back(std::move(rec));
        }
    }
    size_t missing_L = 0, missing_R = 0;
    for (uint64_t c : valid_codes) {
        if (!base_idx_L.count(c)) ++missing_L;
        if (!base_idx_R.count(c)) ++missing_R;
    }
    std::cout << "[2] base_games_6p_all.txt loaded: " << base_recs.size()
              << " records (L=" << base_idx_L.size() << ", R=" << base_idx_R.size()
              << ", missing_L=" << missing_L << ", missing_R=" << missing_R << ")\n" << std::flush;

    // Replay ALL 143,930 x 2 = 287,860 base prefix games in clean_chess.hpp!
    double t0 = omp_get_wtime();
    std::atomic<uint64_t> base_ok_W{0}, base_ok_B{0}, base_fail{0};
    std::atomic<uint64_t> final_hm_nonzero{0}, final_ep_raw_set{0}, final_in_check{0}, final_no_moves{0};
    std::atomic<uint64_t> hm_ge_140{0}, hm_ge_145{0}, hm_eq_149{0}, hm_ge_150{0};
    std::atomic<uint16_t> global_max_hm_W{0}, global_max_hm_B{0};
    std::atomic<int> global_max_rep_W{0}, global_max_rep_B{0};
    std::mutex mtx;
    std::vector<std::string> base_errors;
    std::vector<std::string> high_hm_examples;

    auto update_max_u16 = [](std::atomic<uint16_t>& a, uint16_t v) {
        uint16_t cur = a.load();
        while (v > cur && !a.compare_exchange_weak(cur, v)) {}
    };
    auto update_max_int = [](std::atomic<int>& a, int v) {
        int cur = a.load();
        while (v > cur && !a.compare_exchange_weak(cur, v)) {}
    };

    #pragma omp parallel for schedule(dynamic, 256)
    for (size_t i = 0; i < base_recs.size(); ++i) {
        const auto& rec = base_recs[i];
        Position tgt = expected_base_pos(rec.code, rec.mir != 0);
        Position tgt_bf = tgt.mirror();

        auto record_err = [&](const std::string& msg) {
            base_fail.fetch_add(1);
            std::lock_guard<std::mutex> lk(mtx);
            if (base_errors.size() < 30) base_errors.push_back(msg);
        };

        if (rec.moves.empty()) {
            record_err("Empty move list code=" + std::to_string(rec.code));
            continue;
        }
        Move m0 = rec.moves[0];
        if (sq_rank(m0.from) != 1 || sq_rank(m0.to) != 3 || sq_file(m0.from) != sq_file(m0.to) || m0.promo != NONE) {
            record_err("Bad m0=" + m0.to_uci() + " code=" + std::to_string(rec.code));
            continue;
        }

        // White-first prefix
        {
            Game g(Position::startpos());
            bool ok = true;
            for (size_t k = 0; k < rec.moves.size(); ++k) {
                if (!g.pos.is_legal(rec.moves[k])) {
                    record_err("W illegal move at ply " + std::to_string(k) + " code=" + std::to_string(rec.code) + " mir=" + std::to_string(rec.mir));
                    ok = false; break;
                }
                g.push(rec.moves[k]);
                if (g.is_automatic_game_over()) {
                    record_err("W auto game-over at ply " + std::to_string(k) + " hm=" + std::to_string(g.pos.halfmove_clock) +
                               " rep=" + std::to_string(g.current_repetition_count()) + " code=" + std::to_string(rec.code));
                    ok = false; break;
                }
            }
            if (ok) {
                if (g.pos.board_fen() != tgt.board_fen() || g.pos.turn != WHITE || g.pos.castling != CR_NONE || g.pos.has_legal_en_passant()) {
                    record_err("W final state mismatch code=" + std::to_string(rec.code) + " mir=" + std::to_string(rec.mir) +
                               " got=" + g.pos.fen() + " exp=" + tgt.fen());
                    ok = false;
                }
                if (g.pos.halfmove_clock != 0) {
                    final_hm_nonzero.fetch_add(1);
                    record_err("W final hm != 0 (" + std::to_string(g.pos.halfmove_clock) + ") code=" + std::to_string(rec.code));
                    ok = false;
                }
                if (g.pos.ep_square != NO_SQ) final_ep_raw_set.fetch_add(1);
                if (g.pos.in_check(WHITE) || g.pos.in_check(BLACK)) {
                    final_in_check.fetch_add(1);
                    record_err("W final BASE in check! code=" + std::to_string(rec.code) + " fen=" + g.pos.fen());
                    ok = false;
                }
                if (!g.pos.has_any_legal_move()) {
                    final_no_moves.fetch_add(1);
                    ok = false;
                }
                if (g.max_clock_seen >= 140) hm_ge_140.fetch_add(1);
                if (g.max_clock_seen >= 145) hm_ge_145.fetch_add(1);
                if (g.max_clock_seen == 149) {
                    hm_eq_149.fetch_add(1);
                    std::lock_guard<std::mutex> lk(mtx);
                    if (high_hm_examples.size() < 10) {
                        high_hm_examples.push_back("code=" + std::to_string(rec.code) + " mir=" + std::to_string(rec.mir) +
                                                   " plies=" + std::to_string(rec.moves.size()) +
                                                   " max_hm=" + std::to_string(g.max_clock_seen) +
                                                   " final_hm=" + std::to_string(g.pos.halfmove_clock) +
                                                   " last_move=" + rec.moves.back().to_uci() +
                                                   " max_rep=" + std::to_string(g.max_rep_seen));
                    }
                }
                if (g.max_clock_seen >= 150) hm_ge_150.fetch_add(1);
                update_max_u16(global_max_hm_W, g.max_clock_seen);
                update_max_int(global_max_rep_W, g.max_rep_seen);
                if (ok) base_ok_W.fetch_add(1);
            }
        }

        // Black-first 4-ply twin prefix
        {
            auto bf_moves = make_black_first_twin(rec.moves);
            Game g(Position::startpos());
            bool ok = true;
            for (size_t k = 0; k < bf_moves.size(); ++k) {
                if (!g.pos.is_legal(bf_moves[k])) {
                    record_err("B illegal move at ply " + std::to_string(k) + " code=" + std::to_string(rec.code) + " mir=" + std::to_string(rec.mir));
                    ok = false; break;
                }
                g.push(bf_moves[k]);
                if (g.is_automatic_game_over()) {
                    record_err("B auto game-over at ply " + std::to_string(k) + " hm=" + std::to_string(g.pos.halfmove_clock) +
                               " rep=" + std::to_string(g.current_repetition_count()) + " code=" + std::to_string(rec.code));
                    ok = false; break;
                }
            }
            if (ok) {
                if (g.pos.board_fen() != tgt_bf.board_fen() || g.pos.turn != BLACK || g.pos.castling != CR_NONE ||
                    g.pos.has_legal_en_passant() || g.pos.halfmove_clock != 0) {
                    record_err("B final state mismatch code=" + std::to_string(rec.code) + " mir=" + std::to_string(rec.mir));
                    ok = false;
                }
                update_max_u16(global_max_hm_B, g.max_clock_seen);
                update_max_int(global_max_rep_B, g.max_rep_seen);
                if (ok) base_ok_B.fetch_add(1);
            }
        }
    }
    double t1 = omp_get_wtime();
    std::cout << "  Base Prefixes Verified: W=" << base_ok_W.load() << "/" << base_recs.size()
              << ", B=" << base_ok_B.load() << "/" << base_recs.size()
              << " (total=" << (base_ok_W.load() + base_ok_B.load()) << "/" << (base_recs.size() * 2)
              << ", fails=" << base_fail.load() << ") in " << std::fixed << std::setprecision(2) << (t1 - t0) << "s\n";
    std::cout << "  Base Clock/Rep/End Stats: max_hm_W=" << global_max_hm_W.load()
              << ", max_hm_B=" << global_max_hm_B.load()
              << ", max_rep_W=" << global_max_rep_W.load()
              << ", max_rep_B=" << global_max_rep_B.load()
              << ", final_hm_nonzero=" << final_hm_nonzero.load()
              << ", final_ep_raw_set=" << final_ep_raw_set.load()
              << ", final_in_check=" << final_in_check.load()
              << ", final_no_moves=" << final_no_moves.load() << "\n";
    std::cout << "  Base High-HM Distribution (W prefixes): >=140: " << hm_ge_140.load()
              << ", >=145: " << hm_ge_145.load()
              << ", ==149: " << hm_eq_149.load()
              << ", >=150: " << hm_ge_150.load() << "\n";
    for (const auto& ex : high_hm_examples) std::cout << "    [hm==149] " << ex << "\n";
    for (const auto& er : base_errors) std::cout << "    [BASE_ERR] " << er << "\n";
    std::cout << std::flush;

    // 3. Replay ALL 16 extreme 15-capture 6v0 games (games_6v0_15cap.txt)
    {
        std::ifstream f(t15_dir + "/games_6v0_15cap.txt");
        if (!f) { std::cerr << "Cannot open games_6v0_15cap.txt\n"; return 1; }
        std::string line;
        int ok15 = 0, fail15 = 0;
        uint16_t max_hm_15 = 0;
        int max_rep_15 = 1;
        std::set<std::string> unique_fens_15;
        while (std::getline(f, line)) {
            if (line.empty()) continue;
            size_t bar = line.find(" | ");
            std::string fen_part = line.substr(0, bar);
            std::string board_fen = fen_part.substr(0, fen_part.find(' '));
            unique_fens_15.insert(board_fen);
            std::istringstream iss(line.substr(bar + 3));
            std::vector<Move> mv;
            std::string u;
            while (iss >> u) mv.push_back(Move::from_uci(u));

            auto rW = replay_full_mate_game(mv, board_fen, WHITE);
            if (rW.ok) { ++ok15; max_hm_15 = std::max(max_hm_15, rW.max_hm); max_rep_15 = std::max(max_rep_15, rW.max_rep); }
            else { ++fail15; std::cout << "    [15CAP_ERR W] " << rW.err << "\n"; }

            auto mvB = make_black_first_twin(mv);
            std::string board_fen_B = Position::from_fen(fen_part).mirror().board_fen();
            auto rB = replay_full_mate_game(mvB, board_fen_B, BLACK);
            if (rB.ok) { ++ok15; max_hm_15 = std::max(max_hm_15, rB.max_hm); max_rep_15 = std::max(max_rep_15, rB.max_rep); }
            else { ++fail15; std::cout << "    [15CAP_ERR B] " << rB.err << "\n"; }
        }
        std::cout << "[3] games_6v0_15cap.txt: " << ok15 << "/16 games PASS (fail=" << fail15
                  << ", unique_W_fens=" << unique_fens_15.size()
                  << ", max_hm=" << max_hm_15 << ", max_rep=" << max_rep_15 << ")\n" << std::flush;
    }

    // 4. Replay ALL 52 PGNs in Six-Pawn-Witnesses.pgn
    {
        auto pgns = parse_pgn_file(t15_dir + "/Six-Pawn-Witnesses.pgn");
        int ok_pgn = 0, fail_pgn = 0;
        uint16_t max_hm_pgn = 0;
        int max_rep_pgn = 1;
        for (size_t gi = 0; gi < pgns.size(); ++gi) {
            const auto& pg = pgns[gi];
            Game g(Position::startpos());
            bool ok = true;
            for (size_t k = 0; k < pg.san_moves.size(); ++k) {
                try {
                    g.push_san(pg.san_moves[k]);
                } catch (const std::exception& e) {
                    std::cout << "    [PGN_ERR #" << gi << "] " << e.what() << "\n";
                    ok = false; break;
                }
                if (k + 1 < pg.san_moves.size()) {
                    if (g.is_automatic_game_over()) {
                        std::cout << "    [PGN_ERR #" << gi << "] premature auto game over at ply " << k << "\n";
                        ok = false; break;
                    }
                } else {
                    if (!g.pos.is_checkmate()) {
                        std::cout << "    [PGN_ERR #" << gi << "] not checkmate\n";
                        ok = false; break;
                    }
                }
            }
            if (ok) {
                std::string res = g.outcome_string();
                auto it_res = pg.headers.find("Result");
                auto it_ply = pg.headers.find("PlyCount");
                auto it_mhm = pg.headers.find("MaxHalfmoveClock");
                auto it_fen = pg.headers.find("FinalFEN");
                if (it_res != pg.headers.end() && it_res->second != res) {
                    std::cout << "    [PGN_HDR_ERR #" << gi << "] Result mismatch\n"; ok = false;
                }
                if (it_ply != pg.headers.end() && std::stoi(it_ply->second) != g.ply_count) {
                    std::cout << "    [PGN_HDR_ERR #" << gi << "] PlyCount mismatch\n"; ok = false;
                }
                if (it_mhm != pg.headers.end() && std::stoi(it_mhm->second) != g.max_clock_seen) {
                    std::cout << "    [PGN_HDR_ERR #" << gi << "] MaxHalfmoveClock mismatch: hdr=" << it_mhm->second << " got=" << g.max_clock_seen << "\n"; ok = false;
                }
                if (it_fen != pg.headers.end() && it_fen->second != g.pos.fen()) {
                    std::cout << "    [PGN_HDR_ERR #" << gi << "] FinalFEN mismatch: hdr=" << it_fen->second << " got=" << g.pos.fen() << "\n"; ok = false;
                }
            }
            if (ok) {
                ++ok_pgn;
                max_hm_pgn = std::max(max_hm_pgn, g.max_clock_seen);
                max_rep_pgn = std::max(max_rep_pgn, g.max_rep_seen);
            } else {
                ++fail_pgn;
            }
        }
        std::cout << "[4] Six-Pawn-Witnesses.pgn: " << ok_pgn << "/" << pgns.size()
                  << " PGN games PASS (fail=" << fail_pgn
                  << ", max_hm=" << max_hm_pgn << ", max_rep=" << max_rep_pgn << ")\n" << std::flush;
    }

    // 5. Replay ALL 6-pawn sample files (4 symmetry games each = 4,880 games!)
    {
        std::vector<std::string> sample_files;
        for (const auto& entry : fs::directory_iterator(t15_dir)) {
            std::string fn = entry.path().filename().string();
            if (fn.rfind("samples_", 0) == 0 && fn.size() >= 4 && fn.substr(fn.size() - 4) == ".txt") {
                if (fn.find("4p") != std::string::npos || fn.find("5p") != std::string::npos) continue;
                sample_files.push_back(entry.path().string());
            }
        }
        std::sort(sample_files.begin(), sample_files.end());

        struct SampleItem {
            std::string file;
            uint64_t code;
            std::string target_fen;
            std::vector<Move> cont;
        };
        std::vector<SampleItem> samples;
        for (const auto& sf : sample_files) {
            std::ifstream f(sf);
            std::string line;
            while (std::getline(f, line)) {
                if (line.empty()) continue;
                size_t b1 = line.find(" | ");
                size_t b2 = line.find(" | ", b1 + 3);
                if (b1 == std::string::npos || b2 == std::string::npos) continue;
                SampleItem it;
                it.file = fs::path(sf).filename().string();
                std::istringstream hss(line.substr(0, b1));
                int w, b_cnt;
                hss >> w >> b_cnt >> it.code;
                std::string fpart = line.substr(b1 + 3, b2 - (b1 + 3));
                it.target_fen = fpart.substr(0, fpart.find(' '));
                std::istringstream mss(line.substr(b2 + 3));
                std::string u;
                while (mss >> u) it.cont.push_back(Move::from_uci(u));
                samples.push_back(std::move(it));
            }
        }

        std::atomic<uint64_t> s_ok{0}, s_fail{0}, s_cross_rep{0}, s_splice_hm_nz{0};
        std::atomic<uint16_t> s_max_hm{0}, s_max_cont_hm{0};
        std::atomic<int> s_max_rep{0};
        std::vector<std::string> s_errors;

        #pragma omp parallel for schedule(dynamic, 16)
        for (size_t i = 0; i < samples.size(); ++i) {
            const auto& it = samples[i];
            auto itL = base_idx_L.find(it.code);
            auto itR = base_idx_R.find(it.code);
            if (itL == base_idx_L.end() || itR == base_idx_R.end()) {
                s_fail.fetch_add(4);
                std::lock_guard<std::mutex> lk(mtx);
                if (s_errors.size() < 20) s_errors.push_back("Missing base code=" + std::to_string(it.code) + " in " + it.file);
                continue;
            }
            const auto& pL = base_recs[itL->second].moves;
            const auto& pR = base_recs[itR->second].moves;

            // Check continuation-only max_hm from BASE
            {
                Game gc(expected_base_pos(it.code, false));
                for (Move m : it.cont) gc.push(m);
                update_max_u16(s_max_cont_hm, gc.max_clock_seen);
            }

            Position p_tgt = Position::from_fen(it.target_fen + " b - - 0 1");
            std::string fen_W_L = p_tgt.board_fen();
            std::string fen_B_L = p_tgt.mirror().board_fen();
            std::string fen_W_R = p_tgt.flip_horizontal().board_fen();
            std::string fen_B_R = p_tgt.flip_horizontal().mirror().board_fen();

            std::vector<Move> cont_R, cont_B_L, cont_B_R;
            cont_R.reserve(it.cont.size());
            cont_B_L.reserve(it.cont.size());
            cont_B_R.reserve(it.cont.size());
            for (Move m : it.cont) {
                cont_R.push_back(mir_move(m));
                cont_B_L.push_back(flip_rank_move(m));
                cont_B_R.push_back(flip_rank_move(mir_move(m)));
            }

            auto run_one = [&](const std::vector<Move>& pre, const std::vector<Move>& cont,
                               const std::string& exp_fen, Color win, const char* tag) {
                std::vector<Move> full = pre;
                full.insert(full.end(), cont.begin(), cont.end());
                auto r = replay_full_mate_game(full, exp_fen, win, pre.size());
                if (r.ok) {
                    s_ok.fetch_add(1);
                    update_max_u16(s_max_hm, r.max_hm);
                    update_max_int(s_max_rep, r.max_rep);
                    if (r.cross_stage_rep) s_cross_rep.fetch_add(1);
                    if (r.splice_hm != 0) s_splice_hm_nz.fetch_add(1);
                } else {
                    s_fail.fetch_add(1);
                    std::lock_guard<std::mutex> lk(mtx);
                    if (s_errors.size() < 20) s_errors.push_back(std::string(tag) + " (" + it.file + "): " + r.err);
                }
            };

            run_one(pL, it.cont, fen_W_L, WHITE, "W_L");
            run_one(make_black_first_twin(pL), cont_B_L, fen_B_L, BLACK, "B_L");
            run_one(pR, cont_R, fen_W_R, WHITE, "W_R");
            run_one(make_black_first_twin(pR), cont_B_R, fen_B_R, BLACK, "B_R");
        }
        std::cout << "[5] 6P Sample Spliced Full Games (" << sample_files.size() << " files, " << samples.size()
                  << " sample pairs -> " << (samples.size() * 4) << " full games): PASS=" << s_ok.load()
                  << ", FAIL=" << s_fail.load()
                  << ", max_full_hm=" << s_max_hm.load()
                  << ", max_cont_hm=" << s_max_cont_hm.load()
                  << ", max_rep=" << s_max_rep.load()
                  << ", cross_stage_rep=" << s_cross_rep.load()
                  << ", splice_hm_nonzero=" << s_splice_hm_nz.load() << "\n";
        for (const auto& er : s_errors) std::cout << "    [SAMPLE_ERR] " << er << "\n";
    }

    return (base_fail.load() == 0 && invalid_in_valid_file == 0 && missing_L == 0 && missing_R == 0) ? 0 : 1;
}
