// C++20/OpenMP Backward A* Solver for ALL 9,759 non-NxQ OxO + OxP distinct targets
// in Branch II & Branch III-postD!
//
// Starts backward from each 30-piece target and searches for a legal chess path to
// `remove[v_rem]` (initial array minus `v_rem` in {b8, g8, b1, g1, a1, h1, a2, g2, h2},
// EITHER turn=0 or turn=1, ALL required castling rights intact!).
// Because `remove[v_rem]` has verified chess.Board() games for BOTH White-first and Black-first
// starters ending at BOTH turns (0 and 1), EVERY solved target yields TWO explicit verified
// chess.Board() full games (White-first AND Black-first)!

#ifdef NDEBUG
#error Assertions required
#endif
#include <bits/stdc++.h>
#include <omp.h>
using namespace std;
using U = uint64_t;

static inline U bit(int s) { return U(1) << s; }
static int kdist[64][64];
static vector<int> kjump[64];
static U kattack[64];
static const int H[4] = {56, 63, 0, 7}; // a8, h8, a1, h1

static void init_tables() {
    for (int i = 0; i < 64; i++) {
        kattack[i] = 0;
        for (int j = 0; j < 64; j++) {
            if (abs(i / 8 - j / 8) * abs(i % 8 - j % 8) == 2) {
                kjump[i].push_back(j);
                kattack[i] |= bit(j);
            }
            kdist[i][j] = 99;
        }
        kdist[i][i] = 0;
    }
    for (int s = 0; s < 64; s++) {
        queue<int> q;
        q.push(s);
        while (!q.empty()) {
            int u = q.front(); q.pop();
            for (int v : kjump[u]) {
                if (kdist[s][v] > kdist[s][u] + 1) {
                    kdist[s][v] = kdist[s][u] + 1;
                    q.push(v);
                }
            }
        }
    }
}

struct PawnTask {
    int color; // 0=Black, 1=White
    int home;
    int mid;   // -1 if single step, else intermediate square
    int dst;
};

struct State {
    uint8_t cap;    // 0=at x_home, 1=at x (only when x != x_home), 2=at y (captured W knight)
    uint8_t turn;   // 0=Black, 1=White
    uint8_t r[4];   // actual square 0..63 or 64 if absent
    uint8_t b_sq;   // moving bishop square 0..63 or 64 if static
    uint8_t p[6];   // 0=home, 1=mid (if mid>=0), 2=dst (or 1=dst if mid==-1)
    uint8_t u1, u2; // sorted Black knights (64 if absent)
    uint8_t v1, v2; // sorted White knights (64 if absent)

    bool operator==(const State& o) const {
        return cap == o.cap && turn == o.turn && b_sq == o.b_sq &&
               r[0]==o.r[0] && r[1]==o.r[1] && r[2]==o.r[2] && r[3]==o.r[3] &&
               p[0]==o.p[0] && p[1]==o.p[1] && p[2]==o.p[2] && p[3]==o.p[3] && p[4]==o.p[4] && p[5]==o.p[5] &&
               u1==o.u1 && u2==o.u2 && v1==o.v1 && v2==o.v2;
    }
};

struct StateHash {
    size_t operator()(const State& s) const {
        uint64_t h1 = (uint64_t(s.cap) << 62) | (uint64_t(s.turn) << 61) |
                      (uint64_t(s.u1) << 54) | (uint64_t(s.u2) << 47) |
                      (uint64_t(s.v1) << 40) | (uint64_t(s.v2) << 33) |
                      (uint64_t(s.b_sq) << 26);
        uint64_t h2 = s.r[0] | (uint64_t(s.r[1]) << 7) | (uint64_t(s.r[2]) << 14) | (uint64_t(s.r[3]) << 21);
        for (int i = 0; i < 6; i++) h2 = h2 * 3 + s.p[i];
        h1 ^= (h2 * 0x9e3779b97f4a7c15ULL);
        h1 ^= h1 >> 33;
        h1 *= 0xff51afd7ed558ccdULL;
        h1 ^= h1 >> 33;
        return h1;
    }
};

static string sq_name(int sq) {
    string s(2, ' ');
    s[0] = 'a' + (sq % 8);
    s[1] = '1' + (sq / 8);
    return s;
}

