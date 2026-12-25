// C++20/OpenMP Exact 3-Knight Reachability Prover for:
//   Part 1: ALL I-preD O×N (officer takes knight before D) across ALL 11 castling tags
//           (Q01, Q02, Q10, Q11, Q12, Q20, Q21, Q22, B02, B12, B22) and BOTH victim colors!
//   Part 2: ALL 43,593 distinct 30-piece O×N (NxN / RxN) targets in i_postd_oxn.txt
//           (s5 + w5ucorner + w5c3 + wave4/bishop)!
//
// Seeds: Independently verified (Qd1/Bf1 + Nb1/Nb8) KQkq seeds from verify_seeds.py
// (both starters, both turns, all 4 castling rights intact, zero EP).
// Every edge is a legal quiet move preserving reserved castling rights and king safety.

#ifdef NDEBUG
#error keep assertions
#endif
#include <bits/stdc++.h>
#include <omp.h>
using namespace std;

using U64 = uint64_t;
static inline U64 bit(int s) { return U64(1) << s; }

static U64 KNIGHT_ATK[64];
static int PAIR_IDX[37][37];
static pair<int,int> PAIR_SQ[666];

static void init_tables() {
    for (int s = 0; s < 64; s++) {
        int r = s / 8, f = s % 8;
        U64 m = 0;
        const int dr[8] = {-2,-2,-1,-1,1,1,2,2};
        const int df[8] = {-1,1,-2,2,-2,2,-1,1};
        for (int k = 0; k < 8; k++) {
            int nr = r + dr[k], nf = f + df[k];
            if (nr >= 0 && nr < 8 && nf >= 0 && nf < 8) m |= bit(nr * 8 + nf);
        }
        KNIGHT_ATK[s] = m;
    }
    int idx = 0;
    for (int i = 0; i < 37; i++) {
        for (int j = 0; j < 37; j++) PAIR_IDX[i][j] = -1;
    }
    for (int i = 0; i < 37; i++) {
        for (int j = i + 1; j < 37; j++) {
            PAIR_IDX[i][j] = PAIR_IDX[j][i] = idx;
            PAIR_SQ[idx] = {i, j};
            idx++;
        }
    }
    assert(idx == 666);
}

// Wing corners: 0=a8(56), 1=h8(63), 2=a1(0), 3=h1(7)
static const int HCORN[4] = {56, 63, 0, 7};

struct Frame {
    int code; // packed (w0..w3 base-5, fu, fl, kd1)
    U64 occ;  // 27 non-knight pieces
    int lking; // 4 (e1) or 3 (d1)
    int uking; // 60 (e8)
    int sq_of[37];
    int slot_of[64];
    struct Edge { int dst_frame; int side; int from_sq; int to_sq; int is_king; };
    vector<Edge> edges;
};

struct TagSpec {
    char kind; // 'Q' or 'B'
    int tu, tl; // 0, 1, 2
    string name() const { return string(1, kind) + to_string(tu) + to_string(tl); }
};

// Check if king at ksq is attacked by ANY opponent non-knight piece (pawns, rooks, bishops, queens, king)
// For our frames, sliders/pawns/kings are fixed and known; checking explicitly ensures 100% safety even after D!
static bool slider_or_pawn_attacks(U64 occ, U64 opp_pawns, U64 opp_rooks, U64 opp_bishops, U64 opp_queens, int opp_color, int ksq) {
    // Pawn attacks on ksq: if opp is White (1), pawns below attack ksq; if Black (0), pawns above attack ksq
    int kr = ksq / 8, kf = ksq % 8;
    int pr = opp_color == 1 ? kr - 1 : kr + 1;
    if (pr >= 0 && pr < 8) {
        if (kf > 0 && (opp_pawns & bit(pr * 8 + kf - 1))) return true;
        if (kf < 7 && (opp_pawns & bit(pr * 8 + kf + 1))) return true;
    }
    // Rook / Queen rays
    const int rdr[4] = {1,-1,0,0}, rdf[4] = {0,0,1,-1};
    U64 rq = opp_rooks | opp_queens;
    for (int d = 0; d < 4; d++) {
        int r = kr + rdr[d], f = kf + rdf[d];
        while (r >= 0 && r < 8 && f >= 0 && f < 8) {
            U64 b = bit(r * 8 + f);
            if (occ & b) { if (rq & b) return true; break; }
            r += rdr[d]; f += rdf[d];
        }
    }
    // Bishop / Queen rays
    const int bdr[4] = {1,1,-1,-1}, bdf[4] = {1,-1,1,-1};
    U64 bq = opp_bishops | opp_queens;
    for (int d = 0; d < 4; d++) {
        int r = kr + bdr[d], f = kf + bdf[d];
        while (r >= 0 && r < 8 && f >= 0 && f < 8) {
            U64 b = bit(r * 8 + f);
            if (occ & b) { if (bq & b) return true; break; }
            r += bdr[d]; f += bdf[d];
        }
    }
    return false;
}

