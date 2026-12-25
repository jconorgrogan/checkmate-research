// rebuild_starts_and_remove.cpp — Clean-Room Rebuilder from Start Position Only (C++20 + OpenMP)
// Rebuilds from fresh inputs using clean_chess.hpp:
//   1. Checkmate-32-Proof/remove (all 56 piece-removal games constructed from startpos)
//   2. pawn31/full.log & full.err (all 138 graphs from verified startpos allseeds + legal-move cross-check)
//   3. pawn31/filter.log (1,075 diagrams via clean-room two-jump restoration on rebuilt 2,617 misses)
//   4. model4/starts (3,852 rows = 9 n=1 + 3,843 n=2 from rebuilt filter.log + verified pairs/)
//   5. 13-pawn locked rows (1,916 rows) + exact upper bound 1,498,590,000 (both rank13 & audit13 algorithms)

#include "clean_chess.hpp"

#include <algorithm>
#include <array>
#include <chrono>
#include <deque>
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

static std::vector<std::string> split_ws(const std::string& s) {
    std::istringstream iss(s);
    std::vector<std::string> out;
    std::string w;
    while (iss >> w) out.push_back(std::move(w));
    return out;
}

static std::string trim_cr(std::string s) {
    while (!s.empty() && (s.back() == '\r' || s.back() == '\n')) s.pop_back();
    return s;
}

static uint8_t reservation_cr(const std::string& tag) {
    uint8_t cr = CR_NONE;
    if (tag[0] == '1') cr |= CR_BQ;
    else if (tag[0] == '2') cr |= CR_BK;
    if (tag[1] == '1') cr |= CR_WQ;
    else if (tag[1] == '2') cr |= CR_WK;
    return cr;
}

// =========================================================================
// REBUILD 1: Checkmate-32-Proof/remove (56 piece-removal games from startpos)
// =========================================================================
static void rebuild_remove() {
    std::cout << "\n=== REBUILD 1: Checkmate-32-Proof/remove (from Start Position Only) ===\n";

    auto inv_uci = [](const std::string& m) { return m.substr(2, 2) + m.substr(0, 2); };

    auto knight_paths = [&](const std::string& goal) {
        std::vector<std::vector<std::string>> res;
        for (const std::string& st : {"b8", "g8"}) {
            std::deque<std::vector<std::string>> q;
            q.push_back({st});
            while (!q.empty()) {
                auto seq = std::move(q.front());
                q.pop_front();
                if (seq.size() > 6) break;
                if (seq.back() == goal) {
                    std::vector<std::string> moves;
                    for (size_t i = 0; i + 1 < seq.size(); ++i) moves.push_back(seq[i] + seq[i + 1]);
                    res.push_back(std::move(moves));
                    continue;
                }
                int cur = parse_square(seq.back());
                uint64_t atk = knight_attacks(cur);
                while (atk) {
                    int x = std::countr_zero(atk);
                    atk &= atk - 1;
                    std::string s = square_name(x);
                    if (std::find(seq.begin(), seq.end(), s) != seq.end()) continue;
                    if (s != goal) {
                        char rk = s[1];
                        if (rk == '1' || rk == '2' || rk == '7' || rk == '8' || s == "d3" || s == "f3") continue;
                    }
                    auto nxt = seq;
                    nxt.push_back(s);
                    q.push_back(std::move(nxt));
                }
            }
        }
        return res;
    };

    auto produce = [&](const std::string& piece, int s, int t) -> std::vector<std::string> {
        int adc = t - s;
        bool odd = (adc != 0);
        std::string target = piece;
        Position v = Position::startpos();
        v.remove_piece(parse_square(piece));

        struct Opt { std::vector<std::string> a, d; std::string wait; };
        std::vector<Opt> opts;
        if (piece[1] == '2') {
            char f = piece[0];
            target = std::string(1, f) + "4";
            std::vector<std::string> b;
            if (odd) b = {std::string(1, f) + "2" + target};
            else b = {std::string(1, f) + "2" + std::string(1, f) + "3",
                      std::string(1, f) + "3" + target};
            for (const std::string& w : {"b1a3", "g1h3", "b1c3", "g1f3"}) {
                if (w[2] != f) opts.push_back({b, {}, w});
            }
        } else {
            bool left = (piece[0] == 'a' || piece[0] == 'b' || piece[0] == 'c');
            std::string r = left ? "a1" : "h1";
            std::string k = left ? "b1" : "g1";
            std::string b = left ? "c1" : "f1";
            std::string away = left ? "g1h3" : "b1a3";
            std::vector<std::string> qs = left ? std::vector<std::string>{"a3", "c3"}
                                               : std::vector<std::string>{"h3", "f3"};
            for (const auto& q : qs) {
                if (piece == r) {
                    if (odd) target = k;
                    opts.push_back({odd ? std::vector<std::string>{k + q, r + k} : std::vector<std::string>{},
                                    odd ? std::vector<std::string>{q + k} : std::vector<std::string>{}, away});
                } else if (piece == k) {
                    opts.push_back({odd ? std::vector<std::string>{k + q} : std::vector<std::string>{}, {}, away});
                } else if (piece == b) {
                    opts.push_back({{}, odd ? std::vector<std::string>{k + q, r + k, k + b, b + r, q + k}
                                            : std::vector<std::string>{}, away});
                }
            }
        }

        uint8_t req_cr = CR_ALL;
        if (piece == "a1" || piece == "c1") req_cr &= ~CR_WQ;
        if (piece == "f1" || piece == "h1") req_cr &= ~CR_WK;

        for (const auto& opt : opts) {
            std::string cur_target = target;
            if ((piece[0] == 'b' || piece[0] == 'g') && piece[1] == '1' && odd) {
                cur_target = opt.a[0].substr(2, 2);
            }
            for (const auto& path : knight_paths(cur_target)) {
                for (int extra = 0; extra < 5; ++extra) {
                    for (const std::string& pre : {"b8a6", "g8h6", "b8c6", "g8f6"}) {
                        std::vector<std::string> black;
                        for (int e = 0; e < extra; ++e) { black.push_back(pre); black.push_back(inv_uci(pre)); }
                        for (const auto& m : path) black.push_back(m);
                        for (auto it = path.rbegin(); it != path.rend(); ++it) black.push_back(inv_uci(*it));

                        int n = static_cast<int>(black.size()) + adc -
                                static_cast<int>(opt.a.size()) - static_cast<int>(opt.d.size());
                        if (n < 0 || (n % 2 != 0)) continue;
                        std::vector<std::string> white = opt.a;
                        for (int e = 0; e < n / 2; ++e) { white.push_back(opt.wait); white.push_back(inv_uci(opt.wait)); }
                        for (const auto& m : opt.d) white.push_back(m);

                        Position q = Position::startpos();
                        q.turn = (s == 0) ? WHITE : BLACK;
                        Game g(q);
                        std::vector<std::string> game;
                        bool ok = true;
                        size_t tot = white.size() + black.size();
                        for (size_t j = 0; j < tot; ++j) {
                            const auto& mv_str = (((j % 2) ^ s) == 0) ? white[j / 2] : black[j / 2];
                            Move mv = Move::from_uci(mv_str);
                            if (!g.pos.is_legal(mv) || g.is_automatic_game_over()) { ok = false; break; }
                            g.push(mv);
                            game.push_back(mv_str);
                        }
                        if (!ok) continue;
                        Color expect_turn = (t == 0) ? WHITE : BLACK;
                        if (g.pos.board_fen() == v.board_fen() && g.pos.turn == expect_turn &&
                            (g.pos.castling & req_cr) == req_cr && !g.pos.has_legal_en_passant() &&
                            !g.is_automatic_game_over()) {
                            return game;
                        }
                    }
                }
            }
        }
        throw std::runtime_error("Failed to build remove entry for " + piece);
    };

    std::ostringstream oss;
    std::vector<std::string> pieces = {
        "a2","b2","c2","d2","e2","f2","g2","h2","a1","b1","c1","f1","g1","h1"
    };
    int built = 0;
    for (const auto& p : pieces) {
        for (int s : {0, 1}) {
            for (int t : {0, 1}) {
                auto game = produce(p, s, t);
                oss << p << " " << s << " " << t;
                for (const auto& m : game) oss << " " << m;
                oss << "\n";
                ++built;
            }
        }
    }
    std::string rebuilt = oss.str();
    write_file_bytes(OUT + "/rebuilt_remove", rebuilt);
    std::string orig = read_file_bytes(ROOT + "/Knight-Defense/prior/Checkmate-32-Proof/remove");
    bool exact = (rebuilt == orig);
    check(built == 56 && exact, "rebuilt_remove exact byte-for-byte match with archived Checkmate-32-Proof/remove");
    std::cout << "  Constructed " << built << "/56 piece-removal games from startpos. Byte-for-byte diff vs archive: "
              << (exact ? "EXACT BIT-FOR-BIT MATCH (0 bytes diff)" : "DIFFERS") << "\n";
}

