#ifdef NDEBUG
#error Assertions required for clean-room audit
#endif

#include "/Users/computer/checkmate-work/tracks/t20_cleanroom_qc/clean_chess.hpp"

#include <atomic>
#include <cassert>
#include <chrono>
#include <cstdint>
#include <fstream>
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

static std::vector<std::string> split_ws(const std::string& s) {
    std::vector<std::string> out;
    std::istringstream iss(s);
    std::string tok;
    while (iss >> tok) out.push_back(tok);
    return out;
}

static std::vector<std::string> split_pipe(const std::string& s) {
    std::vector<std::string> out;
    size_t pos = 0;
    while (true) {
        size_t next = s.find(" | ", pos);
        if (next == std::string::npos) {
            out.push_back(s.substr(pos));
            break;
        }
        out.push_back(s.substr(pos, next - pos));
        pos = next + 3;
    }
    return out;
}

static std::vector<std::string> read_lines(const std::string& path) {
    std::ifstream in(path);
    if (!in) throw std::runtime_error("Cannot open: " + path);
    std::vector<std::string> lines;
    std::string line;
    while (std::getline(in, line)) {
        if (!line.empty() && line.back() == '\r') line.pop_back();
        if (!line.empty()) lines.push_back(line);
    }
    return lines;
}

static uint8_t expected_rights_after_removing(int sq) {
    uint8_t r = CR_ALL;
    if (sq == A1) r &= ~CR_WQ;
    else if (sq == H1 || sq == F1) r &= ~CR_WK;
    else if (sq == A8) r &= ~CR_BQ;
    else if (sq == H8 || sq == F8) r &= ~CR_BK;
    return r;
}

struct ReplayStats {
    uint64_t games = 0;
    uint64_t j_games = 0;
    uint16_t max_hm = 0;
    uint16_t max_end_hm = 0;
    int max_rep = 0;
    int max_end_rep = 0;
    size_t max_len = 0;
    uint64_t pseudo_ep_end = 0;
    uint64_t extra_rights_end = 0;
};

struct ReplayOneResult {
    uint16_t max_hm = 0;
    uint16_t end_hm = 0;
    int max_rep = 0;
    int end_rep = 0;
    size_t len = 0;
    bool pseudo_ep = false;
    bool extra_rights = false;
};

static ReplayOneResult replay_strict(Color starter, const std::vector<Move>& moves,
                                     const Position& target, bool require_30p = true,
                                     bool require_no_check = true) {
    Position start = Position::startpos();
    start.turn = starter;
    Game g(start);
    assert(g.pos.castling == CR_ALL);
    assert(g.pos.piece_count() == 32);

    for (size_t i = 0; i < moves.size(); ++i) {
        const Move& m = moves[i];
        if (m.promo != NONE) {
            throw std::runtime_error("Promotion found at ply " + std::to_string(i) + ": " + m.to_uci());
        }
        if (!g.pos.is_legal(m)) {
            throw std::runtime_error("Illegal move at ply " + std::to_string(i) + ": " + m.to_uci() +
                                     " in " + g.pos.fen());
        }
        g.push(m);
        if (g.is_automatic_game_over()) {
            throw std::runtime_error("Automatic FIDE game over at ply " + std::to_string(i) +
                                     " outcome=" + g.outcome_string() + " hm=" + std::to_string(g.pos.halfmove_clock) +
                                     " rep=" + std::to_string(g.current_repetition_count()) + " fen=" + g.pos.fen());
        }
        if (g.pos.halfmove_clock >= 150) {
            throw std::runtime_error("75-move clock reached: " + std::to_string(g.pos.halfmove_clock));
        }
        if (g.current_repetition_count() >= 5) {
            throw std::runtime_error("5-fold repetition reached");
        }
    }

    if (!g.pos.is_valid()) {
        throw std::runtime_error("Final position invalid: " + g.pos.fen());
    }
    if (g.pos.clean_castling_rights() != g.pos.castling) {
        throw std::runtime_error("Unclean castling rights at end: " + g.pos.fen());
    }
    if (require_30p && g.pos.piece_count() != 30) {
        throw std::runtime_error("Final piece count != 30: " + std::to_string(g.pos.piece_count()));
    }
    if (g.pos.board_fen() != target.board_fen()) {
        throw std::runtime_error("Board FEN mismatch: got " + g.pos.board_fen() + " expected " + target.board_fen());
    }
    if (g.pos.turn != target.turn) {
        throw std::runtime_error("Turn mismatch in " + target.fen4());
    }
    if ((g.pos.castling & target.castling) != target.castling) {
        throw std::runtime_error("Castling rights mismatch: got " + g.pos.castling_fen() +
                                 " required " + target.castling_fen() + " in " + target.fen4());
    }
    if (g.pos.has_legal_en_passant()) {
        throw std::runtime_error("Legal en passant present at target: " + g.pos.fen());
    }
    if (require_no_check && g.pos.in_check()) {
        throw std::runtime_error("Target in check: " + g.pos.fen());
    }

    ReplayOneResult res;
    res.max_hm = g.max_clock_seen;
    res.end_hm = g.pos.halfmove_clock;
    res.max_rep = g.max_rep_seen;
    res.end_rep = g.current_repetition_count();
    res.len = moves.size();
    res.pseudo_ep = (g.pos.ep_square != NO_SQ);
    res.extra_rights = (g.pos.castling != target.castling);
    return res;
}