// Build pre-D frame graph for a given TagSpec
static vector<Frame> build_pred_frames(const TagSpec& ts, vector<int>& code_to_idx) {
    code_to_idx.assign(5000, -1);
    vector<Frame> frames;
    int max_kd1 = (ts.kind == 'Q' && ts.tl == 0) ? 2 : 1;
    int max_fu = (ts.tu != 0) ? 2 : 1;
    int max_fl = (ts.tl != 0) ? 2 : 1;

    for (int kd1 = 0; kd1 < max_kd1; kd1++)
    for (int fl = 0; fl < max_fl; fl++)
    for (int fu = 0; fu < max_fu; fu++)
    for (int r = 0; r < 625; r++) {
        int w[4] = {r % 5, (r / 5) % 5, (r / 25) % 5, (r / 125) % 5};
        // Check reservations: tu==1 -> w[0] in {0,2}; tu==2 -> w[1] in {0,2}; tl==1 -> w[2] in {0,2}; tl==2 -> w[3] in {0,2}
        if (ts.tu == 1 && (w[0] != 0 && w[0] != 2)) continue;
        if (ts.tu == 2 && (w[1] != 0 && w[1] != 2)) continue;
        if (ts.tl == 1 && (w[2] != 0 && w[2] != 2)) continue;
        if (ts.tl == 2 && (w[3] != 0 && w[3] != 2)) continue;

        U64 occ = 0xFFFF00000000FFFFULL;
        // Remove all 4 knights + first victim (d1=3 or f1=5)
        occ ^= bit(1) | bit(6) | bit(57) | bit(62) | bit(ts.kind == 'Q' ? 3 : 5);
        if (kd1) { occ ^= bit(4); occ |= bit(3); }
        for (int i = 0; i < 4; i++) {
            int h = HCORN[i];
            if (w[i] >= 2) { occ ^= bit(h ^ 8); occ |= bit(h ^ 16); }
            if (w[i] == 1 || w[i] == 3) { occ ^= bit(h); occ |= bit(h ^ 1); }
            if (w[i] == 4) { occ ^= bit(h); occ |= bit(h ^ 8); }
        }
        if (fu) { occ ^= bit(53); occ |= bit(45); }
        if (fl) { occ ^= bit(13); occ |= bit(21); }
        assert(__builtin_popcountll(occ) == 27);

        Frame fr;
        fr.code = r + 625 * (fu + 2 * fl + 4 * kd1);
        fr.occ = occ;
        fr.lking = kd1 ? 3 : 4;
        fr.uking = 60;
        int cnt = 0;
        for (int s = 0; s < 64; s++) {
            if (!(occ & bit(s))) {
                fr.slot_of[s] = cnt;
                fr.sq_of[cnt] = s;
                cnt++;
            } else {
                fr.slot_of[s] = -1;
            }
        }
        assert(cnt == 37);
        code_to_idx[fr.code] = (int)frames.size();
        frames.push_back(move(fr));
    }

    // Build transitions between frames
    for (int fi = 0; fi < (int)frames.size(); fi++) {
        int code = frames[fi].code;
        int r = code % 625;
        int rem = code / 625;
        int fu = rem & 1, fl = (rem >> 1) & 1, kd1 = (rem >> 2) & 1;
        int w[4] = {r % 5, (r / 5) % 5, (r / 25) % 5, (r / 125) % 5};
        int p5[4] = {1, 5, 25, 125};

        auto add_edge = [&](int dst_code, int side, int from_sq, int to_sq, int is_king) {
            int di = code_to_idx[dst_code];
            if (di >= 0) frames[fi].edges.push_back({di, side, from_sq, to_sq, is_king});
        };

        for (int i = 0; i < 4; i++) {
            int side = (i < 2) ? 0 : 1; // 0=Upper(Black), 1=Lower(White)
            int h = HCORN[i];
            int d = w[i];
            auto wlink = [&](int nd, int fsq, int tsq) {
                add_edge(code + (nd - d) * p5[i], side, fsq, tsq, 0);
            };
            if (d == 0 || d == 2) wlink(d + 1, h, h ^ 1);
            if (d == 1 || d == 3) wlink(d - 1, h ^ 1, h);
            if (d == 2) wlink(4, h, h ^ 8);
            if (d == 4) wlink(2, h ^ 8, h);
            if (d < 2) wlink(d + 2, h ^ 8, h ^ 16); // pawn single step (irreversible!)
        }
        if (!fu && max_fu == 2) add_edge(code + 625, 0, 53, 45, 0);
        if (!fl && max_fl == 2) add_edge(code + 1250, 1, 13, 21, 0);
        if (max_kd1 == 2) {
            if (!kd1) add_edge(code + 2500, 1, 4, 3, 1);
            else add_edge(code - 2500, 1, 3, 4, 1);
        }
    }
    return frames;
}

static const int STATES_PER_FRAME = 666 * 37 * 2; // 49,284

static inline size_t state_idx(int fi, int pair_i, int sing_i, int turn) {
    return (size_t)fi * STATES_PER_FRAME + (pair_i * 37 + sing_i) * 2 + turn;
}

// Run full pre-D 3-knight BFS for (ts, vic_color)
// vic_color: 0 = Upper knight missing (Lower has 2 knights -> pair, Upper has 1 -> single)
//            1 = Lower knight missing (Upper has 2 knights -> pair, Lower has 1 -> single)
struct PreDResult {
    TagSpec ts;
    int vic_color;
    vector<Frame> frames;
    vector<int> code_to_idx;
    vector<uint8_t> vis; // 1 byte per state (fast, ~100MB max)
    long long reachable_cnt = 0;
    long long targets_cnt = 0;
    long long miss_noncheck = 0;
    long long miss_check_no_origin = 0;
    long long miss_check_real = 0;
    vector<tuple<int,int,int,int,int>> nc_samples; // code, sq_a, sq_b, sq_s, is_chk
    vector<tuple<int,int,int,int,int>> chk_samples;
};

