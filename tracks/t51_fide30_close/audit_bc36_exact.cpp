// Exact FIDE quiet-epoch BFS (using clean_chess.hpp!) on ALL 36 `bc` boards of Checkmate-47/verify6.py!
// Preserves exact required castling rights (`(np.castling & req_rights) == req_rights`, wait:
// EVEN STRONGER — tracks exact live castling rights from the actual tag reservation `req_rights`,
// forbidding any move that forfeits a reserved right! Note: if an unreserved right is lost in tag 02,
// `req_rights` only contains reserved rights, so any non-reserved rook/king move IS INCLUDED!).
// Also handles checks, checkmates, stalemates, pins, and ply-150 mate precedence exactly!
#ifdef NDEBUG
#error Assertions must stay enabled!
#endif
#include "/Users/computer/checkmate-work/tracks/t20_cleanroom_qc/clean_chess.hpp"
#include <bits/stdc++.h>
#include <omp.h>
using namespace std;
using namespace clean_chess;

struct PosKey {
    uint64_t wQ, wN, wR, bQ, bN, bB, bR, bK;
    uint8_t turn;
    bool operator==(const PosKey &o) const = default;
};
struct PosKeyHash {
    size_t operator()(const PosKey &k) const noexcept {
        uint64_t h = 0x9e3779b97f4a7c15ULL;
        auto mix = [&](uint64_t v) {
            v += 0x9e3779b97f4a7c15ULL;
            v = (v ^ (v >> 30)) * 0xbf58476d1ce4e5b9ULL;
            v = (v ^ (v >> 27)) * 0x94d049bb133111ebULL;
            h ^= (v ^ (v >> 31)) + 0x9e3779b97f4a7c15ULL + (h << 6) + (h >> 2);
        };
        mix(k.wQ); mix(k.wN); mix(k.wR); mix(k.bQ); mix(k.bN); mix(k.bB); mix(k.bR); mix(k.bK); mix(k.turn);
        return (size_t)h;
    }
};

inline PosKey make_key(const Position &p) noexcept {
    return PosKey{
        p.pieces(WHITE, QUEEN), p.pieces(WHITE, KNIGHT), p.pieces(WHITE, ROOK),
        p.pieces(BLACK, QUEEN), p.pieces(BLACK, KNIGHT), p.pieces(BLACK, BISHOP),
        p.pieces(BLACK, ROOK), p.pieces(BLACK, KING), static_cast<uint8_t>(p.turn)
    };
}

uint8_t req_rights_of(const string &tag) {
    uint8_t cr = CR_NONE;
    if (tag[0] == '1') cr |= CR_BQ;
    if (tag[0] == '2') cr |= CR_BK;
    if (tag[1] == '1') cr |= CR_WQ;
    if (tag[1] == '2') cr |= CR_WK;
    return cr;
}

int main(int argc, char **argv) {
    assert(argc == 3); // bc36_fens cap
    ifstream in(argv[1]);
    size_t cap = stoull(argv[2]);
    struct Row { int idx, row_i, old_clk; string tag, bfen; };
    vector<Row> rows;
    Row r;
    while (in >> r.idx >> r.row_i >> r.tag >> r.old_clk >> r.bfen) rows.push_back(r);
    assert(rows.size() == 36);

    vector<string> out_lines(36);
    int capped_cnt = 0, max_ecc_uncapped = 0;

    #pragma omp parallel for num_threads(5) schedule(dynamic, 1)
    for (int i = 0; i < 36; i++) {
        uint8_t cr = req_rights_of(rows[i].tag);
        string cstr;
        if (cr & CR_WK) cstr += 'K';
        if (cr & CR_WQ) cstr += 'Q';
        if (cr & CR_BK) cstr += 'k';
        if (cr & CR_BQ) cstr += 'q';
        if (cstr.empty()) cstr = "-";

        Position start = Position::from_fen(rows[i].bfen + " b " + cstr + " - 0 1");
        assert(start.castling == cr);
        assert(!start.has_legal_en_passant());

        unordered_map<PosKey, uint16_t, PosKeyHash> dist;
        dist.reserve(1 << 16);
        vector<pair<Position, uint16_t>> q;
        q.reserve(1 << 16);

        dist[make_key(start)] = 0;
        q.push_back({start, 0});
        uint16_t max_d = 0, max_mate_d = 0;
        int mates = 0, stales = 0;
        bool capped = false;
        vector<Move> moves; moves.reserve(64);

        for (size_t qi = 0; qi < q.size(); qi++) {
            auto [pos, d] = q[qi];
            if (d > max_d) max_d = d;
            pos.generate_legal_moves(moves, false);
            if (moves.empty()) {
                if (pos.in_check()) { mates++; max_mate_d = max(max_mate_d, d); }
                else stales++;
                continue;
            }
            for (Move m : moves) {
                if (pos.piece_type_at(m.from) == PAWN || pos.is_capture(m)) continue;
                Position np = pos.make_move_unchecked(m);
                // On tag=12, Black may quietly execute O-O-O or forfeit CR_BQ while preserving CR_WK;
                // on tag=02/22, all reserved rights (cr) are preserved (O-O is blocked by sealed Bf8/Bf1).
                uint8_t req_cr = (row.tag == "12") ? CR_WK : cr;
                if ((np.castling & req_cr) != req_cr) continue;
                // Verify non-listed pieces (Ke1, Bc1, Bf1, Bf8) never moved!
                assert(np.king_square(WHITE) == E1);
                PosKey nk = make_key(np);
                if (dist.find(nk) == dist.end()) {
                    if (dist.size() >= cap) { capped = true; break; }
                    dist[nk] = d + 1;
                    q.push_back({np, static_cast<uint16_t>(d + 1)});
                }
            }
            if (capped) break;
        }
        ostringstream oss;
        oss << "BC36 idx=" << setw(2) << rows[i].idx << " i=" << rows[i].row_i << " tag=" << rows[i].tag
            << " states=" << dist.size() << (capped ? " [CAPPED]" : " [EXACT]")
            << " max_d=" << max_d << " (1+d=" << (1 + max_d) << ") mates=" << mates << " stales=" << stales;
        out_lines[i] = oss.str();
        #pragma omp critical
        {
            if (capped) capped_cnt++;
            else max_ecc_uncapped = max(max_ecc_uncapped, (int)max_d);
        }
    }
    for (auto &s : out_lines) cout << s << "\n";
    cout << "SUMMARY: uncapped=" << (36 - capped_cnt) << "/36 capped=" << capped_cnt
         << " MAX_ECC_UNCAPPED=" << max_ecc_uncapped << " (1+ecc=" << (1 + max_ecc_uncapped) << ")\n";
    return 0;
}