using SeedKey = std::tuple<int, int, int>; // (sq, starter==WHITE, end_turn==WHITE)

static std::map<SeedKey, std::vector<Move>> load_and_verify_112_seeds() {
    const std::string remove_path =
        "/Users/computer/checkmate-work/extracted/Knight-Defense/mirror/"
        "Checkmate-47/Checkmate-31-Equality/Checkmate-Four-Diagonals/"
        "Checkmate-Three-Steps/Checkmate-30-Proof/Checkmate-Layers/"
        "Checkmate-31-Proof/Checkmate-32-Proof/remove";

    std::map<SeedKey, std::vector<Move>> seeds;
    uint16_t max_hm = 0;
    int max_rep = 0;

    for (const auto& line : read_lines(remove_path)) {
        auto toks = split_ws(line);
        assert(toks.size() >= 4);
        int sq = parse_square(toks[0]);
        assert(sq != NO_SQ);
        int s_int = std::stoi(toks[1]);
        int t_int = std::stoi(toks[2]);
        Color starter = (s_int == 0) ? WHITE : BLACK;
        Color end_turn = (t_int == 0) ? WHITE : BLACK;

        std::vector<Move> moves;
        for (size_t i = 3; i < toks.size(); ++i) moves.push_back(Move::from_uci(toks[i]));

        // Check first move belongs to starter on startpos
        Position b0 = Position::startpos();
        assert(b0.color_at(moves[0].from) == starter);

        Position goal = Position::startpos();
        goal.remove_piece(sq);
        goal.turn = end_turn;
        goal.castling = (sq == C1) ? CR_NONE : expected_rights_after_removing(sq);

        auto r1 = replay_strict(starter, moves, goal, false, true);
        assert(r1.len == moves.size());
        max_hm = std::max(max_hm, r1.max_hm);
        max_rep = std::max(max_rep, r1.max_rep);

        if (sq != C1) {
            SeedKey k{sq, starter == WHITE ? 1 : 0, end_turn == WHITE ? 1 : 0};
            assert(seeds.find(k) == seeds.end());
            seeds[k] = moves;
        }

        // Mirror for upper side
        int msq = sq ^ 56;
        std::vector<Move> mmoves;
        mmoves.reserve(moves.size());
        for (const Move& m : moves) mmoves.push_back(m.mirror());

        Position mgoal = Position::startpos();
        mgoal.remove_piece(msq);
        mgoal.turn = !end_turn;
        mgoal.castling = (msq == C8) ? CR_NONE : expected_rights_after_removing(msq);

        auto r2 = replay_strict(!starter, mmoves, mgoal, false, true);
        assert(r2.max_hm == r1.max_hm && r2.max_rep == r1.max_rep);

        if (msq != C8) {
            SeedKey mk{msq, (!starter) == WHITE ? 1 : 0, (!end_turn) == WHITE ? 1 : 0};
            assert(seeds.find(mk) == seeds.end());
            seeds[mk] = mmoves;
        }
    }

    // c1 and c8 removals with ALL 4 rights from bishop.py
    std::vector<std::string> U = {"b8c6","c6a5","a5b3","b3c1","c1b3","b3a5","a5c6","c6b8","b8c6","c6b8"};
    std::vector<std::string> loop = {"g1f3","f3g1"};
    std::vector<std::string> sh = {"g1f3","f3g1","g1f3","f3g1","b1a3","d1c1","c1b1","b1d1","a3b1"};

    for (int low_i : {0, 1}) {
        for (int turn_i : {0, 1}) {
            bool low = (low_i == 1);
            bool turn = (turn_i == 1);
            std::vector<std::string> L;
            if (low == turn) {
                for (int k = 0; k < 5; ++k) L.insert(L.end(), loop.begin(), loop.end());
            } else if (low) {
                L = sh;
                L.insert(L.end(), loop.begin(), loop.end());
            } else {
                L = sh;
            }
            size_t iu = 0, il = 0;
            bool cur = low;
            std::vector<Move> moves;
            while (iu < U.size() || il < L.size()) {
                if (cur) moves.push_back(Move::from_uci(L[il++]));
                else moves.push_back(Move::from_uci(U[iu++]));
                cur = !cur;
            }
            assert(iu == U.size() && il == L.size());

            Position goal = Position::startpos();
            goal.remove_piece(C1);
            goal.turn = turn ? WHITE : BLACK;
            goal.castling = CR_ALL;

            auto r1 = replay_strict(low ? WHITE : BLACK, moves, goal, false, true);
            max_hm = std::max(max_hm, r1.max_hm);
            max_rep = std::max(max_rep, r1.max_rep);
            seeds[{C1, low_i, turn_i}] = moves;

            std::vector<Move> mmoves;
            for (const Move& m : moves) mmoves.push_back(m.mirror());
            Position mgoal = Position::startpos();
            mgoal.remove_piece(C8);
            mgoal.turn = turn ? BLACK : WHITE;
            mgoal.castling = CR_ALL;
            auto r2 = replay_strict(low ? BLACK : WHITE, mmoves, mgoal, false, true);
            assert(r2.max_hm == r1.max_hm && r2.max_rep == r1.max_rep);
            seeds[{C8, 1 - low_i, 1 - turn_i}] = mmoves;
        }
    }

    assert(seeds.size() == 112);
    std::cout << "[CLEANROOM 1/4] Verified ALL 112 single-removal seeds from raw remove + bishop.py "
              << "(max_hm=" << max_hm << ", max_rep=" << max_rep << "): PASS\n";
    return seeds;
}