// =========================================================================
// REBUILD 2..5: Startpos -> pawn31 (138 graphs) -> filter.log (1,075) ->
//               model4/starts (3,852) -> 13-pawn rows (1,916) -> 1,498,590,000
// =========================================================================
struct Pawn31FamilySpec {
    std::string tag;
    int src;
    int landing;
};

struct Pawn31SeedRow {
    std::string tag;
    int src, landing, kind, raw;
    uint64_t upper, lower;
};

// Decode a pawn31 frame + knights into a real clean_chess::Position (for legal-move cross-validation & filter)
static Position decode_pawn31_position(const std::string& tag, int src, int landing,
                                       int raw, uint64_t upper, uint64_t lower, Color turn) {
    Position b = Position::startpos();
    for (int sq : {int(B1), int(G1), int(B8), int(G8), int(A7) + src}) b.remove_piece(sq);
    static constexpr int CORNERS[4] = {A8, H8, A1, H1};
    int p5 = 1;
    for (int i = 0; i < 4; ++i) {
        int digit = (raw / p5) % 5;
        p5 *= 5;
        int c = CORNERS[i];
        if (digit >= 2 && !(i < 2 && src == (c & 7))) {
            Color pc = (i < 2) ? BLACK : WHITE;
            b.remove_piece(c ^ 8);
            b.put_piece(c ^ 16, pc, PAWN);
        }
        if (digit == 4) {
            Color rc = (i < 2) ? BLACK : WHITE;
            b.remove_piece(c);
            b.put_piece(c ^ 8, rc, ROOK);
        }
        if (digit == 1 || digit == 3) {
            Color rc = (i < 2) ? BLACK : WHITE;
            b.remove_piece(c);
            b.put_piece(c ^ 1, rc, ROOK);
        }
    }
    if ((raw / 625) & 1) { b.remove_piece(F7); b.put_piece(F6, BLACK, PAWN); }
    if ((raw / 625) & 2) { b.remove_piece(F2); b.put_piece(F3, WHITE, PAWN); }
    while (upper) { int sq = std::countr_zero(upper); upper &= upper - 1; b.put_piece(sq, BLACK, KNIGHT); }
    while (lower) { int sq = std::countr_zero(lower); lower &= lower - 1; b.put_piece(sq, WHITE, KNIGHT); }
    b.put_piece(landing, BLACK, PAWN);
    b.castling = reservation_cr(tag);
    b.turn = turn;
    return b;
}

struct Pawn31RunOut {
    std::string log_line;
    std::string err_lines;
    long long legal_edges_verified = 0;
};

