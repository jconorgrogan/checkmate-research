#ifdef NDEBUG
#error Assertions required
#endif
#include <cassert>
#include <cstdint>
#include <fstream>
#include <iostream>
#include <sstream>
#include <string>
#include <unordered_map>
#include <vector>

#include "/Users/computer/checkmate-work/tracks/t20_cleanroom_qc/clean_chess.hpp"

using namespace clean_chess;

static std::vector<Move> parse_moves(const std::vector<std::string> &toks, size_t start_idx) {
    std::vector<Move> mv;
    mv.reserve(toks.size() - start_idx);
    for (size_t i = start_idx; i < toks.size(); ++i) {
        mv.push_back(Move::from_uci(toks[i]));
    }
    return mv;
}

struct Stats {
    uint64_t games_checked = 0;
    uint64_t j_mirrors_checked = 0;
    uint16_t max_hm = 0;
    uint64_t draw75_hits = 0;
    uint64_t rep5_hits = 0;
};

static void verify_full_game(
    bool white_first,
    const std::vector<Move> &moves,
    const std::string &expected_bfen,
    bool expected_white_turn,
    uint64_t expected_rights_bb,
    Stats &st
) {
    Position p = Position::startpos();
    p.turn = white_first ? WHITE : BLACK;
    std::unordered_map<StateKey, int, StateKeyHash> rep_counts;
    rep_counts[p.state_key()] = 1;

    for (const Move &m : moves) {
        assert(m.promo == NONE);
        assert(p.is_legal(m));
        assert(!p.is_castling(m));
        p = p.make_move_unchecked(m);
        if (p.halfmove_clock > st.max_hm) st.max_hm = p.halfmove_clock;
        if (p.is_seventyfive_moves()) st.draw75_hits++;
        int cnt = ++rep_counts[p.state_key()];
        if (cnt >= 5 && p.has_any_legal_move()) st.rep5_hits++;
    }
    assert(p.board_fen() == expected_bfen);
    assert((p.turn == WHITE) == expected_white_turn);
    assert((p.castling_corners_bb() & expected_rights_bb) == expected_rights_bb);
    assert(!p.has_legal_en_passant());
    assert(p.has_any_legal_move()); // not checkmate or stalemate
    st.games_checked++;

    // For every Black-first game, ALSO replay its J-mirror from standard White-first startpos!
    if (!white_first) {
        Position jp = Position::startpos();
        assert(jp.turn == WHITE);
        for (const Move &m : moves) {
            Move jm = m.mirror();
            assert(jm.promo == NONE);
            assert(jp.is_legal(jm));
            assert(!jp.is_castling(jm));
            jp = jp.make_move_unchecked(jm);
        }
        Position pm = p.mirror();
        assert(jp.board_fen() == pm.board_fen());
        assert(jp.turn == pm.turn);
        assert(jp.castling == pm.castling);
        assert(!jp.has_legal_en_passant());
        assert(jp.has_any_legal_move());
        st.j_mirrors_checked++;
    }
}