static ReplayStats verify_cert_file(const std::string& name, const std::string& path,
                                    bool is_remove, size_t expected_n,
                                    const std::map<SeedKey, std::vector<Move>>& seeds,
                                    std::unordered_set<std::string>& out_fens) {
    auto lines = read_lines(path);
    if (lines.size() != expected_n) {
        throw std::runtime_error(name + ": expected " + std::to_string(expected_n) +
                                 " lines, got " + std::to_string(lines.size()));
    }

    out_fens.clear();
    out_fens.reserve(lines.size() * 2);
    for (const auto& l : lines) {
        auto parts = split_pipe(l);
        assert(parts.size() == 4);
        auto [it, inserted] = out_fens.insert(parts[1]);
        if (!inserted) {
            throw std::runtime_error(name + ": duplicate FEN " + parts[1]);
        }
    }

    std::atomic<bool> failed{false};
    std::string err_msg;

    uint64_t tot_games = 0, tot_j = 0, tot_pep = 0, tot_extra_r = 0;
    uint16_t g_hm = 0, g_end_hm = 0;
    int g_rep = 0, g_end_rep = 0;
    size_t g_len = 0;

    #pragma omp parallel
    {
        uint64_t l_games = 0, l_j = 0, l_pep = 0, l_extra_r = 0;
        uint16_t l_hm = 0, l_end_hm = 0;
        int l_rep = 0, l_end_rep = 0;
        size_t l_len = 0;

        #pragma omp for schedule(dynamic, 64)
        for (size_t idx = 0; idx < lines.size(); ++idx) {
            if (failed.load(std::memory_order_relaxed)) continue;
            try {
                auto parts = split_pipe(lines[idx]);
                Position tar = Position::from_fen(parts[1] + " 0 1");
                assert(tar.is_valid());
                assert(tar.piece_count() == 30);
                assert(!tar.has_legal_en_passant());
                assert(tar.ep_square == NO_SQ);
                assert(!tar.in_check());

                std::vector<Move> seq_w, seq_b;
                if (is_remove) {
                    auto meta = split_ws(parts[2]);
                    assert(meta.size() == 2);
                    int v_rem = std::stoi(meta[0]);
                    int iturn = std::stoi(meta[1]);
                    assert(iturn == 0 || iturn == 1);
                    auto suf_toks = split_ws(parts[3]);
                    std::vector<Move> suf;
                    suf.reserve(suf_toks.size());
                    for (const auto& u : suf_toks) suf.push_back(Move::from_uci(u));

                    const auto& pw = seeds.at({v_rem, 1, iturn});
                    const auto& pb = seeds.at({v_rem, 0, iturn});
                    seq_w = pw;
                    seq_w.insert(seq_w.end(), suf.begin(), suf.end());
                    seq_b = pb;
                    seq_b.insert(seq_b.end(), suf.begin(), suf.end());
                } else {
                    for (const auto& u : split_ws(parts[2])) seq_w.push_back(Move::from_uci(u));
                    for (const auto& u : split_ws(parts[3])) seq_b.push_back(Move::from_uci(u));
                }

                // 1) White-first game from TRUE startpos (w KQkq) -> tar
                auto rw = replay_strict(WHITE, seq_w, tar, true, true);
                l_games++;
                l_hm = std::max(l_hm, rw.max_hm);
                l_end_hm = std::max(l_end_hm, rw.end_hm);
                l_rep = std::max(l_rep, rw.max_rep);
                l_end_rep = std::max(l_end_rep, rw.end_rep);
                l_len = std::max(l_len, rw.len);
                if (rw.pseudo_ep) l_pep++;
                if (rw.extra_rights) l_extra_r++;

                // 2) Black-first game from startpos (b KQkq) -> tar
                auto rb = replay_strict(BLACK, seq_b, tar, true, true);
                l_games++;
                l_hm = std::max(l_hm, rb.max_hm);
                l_end_hm = std::max(l_end_hm, rb.end_hm);
                l_rep = std::max(l_rep, rb.max_rep);
                l_end_rep = std::max(l_end_rep, rb.end_rep);
                l_len = std::max(l_len, rb.len);
                if (rb.pseudo_ep) l_pep++;
                if (rb.extra_rights) l_extra_r++;

                // 3) J-reflected Black-first game from TRUE startpos (w KQkq) -> tar.mirror()
                std::vector<Move> jseq;
                jseq.reserve(seq_b.size());
                for (const Move& m : seq_b) jseq.push_back(m.mirror());
                Position jtar = tar.mirror();
                auto rj = replay_strict(WHITE, jseq, jtar, true, true);
                if (rj.max_hm != rb.max_hm || rj.end_hm != rb.end_hm ||
                    rj.max_rep != rb.max_rep || rj.end_rep != rb.end_rep || rj.len != rb.len) {
                    throw std::runtime_error("Mirror invariance mismatch on " + parts[1]);
                }
                l_j++;
            } catch (const std::exception& e) {
                #pragma omp critical
                {
                    if (!failed.exchange(true)) {
                        err_msg = name + " line " + std::to_string(idx) + ": " + e.what();
                    }
                }
            }
        }

        #pragma omp critical
        {
            tot_games += l_games;
            tot_j += l_j;
            tot_pep += l_pep;
            tot_extra_r += l_extra_r;
            g_hm = std::max(g_hm, l_hm);
            g_end_hm = std::max(g_end_hm, l_end_hm);
            g_rep = std::max(g_rep, l_rep);
            g_end_rep = std::max(g_end_rep, l_end_rep);
            g_len = std::max(g_len, l_len);
        }
    }

    if (failed.load()) throw std::runtime_error(err_msg);
    assert(tot_games == expected_n * 2);
    assert(tot_j == expected_n);

    std::cout << "  " << name << ": " << expected_n << " targets | "
              << tot_games << " games + " << tot_j << " J-reflected = " << (tot_games + tot_j)
              << " | max_hm=" << g_hm << " (end_hm<=" << g_end_hm << "), max_rep=" << g_rep
              << " (end_rep<=" << g_end_rep << "), max_len=" << g_len
              << " | pseudo_ep_end=" << tot_pep << ", extra_rights_end=" << tot_extra_r << "\n";

    return {tot_games, tot_j, g_hm, g_end_hm, g_rep, g_end_rep, g_len, tot_pep, tot_extra_r};
}