static PreDResult run_pred_bfs(const TagSpec& ts, int vic_color) {
    PreDResult res;
    res.ts = ts;
    res.vic_color = vic_color;
    res.frames = build_pred_frames(ts, res.code_to_idx);
    int NF = (int)res.frames.size();
    res.vis.assign((size_t)NF * STATES_PER_FRAME, 0);

    // Pair color = 1 - vic_color, Single color = vic_color
    // Seed: frame 0 (all pawns home, rooks on corners, Ke1, Ke8), both turns!
    // Missing knight: b8 (57) if vic_color==0 else b1 (1).
    // Surviving knights:
    //   if vic_color==0: Lower pair = {1, 6}, Upper single = 62 (g8)
    //   if vic_color==1: Upper pair = {57, 62}, Lower single = 6 (g1)
    int f0 = res.code_to_idx[0];
    assert(f0 >= 0);
    const Frame& fr0 = res.frames[f0];
    int p1 = (vic_color == 0) ? fr0.slot_of[1] : fr0.slot_of[57];
    int p2 = (vic_color == 0) ? fr0.slot_of[6] : fr0.slot_of[62];
    int sg = (vic_color == 0) ? fr0.slot_of[62] : fr0.slot_of[6];
    assert(p1 >= 0 && p2 >= 0 && sg >= 0);
    int pi0 = PAIR_IDX[p1][p2];

    deque<uint32_t> q; // wait: up to 2000 * 49284 = 98M fits in uint32_t!
    auto enqueue = [&](int fi, int pi, int si, int turn) {
        size_t id = state_idx(fi, pi, si, turn);
        if (!res.vis[id]) {
            res.vis[id] = 1;
            q.push_back((uint32_t)id);
        }
    };
    enqueue(f0, pi0, sg, 0);
    enqueue(f0, pi0, sg, 1);

    int pair_col = 1 - vic_color;

    while (!q.empty()) {
        uint32_t id = q.front();
        q.pop_front();
        int turn = id & 1;
        uint32_t tmp = id >> 1;
        int si = tmp % 37;
        tmp /= 37;
        int pi = tmp % 666;
        int fi = tmp / 666;

        const Frame& fr = res.frames[fi];
        auto [a, b] = PAIR_SQ[pi];
        int sq_a = fr.sq_of[a], sq_b = fr.sq_of[b], sq_s = fr.sq_of[si];
        U64 k_occ = bit(sq_a) | bit(sq_b) | bit(sq_s);
        U64 full_occ = fr.occ | k_occ;
        int opp_king = (turn == 0) ? fr.lking : fr.uking;
        int own_king = (turn == 0) ? fr.uking : fr.lking;

        // 1) Quiet knight moves by `turn` (must not give check to opp_king! Own king already safe since prev didn't check)
        if (turn == pair_col) {
            // Move sq_a or sq_b
            for (int which = 0; which < 2; which++) {
                int src_sq = (which == 0) ? sq_a : sq_b;
                int other_slot = (which == 0) ? b : a;
                U64 mvs = KNIGHT_ATK[src_sq] & ~full_occ & ~KNIGHT_ATK[opp_king];
                while (mvs) {
                    int dst_sq = __builtin_ctzll(mvs);
                    mvs &= mvs - 1;
                    int dst_slot = fr.slot_of[dst_sq];
                    enqueue(fi, PAIR_IDX[other_slot][dst_slot], si, 1 - turn);
                }
            }
        } else {
            // Move sq_s
            U64 mvs = KNIGHT_ATK[sq_s] & ~full_occ & ~KNIGHT_ATK[opp_king];
            while (mvs) {
                int dst_sq = __builtin_ctzll(mvs);
                mvs &= mvs - 1;
                int dst_slot = fr.slot_of[dst_sq];
                enqueue(fi, pi, dst_slot, 1 - turn);
            }
        }

        // 2) Frame edges (rook, pawn single step, Lower king e1<->d1) by `turn`
        for (const auto& e : fr.edges) {
            if (e.side != turn) continue;
            if (k_occ & bit(e.to_sq)) continue; // blocked by knight!
            if (e.is_king) {
                // Lower king moves to e.to_sq: must NOT be attacked by Upper knight(s)!
                U64 u_knights = (vic_color == 0) ? bit(sq_s) : (bit(sq_a) | bit(sq_b));
                if (KNIGHT_ATK[e.to_sq] & u_knights) continue;
            }
            const Frame& dfr = res.frames[e.dst_frame];
            int na = dfr.slot_of[sq_a], nb = dfr.slot_of[sq_b], ns = dfr.slot_of[sq_s];
            assert(na >= 0 && nb >= 0 && ns >= 0);
            enqueue(e.dst_frame, PAIR_IDX[na][nb], ns, 1 - turn);
        }
    }

    // Count reachable and verify ALL I-preD O×N targets!
    // Immediately after an officer captures a knight of color `vic_color`, turn == `vic_color`!
    // Wait: side that just moved (`pair_col = 1 - vic_color`) cannot be in check.
    // Side to move (`vic_color`) may be in check ONLY if the capturing knight (`pair_col`) gives check!
    for (int fi = 0; fi < NF; fi++) {
        const Frame& fr = res.frames[fi];
        int vic_king = (vic_color == 0) ? fr.uking : fr.lking;
        int cap_king = (vic_color == 0) ? fr.lking : fr.uking;
        for (int pi = 0; pi < 666; pi++) {
            auto [a, b] = PAIR_SQ[pi];
            int sq_a = fr.sq_of[a], sq_b = fr.sq_of[b];
            bool a_chk = (KNIGHT_ATK[vic_king] & bit(sq_a)) != 0;
            bool b_chk = (KNIGHT_ATK[vic_king] & bit(sq_b)) != 0;
            if (a_chk && b_chk) continue; // double knight check impossible on a single capture!
            for (int si = 0; si < 37; si++) {
                if (si == a || si == b) continue;
                int sq_s = fr.sq_of[si];
                if (KNIGHT_ATK[cap_king] & bit(sq_s)) continue; // capturer's king cannot be in check!
                // Count reachable states
                if (res.vis[state_idx(fi, pi, si, 0)]) res.reachable_cnt++;
                if (res.vis[state_idx(fi, pi, si, 1)]) res.reachable_cnt++;
                // Check target (turn == vic_color)
                res.targets_cnt++;
                if (!a_chk && !b_chk) {
                    if (!res.vis[state_idx(fi, pi, si, vic_color)]) {
                        res.miss_noncheck++;
                        if (res.nc_samples.size() < 5) res.nc_samples.emplace_back(fr.code, sq_a, sq_b, sq_s, 0);
                    }
                } else {
                    // Exactly one pair_col knight gives check to vic_king -> must be the capturing knight!
                    // Test whether moving that knight back to some empty nonchecking origin hits a visited state with turn == pair_col!
                    int chk_sq = a_chk ? sq_a : sq_b;
                    int oth_slot = a_chk ? b : a;
                    U64 full_occ = fr.occ | bit(sq_a) | bit(sq_b) | bit(sq_s);
                    U64 origins = KNIGHT_ATK[chk_sq] & ~full_occ & ~KNIGHT_ATK[vic_king];
                    if (!origins) {
                        res.miss_check_no_origin++;
                        continue;
                    }
                    bool ok = false;
                    U64 m = origins;
                    while (m) {
                        int osq = __builtin_ctzll(m);
                        m &= m - 1;
                        int oslot = fr.slot_of[osq];
                        if (res.vis[state_idx(fi, PAIR_IDX[oth_slot][oslot], si, pair_col)]) {
                            ok = true;
                            break;
                        }
                    }
                    if (!ok) {
                        res.miss_check_real++;
                        if (res.chk_samples.size() < 5) res.chk_samples.emplace_back(fr.code, sq_a, sq_b, sq_s, 1);
                    }
                }
            }
        }
    }
    return res;
}