// Clean-room independent graph BFS for a single (tag, src, landing) pawn31 family
static Pawn31RunOut solve_pawn31_family(const Pawn31FamilySpec& fam,
                                        const std::vector<Pawn31SeedRow>& all_seeds) {
    const int src = fam.src;
    const int landing = fam.landing;
    const int prot[2] = {fam.tag[0] - '0', fam.tag[1] - '0'};
    const int extra = (src == 0) ? 2 : (src == 7) ? 10 : 0;
    static constexpr int HOME[4] = {A8, H8, A1, H1};
    static constexpr int STEP[4] = {1, 5, 25, 125};
    auto digit = [](int m, int j) { return (m / STEP[j]) % 5; };
    auto set_digit = [&](int m, int j, int val) { return m + (val - digit(m, j)) * STEP[j]; };

    // Enumerate valid static frames `raw` in [0, 2500)
    std::array<int, 2500> raw_to_id;
    raw_to_id.fill(-1);
    std::vector<int> id_to_raw;
    for (int m = 0; m < 2500; ++m) {
        bool ok = true;
        if (src == 0 && digit(m, 0) < 2) ok = false;
        if (src == 7 && digit(m, 1) < 2) ok = false;
        if (src == 5 && ((m / 625) & 1)) ok = false;
        if (landing == 40 && digit(m, 0) >= 2) ok = false;
        if (landing == 47 && digit(m, 1) >= 2) ok = false;
        if (landing == 45 && ((m / 625) & 1)) ok = false;
        for (int side = 0; side < 2; ++side) {
            if (!prot[side]) {
                if ((m / 625) & (1 << side)) ok = false;
            } else {
                int d = digit(m, side * 2 + prot[side] - 1);
                if (d != 0 && d != 2) ok = false;
            }
        }
        if (ok) {
            raw_to_id[m] = static_cast<int>(id_to_raw.size());
            id_to_raw.push_back(m);
        }
    }
    const int M = static_cast<int>(id_to_raw.size());

    // Pair indexing for 2 unordered Black knights over 36 free squares: C(36,2) = 630
    constexpr int K = 630;
    constexpr int SIZE = K * 36;
    std::array<uint64_t, K> pair_mask{};
    std::array<int, K> pa{}, pb{};
    std::array<std::array<int, 36>, 36> pid{};
    int pc = 0;
    for (int i = 0; i < 36; ++i) {
        for (int j = i + 1; j < 36; ++j) {
            pa[pc] = i; pb[pc] = j;
            pid[i][j] = pid[j][i] = pc;
            pair_mask[pc] = bb_sq(i) | bb_sq(j);
            ++pc;
        }
    }

    struct Frame {
        int raw = 0;
        int pawn_layer = 0;
        std::array<int, 36> sq{};
        std::array<int, 64> slot{};
        uint64_t free_board = 0;
        std::array<uint64_t, 36> adj{};
        std::array<uint64_t, 2> safe{}; // safe[0]=Black knight safe from e1, safe[1]=White knight safe from e8
        // Frame-changing edges per side (side 0 = Black, side 1 = White): {dst_frame_id, req_empty_slot, move_from_sq, move_to_sq}
        struct FEdge { int dst_id, req_slot, from_sq, to_sq; };
        std::vector<FEdge> edges[2];
    };

    std::vector<Frame> frames(M);
    for (int fid = 0; fid < M; ++fid) {
        Frame& F = frames[fid];
        F.raw = id_to_raw[fid];
        F.slot.fill(-1);

        // Compute the EXACT 36 empty squares directly by constructing a real clean_chess::Position with no knights!
        Position base = decode_pawn31_position(fam.tag, src, landing, F.raw, 0, 0, WHITE);
        uint64_t empty_bb = ~base.occ_all;
        assert(std::popcount(empty_bb) == 36);
        int idx = 0;
        uint64_t tmp = empty_bb;
        while (tmp) {
            int s = std::countr_zero(tmp);
            tmp &= tmp - 1;
            F.sq[idx] = s;
            F.slot[s] = idx;
            ++idx;
        }
        F.free_board = empty_bb;

        // Pawn layer mask (6 bits: 4 wing pawns + 2 f-pawns)
        int layer = 0;
        for (int j = 0; j < 4; ++j) if (digit(F.raw, j) >= 2) layer |= (1 << j);
        if ((F.raw / 625) & 1) layer |= 16;
        if ((F.raw / 625) & 2) layer |= 32;
        F.pawn_layer = layer;

        // Knight adjacency and non-check masks using clean_chess::knight_attacks
        uint64_t atk_e1 = knight_attacks(E1);
        uint64_t atk_e8 = knight_attacks(E8);
        for (int i = 0; i < 36; ++i) {
            int s = F.sq[i];
            if (!(atk_e1 & bb_sq(s))) F.safe[0] |= bb_sq(i);
            if (!(atk_e8 & bb_sq(s))) F.safe[1] |= bb_sq(i);
            uint64_t ka = knight_attacks(s) & empty_bb;
            while (ka) {
                int ns = std::countr_zero(ka);
                ka &= ka - 1;
                F.adj[i] |= bb_sq(F.slot[ns]);
            }
        }

        // Frame edges: f-pawn pushes, wing-pawn pushes, unfrozen rook shifts
        for (int side = 0; side < 2; ++side) {
            if (!((F.raw / 625) & (1 << side)) && prot[side]) {
                if (side == 1 || (landing != F6 && src != 5)) {
                    int nraw = F.raw + (625 << side);
                    int nid = raw_to_id[nraw];
                    int from_sq = (side == 0) ? F7 : F2;
                    int to_sq   = (side == 0) ? F6 : F3;
                    assert(nid >= 0 && F.slot[to_sq] >= 0);
                    F.edges[side].push_back({nid, F.slot[to_sq], from_sq, to_sq});
                }
            }
        }
        for (int j = 0; j < 4; ++j) {
            int side = j / 2;
            int h = HOME[j], pawn_sq = h ^ 8, push_sq = h ^ 16;
            int d = digit(F.raw, j);
            if (d < 2 && landing != push_sq) {
                int nid = raw_to_id[set_digit(F.raw, j, d + 2)];
                assert(nid >= 0 && F.slot[push_sq] >= 0);
                F.edges[side].push_back({nid, F.slot[push_sq], pawn_sq, push_sq});
            }
            if (prot[side] == 1 + (j % 2)) continue; // Frozen rook
            if (d == 0 || d == 2) {
                int nid = raw_to_id[set_digit(F.raw, j, d + 1)];
                assert(nid >= 0 && F.slot[h ^ 1] >= 0);
                F.edges[side].push_back({nid, F.slot[h ^ 1], h, h ^ 1});
            }
            if (d == 1 || d == 3) {
                int nid = raw_to_id[set_digit(F.raw, j, d - 1)];
                assert(nid >= 0 && F.slot[h] >= 0);
                F.edges[side].push_back({nid, F.slot[h], h ^ 1, h});
            }
            if (d == 2) {
                int nid = raw_to_id[set_digit(F.raw, j, 4)];
                assert(nid >= 0 && F.slot[pawn_sq] >= 0);
                F.edges[side].push_back({nid, F.slot[pawn_sq], h, pawn_sq});
            }
            if (d == 4) {
                int nid = raw_to_id[set_digit(F.raw, j, 2)];
                assert(nid >= 0 && F.slot[h] >= 0);
                F.edges[side].push_back({nid, F.slot[h], pawn_sq, h});
            }
        }
    }

    // Cross-validate EVERY frame's static transitions directly against clean_chess::Position::is_legal!
    long long legal_verified = 0;
    for (int fid = 0; fid < M; ++fid) {
        const Frame& F = frames[fid];
        for (int side = 0; side < 2; ++side) {
            Position base = decode_pawn31_position(fam.tag, src, landing, F.raw, 0, 0,
                                                   side == 0 ? BLACK : WHITE);
            for (const auto& e : F.edges[side]) {
                Move mv(e.from_sq, e.to_sq);
                assert(base.is_legal(mv) && !base.is_capture(mv));
                Position after = base.make_move_unchecked(mv);
                assert(after.castling == base.castling);
                Position expect = decode_pawn31_position(fam.tag, src, landing, frames[e.dst_id].raw, 0, 0,
                                                         side == 0 ? WHITE : BLACK);
                assert(after.bb == expect.bb);
                ++legal_verified;
            }
        }
    }

    // Layer-by-layer BFS over all reachable (frame, turn, upper_pair, lower_slot) states
    auto state_id = [&](int fid, int t, int u, int v) -> int {
        return (fid * 2 + t) * SIZE + u * 36 + v;
    };
    std::vector<uint8_t> vis(static_cast<size_t>(M) * 2 * SIZE, 0);

    int seed_cnt = 0;
    for (const auto& s : all_seeds) {
        if (s.tag != fam.tag || s.src != src || s.landing != landing) continue;
        int fid = raw_to_id[s.raw + extra];
        assert(fid >= 0);
        const Frame& F = frames[fid];
        assert(!(s.upper & s.lower) && !((s.upper | s.lower) & ~F.free_board));
        int u1 = std::countr_zero(s.upper);
        int u2 = std::countr_zero(s.upper & (s.upper - 1));
        int u = pid[F.slot[u1]][F.slot[u2]];
        int v = F.slot[std::countr_zero(s.lower)];
        for (int t : {0, 1}) vis[state_id(fid, t, u, v)] = 1;
        ++seed_cnt;
    }
    assert(seed_cnt > 0);

    // Precompute slot mapping across frame edges: when a piece moves from `from_sq` to `to_sq`,
    // all remaining 35 empty squares stay identical! Only `to_sq` (which must be empty) disappears
    // and `from_sq` appears. So a knight on any of the other 35 empty squares keeps its board square,
    // which maps to `dst.slot[src.sq[k]]`!
    struct EdgeMap {
        int dst_id;
        int req_slot;
        std::array<int, 36> slot_map;
    };
    std::vector<std::vector<EdgeMap>> emaps[2];
    emaps[0].resize(M);
    emaps[1].resize(M);
    for (int fid = 0; fid < M; ++fid) {
        for (int side = 0; side < 2; ++side) {
            for (const auto& e : frames[fid].edges[side]) {
                EdgeMap em;
                em.dst_id = e.dst_id;
                em.req_slot = e.req_slot;
                em.slot_map.fill(-1);
                for (int k = 0; k < 36; ++k) {
                    if (k == e.req_slot) continue;
                    em.slot_map[k] = frames[e.dst_id].slot[frames[fid].sq[k]];
                    assert(em.slot_map[k] >= 0);
                }
                emaps[side][fid].push_back(em);
            }
        }
    }

    for (int layer = 0; layer < 64; ++layer) {
        std::vector<int> q;
        for (int fid = 0; fid < M; ++fid) {
            if (frames[fid].pawn_layer != layer) continue;
            int base = fid * 2 * SIZE;
            for (int off = 0; off < 2 * SIZE; ++off) {
                if (vis[base + off] == 1) q.push_back(base + off);
            }
        }
        for (size_t qi = 0; qi < q.size(); ++qi) {
            int st = q[qi];
            int v = st % 36;
            int u = (st / 36) % K;
            int t = (st / SIZE) % 2;
            int fid = st / (2 * SIZE);
            const Frame& F = frames[fid];
            uint64_t occ = pair_mask[u] | bb_sq(v);

            auto push_state = [&](int nfid, int nt, int nu, int nv) {
                int ns = state_id(nfid, nt, nu, nv);
                if (vis[ns] == 0) {
                    vis[ns] = 1;
                    if (frames[nfid].pawn_layer == layer) q.push_back(ns);
                }
            };

            // Knight moves
            if (t == 1) {
                uint64_t dst = F.adj[v] & F.safe[1] & ~occ;
                while (dst) {
                    int nv = std::countr_zero(dst);
                    dst &= dst - 1;
                    push_state(fid, 0, u, nv);
                }
            } else {
                for (int x : {pa[u], pb[u]}) {
                    int other_u = pa[u] ^ pb[u] ^ x;
                    uint64_t dst = F.adj[x] & F.safe[0] & ~occ;
                    while (dst) {
                        int nx = std::countr_zero(dst);
                        dst &= dst - 1;
                        push_state(fid, 1, pid[nx][other_u], v);
                    }
                }
            }

            // Frame transitions (pawn pushes + rook shifts)
            for (const auto& em : emaps[t][fid]) {
                if (occ & bb_sq(em.req_slot)) continue;
                int nu = pid[em.slot_map[pa[u]]][em.slot_map[pb[u]]];
                int nv = em.slot_map[v];
                push_state(em.dst_id, 1 - t, nu, nv);
            }
        }
    }

    // Scan all geometric targets at turn == 1 (White to move after Black's pawn capture/push)
    long long total1 = 0, left = 0;
    std::ostringstream err_oss;
    for (int fid = 0; fid < M; ++fid) {
        const Frame& F = frames[fid];
        int raw = F.raw;
        for (int u = 0; u < K; ++u) {
            if (pair_mask[u] & ~F.safe[0]) continue;
            uint64_t u_bb = bb_sq(F.sq[pa[u]]) | bb_sq(F.sq[pb[u]]);
            uint64_t vv = F.safe[1] & ~pair_mask[u];
            while (vv) {
                int v = std::countr_zero(vv);
                vv &= vv - 1;
                uint64_t v_bb = bb_sq(F.sq[v]);
                if (landing >= 40 && ((u_bb | v_bb) & bb_sq(48 + src))) continue;
                if (landing >= 40 && ((src == 0 && digit(raw, 0) == 4) || (src == 7 && digit(raw, 1) == 4))) continue;
                if (landing < 40 && ((u_bb | v_bb) & bb_sq(40 + src))) continue;
                ++total1;
                if (vis[state_id(fid, 1, u, v)] == 0) {
                    ++left;
                    bool corner = (src == 0 && ((u_bb | v_bb) & bb_sq(A8))) ||
                                  (src == 7 && ((u_bb | v_bb) & bb_sq(H8)));
                    if (landing < 40 || !corner || src == 5) {
                        err_oss << fam.tag << " " << src << " " << landing << " "
                                << raw << " " << u_bb << " " << v_bb << "\n";
                    }
                }
            }
        }
    }
    std::ostringstream log_oss;
    log_oss << fam.tag << " " << src << " " << landing << " " << total1 << " " << left << "\n";
    return {log_oss.str(), err_oss.str(), legal_verified};
}