struct Job {
    int id;
    int v_rem, v_rem2;
    int x_home, x, y;
    int rmask;
    int extra_rook_mode; // 0=normal, 1=Ra8 on a-file, 2=Rh1 on {h1,g1,h2,g2}
    int bishop_mode;     // 0=none, 1=Bc8 on c8-h3, 2=Bf1 on f1-h3
    int b_sq;
    int npawns;
    PawnTask pawns[6];
    State start_target;
    string fen;
    string meta;
};

// Full check verification on e1 (White king, opp=0) and e8 (Black king, opp=1)
// Including knights, pawns, rooks, bishops, queens!
static bool any_king_in_check(U occ, U b_knights, U w_knights, U b_pawns, U w_pawns,
                              U b_rooks, U w_rooks, U b_bishops, U w_bishops,
                              U b_queens, U w_queens) {
    if (kattack[4] & b_knights) return true;
    if (kattack[60] & w_knights) return true;
    // Pawns: Black pawns on d2(11)/f2(13) check e1; White pawns on d7(51)/f7(53) check e8
    if (b_pawns & (bit(11) | bit(13))) return true;
    if (w_pawns & (bit(51) | bit(53))) return true;

    auto ray_check = [&](int ksq, U rq, U bq) -> bool {
        int kr = ksq / 8, kf = ksq % 8;
        const int rdr[4] = {1,-1,0,0}, rdf[4] = {0,0,1,-1};
        for (int d = 0; d < 4; d++) {
            int r = kr + rdr[d], f = kf + rdf[d];
            while (r >= 0 && r < 8 && f >= 0 && f < 8) {
                U b = bit(r * 8 + f);
                if (occ & b) { if (rq & b) return true; break; }
                r += rdr[d]; f += rdf[d];
            }
        }
        const int bdr[4] = {1,1,-1,-1}, bdf[4] = {1,-1,1,-1};
        for (int d = 0; d < 4; d++) {
            int r = kr + bdr[d], f = kf + bdf[d];
            while (r >= 0 && r < 8 && f >= 0 && f < 8) {
                U b = bit(r * 8 + f);
                if (occ & b) { if (bq & b) return true; break; }
                r += bdr[d]; f += bdf[d];
            }
        }
        return false;
    };
    if (ray_check(4, b_rooks | b_queens, b_bishops | b_queens)) return true;
    if (ray_check(60, w_rooks | w_queens, w_bishops | w_queens)) return true;
    return false;
}