static void audit_oxp35_tree(const std::string& parents_path,
                             const std::unordered_set<std::string>& cert_fens) {
    auto parents = read_lines(parents_path);
    assert(parents.size() == 35);
    static const std::unordered_set<std::string> d2_moves = {"a2a3", "f2f3", "h2h3", "a3a4", "h3h4"};

    std::map<std::string, int> st;
    std::unordered_set<std::string> used_leaves;
    int forced_reply_cap = 0, forced_reply_lose_cr = 0;
    int pseudo_ep_leaves = 0;

    for (const auto& pfen : parents) {
        Position b = Position::from_fen(pfen + " 0 1");
        assert(b.is_valid());
        assert(b.turn == WHITE);
        assert(b.piece_count() == 30);
        assert(!b.in_check());
        assert(!b.has_legal_en_passant());
        assert(b.castling != CR_NONE);

        auto m1s = b.legal_moves();
        assert(!m1s.empty()); // not mate or stalemate

        for (Move m1 : m1s) {
            assert(m1.promo == NONE);
            assert(!b.is_castling(m1));
            Position q1 = b.push(m1);
            if (q1.castling != b.castling) {
                // Verify strict subset of rights
                assert((q1.castling & b.castling) == q1.castling);
                st["d1_lose_rights"]++;
                continue;
            }
            if (b.is_capture(m1)) {
                assert(q1.piece_count() == 29);
                st["d1_cap3"]++;
                continue;
            }
            assert(q1.piece_count() == 30);
            assert(!q1.is_checkmate());
            assert(!q1.is_stalemate());

            if (q1.in_check()) {
                auto replies = q1.legal_moves();
                assert(!replies.empty());
                for (Move n : replies) {
                    assert(n.promo == NONE);
                    assert(!q1.is_castling(n));
                    Position r = q1.push(n);
                    bool is_cap = q1.is_capture(n);
                    bool loses_cr = (r.castling != q1.castling);
                    if (!is_cap && !loses_cr) {
                        throw std::runtime_error("OxP-35 UNHANDLED quiet check reply: " +
                                                 pfen + " " + m1.to_uci() + " " + n.to_uci());
                    }
                    if (is_cap) {
                        assert(r.piece_count() == 29);
                        forced_reply_cap++;
                    } else {
                        forced_reply_lose_cr++;
                    }
                }
                st["d1_chk_forced3"]++;
                continue;
            }

            std::string u1 = m1.to_uci();
            if (d2_moves.find(u1) == d2_moves.end()) {
                assert(!q1.has_legal_en_passant());
                if (q1.ep_square != NO_SQ) pseudo_ep_leaves++;
                std::string f1 = q1.fen4(true);
                if (cert_fens.find(f1) == cert_fens.end()) {
                    throw std::runtime_error("OxP-35 MISSING d1 leaf cert: " + pfen + " " + u1 + " -> " + f1);
                }
                used_leaves.insert(f1);
                st["d1_leaf_cert"]++;
            } else {
                auto m2s = q1.legal_moves();
                assert(!m2s.empty());
                for (Move m2 : m2s) {
                    assert(m2.promo == NONE);
                    assert(!q1.is_castling(m2));
                    Position q2 = q1.push(m2);
                    if (q2.castling != q1.castling) {
                        assert((q2.castling & q1.castling) == q2.castling);
                        st["d2_lose_rights"]++;
                        continue;
                    }
                    if (q1.is_capture(m2)) {
                        assert(q2.piece_count() == 29);
                        st["d2_cap3"]++;
                        continue;
                    }
                    assert(q2.piece_count() == 30);
                    assert(!q2.is_checkmate());
                    assert(!q2.is_stalemate());
                    assert(!q2.in_check());
                    assert(!q2.has_legal_en_passant());
                    if (q2.ep_square != NO_SQ) pseudo_ep_leaves++;
                    std::string f2 = q2.fen4(true);
                    if (cert_fens.find(f2) == cert_fens.end()) {
                        throw std::runtime_error("OxP-35 MISSING d2 leaf cert: " + pfen + " " + u1 + " " + m2.to_uci() + " -> " + f2);
                    }
                    used_leaves.insert(f2);
                    st["d2_leaf_cert"]++;
                }
            }
        }
    }

    std::cout << "[CLEANROOM 3a/4] OxP-35 Depth-1/2 tree: ";
    for (const auto& [k, v] : st) std::cout << k << "=" << v << " ";
    std::cout << "| used_uniq_leaves=" << used_leaves.size() << "/" << cert_fens.size()
              << " | forced_replies(cap=" << forced_reply_cap << ", lose_cr=" << forced_reply_lose_cr
              << ") | pseudo_ep_leaves=" << pseudo_ep_leaves << " | PASS\n";
}