// Clean-room 13-pawn bound computations (matching both rank13.py & audit13.py)
static void verify_13pawn_bounds(const std::vector<std::string>& starts_lines) {
    std::cout << "\n=== REBUILD 5: 13-Pawn Rows (1,916) & Exact Upper Bound (1,498,590,000) ===\n";
    // Compute S, A, B
    const std::vector<std::pair<int, int>> S = {{0, 1}, {5, 4}, {5, 6}, {7, 6}};
    using Shape = std::pair<int, std::pair<int, int>>; // (triple_file, (empty0, empty1))
    std::set<Shape> AB;
    for (auto [x, y] : S) {
        for (int z = 0; z < 8; ++z) {
            if (z != x && z != y) AB.insert({y, {std::min(x, z), std::max(x, z)}});
        }
        for (int w = 0; w < 8; ++w) {
            if (w != x && std::abs(w - y) == 1) AB.insert({w, {std::min(x, y), std::max(x, y)}});
        }
    }
    check(AB.size() == 27, "Home shapes |A|B| == 27");

    // Precompute combinations of size 2 and 3 from {0..5}
    std::vector<std::array<int, 2>> c2;
    for (int i = 0; i < 6; ++i) for (int j = i + 1; j < 6; ++j) c2.push_back({i, j});
    std::vector<std::array<int, 3>> c3;
    for (int i = 0; i < 6; ++i) for (int j = i + 1; j < 6; ++j) for (int k = j + 1; k < 6; ++k) c3.push_back({i, j, k});

    auto file_mask = [&](const std::string& w6) -> uint32_t {
        std::vector<int> init;
        for (int i = 0; i < 6; ++i) if (w6[i] != '0') init.push_back(i);
        uint32_t mask = 0;
        if (init.size() == 2) {
            for (size_t j = 0; j < c2.size(); ++j) {
                bool ok = true;
                for (size_t t = 0; t < 2; ++t) {
                    int x = init[t], y = c2[j][t];
                    if (x != y && ((x < y) != (w6[x] == '1'))) { ok = false; break; }
                }
                if (ok) mask |= (1U << j);
            }
        } else if (init.size() == 3) {
            for (size_t j = 0; j < c3.size(); ++j) {
                bool ok = true;
                for (size_t t = 0; t < 3; ++t) {
                    int x = init[t], y = c3[j][t];
                    if (x != y && ((x < y) != (w6[x] == '1'))) { ok = false; break; }
                }
                if (ok) mask |= (1U << j);
            }
        }
        return mask;
    };

    using Locked = std::array<std::string, 8>;
    using Box6 = std::array<uint32_t, 6>;
    std::map<Locked, std::set<Box6>> E;
    std::ostringstream rows13_oss;
    int n13_rows = 0;

    for (const auto& line : starts_lines) {
        auto toks = split_ws(line);
        if (toks[0] != "2") continue;
        const std::string& w = toks[1];
        Locked locked{};
        int tot_len = 0;
        for (int f = 0; f < 8; ++f) {
            std::string sub = w.substr(f * 6, 6);
            if (sub.find('1') != std::string::npos && sub.find('2') != std::string::npos) {
                for (char ch : sub) if (ch != '0') locked[f].push_back(ch);
            }
            tot_len += static_cast<int>(locked[f].size());
        }
        if (tot_len != 13) continue;
        ++n13_rows;
        rows13_oss << line << "\n";
        Box6 box{};
        int bi = 0;
        for (int f = 0; f < 8; ++f) {
            if (!locked[f].empty()) box[bi++] = file_mask(w.substr(f * 6, 6));
        }
        assert(bi == 6);
        E[locked].insert(box);
    }
    write_file_bytes(OUT + "/rebuilt_starts_13.txt", rows13_oss.str());
    check(n13_rows == 1916, "Exactly 1,916 13-pawn rows in model4/starts (got " + std::to_string(n13_rows) + ")");

    // Method A: exact bitmask partition recursion (rank13.py algorithm)
    auto union_size_partition = [&](const std::vector<Box6>& boxes) -> long long {
        auto rec = [&](auto& self, const std::vector<Box6>& cur, int dim) -> long long {
            if (cur.empty()) return 0;
            if (dim == 6) return 1;
            std::map<std::vector<size_t>, int> groups;
            for (int j = 0; j < 20; ++j) {
                std::vector<size_t> subset;
                for (size_t i = 0; i < cur.size(); ++i) {
                    if (cur[i][dim] & (1U << j)) subset.push_back(i);
                }
                if (!subset.empty()) ++groups[subset];
            }
            long long ans = 0;
            for (const auto& [sub, mult] : groups) {
                std::vector<Box6> nxt;
                nxt.reserve(sub.size());
                for (size_t i : sub) nxt.push_back(cur[i]);
                ans += static_cast<long long>(mult) * self(self, nxt, dim + 1);
            }
            return ans;
        };
        return rec(rec, boxes, 0);
    };

    // Method B: independent inclusion-exclusion (audit13.py algorithm)
    auto union_size_inc_exc = [&](const std::vector<Box6>& boxes) -> long long {
        std::map<Box6, long long> terms;
        for (const auto& box : boxes) {
            std::map<Box6, long long> add;
            add[box] += 1;
            for (const auto& [prev, k] : terms) {
                if (k == 0) continue;
                Box6 inter{};
                bool empty = false;
                for (int d = 0; d < 6; ++d) {
                    inter[d] = prev[d] & box[d];
                    if (inter[d] == 0) { empty = true; break; }
                }
                if (!empty) add[inter] -= k;
            }
            for (const auto& [b, k] : add) terms[b] += k;
        }
        long long ans = 0;
        for (const auto& [b, k] : terms) {
            if (k == 0) continue;
            long long prod = 1;
            for (int d = 0; d < 6; ++d) prod *= std::popcount(b[d]);
            ans += k * prod;
        }
        return ans;
    };

    long long pow15_5 = 15LL * 15 * 15 * 15 * 15;
    long long home_bound = static_cast<long long>(AB.size()) * 2 * 20 * pow15_5;
    long long e_part = 0, e_ie = 0;
    std::set<Shape> D;
    for (const auto& [locked, boxset] : E) {
        int t = -1, z0 = -1, z1 = -1;
        for (int f = 0; f < 8; ++f) {
            if (locked[f].size() == 3) t = f;
            else if (locked[f].empty()) { if (z0 == -1) z0 = f; else z1 = f; }
        }
        Shape sh{t, {z0, z1}};
        D.insert(sh);
        if (AB.count(sh)) continue;
        std::vector<Box6> vec(boxset.begin(), boxset.end());
        long long s1 = union_size_partition(vec);
        long long s2 = union_size_inc_exc(vec);
        check(s1 == s2, "Partition vs Inclusion-Exclusion match");
        e_part += s1;
        e_ie += s2;
    }
    std::set<Shape> D_or_AB = AB;
    D_or_AB.insert(D.begin(), D.end());
    long long total_bound = home_bound + e_part;
    check(home_bound == 820125000LL && e_part == 678465000LL && e_ie == 678465000LL && total_bound == 1498590000LL,
          "Exact 13-pawn upper bound 820,125,000 + 678,465,000 = 1,498,590,000");
    check(AB.size() == 27 && D.size() == 45 && D_or_AB.size() == 54, "Exact shape counts 27, 45, 54");
    std::cout << "  13-pawn rows=" << n13_rows << ", shapes=(|A|B|=" << AB.size() << ", |D|=" << D.size()
              << ", |D|A|B|=" << D_or_AB.size() << "), Home=" << home_bound
              << ", E(partition)=" << e_part << ", E(inc-exc)=" << e_ie
              << ", Total=" << total_bound << " : PASS\n";
}