// Parse a 4-field FEN from i_postd_oxn.txt
struct TargetFEN {
    string fen;
    string src;
    string tag;
    int d;
    char kind;
    int tu, tl;
    int vic_color; // 0 if Upper has 1 N, 1 if Lower has 1 N
    int turn; // 0=Black(Upper), 1=White(Lower)
    U64 w_pawns, b_pawns, w_rooks, b_rooks, w_knights, b_knights, w_bishops, b_bishops, w_queens, b_queens;
    int w_king, b_king;
};

static TargetFEN parse_target_line(const string& line) {
    TargetFEN t{};
    auto p1 = line.find(" | ");
    t.fen = line.substr(0, p1);
    auto p2 = line.find(" | ", p1 + 3);
    stringstream ss(line.substr(p1 + 3, p2 - p1 - 3));
    ss >> t.src >> t.tag >> t.d;
    t.kind = t.tag[0];
    t.tu = t.tag[1] - '0';
    t.tl = t.tag[2] - '0';

    stringstream fs(t.fen);
    string placement, side_s, rights_s, ep_s;
    fs >> placement >> side_s >> rights_s >> ep_s;
    t.turn = (side_s == "w") ? 1 : 0;

    int r = 7, f = 0;
    for (char ch : placement) {
        if (ch == '/') { r--; f = 0; continue; }
        if (isdigit(ch)) { f += ch - '0'; continue; }
        int sq = r * 8 + f;
        U64 b = bit(sq);
        switch (ch) {
            case 'P': t.w_pawns |= b; break;
            case 'p': t.b_pawns |= b; break;
            case 'R': t.w_rooks |= b; break;
            case 'r': t.b_rooks |= b; break;
            case 'N': t.w_knights |= b; break;
            case 'n': t.b_knights |= b; break;
            case 'B': t.w_bishops |= b; break;
            case 'b': t.b_bishops |= b; break;
            case 'Q': t.w_queens |= b; break;
            case 'q': t.b_queens |= b; break;
            case 'K': t.w_king = sq; break;
            case 'k': t.b_king = sq; break;
            default: assert(false);
        }
        f++;
    }
    int wn = __builtin_popcountll(t.w_knights);
    int bn = __builtin_popcountll(t.b_knights);
    assert(wn + bn == 3);
    t.vic_color = (bn == 1) ? 0 : 1;
    return t;
}

// Check if target `t` (with 1 or 2 ordinary pawn pushes beyond pre-D) is reachable from `pred`!
// Strategy: Given the exact pawn layout (w_pawns, b_pawns) of `t`, build the small post-pawn frame set
// (same wing rook moves + unmoved a/f/h single steps + Lower king e1<->d1 if allowed, keeping the exact
// ordinary pawn push(es) fixed), seed it by pushing the ordinary pawn move(s) from `pred.vis`
// (for 1 push: direct push from pre-D; for 2 pushes: push 1 then push 2!), propagate ALL safe quiet
// knight/rook/king/single-step moves, and check if `t` is marked visited!
struct ExtraPawnKey {
    char kind;
    int tu, tl, vic_color;
    // Ordinary moved pawns (excluding permitted single steps a3,h3,a6,h6, and reserved f3,f6)
    // Encode as sorted vector of (from_sq, to_sq) for each non-restricted moved pawn!
    vector<pair<int,int>> ord_pushes;
    bool operator<(const ExtraPawnKey& o) const {
        return tie(kind, tu, tl, vic_color, ord_pushes) < tie(o.kind, o.tu, o.tl, o.vic_color, o.ord_pushes);
    }
};

static ExtraPawnKey extract_ord_pushes(const TargetFEN& t) {
    ExtraPawnKey k;
    k.kind = t.kind; k.tu = t.tu; k.tl = t.tl; k.vic_color = t.vic_color;
    for (int f = 0; f < 8; f++) {
        // White pawn on file f
        U64 wp = t.w_pawns & (0x0101010101010101ULL << f);
        assert(__builtin_popcountll(wp) == 1);
        int wsq = __builtin_ctzll(wp);
        int wh = 8 + f;
        if (wsq != wh) {
            bool is_res_step = (wsq == wh + 8) && (f == 0 || f == 7 || (f == 5 && t.tl != 0));
            if (!is_res_step) k.ord_pushes.push_back({wh, wsq});
        }
        // Black pawn on file f
        U64 bp = t.b_pawns & (0x0101010101010101ULL << f);
        assert(__builtin_popcountll(bp) == 1);
        int bsq = __builtin_ctzll(bp);
        int bh = 48 + f;
        if (bsq != bh) {
            bool is_res_step = (bsq == bh - 8) && (f == 0 || f == 7 || (f == 5 && t.tu != 0));
            if (!is_res_step) k.ord_pushes.push_back({bh, bsq});
        }
    }
    return k;
}