int main() {
    const std::string T38 = "/Users/computer/checkmate-work/tracks/t38_domino_29_27/";
    const std::string REM =
        "/Users/computer/checkmate-work/extracted/Knight-Defense/mirror/Checkmate-47/"
        "Checkmate-31-Equality/Checkmate-Four-Diagonals/Checkmate-Three-Steps/"
        "Checkmate-30-Proof/Checkmate-Layers/Checkmate-31-Proof/Checkmate-32-Proof/remove";

    // 1. Load & verify ALL 4 Checkmate-32 remove(h2) seed prefixes (both starters -> A_{-h2} w/b KQkq)
    std::vector<Move> rem_h2[2][2]; // [first_w][end_w]
    {
        std::ifstream in(REM);
        assert(in.good());
        std::string line;
        while (std::getline(in, line)) {
            if (line.empty()) continue;
            std::istringstream iss(line);
            std::string sq_s;
            int s_i, t_i;
            iss >> sq_s >> s_i >> t_i;
            if (sq_s != "h2") continue;
            int first_w = (s_i == 0) ? 1 : 0;
            int end_w = (t_i == 0) ? 1 : 0;
            std::vector<Move> mv;
            std::string u;
            while (iss >> u) mv.push_back(Move::from_uci(u));
            rem_h2[first_w][end_w] = mv;
        }
        const std::string A_MH2 = "rnbqkbnr/pppppppp/8/8/8/8/PPPPPPP1/RNBQKBNR";
        const uint64_t ALL_CR = bb_sq(A1) | bb_sq(H1) | bb_sq(A8) | bb_sq(H8);
        Stats tmp{};
        for (int fw = 0; fw < 2; ++fw) {
            for (int ew = 0; ew < 2; ++ew) {
                assert(!rem_h2[fw][ew].empty());
                verify_full_game(fw != 0, rem_h2[fw][ew], A_MH2, ew != 0, ALL_CR, tmp);
            }
        }
        assert(tmp.games_checked == 4 && tmp.j_mirrors_checked == 2);
    }

    Stats st{};
    struct CertSpec {
        std::string fname;
        bool has_tag;
        bool is_d2rem;
    };
    const std::vector<CertSpec> specs = {
        {"certs_591_pxn.txt",        false, false},
        {"certs_b2_45_bxp.txt",      true,  false},
        {"certs_b2_45_bxp_d2rem.txt",true,  true},
        {"certs_r29_34_vampires.txt",true,  false},
        {"certs_b3dir_356.txt",      false, false},
        {"certs_non_dh_259.txt",     true,  false},
        {"certs_non_dh_175_ext.txt", true,  false},
        {"certs_non_dh_final82.txt", true,  false},
    };

    for (const auto &sp : specs) {
        std::ifstream in(T38 + sp.fname);
        assert(in.good());
        std::string line;
        uint64_t f_games = 0;
        while (std::getline(in, line)) {
            if (line.empty()) continue;
            std::istringstream iss(line);
            std::vector<std::string> toks;
            std::string tok;
            while (iss >> tok) toks.push_back(tok);
            size_t off = sp.has_tag ? 1 : 0;
            std::string bfen = toks[off + 0];
            bool exp_turn = (std::stoi(toks[off + 1]) != 0);
            uint64_t exp_rights = std::stoull(toks[off + 2]);
            int wt = std::stoi(toks[off + 3]);
            std::vector<Move> mv = parse_moves(toks, off + 4);
            if (sp.is_d2rem) {
                assert(wt == 0 || wt == 1);
                // Replay BOTH full startpos games: remove(h2)[B->wt] + suffix AND remove(h2)[W->wt] + suffix!
                std::vector<Move> full0 = rem_h2[0][wt];
                full0.insert(full0.end(), mv.begin(), mv.end());
                verify_full_game(false, full0, bfen, exp_turn, exp_rights, st);

                std::vector<Move> full1 = rem_h2[1][wt];
                full1.insert(full1.end(), mv.begin(), mv.end());
                verify_full_game(true, full1, bfen, exp_turn, exp_rights, st);
                f_games += 2;
            } else {
                verify_full_game(wt != 0, mv, bfen, exp_turn, exp_rights, st);
                f_games++;
            }
        }
        std::cout << "  [clean_chess PASS] " << sp.fname << ": " << f_games << " full startpos games verified\n";
    }
    assert(st.games_checked == 22818);
    assert(st.j_mirrors_checked == 11409);
    std::cout << "CLEAN_CHESS TOTAL: " << st.games_checked << " full games + "
              << st.j_mirrors_checked << " J-mirrors VERIFIED! "
              << "max_hm=" << st.max_hm << " draw75=" << st.draw75_hits
              << " rep5=" << st.rep5_hits << "\n";
    return 0;
}
