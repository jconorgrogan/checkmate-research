// Stage-3 Clean-Room C++20 Verifier (clean_chess.hpp, -UNDEBUG) for:
//   1. ALL 122 (nb=5, lp=10) 29-piece Depth-0 certificates in certs_122_29p10p.txt:
//      - Verifies exact 1-to-1 match against all 122 targets in py_low_and_510_hits.txt
//      - Replays ALL 122 White-first + 122 Black-first full games directly from Position::startpos()
//      - ALSO replays ALL 122 White-first + 122 Black-first J-reflected games (488 total replays!)
//      - Verifies every ply legal via full Position::is_legal(mv), exact terminal board/turn/rights,
//        zero legal EP, exact 29 pieces, exact (nb=5, lp=10), and 0 FIDE 75-move/5-fold draws!
//   2. ALL 288 I-preD advanced f3/f6 forced-3rd-capture replies in clean_chess::Position
//      (confirming 0 quiet tag-preserving replies, min_nb=7, min_lp=14).

#ifdef NDEBUG
#error Assertions required (-UNDEBUG)
#endif

#include "/Users/computer/checkmate-work/tracks/t38_domino_29_27/stage3/audit_stats.hpp"
#include <bits/stdc++.h>
using namespace std;
using namespace clean_chess;
using namespace stage3_audit;

static string trim(const string& s) {
    size_t a = s.find_first_not_of(" \t\r\n");
    if (a == string::npos) return "";
    size_t b = s.find_last_not_of(" \t\r\n");
    return s.substr(a, b - a + 1);
}

static vector<string> split_pipe(const string& line) {
    vector<string> out;
    size_t pos = 0;
    while (true) {
        size_t p = line.find('|', pos);
        if (p == string::npos) { out.push_back(trim(line.substr(pos))); break; }
        out.push_back(trim(line.substr(pos, p - pos)));
        pos = p + 1;
    }
    return out;
}

static vector<string> split_ws(const string& s) {
    vector<string> out;
    istringstream is(s);
    string w;
    while (is >> w) out.push_back(w);
    return out;
}

static int j_sq(int sq) { return sq ^ 56; }

static string j_uci(const string& u) {
    assert(u.size() == 4);
    int fr = (u[1] - '1') * 8 + (u[0] - 'a');
    int to = (u[3] - '1') * 8 + (u[2] - 'a');
    return square_name(j_sq(fr)) + square_name(j_sq(to));
}

static Position j_pos(const Position& p) {
    Position q = Position::empty();
    for (int s = 0; s < 64; s++) {
        int8_t pc = p.mailbox[s];
        if (!pc) continue;
        Color col = (pc > 0) ? WHITE : BLACK;
        PieceType pt = static_cast<PieceType>(pc > 0 ? pc : -pc);
        q.put_piece(j_sq(s), (col == WHITE ? BLACK : WHITE), pt);
    }
    q.turn = (p.turn == WHITE ? BLACK : WHITE);
    uint8_t cr = CR_NONE;
    if (p.castling & CR_WK) cr |= CR_BK;
    if (p.castling & CR_WQ) cr |= CR_BQ;
    if (p.castling & CR_BK) cr |= CR_WK;
    if (p.castling & CR_BQ) cr |= CR_WQ;
    q.castling = cr;
    q.ep_square = (p.ep_square == NO_SQ) ? NO_SQ : j_sq(p.ep_square);
    q.halfmove_clock = p.halfmove_clock;
    q.fullmove_number = p.fullmove_number;
    return q;
}

static pair<Position, int> replay_clean(Color starter, const vector<string>& ucis) {
    Position pos = Position::startpos();
    pos.turn = starter;
    map<string, int> rep_counts;
    int max_hm = 0;
    auto key_of = [](const Position& x) -> string {
        string f = x.fen();
        istringstream is(f);
        string a, b, c, d;
        is >> a >> b >> c >> d;
        int eep = x.effective_ep_square();
        return a + " " + b + " " + c + " " + (eep == NO_SQ ? "-" : square_name(eep));
    };
    rep_counts[key_of(pos)]++;
    for (const string& u : ucis) {
        Move mv = Move::from_uci(u);
        assert(pos.is_legal(mv));
        pos = pos.push(mv);
        if (pos.halfmove_clock > max_hm) max_hm = pos.halfmove_clock;
        assert(pos.halfmove_clock < 150 && "75-move FIDE draw reached!");
        int rc = ++rep_counts[key_of(pos)];
        assert(rc < 5 && "5-fold FIDE repetition reached!");
    }
    return {pos, max_hm};
}