int main(int argc, char** argv) {
    init_tables();
    double t0 = omp_get_wtime();
    string target_file = (argc > 1) ? string(argv[1]) : string("/Users/computer/checkmate-work/tracks/t07_30p_14to16/i_postd_oxn.txt");

    vector<TagSpec> tags = {
        {'Q',0,1}, {'Q',0,2}, {'Q',1,0}, {'Q',1,1}, {'Q',1,2}, {'Q',2,0}, {'Q',2,1}, {'Q',2,2},
        {'B',0,2}, {'B',1,2}, {'B',2,2}
    };

    // Part 1: Run all 22 (tag, vic_color) pre-D 3-knight BFS in parallel!
    vector<PreDResult> preds(22);
    #pragma omp parallel for schedule(dynamic)
    for (int idx = 0; idx < 22; idx++) {
        preds[idx] = run_pred_bfs(tags[idx / 2], idx % 2);
    }

    cout << "========================================================================\n";
    cout << "PART 1: I-preD O×N ACROSS ALL 11 CASTLING TAGS (22 SWEEPS)\n";
    cout << "========================================================================\n";
    long long tot_reach = 0, tot_tar = 0, tot_mnc = 0, tot_mcno = 0, tot_mcr = 0;
    for (const auto& r : preds) {
        cout << r.ts.name() << " vic=" << (r.vic_color ? "L" : "U")
             << " frames=" << r.frames.size()
             << " reach=" << r.reachable_cnt
             << " targets=" << r.targets_cnt
             << " miss_nc=" << r.miss_noncheck
             << " miss_chk_noorig=" << r.miss_check_no_origin
             << " miss_chk_real=" << r.miss_check_real << "\n";
        tot_reach += r.reachable_cnt;
        tot_tar += r.targets_cnt;
        tot_mnc += r.miss_noncheck;
        tot_mcno += r.miss_check_no_origin;
        tot_mcr += r.miss_check_real;
    }
    cout << "PART 1 TOTALS (time=" << fixed << setprecision(2) << (omp_get_wtime() - t0) << "s):\n"
         << "  Targets=" << tot_tar << " Reachable=" << tot_reach
         << " RealMiss(noncheck)=" << tot_mnc
         << " RealMiss(check)=" << tot_mcr
         << " UnreachableCheckNoOrig=" << tot_mcno << "\n";
    auto sqn = [](int s) { return string(1, 'a' + s % 8) + string(1, '1' + s / 8); };
    for (const auto& r : preds) {
        if (!r.nc_samples.empty()) {
            auto [cd, a, b, s, _] = r.nc_samples[0];
            cout << "  NC sample " << r.ts.name() << " vic=" << (r.vic_color?"L":"U")
                 << " code=" << cd << " pair=(" << sqn(a) << "," << sqn(b) << ") sing=" << sqn(s) << "\n";
        }
        if (!r.chk_samples.empty()) {
            auto [cd, a, b, s, _] = r.chk_samples[0];
            cout << "  CHK sample " << r.ts.name() << " vic=" << (r.vic_color?"L":"U")
                 << " code=" << cd << " pair=(" << sqn(a) << "," << sqn(b) << ") sing=" << sqn(s) << "\n";
        }
    }
    cout << "\n";

    // Part 2: Load all 43,593 targets from i_postd_oxn.txt and verify EVERY SINGLE ONE!
    double t1 = omp_get_wtime();
    ifstream fin(target_file);
    assert(fin.good());
    vector<TargetFEN> targets;
    string line;
    while (getline(fin, line)) {
        if (!line.empty()) targets.push_back(parse_target_line(line));
    }
    cout << "========================================================================\n";
    cout << "PART 2: VERIFYING ALL " << targets.size() << " i_postd_oxn.txt TARGETS\n";
    cout << "========================================================================\n";

    // Map (kind, tu, tl, vic_color) -> index in preds
    map<tuple<char,int,int,int>, int> pred_map;
    for (int i = 0; i < 22; i++) {
        pred_map[{preds[i].ts.kind, preds[i].ts.tu, preds[i].ts.tl, preds[i].vic_color}] = i;
    }

    // Group targets by ExtraPawnKey
    map<ExtraPawnKey, vector<int>> groups;
    for (int i = 0; i < (int)targets.size(); i++) {
        groups[extract_ord_pushes(targets[i])].push_back(i);
    }
    vector<pair<ExtraPawnKey, vector<int>>> group_vec(groups.begin(), groups.end());
    cout << "Distinct (tag, vic_color, ord_pushes) groups: " << group_vec.size() << "\n";

    atomic<long long> p2_hit{0}, p2_miss{0};
    vector<string> p2_miss_samples;
    mutex mtx;

    #pragma omp parallel for schedule(dynamic)
    for (int gi = 0; gi < (int)group_vec.size(); gi++) {
        const auto& [ek, idxs] = group_vec[gi];
        int pi_pred = pred_map.at({ek.kind, ek.tu, ek.tl, ek.vic_color});
        const PreDResult& pr = preds[pi_pred];
        const TagSpec& ts = pr.ts;
        int vc = ek.vic_color;
        int pair_col = 1 - vc;

        // Build post-push frame graph!
        // Note: ord_pushes has 1 or 2 ordinary pawn pushes!
        // To keep it ultra-clean: support 1 push directly from pre-D, and for 2 pushes, do 1st push -> propagate -> 2nd push -> propagate!
        // Helper: given a set of fixed pushes `pushes`, build frames and propagate from seeds!
        auto build_post_frames = [&](const vector<pair<int,int>>& pushes, vector<int>& c2i) {
            c2i.assign(5000, -1);
            vector<Frame> frames;
            int max_kd1 = (ts.kind == 'Q' && ts.tl == 0) ? 2 : 1;
            int max_fu = (ts.tu != 0) ? 2 : 1;
            int max_fl = (ts.tl != 0) ? 2 : 1;
            // Which home squares are consumed by `pushes`?
            U64 push_from = 0, push_to = 0;
            for (auto [fs, ts_sq] : pushes) { push_from |= bit(fs); push_to |= bit(ts_sq); }
            for (int kd1 = 0; kd1 < max_kd1; kd1++)
            for (int fl = 0; fl < max_fl; fl++)
            for (int fu = 0; fu < max_fu; fu++)
            for (int r = 0; r < 625; r++) {
                int w[4] = {r % 5, (r / 5) % 5, (r / 25) % 5, (r / 125) % 5};
                if (ts.tu == 1 && (w[0] != 0 && w[0] != 2)) continue;
                if (ts.tu == 2 && (w[1] != 0 && w[1] != 2)) continue;
                if (ts.tl == 1 && (w[2] != 0 && w[2] != 2)) continue;
                if (ts.tl == 2 && (w[3] != 0 && w[3] != 2)) continue;
                // If an edge pawn is in `pushes`, its wing digit MUST have pawn stepped (w[i] >= 2) if rook on h^8 or wait:
                // Actually if edge pawn moved to rank 4/5 (in pushes), then h^8 is empty, h^16 is empty!
                // Encode wing rook solely via w[i] in {0(corner), 1(knight-sq), 4(h^8)}! Wait: simpler: if push_from & bit(h^8), require w[i] in {2,3,4} and don't put pawn on h^16!
                bool ok = true;
                for (int i = 0; i < 4; i++) {
                    int h = HCORN[i];
                    if (push_from & bit(h ^ 8)) {
                        if (w[i] < 2) { ok = false; break; }
                    }
                    if (push_to & bit(h ^ 16)) {
                        if (w[i] >= 2) { ok = false; break; }
                    }
                }
                if (fu && ((push_from & bit(53)) || (push_to & bit(45)))) ok = false;
                if (fl && ((push_from & bit(13)) || (push_to & bit(21)))) ok = false;
                if (!ok) continue;

                // In Part 2, build_post_frames applies pushes FIRST, then wing rook moves!
                U64 occ = 0xFFFF00000000FFFFULL;
                occ ^= bit(1) | bit(6) | bit(57) | bit(62) | bit(ts.kind == 'Q' ? 3 : 5);
                if (kd1) { occ ^= bit(4); occ |= bit(3); }
                for (auto [fs, tsq] : pushes) {
                    if (occ & bit(tsq)) { ok = false; break; }
                    occ ^= bit(fs); occ |= bit(tsq);
                }
                if (!ok) continue;
                for (int i = 0; i < 4; i++) {
                    int h = HCORN[i];
                    if (w[i] >= 2 && !(push_from & bit(h ^ 8))) {
                        if (occ & bit(h ^ 16)) { ok = false; break; }
                        occ ^= bit(h ^ 8); occ |= bit(h ^ 16);
                    }
                    if (w[i] == 1 || w[i] == 3) {
                        if (occ & bit(h ^ 1)) { ok = false; break; }
                        occ ^= bit(h); occ |= bit(h ^ 1);
                    }
                    if (w[i] == 4) {
                        if (occ & bit(h ^ 8)) { ok = false; break; }
                        occ ^= bit(h); occ |= bit(h ^ 8);
                    }
                }
                if (!ok) continue;
                if (fu) { if (occ & bit(45)) continue; occ ^= bit(53); occ |= bit(45); }
                if (fl) { if (occ & bit(21)) continue; occ ^= bit(13); occ |= bit(21); }
                assert(__builtin_popcountll(occ) == 27);

                Frame fr;
                fr.code = r + 625 * (fu + 2 * fl + 4 * kd1);
                fr.occ = occ;
                fr.lking = kd1 ? 3 : 4;
                fr.uking = 60;
                int cnt = 0;
                for (int s = 0; s < 64; s++) {
                    if (!(occ & bit(s))) { fr.slot_of[s] = cnt; fr.sq_of[cnt] = s; cnt++; }
                    else fr.slot_of[s] = -1;
                }
                assert(cnt == 37);
                c2i[fr.code] = (int)frames.size();
                frames.push_back(move(fr));
            }
            // Build edges
            for (int fi = 0; fi < (int)frames.size(); fi++) {
                int code = frames[fi].code;
                int r = code % 625, rem = code / 625;
                int fu = rem & 1, fl = (rem >> 1) & 1, kd1 = (rem >> 2) & 1;
                int w[4] = {r % 5, (r / 5) % 5, (r / 25) % 5, (r / 125) % 5};
                int p5[4] = {1, 5, 25, 125};
                auto add_edge = [&](int dst_code, int side, int fsq, int tsq, int is_k) {
                    int di = c2i[dst_code];
                    if (di >= 0) frames[fi].edges.push_back({di, side, fsq, tsq, is_k});
                };
                for (int i = 0; i < 4; i++) {
                    int side = (i < 2) ? 0 : 1, h = HCORN[i], d = w[i];
                    auto wlink = [&](int nd, int fsq, int tsq) { add_edge(code + (nd - d) * p5[i], side, fsq, tsq, 0); };
                    if (d == 0 || d == 2) wlink(d + 1, h, h ^ 1);
                    if (d == 1 || d == 3) wlink(d - 1, h ^ 1, h);
                    if (d == 2) wlink(4, h, h ^ 8);
                    if (d == 4) wlink(2, h ^ 8, h);
                    if (d < 2 && !(push_from & bit(h ^ 8))) wlink(d + 2, h ^ 8, h ^ 16);
                }
                if (!fu && max_fu == 2 && !(push_from & bit(53))) add_edge(code + 625, 0, 53, 45, 0);
                if (!fl && max_fl == 2 && !(push_from & bit(13))) add_edge(code + 1250, 1, 13, 21, 0);
                if (max_kd1 == 2) {
                    if (!kd1) add_edge(code + 2500, 1, 4, 3, 1);
                    else add_edge(code - 2500, 1, 3, 4, 1);
                }
            }
            return frames;
        };

        auto apply_push_and_bfs = [&](const vector<Frame>& src_frames, const vector<int>& src_c2i, const vector<uint8_t>& src_vis,
                                      const vector<pair<int,int>>& cur_pushes, pair<int,int> new_push,
                                      vector<Frame>& dst_frames, vector<int>& dst_c2i, vector<uint8_t>& dst_vis) {
            dst_frames = build_post_frames(cur_pushes, dst_c2i);
            dst_vis.assign((size_t)dst_frames.size() * STATES_PER_FRAME, 0);
            deque<uint32_t> q;
            auto enq = [&](int fi, int pi, int si, int turn) {
                size_t id = state_idx(fi, pi, si, turn);
                if (!dst_vis[id]) { dst_vis[id] = 1; q.push_back((uint32_t)id); }
            };

            auto [pfrom, pto] = new_push;
            int pside = (pfrom < 16) ? 1 : 0; // 1=White, 0=Black
            int pfile = pfrom % 8;
            int step_dir = (pside == 1) ? 8 : -8;
            bool is_double = (abs(pto - pfrom) == 16);
            int mid_sq = pfrom + step_dir;

            // Seed from src_frames via either direct push (pfrom -> pto) or split push (mid_sq -> pto if already stepped!)
            for (int sfi = 0; sfi < (int)src_frames.size(); sfi++) {
                const Frame& sfr = src_frames[sfi];
                int scode = sfr.code;
                int sr = scode % 625, srem = scode / 625;
                int sfu = srem & 1, sfl = (srem >> 1) & 1, skd1 = (srem >> 2) & 1;
                int sw[4] = {sr % 5, (sr / 5) % 5, (sr / 25) % 5, (sr / 125) % 5};

                // Determine if direct push or split push applies from sfr!
                // Case 1: pawn is at pfrom in sfr -> direct push pfrom -> pto (requires pto empty, and mid_sq empty if double)
                // Case 2: is_double and pawn is already at mid_sq in sfr -> single step mid_sq -> pto (requires pto empty)
                bool can_direct = false, can_split = false;
                int dst_code = scode;
                int wing_i = -1;
                if (pfrom == 48) wing_i = 0;
                else if (pfrom == 55) wing_i = 1;
                else if (pfrom == 8) wing_i = 2;
                else if (pfrom == 15) wing_i = 3;

                if (wing_i >= 0) {
                    int p5[4] = {1, 5, 25, 125};
                    if (sw[wing_i] < 2) {
                        can_direct = true;
                        dst_code = scode + 2 * p5[wing_i]; // now w >= 2 (marks pawn left h^8, rook still on corner or knight-sq)
                    } else {
                        // pawn already stepped to h^16 = mid_sq!
                        if (is_double) {
                            can_split = true;
                            dst_code = scode; // w stays in {2,3,4}!
                        }
                    }
                } else if (pfrom == 53 && ts.tu != 0) {
                    if (!sfu) { can_direct = true; dst_code = scode; }
                    else if (is_double) { can_split = true; dst_code = scode - 625; }
                } else if (pfrom == 13 && ts.tl != 0) {
                    if (!sfl) { can_direct = true; dst_code = scode; }
                    else if (is_double) { can_split = true; dst_code = scode - 1250; }
                } else {
                    can_direct = true;
                    dst_code = scode;
                }

                int dfi = dst_c2i[dst_code];
                if (dfi < 0 || (!can_direct && !can_split)) continue;
                const Frame& dfr = dst_frames[dfi];

                // Check non-knight occupancy of pto (and mid_sq for direct double)
                if (sfr.occ & bit(pto)) continue;
                if (can_direct && is_double && (sfr.occ & bit(mid_sq))) continue;
                // Note: pawn push cannot attack opp king on rank 1/8 since pto is on rank 3..6!
                U64 must_be_free = bit(pto) | (can_direct && is_double ? bit(mid_sq) : 0ULL);

                for (int pi = 0; pi < 666; pi++) {
                    auto [a, b] = PAIR_SQ[pi];
                    int sq_a = sfr.sq_of[a], sq_b = sfr.sq_of[b];
                    if ((bit(sq_a) | bit(sq_b)) & must_be_free) continue;
                    int na = dfr.slot_of[sq_a], nb = dfr.slot_of[sq_b];
                    if (na < 0 || nb < 0) continue;
                    int npi = PAIR_IDX[na][nb];
                    for (int si = 0; si < 37; si++) {
                        if (si == a || si == b) continue;
                        if (!src_vis[state_idx(sfi, pi, si, pside)]) continue;
                        int sq_s = sfr.sq_of[si];
                        if (bit(sq_s) & must_be_free) continue;
                        int ns = dfr.slot_of[sq_s];
                        if (ns < 0) continue;
                        enq(dfi, npi, ns, 1 - pside);
                    }
                }
            }

            // Propagate quiet moves in dst_frames
            while (!q.empty()) {
                uint32_t id = q.front(); q.pop_front();
                int turn = id & 1;
                uint32_t tmp = id >> 1;
                int si = tmp % 37; tmp /= 37;
                int pi = tmp % 666; int fi = tmp / 666;
                const Frame& fr = dst_frames[fi];
                auto [a, b] = PAIR_SQ[pi];
                int sq_a = fr.sq_of[a], sq_b = fr.sq_of[b], sq_s = fr.sq_of[si];
                U64 k_occ = bit(sq_a) | bit(sq_b) | bit(sq_s);
                U64 full_occ = fr.occ | k_occ;
                int opp_king = (turn == 0) ? fr.lking : fr.uking;
                if (turn == pair_col) {
                    for (int which = 0; which < 2; which++) {
                        int src_sq = (which == 0) ? sq_a : sq_b;
                        int other_slot = (which == 0) ? b : a;
                        U64 mvs = KNIGHT_ATK[src_sq] & ~full_occ & ~KNIGHT_ATK[opp_king];
                        while (mvs) {
                            int dst_sq = __builtin_ctzll(mvs); mvs &= mvs - 1;
                            enq(fi, PAIR_IDX[other_slot][fr.slot_of[dst_sq]], si, 1 - turn);
                        }
                    }
                } else {
                    U64 mvs = KNIGHT_ATK[sq_s] & ~full_occ & ~KNIGHT_ATK[opp_king];
                    while (mvs) {
                        int dst_sq = __builtin_ctzll(mvs); mvs &= mvs - 1;
                        enq(fi, pi, fr.slot_of[dst_sq], 1 - turn);
                    }
                }
                for (const auto& e : fr.edges) {
                    if (e.side != turn || (k_occ & bit(e.to_sq))) continue;
                    if (e.is_king) {
                        U64 u_knights = (vc == 0) ? bit(sq_s) : (bit(sq_a) | bit(sq_b));
                        if (KNIGHT_ATK[e.to_sq] & u_knights) continue;
                    }
                    const Frame& dfr = dst_frames[e.dst_frame];
                    enq(e.dst_frame, PAIR_IDX[dfr.slot_of[sq_a]][dfr.slot_of[sq_b]], dfr.slot_of[sq_s], 1 - turn);
                }
            }
        };

        // Run sequential pushes (1 or 2 ordinary pushes)
        vector<Frame> cur_f;
        vector<int> cur_c2i;
        vector<uint8_t> cur_vis;
        if (ek.ord_pushes.empty()) {
            // Shouldn't happen except maybe B02 f7-f6 where f7-f6 IS ordinary because tu==0!
            cur_f = pr.frames; cur_c2i = pr.code_to_idx; cur_vis = pr.vis;
        } else if (ek.ord_pushes.size() == 1) {
            apply_push_and_bfs(pr.frames, pr.code_to_idx, pr.vis, ek.ord_pushes, ek.ord_pushes[0], cur_f, cur_c2i, cur_vis);
        } else {
            assert(ek.ord_pushes.size() == 2);
            // Try BOTH orders of the 2 pushes and union them!
            vector<Frame> f1, f2a, f2b;
            vector<int> c1, c2a, c2b;
            vector<uint8_t> v1, v2a, v2b;
            apply_push_and_bfs(pr.frames, pr.code_to_idx, pr.vis, {ek.ord_pushes[0]}, ek.ord_pushes[0], f1, c1, v1);
            apply_push_and_bfs(f1, c1, v1, ek.ord_pushes, ek.ord_pushes[1], cur_f, cur_c2i, cur_vis);
            // Also try reverse order and OR into cur_vis
            apply_push_and_bfs(pr.frames, pr.code_to_idx, pr.vis, {ek.ord_pushes[1]}, ek.ord_pushes[1], f1, c1, v1);
            apply_push_and_bfs(f1, c1, v1, ek.ord_pushes, ek.ord_pushes[0], f2b, c2b, v2b);
            assert(cur_vis.size() == v2b.size());
            for (size_t k = 0; k < cur_vis.size(); k++) cur_vis[k] |= v2b[k];
        }

        // Lookup each target in idxs!
        // Build occ -> frame index map for exact lookup (zero ambiguity!)
        unordered_map<U64, int> occ_to_fi;
        for (int fi = 0; fi < (int)cur_f.size(); fi++) occ_to_fi[cur_f[fi].occ] = fi;

        for (int ti : idxs) {
            const TargetFEN& t = targets[ti];
            U64 non_k_occ = t.w_pawns | t.b_pawns | t.w_rooks | t.b_rooks | t.w_bishops | t.b_bishops | t.w_queens | t.b_queens | bit(t.w_king) | bit(t.b_king);
            auto it = occ_to_fi.find(non_k_occ);
            bool hit = false;
            if (it != occ_to_fi.end()) {
                int fi = it->second;
                const Frame& fr = cur_f[fi];
                U64 p_bb = (vc == 0) ? t.w_knights : t.b_knights;
                U64 s_bb = (vc == 0) ? t.b_knights : t.w_knights;
                int s1 = __builtin_ctzll(p_bb);
                int s2 = __builtin_ctzll(p_bb & (p_bb - 1));
                int ss = __builtin_ctzll(s_bb);
                int pi = PAIR_IDX[fr.slot_of[s1]][fr.slot_of[s2]];
                int si = fr.slot_of[ss];
                if (cur_vis[state_idx(fi, pi, si, t.turn)]) {
                    hit = true;
                } else {
                    // Check if target is IN CHECK by a knight -> check predecessor!
                    int opp_king = (t.turn == 0) ? fr.uking : fr.lking;
                    U64 chk_knights = (t.turn == 0 ? t.w_knights : t.b_knights) & KNIGHT_ATK[opp_king];
                    if (__builtin_popcountll(chk_knights) == 1) {
                        int csq = __builtin_ctzll(chk_knights);
                        U64 full_occ = non_k_occ | p_bb | s_bb;
                        U64 origs = KNIGHT_ATK[csq] & ~full_occ & ~KNIGHT_ATK[opp_king];
                        while (origs) {
                            int osq = __builtin_ctzll(origs); origs &= origs - 1;
                            if (t.turn == vc) {
                                int oth = (csq == s1) ? s2 : s1;
                                if (cur_vis[state_idx(fi, PAIR_IDX[fr.slot_of[oth]][fr.slot_of[osq]], si, 1 - t.turn)]) { hit = true; break; }
                            } else {
                                if (cur_vis[state_idx(fi, pi, fr.slot_of[osq], 1 - t.turn)]) { hit = true; break; }
                            }
                        }
                    }
                }
            }
            if (hit) p2_hit++;
            else {
                p2_miss++;
                lock_guard<mutex> lk(mtx);
                if (p2_miss_samples.size() < 20) p2_miss_samples.push_back(t.fen + " | " + t.src + " " + t.tag + " d=" + to_string(t.d));
            }
        }
    }

    cout << "PART 2 RESULT (time=" << fixed << setprecision(2) << (omp_get_wtime() - t1) << "s):\n"
         << "  TOTAL=" << targets.size() << " HIT=" << p2_hit << " MISS=" << p2_miss << "\n";
    for (const auto& s : p2_miss_samples) cout << "  MISS SAMPLE: " << s << "\n";
    return 0;
}