static tuple<bool, int, vector<pair<int,int>>> solve_one(const Job& job, int v_rem, int weight, int max_expansions) {
    // Goal knight locations (sorted; 64 if absent)
    int gu1, gu2, gv1, gv2;
    if (v_rem == 57) { gu1 = 62; gu2 = 64; gv1 = 1; gv2 = 6; }
    else if (v_rem == 62) { gu1 = 57; gu2 = 64; gv1 = 1; gv2 = 6; }
    else if (v_rem == 1) { gu1 = 57; gu2 = 62; gv1 = 6; gv2 = 64; }
    else if (v_rem == 6) { gu1 = 57; gu2 = 62; gv1 = 1; gv2 = 64; }
    else { gu1 = 57; gu2 = 62; gv1 = 1; gv2 = 6; }

    int b_home = (job.bishop_mode == 1) ? 58 : (job.bishop_mode == 2 ? 5 : 64);

    // Fixed static pieces (kings, queens, static bishops, unmoved pawns excluding v_rem, x_home, job.pawns)
    U base_occ = bit(2)|bit(3)|bit(4)|bit(5) | bit(58)|bit(59)|bit(60)|bit(61);
    if (b_home < 64) base_occ &= ~bit(b_home);
    U w_home_pawns = 0x000000000000ff00ULL;
    U b_home_pawns = 0x00ff000000000000ULL;
    if (v_rem >= 8 && v_rem < 16) w_home_pawns &= ~bit(v_rem);
    if (v_rem >= 48 && v_rem < 56) b_home_pawns &= ~bit(v_rem);
    b_home_pawns &= ~bit(job.x_home);
    for (int i = 0; i < job.npawns; i++) {
        if (job.pawns[i].color == 1) w_home_pawns &= ~bit(job.pawns[i].home);
        else b_home_pawns &= ~bit(job.pawns[i].home);
    }
    base_occ |= w_home_pawns | b_home_pawns;

    U static_wb = (bit(2) | bit(5)) & ~(b_home == 5 ? bit(5) : 0);
    U static_bb = (bit(58) | bit(61)) & ~(b_home == 58 ? bit(58) : 0);

    auto pawn_sq = [&](const State& s, int i) -> int {
        const auto& pt = job.pawns[i];
        if (s.p[i] == 0) return pt.home;
        if (pt.mid >= 0 && s.p[i] == 1) return pt.mid;
        return pt.dst;
    };

    auto cap_pawn_sq = [&](const State& s) -> int {
        if (s.cap == 0) return job.x_home;
        if (s.cap == 1) return job.x;
        return job.y;
    };

    auto build_boards = [&](const State& s, U& occ, U& bk, U& wk, U& bp, U& wp, U& br, U& wr, U& bb, U& wb) {
        occ = base_occ;
        wp = w_home_pawns;
        bp = b_home_pawns;
        int cs = cap_pawn_sq(s);
        occ |= bit(cs); bp |= bit(cs);
        br = wr = 0;
        for (int j = 0; j < 4; j++) {
            if (s.r[j] < 64) {
                occ |= bit(s.r[j]);
                if (j < 2) br |= bit(s.r[j]); else wr |= bit(s.r[j]);
            }
        }
        wb = static_wb; bb = static_bb;
        if (s.b_sq < 64) {
            occ |= bit(s.b_sq);
            if (job.bishop_mode == 1) bb |= bit(s.b_sq);
            else wb |= bit(s.b_sq);
        }
        for (int i = 0; i < job.npawns; i++) {
            int ps = pawn_sq(s, i);
            occ |= bit(ps);
            if (job.pawns[i].color == 1) wp |= bit(ps); else bp |= bit(ps);
        }
        bk = (s.u1 < 64 ? bit(s.u1) : 0) | (s.u2 < 64 ? bit(s.u2) : 0);
        wk = (s.v1 < 64 ? bit(s.v1) : 0) | (s.v2 < 64 ? bit(s.v2) : 0);
        occ |= bk | wk;
    };

    auto heuristic = [&](const State& s) -> int {
        int h = (s.cap == 2 ? (job.x == job.x_home ? 1 : 2) : (int)s.cap);
        for (int j = 0; j < 4; j++) if (s.r[j] < 64 && s.r[j] != H[j]) h++;
        if (b_home < 64 && s.b_sq != b_home) h++;
        for (int i = 0; i < job.npawns; i++) h += (s.p[i] > 0 ? 1 : 0);
        int du = 0;
        if (gu2 == 64) du = kdist[s.u1][gu1];
        else du = min(kdist[s.u1][gu1] + kdist[s.u2][gu2], kdist[s.u1][gu2] + kdist[s.u2][gu1]);
        int dv = 0;
        if (gv2 == 64) {
            // Only 1 White knight at goal (gv1)
            dv = (s.cap < 2) ? kdist[s.v1][gv1] : kdist[job.y][gv1];
        } else {
            if (s.cap < 2) dv = min(kdist[s.v1][gv1] + kdist[s.v2][gv2], kdist[s.v1][gv2] + kdist[s.v2][gv1]);
            else dv = min(kdist[s.v1][gv1] + kdist[job.y][gv2], kdist[s.v1][gv2] + kdist[job.y][gv1]);
        }
        return h + du + dv;
    };

    auto is_goal = [&](const State& s) -> bool {
        if (s.cap != 0) return false;
        if (s.u1 != gu1 || s.u2 != gu2 || s.v1 != gv1 || s.v2 != gv2) return false;
        if (s.b_sq != b_home) return false;
        for (int j = 0; j < 4; j++) {
            int want_r = (H[j] == v_rem) ? 64 : H[j];
            if (s.r[j] != want_r) return false;
        }
        for (int i = 0; i < job.npawns; i++) if (s.p[i] != 0) return false;
        return true;
    };

    vector<State> nodes;
    vector<int> parent_idx;
    vector<pair<int,int>> forward_move;
    vector<int> g_cost;
    unordered_map<State, int, StateHash> visited;
    visited.reserve(8192);

    using PQItem = tuple<int, int, int>;
    priority_queue<PQItem, vector<PQItem>, greater<PQItem>> pq;

    nodes.push_back(job.start_target);
    parent_idx.push_back(-1);
    forward_move.push_back({-1, -1});
    g_cost.push_back(0);
    visited[job.start_target] = 0;
    pq.emplace(weight * heuristic(job.start_target), 0, 0);

    int expansions = 0;
    while (!pq.empty() && expansions < max_expansions) {
        auto top_item = pq.top(); pq.pop();
        int g = get<1>(top_item), idx = get<2>(top_item);
        if (g > g_cost[idx]) continue;
        State cur = nodes[idx];
        if (is_goal(cur)) {
            vector<pair<int,int>> seq;
            int c = idx;
            while (parent_idx[c] != -1) {
                seq.push_back(forward_move[c]);
                c = parent_idx[c];
            }
            return {true, int(cur.turn), seq};
        }
        expansions++;

        U occ, bk, wk, bp, wp, br, wr, bb, wb;
        build_boards(cur, occ, bk, wk, bp, wp, br, wr, bb, wb);
        int mover = 1 - cur.turn;

        auto push_prev = [&](State nxt, int fm_from, int fm_to, bool is_double_push, bool allow_e8_knight_check = false) {
            // Avoid creating legal EP on the VERY LAST forward move (idx == 0)!
            if (idx == 0 && is_double_push) {
                int dst_f = fm_to % 8;
                U enemy_pawns = (mover == 1) ? bp : wp;
                if (dst_f > 0 && (enemy_pawns & bit(fm_to - 1))) return;
                if (dst_f < 7 && (enemy_pawns & bit(fm_to + 1))) return;
            }
            U nocc, nbk, nwk, nbp, nwp, nbr, nwr, nbb, nwb;
            build_boards(nxt, nocc, nbk, nwk, nbp, nwp, nbr, nwr, nbb, nwb);
            if (allow_e8_knight_check) {
                U nwk_other = nwk & ~bit(job.y);
                if (any_king_in_check(nocc, nbk, nwk_other, nbp, nwp, nbr, nwr, nbb, nwb, bit(59), bit(3))) return;
            } else {
                if (any_king_in_check(nocc, nbk, nwk, nbp, nwp, nbr, nwr, nbb, nwb, bit(59), bit(3))) return;
            }
            nxt.turn = mover;
            int ng = g + 1;
            auto it = visited.find(nxt);
            if (it != visited.end()) {
                if (ng < g_cost[it->second]) {
                    g_cost[it->second] = ng;
                    parent_idx[it->second] = idx;
                    forward_move[it->second] = {fm_from, fm_to};
                    pq.emplace(ng + weight * heuristic(nxt), ng, it->second);
                }
                return;
            }
            int nid = (int)nodes.size();
            nodes.push_back(nxt);
            parent_idx.push_back(idx);
            forward_move.push_back({fm_from, fm_to});
            g_cost.push_back(ng);
            visited[nxt] = nid;
            pq.emplace(ng + weight * heuristic(nxt), ng, nid);
        };

        // Special handling: if cur has Black king e8 in check by a White knight on job.y (only right after undoing cap1 with y in {d6, f6}!)
        if (cur.turn == 0 && (kattack[60] & wk)) {
            int chk_sq = job.y;
            int cnt = (cur.v1 == 64) ? 0 : ((cur.v2 < 64) ? 2 : 1);
            int oth = (cur.v1 == chk_sq) ? cur.v2 : cur.v1;
            if ((cur.v1 == chk_sq || cur.v2 == chk_sq) && (oth == 64 || !(kattack[60] & bit(oth)))) {
                for (int from : kjump[chk_sq]) {
                    if (occ & bit(from)) continue;
                    State nxt = cur;
                    if (cnt == 1) {
                        nxt.v1 = from; nxt.v2 = 64;
                    } else {
                        uint8_t a = from, b = oth;
                        if (a > b) swap(a, b);
                        nxt.v1 = a; nxt.v2 = b;
                    }
                    push_prev(nxt, from, chk_sq, false, false);
                }
            }
            continue;
        }

        // 1. Reverse capture1 x -> y (mover==0 Black, cur.cap==2, x vacant)
        // Guard against dead-ending Bc8 (bishop_mode==1 requires b_sq==c8 before restoring d7)
        // or Ra8 on a-file (extra_rook_mode==1 requires r[0] in {a8, b8} before restoring a7)!
        bool allow_undo_cap = true;
        if (job.bishop_mode == 1 && cur.b_sq != 58) allow_undo_cap = false;
        if (job.extra_rook_mode == 1 && cur.r[0] != 56 && cur.r[0] != 57) allow_undo_cap = false;
        if (allow_undo_cap && mover == 0 && cur.cap == 2 && !(occ & bit(job.x))) {
            State nxt = cur;
            nxt.cap = (job.x == job.x_home) ? 0 : 1;
            // Resurrect White knight on job.y!
            if (cur.v1 == 64) {
                nxt.v1 = job.y; nxt.v2 = 64;
            } else {
                uint8_t a = cur.v1, b = job.y;
                if (a > b) swap(a, b);
                nxt.v1 = a; nxt.v2 = b;
            }
            push_prev(nxt, job.x, job.y, false, (kattack[60] & bit(job.y)) != 0);
        }
        // Reverse step x_home -> x (mover==0 Black, cur.cap==1, x_home vacant)
        if (allow_undo_cap && mover == 0 && cur.cap == 1 && !(occ & bit(job.x_home))) {
            State nxt = cur;
            nxt.cap = 0;
            push_prev(nxt, job.x_home, job.x, false, false);
        }

        // 2. Reverse other pawn moves by `mover`
        for (int i = 0; i < job.npawns; i++) {
            if (job.pawns[i].color != mover) continue;
            int st = cur.p[i];
            if (st == 0) continue;
            const auto& pt = job.pawns[i];
            if (pt.mid < 0) {
                if (!(occ & bit(pt.home))) {
                    State nxt = cur; nxt.p[i] = 0;
                    push_prev(nxt, pt.home, pt.dst, false);
                }
            } else {
                if (st == 2) {
                    if (!(occ & bit(pt.mid))) {
                        State nxt = cur; nxt.p[i] = 1;
                        push_prev(nxt, pt.mid, pt.dst, false);
                        if (!(occ & bit(pt.home))) {
                            State nxt2 = cur; nxt2.p[i] = 0;
                            push_prev(nxt2, pt.home, pt.dst, true);
                        }
                    }
                } else {
                    if (!(occ & bit(pt.home))) {
                        State nxt = cur; nxt.p[i] = 0;
                        push_prev(nxt, pt.home, pt.mid, false);
                    }
                }
            }
        }

        // 3. Reverse moving bishop moves
        if (job.bishop_mode == 1 && mover == 0) {
            // Bc8 along c8(58), d7(51), e6(44), f5(37), g4(30), h3(23)
            static const int DIAG[6] = {58, 51, 44, 37, 30, 23};
            int pos = -1;
            for (int k = 0; k < 6; k++) if (DIAG[k] == cur.b_sq) pos = k;
            assert(pos >= 0);
            for (int dir : {-1, 1}) {
                for (int k = pos + dir; k >= 0 && k < 6; k += dir) {
                    if (occ & bit(DIAG[k])) break;
                    State nxt = cur; nxt.b_sq = DIAG[k];
                    push_prev(nxt, DIAG[k], cur.b_sq, false);
                }
            }
        } else if (job.bishop_mode == 2 && mover == 1) {
            // Bf1 along f1(5), g2(14), h3(23)
            static const int DIAG[3] = {5, 14, 23};
            int pos = -1;
            for (int k = 0; k < 3; k++) if (DIAG[k] == cur.b_sq) pos = k;
            assert(pos >= 0);
            for (int dir : {-1, 1}) {
                for (int k = pos + dir; k >= 0 && k < 3; k += dir) {
                    if (occ & bit(DIAG[k])) break;
                    State nxt = cur; nxt.b_sq = DIAG[k];
                    push_prev(nxt, DIAG[k], cur.b_sq, false);
                }
            }
        }

        // 4. Reverse unreserved rook moves
        for (int j = 0; j < 4; j++) {
            int rcol = (j < 2) ? 0 : 1;
            if (rcol != mover) continue;
            if (job.rmask & (1 << j)) continue; // reserved!
            int cur_sq = cur.r[j];
            if (cur_sq == 64) continue;

            if (j == 0 && job.extra_rook_mode == 1) {
                // Ra8: a8(56), b8(57), a7(48), a6(40), a5(32), a4(24), a3(16)
                if (cur_sq == 56) {
                    if (!(occ & bit(57))) { State nxt = cur; nxt.r[0] = 57; push_prev(nxt, 57, 56, false); }
                    for (int sq = 48; sq >= 16; sq -= 8) {
                        if (occ & bit(sq)) break;
                        State nxt = cur; nxt.r[0] = sq; push_prev(nxt, sq, 56, false);
                    }
                } else if (cur_sq == 57) {
                    if (!(occ & bit(56))) { State nxt = cur; nxt.r[0] = 56; push_prev(nxt, 56, 57, false); }
                } else {
                    // On a-file (48..16)
                    for (int sq = cur_sq + 8; sq <= 56; sq += 8) {
                        if (occ & bit(sq)) break;
                        State nxt = cur; nxt.r[0] = sq; push_prev(nxt, sq, cur_sq, false);
                    }
                    for (int sq = cur_sq - 8; sq >= 16; sq -= 8) {
                        if (occ & bit(sq)) break;
                        State nxt = cur; nxt.r[0] = sq; push_prev(nxt, sq, cur_sq, false);
                    }
                }
            } else if (j == 3 && job.extra_rook_mode == 2) {
                // Rh1 on {h1(7), g1(6), h2(15), g2(14)}
                static const int ADJ[4][2] = {{6,15}, {7,14}, {7,14}, {6,15}};
                static const int SQS[4] = {7, 6, 15, 14};
                int idx4 = -1;
                for (int k = 0; k < 4; k++) if (SQS[k] == cur_sq) idx4 = k;
                assert(idx4 >= 0);
                for (int t = 0; t < 2; t++) {
                    int nsq = ADJ[idx4][t];
                    if (!(occ & bit(nsq))) {
                        State nxt = cur; nxt.r[3] = nsq;
                        push_prev(nxt, nsq, cur_sq, false);
                    }
                }
            } else {
                // Standard wing rook on {H[j], H[j]^1, H[j]^8}
                int h = H[j];
                if (cur_sq == h) {
                    for (int nsq : {h ^ 1, h ^ 8}) {
                        if (!(occ & bit(nsq))) {
                            State nxt = cur; nxt.r[j] = nsq;
                            push_prev(nxt, nsq, h, false);
                        }
                    }
                } else {
                    if (!(occ & bit(h))) {
                        State nxt = cur; nxt.r[j] = h;
                        push_prev(nxt, h, cur_sq, false);
                    }
                }
            }
        }

        // 5. Reverse knight moves by `mover`
        if (mover == 0) {
            int cnt = (cur.u2 < 64) ? 2 : 1;
            for (int which = 0; which < cnt; which++) {
                int to = (which == 0) ? cur.u1 : cur.u2;
                int oth = (which == 0) ? cur.u2 : cur.u1;
                for (int from : kjump[to]) {
                    if (occ & bit(from)) continue;
                    State nxt = cur;
                    if (cnt == 1) {
                        nxt.u1 = from; nxt.u2 = 64;
                    } else {
                        uint8_t a = from, b = oth;
                        if (a > b) swap(a, b);
                        nxt.u1 = a; nxt.u2 = b;
                    }
                    push_prev(nxt, from, to, false);
                }
            }
        } else {
            int cnt = (cur.v1 == 64) ? 0 : ((cur.v2 < 64) ? 2 : 1);
            for (int which = 0; which < cnt; which++) {
                int to = (which == 0) ? cur.v1 : cur.v2;
                int oth = (which == 0) ? cur.v2 : cur.v1;
                for (int from : kjump[to]) {
                    if (occ & bit(from)) continue;
                    State nxt = cur;
                    if (cnt == 1) {
                        nxt.v1 = from; nxt.v2 = 64;
                    } else {
                        uint8_t a = from, b = oth;
                        if (a > b) swap(a, b);
                        nxt.v1 = a; nxt.v2 = b;
                    }
                    push_prev(nxt, from, to, false);
                }
            }
        }
    }
    return {false, -1, {}};
}