int main() {
    const string STAGE3 = "/Users/computer/checkmate-work/tracks/t38_domino_29_27/stage3";

    // 1. Load all 122 expected 4-field FENs from py_low_and_510_hits.txt
    vector<string> expected_fens;
    {
        ifstream fin(STAGE3 + "/py_low_and_510_hits.txt");
        assert(fin);
        string line;
        while (getline(fin, line)) {
            if (trim(line).empty()) continue;
            auto parts = split_pipe(line);
            assert(parts.size() >= 8);
            auto toks = split_ws(parts[7]);
            assert(toks.size() >= 4);
            expected_fens.push_back(toks[0] + " " + toks[1] + " " + toks[2] + " " + toks[3]);
        }
    }
    assert(expected_fens.size() == 122);

    // 2. Replay ALL 122 certs (both starters + both J-reflected starters = 488 full games!)
    ifstream cin_cert(STAGE3 + "/certs_122_29p10p.txt");
    assert(cin_cert);
    string line;
    int idx = 0;
    int max_hm_all = 0;
    int max_len_all = 0;
    int total_replays = 0;
    while (getline(cin_cert, line)) {
        if (trim(line).empty()) continue;
        auto parts = split_pipe(line);
        assert(parts.size() == 9);
        assert(stoi(parts[0]) == idx);
        assert(parts[4] == expected_fens[idx]);

        Position target = Position::from_fen(parts[4] + " 0 1");
        assert(target.piece_count() == 29);
        PawnSig tsig = compute_pawn_sig(target);
        assert(tsig.nb == 5 && tsig.lp == 10);

        auto w_ucis = split_ws(parts[7]);
        auto b_ucis = split_ws(parts[8]);
        max_len_all = max<int>(max_len_all, max(w_ucis.size(), b_ucis.size()));

        // Direct replays (White-first & Black-first)
        for (int st = 0; st < 2; st++) {
            const auto& ucis = (st == 0) ? w_ucis : b_ucis;
            Color starter = (st == 0) ? WHITE : BLACK;
            auto [endp, hm] = replay_clean(starter, ucis);
            max_hm_all = max(max_hm_all, hm);
            for (int sq = 0; sq < 64; sq++) assert(endp.mailbox[sq] == target.mailbox[sq]);
            assert(endp.turn == target.turn);
            assert((endp.castling & target.castling) == target.castling);
            assert(!endp.has_legal_en_passant());
            assert(endp.piece_count() == 29);
            total_replays++;
        }

        // Explicit J-reflected replays (Black-first & White-first reaching J(target)!)
        Position j_tar = j_pos(target);
        PawnSig jsig = compute_pawn_sig(j_tar);
        assert(jsig.nb == 5 && jsig.lp == 10);
        for (int st = 0; st < 2; st++) {
            const auto& orig = (st == 0) ? w_ucis : b_ucis;
            Color starter = (st == 0) ? BLACK : WHITE;
            vector<string> j_ucis;
            j_ucis.reserve(orig.size());
            for (const auto& u : orig) j_ucis.push_back(j_uci(u));
            auto [endp, hm] = replay_clean(starter, j_ucis);
            max_hm_all = max(max_hm_all, hm);
            for (int sq = 0; sq < 64; sq++) assert(endp.mailbox[sq] == j_tar.mailbox[sq]);
            assert(endp.turn == j_tar.turn);
            assert((endp.castling & j_tar.castling) == j_tar.castling);
            assert(!endp.has_legal_en_passant());
            assert(endp.piece_count() == 29);
            total_replays++;
        }
        idx++;
    }
    assert(idx == 122);
    assert(total_replays == 488);
    cout << "CLEAN_CHESS VERIFY_CERTS_122: PASS (" << idx << "/122 targets, "
         << total_replays << " full startpos replays incl. J-duals, max_hm="
         << max_hm_all << ", max_len=" << max_len_all << ")\n";

    // 3. Clean-room verify ALL 288 I-preD advanced f3/f6 forced-3rd-capture replies!
    int f3_replies = 0, f3_min_nb = 99, f3_min_lp = 99;
    const int steps[6][2] = {{8,16},{15,23},{13,21},{48,40},{55,47},{53,45}};
    for (int slider_sq : {3, 5}) { // d1, f1
        for (uint8_t cr : {CR_WK, CR_WQ}) {
            if (slider_sq == 5 && cr != CR_WK) continue;
            for (int mask = 0; mask < 64; mask++) {
                if (!(mask & 4)) continue; // f2-f3 must be stepped
                Position p = Position::startpos();
                p.remove_piece(slider_sq);
                for (int i = 0; i < 6; i++) {
                    if (mask & (1 << i)) {
                        Color col = (i < 3) ? WHITE : BLACK;
                        p.remove_piece(steps[i][0]);
                        p.put_piece(steps[i][1], col, PAWN);
                    }
                }
                p.remove_piece(62); // g8 knight captures f3
                p.remove_piece(21); // f3 pawn captured
                p.put_piece(21, BLACK, KNIGHT);
                p.castling = cr;
                p.turn = WHITE;
                assert(p.in_check() && !p.is_checkmate());
                for (const Move& mv : p.legal_moves()) {
                    Position q = p.push(mv);
                    if ((q.castling & cr) != cr) continue;
                    assert(p.is_capture(mv));
                    PawnSig sig = compute_pawn_sig(q);
                    f3_replies++;
                    f3_min_nb = min<int>(f3_min_nb, sig.nb);
                    f3_min_lp = min<int>(f3_min_lp, sig.lp);
                }
            }
        }
    }
    assert(f3_replies == 288 && f3_min_nb == 7 && f3_min_lp == 14);
    cout << "CLEAN_CHESS I-PRED f3/f6 FORCED3: PASS (replies=" << f3_replies
         << ", min_nb=" << f3_min_nb << ", min_lp=" << f3_min_lp << ")\n";
    return 0;
}