static void audit_pxn165_tree(const std::string& parents_path,
                              const std::unordered_set<std::string>& cert_fens) {
    auto parents = read_lines(parents_path);
    assert(parents.size() == 165);

    std::map<std::string, int> st;
    std::unordered_set<std::string> used_leaves;
    int forced_reply_cap = 0, forced_reply_lose_cr = 0;
    int pseudo_ep_leaves = 0;
    int cr_subset_nonempty = 0, cr_subset_empty = 0;

    for (const auto& pfen : parents) {
        Position b = Position::from_fen(pfen + " 0 1");
        assert(b.is_valid());
        assert(b.turn == BLACK);
        assert(b.piece_count() == 30);
        assert(!b.in_check());
        assert(!b.has_legal_en_passant());
        assert(b.castling != CR_NONE);

        auto m1s = b.legal_moves();
        assert(!m1s.empty());

        for (Move m1 : m1s) {
            assert(m1.promo == NONE);
            assert(!b.is_castling(m1));
            Position q1 = b.push(m1);
            if (q1.castling != b.castling) {
                assert((q1.castling & b.castling) == q1.castling);
                if (q1.castling == CR_NONE) cr_subset_empty++;
                else cr_subset_nonempty++;
                st["lose_rights"]++;
                continue;
            }
            if (b.is_capture(m1)) {
                assert(q1.piece_count() == 29);
                st["cap3"]++;
                continue;
            }
            assert(q1.piece_count() == 30);
            assert(!q1.is_checkmate());
            assert(!q1.is_stalemate());

            if (q1.in_check()) {
                auto replies = q1.legal_moves();
                assert(!replies.empty());
                for (Move n : replies) {
                    assert(n.promo == NONE);
                    assert(!q1.is_castling(n));
                    Position r = q1.push(n);
                    bool is_cap = q1.is_capture(n);
                    bool loses_cr = (r.castling != q1.castling);
                    if (!is_cap && !loses_cr) {
                        throw std::runtime_error("PxN-165 UNHANDLED quiet check reply: " +
                                                 pfen + " " + m1.to_uci() + " " + n.to_uci());
                    }
                    if (is_cap) {
                        assert(r.piece_count() == 29);
                        forced_reply_cap++;
                    } else {
                        forced_reply_lose_cr++;
                    }
                }
                st["chk_forced3"]++;
                continue;
            }

            assert(!q1.has_legal_en_passant());
            if (q1.ep_square != NO_SQ) pseudo_ep_leaves++;
            std::string f1 = q1.fen4(true);
            if (cert_fens.find(f1) == cert_fens.end()) {
                throw std::runtime_error("PxN-165 MISSING d1 leaf cert: " + pfen + " " + m1.to_uci() + " -> " + f1);
            }
            used_leaves.insert(f1);
            st["leaf_cert"]++;
        }
    }

    std::cout << "[CLEANROOM 3b/4] PxN-165 Depth-1 tree: ";
    for (const auto& [k, v] : st) std::cout << k << "=" << v << " ";
    std::cout << "| used_uniq_leaves=" << used_leaves.size() << "/" << cert_fens.size()
              << " | lose_cr(->0=" << cr_subset_empty << ", ->non0=" << cr_subset_nonempty
              << ") | forced_replies(cap=" << forced_reply_cap << ", lose_cr=" << forced_reply_lose_cr
              << ") | pseudo_ep_leaves=" << pseudo_ep_leaves << " | PASS\n";
}

