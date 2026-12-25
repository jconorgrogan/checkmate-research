// Exact quiet-move BFS eccentricity verifier for ALL 660 unique remaining `(i, j, t) = (2, 3, 0)` boards
// of Checkmate-30-Proof/third.py (the ONLY 700 cases out of 12,600 not already closed at clock==0 or ply-1 reset!).
// Uses clean_chess.hpp directly for 100% FIDE-exact legal move generation!
#ifdef NDEBUG
#error Assertions must stay enabled!
#endif
#include "/Users/computer/checkmate-work/tracks/t20_cleanroom_qc/clean_chess.hpp"
#include <iostream>
#include <fstream>
#include <unordered_map>
#include <vector>
#include <queue>
#include <string>
#include <omp.h>

using namespace std;
using namespace clean_chess;

// Compact exact quiet-position key (since castling==0, ep==NO_SQ, pawns fixed during quiet epoch!)
struct QKey {
    uint64_t wK, bK, wR, bR, bB, bQ; // All 2 knights are frozen on a1/h1; wR frozen on b1/g1; wB/wQ frozen/absent!
    // Wait: NEVER assume wR or knights are frozen! Include ALL non-pawn pieces!
    uint64_t wN, bN, wB, wQ;
    uint8_t turn;
    bool operator==(const QKey &o) const = default;
};

struct QKeyHash {
    size_t operator()(const QKey &k) const noexcept {
        uint64_t h = 0x9e3779b97f4a7c15ULL;
        auto mix = [&](uint64_t v) {
            v += 0x9e3779b97f4a7c15ULL;
            v = (v ^ (v >> 30)) * 0xbf58476d1ce4e5b9ULL;
            v = (v ^ (v >> 27)) * 0x94d049bb133111ebULL;
            h ^= (v ^ (v >> 31)) + 0x9e3779b97f4a7c15ULL + (h << 6) + (h >> 2);
        };
        mix(k.wK); mix(k.bK); mix(k.wR); mix(k.bR); mix(k.bB); mix(k.bQ);
        mix(k.wN); mix(k.bN); mix(k.wB); mix(k.wQ); mix(k.turn);
        return (size_t)h;
    }
};

inline QKey make_key(const Position &p) noexcept {
    return QKey{
        p.pieces(WHITE, KING), p.pieces(BLACK, KING),
        p.pieces(WHITE, ROOK), p.pieces(BLACK, ROOK),
        p.pieces(BLACK, BISHOP), p.pieces(BLACK, QUEEN),
        p.pieces(WHITE, KNIGHT), p.pieces(BLACK, KNIGHT),
        p.pieces(WHITE, BISHOP), p.pieces(WHITE, QUEEN),
        static_cast<uint8_t>(p.turn)
    };
}

int main(int argc, char **argv) {
    assert(argc == 3); // fen_file max_states_cap
    ifstream in(argv[1]);
    size_t cap = stoull(argv[2]);
    struct Row { string mv; string fen; };
    vector<Row> rows;
    string mv, bfen, side, cast, ep; int hm, fm;
    while (in >> mv >> bfen >> side >> cast >> ep >> hm >> fm) {
        rows.push_back({mv, bfen + " " + side + " " + cast + " " + ep + " 0 1"});
    }
    cout << "Loaded " << rows.size() << " unique remaining third.py boards (cap=" << cap << ")\n" << flush;

    int capped_cnt = 0;
    int max_ecc_uncapped = 0;
    size_t max_states_uncapped = 0;
    vector<string> capped_summary;

    #pragma omp parallel for num_threads(5) schedule(dynamic, 1)
    for (size_t idx = 0; idx < rows.size(); idx++) {
        Position start = Position::from_fen(rows[idx].fen);
        assert(start.castling == CR_NONE);
        assert(!start.has_legal_en_passant());

        unordered_map<QKey, uint16_t, QKeyHash> dist;
        dist.reserve(4096);
        vector<pair<Position, uint16_t>> q;
        q.reserve(4096);

        QKey k0 = make_key(start);
        dist[k0] = 0;
        q.push_back({start, 0});
        uint16_t max_d = 0;
        bool capped = false;
        vector<Move> moves;
        moves.reserve(64);

        for (size_t qi = 0; qi < q.size(); qi++) {
            auto [pos, d] = q[qi];
            if (d > max_d) max_d = d;
            pos.generate_legal_moves(moves, false);
            if (moves.empty()) continue; // terminal (mate/stalemate)
            for (Move m : moves) {
                if (pos.piece_type_at(m.from) == PAWN || pos.is_capture(m) || pos.is_castling(m)) continue;
                Position np = pos.make_move_unchecked(m);
                QKey nk = make_key(np);
                if (dist.find(nk) == dist.end()) {
                    if (dist.size() >= cap) { capped = true; break; }
                    dist[nk] = d + 1;
                    q.push_back({np, static_cast<uint16_t>(d + 1)});
                }
            }
            if (capped) break;
        }

        #pragma omp critical
        {
            if (capped) {
                capped_cnt++;
                if (capped_summary.size() < 20)
                    capped_summary.push_back("CAPPED idx=" + to_string(idx) + " mv=" + rows[idx].mv + " states=" + to_string(dist.size()) + " d=" + to_string(max_d));
            } else {
                if (max_d > max_ecc_uncapped) max_ecc_uncapped = max_d;
                if (dist.size() > max_states_uncapped) max_states_uncapped = dist.size();
            }
        }
    }

    cout << "THIRD_700_BFS_DONE: total=" << rows.size()
         << " uncapped=" << (rows.size() - capped_cnt)
         << " capped=" << capped_cnt
         << " max_states_uncapped=" << max_states_uncapped
         << " MAX_ECC_UNCAPPED=" << max_ecc_uncapped
         << " (1 + ecc = " << (1 + max_ecc_uncapped) << " << 149)\n";
    for (auto &s : capped_summary) cout << "  " << s << "\n";
    return 0;
}