int main(int argc, char** argv) {
    assert(argc == 3);
    init_tables();

    vector<Job> jobs;
    ifstream in(argv[1]);
    assert(in.good());
    string line;
    while (getline(in, line)) {
        if (line.empty()) continue;
        auto p1 = line.find(" | ");
        auto p2 = line.find(" | ", p1 + 3);
        string left = line.substr(0, p1);
        Job job{};
        job.fen = line.substr(p1 + 3, p2 - (p1 + 3));
        job.meta = line.substr(p2 + 3);
        stringstream ss(left);
        int turn, r0, r1, r2, r3, u1, u2, v1;
        ss >> job.id >> job.v_rem >> job.v_rem2 >> job.x_home >> job.x >> job.y
           >> job.rmask >> job.extra_rook_mode >> job.bishop_mode >> job.b_sq
           >> turn >> r0 >> r1 >> r2 >> r3 >> u1 >> u2 >> v1 >> job.npawns;
        job.start_target.cap = 2;
        job.start_target.turn = turn;
        job.start_target.r[0] = r0; job.start_target.r[1] = r1;
        job.start_target.r[2] = r2; job.start_target.r[3] = r3;
        job.start_target.b_sq = job.b_sq;
        job.start_target.u1 = u1; job.start_target.u2 = u2;
        job.start_target.v1 = v1; job.start_target.v2 = 64;
        for (int i = 0; i < 6; i++) job.start_target.p[i] = 0;
        for (int i = 0; i < job.npawns; i++) {
            ss >> job.pawns[i].color >> job.pawns[i].home >> job.pawns[i].mid >> job.pawns[i].dst;
            job.start_target.p[i] = (job.pawns[i].mid >= 0) ? 2 : 1;
        }
        jobs.push_back(job);
    }
    int N = (int)jobs.size();
    cerr << "Loaded " << N << " jobs. Running on " << omp_get_max_threads() << " threads...\n";

    struct Res { bool ok; int v_used; int init_turn; vector<pair<int,int>> seq; };
    vector<Res> results(N);
    atomic<int> solved_cnt{0}, fail_cnt{0};

    double t0 = omp_get_wtime();
    #pragma omp parallel for schedule(dynamic, 16)
    for (int i = 0; i < N; i++) {
        const auto& job = jobs[i];
        int vlist[2] = {job.v_rem, job.v_rem2};
        bool done = false;
        for (int vi = 0; vi < 2 && !done; vi++) {
            int vr = vlist[vi];
            if (vr < 0) continue;
            // Fast greedy pass, then fallback deeper pass
            for (auto [w, lim] : vector<pair<int,int>>{{3, 25000}, {2, 200000}}) {
                auto [ok, iturn, seq] = solve_one(job, vr, w, lim);
                if (ok) {
                    results[i] = {true, vr, iturn, std::move(seq)};
                    done = true;
                    break;
                }
            }
        }
        if (done) solved_cnt++;
        else { results[i] = {false, -1, -1, {}}; fail_cnt++; }
    }
    double dt = omp_get_wtime() - t0;
    cerr << "Done in " << fixed << setprecision(2) << dt << "s: SOLVED=" << solved_cnt.load()
         << " / " << N << " (FAIL=" << fail_cnt.load() << ")\n";

    ofstream out(argv[2]);
    for (int i = 0; i < N; i++) {
        if (results[i].ok) {
            out << jobs[i].id << " | " << jobs[i].fen << " | " << results[i].v_used << " " << results[i].init_turn << " |";
            for (auto [f, t] : results[i].seq) out << " " << sq_name(f) << sq_name(t);
            out << "\n";
        }
    }
    if (fail_cnt.load() > 0) {
        cerr << "First 20 failed jobs:\n";
        int shown = 0;
        for (int i = 0; i < N && shown < 20; i++) {
            if (!results[i].ok) {
                cerr << "  id=" << jobs[i].id << " " << jobs[i].meta << " v=" << jobs[i].v_rem
                     << " " << sq_name(jobs[i].x) << "x" << sq_name(jobs[i].y) << " " << jobs[i].fen << "\n";
                shown++;
            }
        }
    }
    return 0;
}