int main() {
    auto t0 = std::chrono::steady_clock::now();
    std::cout << "========================================================================\n";
    std::cout << "SA-45 CLEAN-ROOM C++20 AUDIT (clean_chess.hpp, ZERO python-chess)\n";
    std::cout << "========================================================================\n";

    auto seeds = load_and_verify_112_seeds();

    const std::string CERTS = "/Users/computer/checkmate-work/tracks/t31_14to16_interruptions/certs/";
    std::unordered_set<std::string> d0_rem, d0_2cap, oxp_leaves, pxn_leaves;

    auto s1 = verify_cert_file("depth0_remove.cert", CERTS + "depth0_remove.cert", true,  9724, seeds, d0_rem);
    auto s2 = verify_cert_file("depth0_2cap.cert",   CERTS + "depth0_2cap.cert",   false, 2205, seeds, d0_2cap);
    auto s3 = verify_cert_file("oxp35_tree.cert",    CERTS + "oxp35_tree.cert",    true,  2195, seeds, oxp_leaves);
    auto s4 = verify_cert_file("b2_pxn165_d1.cert",  CERTS + "b2_pxn165_d1.cert",  false, 2435, seeds, pxn_leaves);

    uint64_t g_games = s1.games + s2.games + s3.games + s4.games;
    uint64_t g_j = s1.j_games + s2.j_games + s3.j_games + s4.j_games;
    uint16_t g_hm = std::max({s1.max_hm, s2.max_hm, s3.max_hm, s4.max_hm});
    int g_rep = std::max({s1.max_rep, s2.max_rep, s3.max_rep, s4.max_rep});
    size_t g_len = std::max({s1.max_len, s2.max_len, s3.max_len, s4.max_len});

    assert(g_games == 33118);
    assert(g_j == 16559);
    assert(g_games + g_j == 49677);

    std::cout << "[CLEANROOM 2/4] ALL " << g_games << " games + " << g_j << " J-reflected = "
              << (g_games + g_j) << " full clean_chess.hpp replays: PASS "
              << "(max_hm=" << g_hm << ", max_rep=" << g_rep << ", max_len=" << g_len << ")\n";

    audit_oxp35_tree(CERTS + "oxp35_parents.txt", oxp_leaves);
    audit_pxn165_tree(CERTS + "b2_pxn165_parents.txt", pxn_leaves);

    // Check disjointness of cert sets
    size_t overlap_d0 = 0;
    for (const auto& f : d0_rem) if (d0_2cap.count(f)) overlap_d0++;
    assert(overlap_d0 == 0);
    auto oxp_p = read_lines(CERTS + "oxp35_parents.txt");
    auto pxn_p = read_lines(CERTS + "b2_pxn165_parents.txt");
    for (const auto& f : oxp_p) assert(!d0_rem.count(f) && !d0_2cap.count(f));
    for (const auto& f : pxn_p) assert(!d0_rem.count(f) && !d0_2cap.count(f));
    std::unordered_set<std::string> oxp_ps(oxp_p.begin(), oxp_p.end());
    for (const auto& f : pxn_p) assert(!oxp_ps.count(f));

    double dt = std::chrono::duration<double>(std::chrono::steady_clock::now() - t0).count();
    std::cout << "[CLEANROOM 4/4] Disjointness & integrity checks: PASS in " << dt << "s\n";
    return 0;
}