static void rebuild_pawn31_to_starts() {
    const std::string base3 = ROOT + "/Knight-Defense/mirror/Checkmate-47/Checkmate-31-Equality/"
                                     "Checkmate-Four-Diagonals/Checkmate-Three-Steps";
    const std::string pawn31_dir = base3 + "/Checkmate-30-Proof/pawn31";
    const std::string pairs_dir = base3 + "/pairs";

    // Stage A: Verify all 756 startpos seed games in pawn31/allseeds using clean_chess.hpp!
    std::cout << "\n=== REBUILD 2: pawn31/full.log & full.err (138 graphs from verified startpos allseeds) ===\n";
    std::map<std::tuple<std::string, int, int, int, int, uint64_t, uint64_t>, std::set<std::pair<int, int>>> seed_map;
    std::vector<Pawn31SeedRow> unique_seeds;
    int allseed_games = 0;
    {
        std::ifstream in(pawn31_dir + "/allseeds");
        std::string line;
        while (std::getline(in, line)) {
            line = trim_cr(line);
            if (line.empty()) continue;
            auto toks = split_ws(line);
            std::string tag = toks[0];
            int src = std::stoi(toks[1]), landing = std::stoi(toks[2]), kind = std::stoi(toks[3]);
            int raw = std::stoi(toks[4]);
            uint64_t upper = std::stoull(toks[5]), lower = std::stoull(toks[6]);
            int first = std::stoi(toks[7]), turn = std::stoi(toks[8]);

            Position b = Position::startpos();
            b.turn = (first == 1) ? WHITE : BLACK;
            Game g(b);
            for (size_t j = 9; j < toks.size(); ++j) {
                Move mv = Move::from_uci(toks[j]);
                check(!g.is_automatic_game_over() && !g.pos.is_castling(mv), "allseeds FIDE legal");
                g.push(mv);
            }
            int adj_raw = raw + ((src == 7 && landing == G5) ? 10 : 0);
            // Reference board matches decode_seed in pawn31/replay.py
            Position ref = Position::startpos();
            for (int sq : {B1, G1, B8, G8}) ref.remove_piece(sq);
            static constexpr int CORNERS[4] = {A8, H8, A1, H1};
            int p5 = 1;
            for (int w = 0; w < 4; ++w) {
                int d = (adj_raw / p5) % 5;
                p5 *= 5;
                int h = CORNERS[w];
                Color c = (w < 2) ? BLACK : WHITE;
                if (d >= 2) { ref.remove_piece(h ^ 8); ref.put_piece(h ^ 16, c, PAWN); }
                if (d == 4) { ref.remove_piece(h); ref.put_piece(h ^ 8, c, ROOK); }
                if (d == 1 || d == 3) { ref.remove_piece(h); ref.put_piece(h ^ 1, c, ROOK); }
            }
            if ((adj_raw / 625) & 1) { ref.remove_piece(F7); ref.put_piece(F6, BLACK, PAWN); }
            if ((adj_raw / 625) & 2) { ref.remove_piece(F2); ref.put_piece(F3, WHITE, PAWN); }
            int origin = A7 + src - ((src == 7 && landing == G5) ? 8 : 0);
            ref.remove_piece(origin);
            ref.put_piece(landing, BLACK, PAWN);
            uint64_t u_tmp = upper, l_tmp = lower;
            while (u_tmp) { int sq = std::countr_zero(u_tmp); u_tmp &= u_tmp - 1; ref.put_piece(sq, BLACK, KNIGHT); }
            while (l_tmp) { int sq = std::countr_zero(l_tmp); l_tmp &= l_tmp - 1; ref.put_piece(sq, WHITE, KNIGHT); }
            ref.castling = reservation_cr(tag);

            check(g.pos.board_fen() == ref.board_fen() &&
                  g.pos.turn == (turn == 1 ? WHITE : BLACK) &&
                  !g.pos.has_legal_en_passant() &&
                  (g.pos.castling & ref.castling) == ref.castling &&
                  ref.piece_count() == 31,
                  "allseeds startpos game matches decoded seed");
            auto key = std::make_tuple(tag, src, landing, kind, raw, upper, lower);
            if (!seed_map.count(key)) unique_seeds.push_back({tag, src, landing, kind, raw, upper, lower});
            seed_map[key].insert({first, turn});
            ++allseed_games;
        }
    }
    check(allseed_games == 756 && unique_seeds.size() == 189, "756 startpos seed games -> 189 unique seeds");
    for (const auto& [k, v] : seed_map) check(v.size() == 4, "Every seed reached under all 4 (starter,turn)");

    // Extract sorted 138 families matching pawn31/replay.py sort order: (tag, int(src), int(landing))
    std::set<std::tuple<std::string, int, int>> fam_set;
    for (const auto& s : unique_seeds) fam_set.emplace(s.tag, s.src, s.landing);
    std::vector<Pawn31FamilySpec> fams;
    for (const auto& [t, sr, la] : fam_set) fams.push_back({t, sr, la});
    check(fams.size() == 138, "138 pawn31 families extracted from startpos seeds");

    // Stage B: Run clean-room 138-family graph BFS in parallel with OpenMP!
    std::vector<Pawn31RunOut> outs(fams.size());
    #pragma omp parallel for schedule(dynamic)
    for (size_t i = 0; i < fams.size(); ++i) {
        outs[i] = solve_pawn31_family(fams[i], unique_seeds);
    }

    std::string rebuilt_full_log, rebuilt_full_err;
    long long total_edges_checked = 0;
    for (const auto& o : outs) {
        rebuilt_full_log += o.log_line;
        rebuilt_full_err += o.err_lines;
        total_edges_checked += o.legal_edges_verified;
    }
    write_file_bytes(OUT + "/rebuilt_pawn31_full.log", rebuilt_full_log);
    write_file_bytes(OUT + "/rebuilt_pawn31_full.err", rebuilt_full_err);

    std::string orig_full_log = read_file_bytes(pawn31_dir + "/full.log");
    std::string orig_full_err = read_file_bytes(pawn31_dir + "/full.err");
    bool log_match = (rebuilt_full_log == orig_full_log);
    // Compare full.err as sets (independent clean-room slot ordering vs archive slot ordering)
    auto to_sorted_lines = [](const std::string& text) {
        std::vector<std::string> v;
        std::istringstream iss(text);
        std::string ln;
        while (std::getline(iss, ln)) { ln = trim_cr(ln); if (!ln.empty()) v.push_back(ln); }
        std::sort(v.begin(), v.end());
        return v;
    };
    auto rebuilt_err_set = to_sorted_lines(rebuilt_full_err);
    auto orig_err_set = to_sorted_lines(orig_full_err);
    bool err_set_match = (rebuilt_err_set == orig_err_set);
    check(log_match && err_set_match, "rebuilt pawn31 full.log exact & full.err 100% set-identical");
    std::cout << "  Verified 756 startpos seed games -> 138 graphs (" << total_edges_checked
              << " frame transitions cross-checked by clean_chess::is_legal).\n"
              << "  full.log diff: " << (log_match ? "EXACT BIT-FOR-BIT MATCH" : "DIFFERS")
              << " | full.err set-diff (" << rebuilt_err_set.size() << " misses): "
              << (err_set_match ? "EXACT 100% SET-IDENTICAL (0 diffs)" : "DIFFERS") << "\n";

    // Stage C: Clean-room filter.py on our freshly rebuilt full.err -> rebuilt filter.log (1,075 diagrams)!
    std::cout << "\n=== REBUILD 3: pawn31/filter.log (1,075 diagrams from freshly rebuilt 2,617 misses) ===\n";
    struct CaseRow { std::string tag; int src, landing; Position b; };
    std::vector<CaseRow> all_cases;
    using MissKey = std::tuple<std::string, int, int, std::string, int, uint8_t>;
    std::set<MissKey> missed;
    auto mkey = [](const std::string& t, int s, int l, const Position& p) -> MissKey {
        return {t, s, l, p.board_fen(), p.turn == WHITE ? 1 : 0, p.castling};
    };
    {
        std::istringstream iss(rebuilt_full_err);
        std::string line;
        while (std::getline(iss, line)) {
            if (line.empty()) continue;
            auto toks = split_ws(line);
            std::string t = toks[0];
            int s = std::stoi(toks[1]), l = std::stoi(toks[2]), raw = std::stoi(toks[3]);
            uint64_t up = std::stoull(toks[4]), lo = std::stoull(toks[5]);
            Position b = decode_pawn31_position(t, s, l, raw, up, lo, WHITE);
            check(b.is_valid() && !b.in_check() && b.piece_count() == 31, "Decoded miss valid");
            all_cases.push_back({t, s, l, b});
            missed.insert(mkey(t, s, l, b));
        }
    }
    check(all_cases.size() == 2617 && missed.size() == 2617, "2,617 freshly rebuilt misses");

    auto step_quiet = [](const Position& b, Move m, Position& out) -> bool {
        if (!b.is_legal(m) || b.is_capture(m)) return false;
        out = b.make_move_unchecked(m);
        return out.castling == b.castling;
    };

    auto pairable_rejoin = [&](const CaseRow& cr) -> bool {
        int origin = (cr.landing < A6 ? A6 : A7) + cr.src;
        int pcc = (cr.src == 0 || cr.src == 7) ? (A8 + cr.src) : NO_SQ;
        auto cand_ok = [&](const Position& p) -> bool {
            if (p.has_piece(origin) || !p.is_valid() || p.in_check()) return false;
            if (cr.landing >= A6 && pcc != NO_SQ && p.piece_type_at(pcc) == KNIGHT) return false;
            return !missed.count(mkey(cr.tag, cr.src, cr.landing, p));
        };
        uint64_t wn = cr.b.pieces(WHITE, KNIGHT);
        uint64_t vac = ~cr.b.occ_all;
        while (wn) {
            int end = std::countr_zero(wn);
            wn &= wn - 1;
            uint64_t l_hops = knight_attacks(end) & vac;
            while (l_hops) {
                int last = std::countr_zero(l_hops);
                l_hops &= l_hops - 1;
                uint64_t p_hops = knight_attacks(last) & vac;
                while (p_hops) {
                    int prev = std::countr_zero(p_hops);
                    p_hops &= p_hops - 1;
                    Position p = cr.b;
                    p.remove_piece(end);
                    p.put_piece(prev, WHITE, KNIGHT);
                    if (!cand_ok(p)) continue;
                    Position mid;
                    if (!step_quiet(p, Move(prev, last), mid)) continue;
                    for (Move outb : mid.legal_moves(false)) {
                        if (mid.piece_type_at(outb.from) == PAWN) continue;
                        Position moved, back, done;
                        if (!step_quiet(mid, outb, moved)) continue;
                        if (!step_quiet(moved, Move(last, end), back)) continue;
                        if (!step_quiet(back, Move(outb.to, outb.from), done)) continue;
                        if (done.turn == cr.b.turn && done.castling == cr.b.castling && done.bb == cr.b.bb) {
                            return true;
                        }
                    }
                }
            }
        }
        return false;
    };

    std::vector<uint8_t> kept(all_cases.size(), 0);
    #pragma omp parallel for schedule(dynamic)
    for (size_t i = 0; i < all_cases.size(); ++i) {
        kept[i] = pairable_rejoin(all_cases[i]) ? 0 : 1;
    }

    struct FilterRow { std::string tag; int x, y; Position b; };
    std::vector<FilterRow> filter_rows;
    std::ostringstream filt_oss;
    int left_cnt = 0;
    for (size_t i = 0; i < all_cases.size(); ++i) if (kept[i]) ++left_cnt;
    filt_oss << "Two-jump restoration " << (static_cast<int>(all_cases.size()) - left_cnt) << "\n";
    filt_oss << "Final misses " << left_cnt << "\n";
    for (size_t i = 0; i < all_cases.size(); ++i) {
        if (!kept[i]) continue;
        const auto& cr = all_cases[i];
        int x = (cr.landing < A6 ? A6 : A7) + cr.src;
        filt_oss << cr.tag << " " << square_name(x) << " " << square_name(cr.landing) << " "
                 << cr.b.board_fen() << "\n";
        filter_rows.push_back({cr.tag, x, cr.landing, cr.b});
    }
    std::string rebuilt_filter_log = filt_oss.str();
    write_file_bytes(OUT + "/rebuilt_filter.log", rebuilt_filter_log);
    std::string orig_filter_log = read_file_bytes(pawn31_dir + "/filter.log");
    bool filter_set_match = (to_sorted_lines(rebuilt_filter_log) == to_sorted_lines(orig_filter_log));
    check(left_cnt == 1075 && filter_set_match, "rebuilt_filter.log 100% set-identical with pawn31/filter.log");
    std::cout << "  Two-jump restoration=" << (2617 - left_cnt) << ", Final misses=" << left_cnt
              << ". Set-diff vs pawn31/filter.log: "
              << (filter_set_match ? "EXACT 100% SET-IDENTICAL (0 diffs)" : "DIFFERS") << "\n";

    // Stage D: Clean-room model4/starts rebuild from freshly rebuilt filter_rows + pairs/!
    // Map pairs/ row indices (which reference filter.log's line order) onto board keys so Stage D
    // operates directly on our freshly rebuilt 1,075 diagrams independent of line ordering!
    std::cout << "\n=== REBUILD 4: model4/starts (3,852 rows = 9 n=1 + 3,843 n=2 from freshly rebuilt 1,075 diagrams) ===\n";
    using DiagKey = std::tuple<std::string, int, int, std::string>; // tag, x, y, board_fen
    std::vector<DiagKey> orig_idx_to_diag;
    {
        std::istringstream iss(orig_filter_log);
        std::string ln;
        int lno = 0;
        while (std::getline(iss, ln)) {
            ln = trim_cr(ln);
            if (++lno <= 2 || ln.empty()) continue;
            auto toks = split_ws(ln);
            orig_idx_to_diag.emplace_back(toks[0], parse_square(toks[1]), parse_square(toks[2]), toks[3]);
        }
    }
    std::set<std::pair<DiagKey, std::string>> covered;
    for (const char* fn : {"a0.txt", "a270.txt", "a540.txt", "a810.txt", "split.txt"}) {
        std::ifstream in(pairs_dir + "/" + fn);
        std::string line;
        while (std::getline(in, line)) {
            line = trim_cr(line);
            if (line.empty()) continue;
            auto toks = split_ws(line);
            if (toks.size() <= 2) continue;
            int idx = std::stoi(toks[0]);
            covered.emplace(orig_idx_to_diag.at(idx), toks[1]);
        }
    }

    using BadKey = std::tuple<std::string, int, int, std::string, int, uint8_t>;
    std::set<BadKey> bad_filter;
    auto bkey = [](const std::string& t, int x, int y, const Position& p) -> BadKey {
        return {t, x, y, p.board_fen(), p.turn == WHITE ? 1 : 0, p.castling};
    };
    for (const auto& fr : filter_rows) bad_filter.insert(bkey(fr.tag, fr.x, fr.y, fr.b));

    auto ok_filter = [&](const std::string& t, int x, int y, const Position& a) -> bool {
        if (a.has_piece(x) || !a.is_valid() || a.in_check()) return false;
        if ((x == 48 || x == 55) && a.piece_type_at(x + 8) == KNIGHT) return false;
        return !bad_filter.count(bkey(t, x, y, a));
    };

    auto locks_fn = [](const Position& b) {
        for (int sq : {0, 7, 23}) if (b.mailbox[sq] == -int(KNIGHT)) return true;
        return false;
    };

    auto word48 = [](const Position& b) -> std::string {
        std::string q;
        q.reserve(48);
        for (int j = 0; j < 8; ++j) {
            for (int x = 8 + j; x < 56; x += 8) {
                if (b.piece_type_at(x) != PAWN) q.push_back('0');
                else q.push_back(b.color_at(x) == WHITE ? '1' : '2');
            }
        }
        return q;
    };

    std::set<std::pair<int, std::string>> seeds;
    auto add_seed = [&](int s, const Position& b) {
        assert(b.piece_count() == 32 - s);
        seeds.emplace(s, word48(b));
        seeds.emplace(s, word48(b.mirror()));
    };

    // n = 1 seeds
    {
        Position b = Position::startpos();
        b.remove_piece(B1);
        add_seed(1, b);
        for (auto [x, y] : std::vector<std::pair<int, int>>{{48, 41}, {53, 44}, {53, 46}, {55, 46}}) {
            Position a = b;
            a.remove_piece(x);
            a.put_piece(y, BLACK, PAWN);
            add_seed(1, a);
        }
    }

    auto replay_cap_end = [&](const Position& a, const std::vector<Move>& seq, Position& out) -> bool {
        Position p = a;
        for (size_t j = 0; j < seq.size(); ++j) {
            Move mv = seq[j];
            bool expect_cap = (j == seq.size() - 1);
            if (!p.is_legal(mv) || p.is_capture(mv) != expect_cap || p.is_castling(mv)) return false;
            p = p.make_move_unchecked(mv);
        }
        if (p.castling != a.castling || p.has_legal_en_passant()) return false;
        out = p;
        return true;
    };

    auto other_cap = [&](const FilterRow& fr, Move mm, Move m, const Position& target) -> bool {
        int s = std::countr_zero(fr.b.pieces(WHITE, KNIGHT));
        int h = s ^ 17;
        if (fr.b.mailbox[h] != -int(KNIGHT)) return false;
        uint64_t cand = knight_attacks(s) & ~fr.b.occ_all;
        while (cand) {
            int z = std::countr_zero(cand);
            cand &= cand - 1;
            Position a = fr.b;
            a.remove_piece(s); a.put_piece(z, WHITE, KNIGHT);
            a.remove_piece(h); a.put_piece(s, BLACK, KNIGHT);
            if (!ok_filter(fr.tag, fr.x, fr.y, a)) continue;
            Position q;
            if (replay_cap_end(a, {mm, Move(s, h), Move(z, s), m}, q)) {
                if (q.turn == target.turn && q.castling == target.castling && q.bb == target.bb) {
                    check(!a.has_legal_en_passant() && fam_set.count({fr.tag, fr.x % 8, fr.y}) == 1,
                          "newseeds other_cap start valid");
                    return true;
                }
            }
        }
        return false;
    };

    int cnt1 = 0, cnt2 = 0, cnt_joined = 0;
    auto takebb = [&](const FilterRow& fr, const Position& b, Move mm, Move m, int j) {
        Position a = b.make_move_unchecked(m);
        if (a.castling != b.castling) return;
        if (j == 1) ++cnt1; else ++cnt2;
        if (j == 2 && !locks_fn(fr.b)) {
            if (other_cap(fr, mm, m, a)) { ++cnt_joined; return; }
        }
        PieceType pf = b.piece_type_at(m.from);
        PieceType pt = b.piece_type_at(m.to);
        check(!(pf == PAWN && pt == PAWN) && pt != NONE, "newseeds non-pvp capture");
        add_seed(2, a);
    };

    for (int i = 0; i < static_cast<int>(filter_rows.size()); ++i) {
        const auto& fr = filter_rows[i];
        DiagKey dk{fr.tag, fr.x, fr.y, fr.b.board_fen()};
        for (Move mm : fr.b.legal_moves(false)) {
            if (fr.b.is_capture(mm)) {
                takebb(fr, fr.b, mm, mm, 1);
                continue;
            }
            Position q;
            if (!step_quiet(fr.b, mm, q)) continue;
            if (covered.count({dk, mm.to_uci()})) continue;
            for (Move n : q.legal_moves(true)) {
                takebb(fr, q, mm, n, 2);
            }
        }
    }

    check(cnt1 == 4513 && cnt2 == 22552 && cnt_joined == 16582 && seeds.size() == 3852,
          "Exact newseeds counts {1:4513, 2:22552, joined:16582} and 3,852 seeds");

    std::ostringstream starts_oss;
    std::vector<std::string> starts_lines;
    int n1_cnt = 0, n2_cnt = 0;
    for (const auto& [s, w] : seeds) {
        std::string row = std::to_string(s) + " " + w;
        starts_oss << row << "\n";
        starts_lines.push_back(row);
        if (s == 1) ++n1_cnt; else ++n2_cnt;
    }
    std::string rebuilt_starts = starts_oss.str();
    write_file_bytes(OUT + "/rebuilt_starts", rebuilt_starts);

    std::string orig_starts_wing = read_file_bytes(ROOT + "/Wing-Checks/Thirteen/model4/starts");
    std::string orig_starts_fd = read_file_bytes(ROOT + "/Knight-Defense/mirror/Checkmate-47/Checkmate-31-Equality/"
                                                        "Checkmate-Four-Diagonals/model4/starts");
    bool match_wing = (rebuilt_starts == orig_starts_wing);
    bool match_fd = (rebuilt_starts == orig_starts_fd);
    check(n1_cnt == 9 && n2_cnt == 3843 && match_wing && match_fd,
          "rebuilt_starts exact byte-for-byte match with BOTH archived model4/starts");
    std::cout << "  counts={1:" << cnt1 << ", 2:" << cnt2 << ", joined:" << cnt_joined
              << "}, seeds=" << seeds.size() << " (n=1: " << n1_cnt << ", n=2: " << n2_cnt << ").\n"
              << "  Byte-for-byte diff vs Wing-Checks/Thirteen/model4/starts: "
              << (match_wing ? "EXACT BIT-FOR-BIT MATCH (0 bytes diff)" : "DIFFERS") << "\n"
              << "  Byte-for-byte diff vs Checkmate-Four-Diagonals/model4/starts: "
              << (match_fd ? "EXACT BIT-FOR-BIT MATCH (0 bytes diff)" : "DIFFERS") << "\n";

    // Stage E: 13-pawn rows & upper bound
    verify_13pawn_bounds(starts_lines);
}

int main() {
    auto t0 = std::chrono::steady_clock::now();
    std::cout << "OpenMP max threads: " << omp_get_max_threads() << "\n";
    try {
        rebuild_remove();
        rebuild_pawn31_to_starts();
    } catch (const std::exception& e) {
        std::cerr << "[EXCEPTION] " << e.what() << "\n";
        ++g_fail;
    }
    auto t1 = std::chrono::steady_clock::now();
    double sec = std::chrono::duration<double>(t1 - t0).count();
    std::cout << "\n=== REBUILD PART 1 SUMMARY ===\n"
              << "Assertions Passed: " << g_pass << "  Failed: " << g_fail
              << "  Elapsed: " << std::fixed << std::setprecision(3) << sec << " s\n";
    return g_fail == 0 ? 0 : 1;
}
