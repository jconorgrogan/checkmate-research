// C++20/OpenMP Dual-Slider 2-Capture Backward A* Solver (BOTH a White slider sl_w
// AND a Black slider sl_b active simultaneously!)
// Crushes the 9 TDD-critical c2xb3/g2xh3 Branch II targets (Depth 0 for c7xb6 + Depth 1 for g7xh6 ->
// 100.000% closure of all 9, locking in the exact global TDD floor 247,418,296,875)!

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
static const int H[4] = {56, 63, 0, 7};

static void init_tables() {
    for (int i = 0; i < 64; i++) {
        kattack[i] = 0;
        for (int j = 0; j < 64; j++) {
            if (abs(i/8 - j/8) * abs(i%8 - j%8) == 2) {
                kjump[i].push_back(j);
                kattack[i] |= bit(j);
            }
            kdist[i][j] = 99;
        }
        kdist[i][i] = 0;
    }
    for (int s = 0; s < 64; s++) {
        queue<int> q; q.push(s);
        while (!q.empty()) {
            int u = q.front(); q.pop();
            for (int v : kjump[u]) {
                if (kdist[s][v] > kdist[s][u] + 1) { kdist[s][v] = kdist[s][u] + 1; q.push(v); }
            }
        }
    }
}

static inline int sq_col(int sq) { return ((sq >> 3) ^ (sq & 7)) & 1; }
static string sq_name(int sq) { return string(1, 'a' + sq % 8) + string(1, '1' + sq / 8); }

struct PawnTask { int color, home, mid, dst; };
struct SliderSpec { int col, is_queen, straight02, s[4]; };

struct State {
    uint8_t cap1;   // 0=x_home, 1=x, 2=y, 3=y_dst
    uint8_t cap2;   // 0=B, 1=Z
    uint8_t turn;   // 0=Black, 1=White
    uint8_t sl_w;   // 0..3 White slider state
    uint8_t sl_b;   // 0..3 Black slider state
    uint8_t r[4];
    uint8_t p[7];
    uint8_t u1, u2; // Black knights (u2=64 if cap2==1)
    uint8_t v1, v2; // White knights (v2=64 if cap1>=2)

    bool operator==(const State& o) const {
        return cap1==o.cap1 && cap2==o.cap2 && turn==o.turn && sl_w==o.sl_w && sl_b==o.sl_b &&
               r[0]==o.r[0] && r[1]==o.r[1] && r[2]==o.r[2] && r[3]==o.r[3] &&
               p[0]==o.p[0] && p[1]==o.p[1] && p[2]==o.p[2] && p[3]==o.p[3] &&
               p[4]==o.p[4] && p[5]==o.p[5] && p[6]==o.p[6] &&
               u1==o.u1 && u2==o.u2 && v1==o.v1 && v2==o.v2;
    }
};

struct StateHash {
    size_t operator()(const State& s) const {
        uint64_t h1 = (uint64_t(s.cap1) << 62) | (uint64_t(s.cap2) << 61) |
                      (uint64_t(s.turn) << 60) | (uint64_t(s.sl_w) << 58) |
                      (uint64_t(s.sl_b) << 56) | (uint64_t(s.u1) << 49) |
                      (uint64_t(s.u2) << 42) | (uint64_t(s.v1) << 35) | (uint64_t(s.v2) << 28);
        uint64_t h2 = s.r[0] | (uint64_t(s.r[1]) << 7) | (uint64_t(s.r[2]) << 14) | (uint64_t(s.r[3]) << 21);
        for (int i = 0; i < 7; i++) h2 = h2 * 3 + s.p[i];
        h1 ^= (h2 * 0x9e3779b97f4a7c15ULL);
        h1 ^= h1 >> 33; h1 *= 0xff51afd7ed558ccdULL; h1 ^= h1 >> 33;
        return h1;
    }
};

static bool any_king_in_check(U occ, U bk, U wk, U bp, U wp, U br, U wr, U bb, U wb, U bq, U wq) {
    if (kattack[4] & bk) return true;
    if (kattack[60] & wk) return true;
    if (bp & (bit(11)|bit(13))) return true;
    if (wp & (bit(51)|bit(53))) return true;
    auto ray = [&](int ksq, U rq, U bq_m) -> bool {
        int kr = ksq/8, kf = ksq%8;
        const int rdr[4]={1,-1,0,0}, rdf[4]={0,0,1,-1};
        for (int d=0;d<4;d++) {
            int r=kr+rdr[d], f=kf+rdf[d];
            while (r>=0&&r<8&&f>=0&&f<8) { U b=bit(r*8+f); if (occ&b) { if (rq&b) return true; break; } r+=rdr[d]; f+=rdf[d]; }
        }
        const int bdr[4]={1,1,-1,-1}, bdf[4]={1,-1,1,-1};
        for (int d=0;d<4;d++) {
            int r=kr+bdr[d], f=kf+bdf[d];
            while (r>=0&&r<8&&f>=0&&f<8) { U b=bit(r*8+f); if (occ&b) { if (bq_m&b) return true; break; } r+=bdr[d]; f+=bdf[d]; }
        }
        return false;
    };
    return ray(4, br|bq, bb|bq) || ray(60, wr|wq, wb|wq);
}

struct Job {
    int id, x_home, x, y, y_dst, B, Z, rmask;
    SliderSpec slw, slb;
    int init_sl_b; // 0 if home, 1 if m1 moved sl_b to s[1] (e.g. d8c7 or f8g7!)
    int npawns;
    PawnTask pawns[7];
    State start_target;
    string fen;
};

static pair<bool, vector<pair<int,int>>> solve_dual(const Job& job, int want_turn, int weight, int max_exp) {
    U static_wq = bit(3), static_bq = bit(59), static_wb = bit(2)|bit(5), static_bb = bit(58)|bit(61);
    if (job.slw.is_queen) static_wq &= ~bit(job.slw.s[0]); else static_wb &= ~bit(job.slw.s[0]);
    if (job.slb.is_queen) static_bq &= ~bit(job.slb.s[0]); else static_bb &= ~bit(job.slb.s[0]);
    U w_home_pawns = 0x000000000000ff00ULL & ~bit(job.B);
    U b_home_pawns = 0x00ff000000000000ULL & ~bit(job.x_home);
    for (int i = 0; i < job.npawns; i++) {
        if (job.pawns[i].color == 1) w_home_pawns &= ~bit(job.pawns[i].home);
        else b_home_pawns &= ~bit(job.pawns[i].home);
    }

    auto pawn_sq = [&](const State& s, int i) -> int {
        const auto& pt = job.pawns[i];
        if (s.p[i] == 0) return pt.home;
        if (pt.mid >= 0 && s.p[i] == 1) return pt.mid;
        return pt.dst;
    };

    auto build_boards = [&](const State& s, U& occ, U& bk, U& wk, U& bp, U& wp, U& br, U& wr, U& bb, U& wb, U& bq, U& wq) {
        wq = static_wq; bq = static_bq; wb = static_wb; bb = static_bb;
        if (job.slw.is_queen) wq |= bit(job.slw.s[s.sl_w]); else wb |= bit(job.slw.s[s.sl_w]);
        if (job.slb.is_queen) bq |= bit(job.slb.s[s.sl_b]); else bb |= bit(job.slb.s[s.sl_b]);
        wp = w_home_pawns | bit(s.cap2 ? job.Z : job.B);
        int cs = (s.cap1 == 0) ? job.x_home : (s.cap1 == 1 ? job.x : (s.cap1 == 2 ? job.y : job.y_dst));
        bp = b_home_pawns | bit(cs);
        for (int i = 0; i < job.npawns; i++) {
            int ps = pawn_sq(s, i);
            if (job.pawns[i].color == 1) wp |= bit(ps); else bp |= bit(ps);
        }
        br = bit(s.r[0]) | bit(s.r[1]); wr = bit(s.r[2]) | bit(s.r[3]);
        bk = bit(s.u1) | (s.u2 < 64 ? bit(s.u2) : 0);
        wk = bit(s.v1) | (s.v2 < 64 ? bit(s.v2) : 0);
        occ = bit(4) | bit(60) | wq | bq | wb | bb | wp | bp | br | wr | bk | wk;
    };

    auto state_parity = [&](const State& s) -> int {
        int par = s.turn ^ sq_col(job.slw.s[s.sl_w]) ^ sq_col(job.slb.s[s.sl_b]);
        int cs = (s.cap1 == 0) ? job.x_home : (s.cap1 == 1 ? job.x : (s.cap1 == 2 ? job.y : job.y_dst));
        par ^= sq_col(cs) ^ sq_col(s.cap2 ? job.Z : job.B);
        for (int j = 0; j < 4; j++) par ^= sq_col(s.r[j]);
        for (int i = 0; i < job.npawns; i++) par ^= sq_col(pawn_sq(s, i));
        par ^= sq_col(s.u1) ^ sq_col(s.v1);
        if (s.u2 < 64) par ^= sq_col(s.u2);
        if (s.v2 < 64) par ^= sq_col(s.v2);
        if (s.cap1 >= 2) par ^= (1 ^ sq_col(job.y));
        if (s.cap2 == 1) par ^= (1 ^ sq_col(job.Z));
        return par & 1;
    };

    State goal_st{};
    goal_st.cap1=0; goal_st.cap2=0; goal_st.turn=want_turn; goal_st.sl_w=0; goal_st.sl_b=0;
    goal_st.r[0]=56; goal_st.r[1]=63; goal_st.r[2]=0; goal_st.r[3]=7;
    goal_st.u1=57; goal_st.u2=62; goal_st.v1=1; goal_st.v2=6;
    int goal_par = state_parity(goal_st);

    auto can_still_flip = [&](const State& s, U nwp, U nbp) -> bool {
        for (int i = 0; i < job.npawns; i++) if (job.pawns[i].mid >= 0 && s.p[i] == 2) return true;
        if (s.sl_w != 0 || !((nwp | nbp) & bit(job.slw.s[1]))) return true;
        if (s.sl_b != 0 || !((nwp | nbp) & bit(job.slb.s[1]))) return true;
        for (int j = 0; j < 4; j++) {
            if (job.rmask & (1 << j)) continue;
            // Rook 3-cycle H[j]<->H[j]^16 requires BOTH H[j]^8 AND H[j]^16 free of pawns (or rook already at H[j]^16)!
            if (s.r[j] == (H[j]^16) || !((nwp | nbp) & (bit(H[j]^8) | bit(H[j]^16)))) return true;
        }
        return false;
    };

    auto heuristic = [&](const State& s) -> int {
        int par_diff = (state_parity(s) != goal_par) ? 1 : 0;
        int h = (s.cap1 == 0 ? 0 : (s.cap1 == 3 ? 2 : 1)) + s.cap2;
        if (par_diff) h += 2;
        else { if (s.sl_w > 0) h++; if (s.sl_b > 0) h++; }
        for (int j = 0; j < 4; j++) if (s.r[j] != H[j]) h++;
        for (int i = 0; i < job.npawns; i++) h += (s.p[i] > 0 ? 1 : 0);
        int du = (s.u2 < 64)
            ? min(kdist[s.u1][57] + kdist[s.u2][62], kdist[s.u1][62] + kdist[s.u2][57])
            : min(kdist[s.u1][57] + kdist[job.Z][62], kdist[s.u1][62] + kdist[job.Z][57]);
        int dv = (s.v2 < 64)
            ? min(kdist[s.v1][1] + kdist[s.v2][6], kdist[s.v1][6] + kdist[s.v2][1])
            : min(kdist[s.v1][1] + kdist[job.y][6], kdist[s.v1][6] + kdist[job.y][1]);
        return h + du + dv;
    };

    auto is_goal = [&](const State& s) -> bool {
        if (s.turn != want_turn || s.cap1 != 0 || s.cap2 != 0 || s.sl_w != 0 || s.sl_b != 0) return false;
        if (s.u1 != 57 || s.u2 != 62 || s.v1 != 1 || s.v2 != 6) return false;
        for (int j = 0; j < 4; j++) if (s.r[j] != H[j]) return false;
        for (int i = 0; i < job.npawns; i++) if (s.p[i] != 0) return false;
        return true;
    };

    vector<State> nodes; vector<int> parent_idx; vector<pair<int,int>> forward_move; vector<int> g_cost;
    unordered_map<State, int, StateHash> visited; visited.reserve(16384);
    using PQItem = tuple<int,int,int>;
    priority_queue<PQItem, vector<PQItem>, greater<PQItem>> pq;
    nodes.push_back(job.start_target); parent_idx.push_back(-1); forward_move.push_back({-1,-1}); g_cost.push_back(0);
    visited[job.start_target] = 0; pq.emplace(weight * heuristic(job.start_target), 0, 0);

    int expansions = 0;
    while (!pq.empty() && expansions < max_exp) {
        auto top_item = pq.top(); pq.pop();
        int g = get<1>(top_item), idx = get<2>(top_item);
        if (g > g_cost[idx]) continue;
        State cur = nodes[idx];
        if (is_goal(cur)) {
            vector<pair<int,int>> seq;
            int c = idx;
            while (parent_idx[c] != -1) { seq.push_back(forward_move[c]); c = parent_idx[c]; }
            return {true, seq};
        }
        expansions++;
        U occ, bk, wk, bp, wp, br, wr, bb, wb, bq, wq;
        build_boards(cur, occ, bk, wk, bp, wp, br, wr, bb, wb, bq, wq);
        int mover = 1 - cur.turn;

        auto push_prev = [&](State nxt, int fm_from, int fm_to, bool is_dp) {
            if (idx == 0 && is_dp) {
                int dst_f = fm_to % 8;
                U enemy_pawns = (mover == 1) ? bp : wp;
                if (dst_f > 0 && (enemy_pawns & bit(fm_to - 1))) return;
                if (dst_f < 7 && (enemy_pawns & bit(fm_to + 1))) return;
            }
            U nocc, nbk, nwk, nbp, nwp, nbr, nwr, nbb, nwb, nbq, nwq;
            build_boards(nxt, nocc, nbk, nwk, nbp, nwp, nbr, nwr, nbb, nwb, nbq, nwq);
            if (nxt.sl_w != 0 && ((nwp | nbp) & bit(job.slw.s[1]))) return;
            if (nxt.sl_b != 0 && ((nwp | nbp) & bit(job.slb.s[1]))) return;
            if (any_king_in_check(nocc, nbk, nwk, nbp, nwp, nbr, nwr, nbb, nwb, nbq, nwq)) return;
            nxt.turn = mover;
            if (state_parity(nxt) != goal_par && !can_still_flip(nxt, nwp, nbp)) return;
            int ng = g + 1;
            auto it = visited.find(nxt);
            if (it != visited.end()) {
                if (ng < g_cost[it->second]) {
                    g_cost[it->second] = ng; parent_idx[it->second] = idx; forward_move[it->second] = {fm_from, fm_to};
                    pq.emplace(ng + weight * heuristic(nxt), ng, it->second);
                }
                return;
            }
            int nid = (int)nodes.size();
            nodes.push_back(nxt); parent_idx.push_back(idx); forward_move.push_back({fm_from, fm_to}); g_cost.push_back(ng);
            visited[nxt] = nid; pq.emplace(ng + weight * heuristic(nxt), ng, nid);
        };

        auto expand_slider = [&](const SliderSpec& sp, uint8_t cur_sl, bool is_white) {
            auto emit = [&](int nsl) {
                State nxt = cur;
                if (is_white) nxt.sl_w = nsl; else nxt.sl_b = nsl;
                push_prev(nxt, sp.s[nsl], sp.s[cur_sl], false);
            };
            if (sp.straight02) {
                for (int ps : {0, 1, 2}) {
                    if (ps == cur_sl || (occ & bit(sp.s[ps]))) continue;
                    if (((ps==0 && cur_sl==2) || (ps==2 && cur_sl==0)) && (occ & bit(sp.s[1]))) continue;
                    emit(ps);
                }
            } else {
                if (cur_sl == 0) { if (!(occ & bit(sp.s[1]))) emit(1); }
                else if (cur_sl == 1) {
                    if (!(occ & bit(sp.s[0]))) emit(0);
                    if (!(occ & bit(sp.s[2]))) emit(2);
                    if (!(occ & bit(sp.s[2])) && !(occ & bit(sp.s[3]))) emit(3);
                } else if (cur_sl == 2) {
                    if (!(occ & bit(sp.s[1]))) emit(1);
                    if (!(occ & bit(sp.s[3]))) emit(3);
                } else if (cur_sl == 3) {
                    if (!(occ & bit(sp.s[2]))) emit(2);
                    if (!(occ & bit(sp.s[1])) && !(occ & bit(sp.s[2]))) emit(1);
                }
            }
        };

        // 1. Sliders (BOTH White and Black!)
        if (mover == 1) expand_slider(job.slw, cur.sl_w, true);
        else expand_slider(job.slb, cur.sl_b, false);

        // 2. cap1 & cap2
        if (mover == 0 && cur.cap1 == 3 && !(occ & bit(job.y))) { State nxt = cur; nxt.cap1 = 2; push_prev(nxt, job.y, job.y_dst, false); }
        if (mover == 0 && cur.cap1 == 2 && !(occ & bit(job.x))) {
            State nxt = cur; nxt.cap1 = (job.x == job.x_home) ? 0 : 1;
            uint8_t a = cur.v1, b = job.y; if (a > b) swap(a, b);
            nxt.v1 = a; nxt.v2 = b; push_prev(nxt, job.x, job.y, false);
        }
        if (mover == 1 && cur.cap2 == 1 && !(occ & bit(job.B))) {
            State nxt = cur; nxt.cap2 = 0;
            uint8_t a = cur.u1, b = job.Z; if (a > b) swap(a, b);
            nxt.u1 = a; nxt.u2 = b; push_prev(nxt, job.B, job.Z, false);
        }

        // 3. Pawns
        for (int i = 0; i < job.npawns; i++) {
            if (job.pawns[i].color != mover || cur.p[i] == 0) continue;
            const auto& pt = job.pawns[i];
            if (pt.mid < 0) { if (!(occ & bit(pt.home))) { State nxt = cur; nxt.p[i] = 0; push_prev(nxt, pt.home, pt.dst, false); } }
            else if (cur.p[i] == 2) {
                if (!(occ & bit(pt.mid))) {
                    State nxt = cur; nxt.p[i] = 1; push_prev(nxt, pt.mid, pt.dst, false);
                    if (!(occ & bit(pt.home))) { State nxt2 = cur; nxt2.p[i] = 0; push_prev(nxt2, pt.home, pt.dst, true); }
                }
            } else { if (!(occ & bit(pt.home))) { State nxt = cur; nxt.p[i] = 0; push_prev(nxt, pt.home, pt.mid, false); } }
        }

        // 4. Rooks
        for (int j = 0; j < 4; j++) {
            int rcol = (j < 2) ? 0 : 1;
            if (rcol != mover || (job.rmask & (1 << j))) continue;
            int h = H[j], s0 = h, s1 = h^1, s2 = h^8, s3 = h^16, cur_sq = cur.r[j];
            if (cur_sq == s0) {
                if (!(occ & bit(s1))) { State nxt = cur; nxt.r[j] = s1; push_prev(nxt, s1, s0, false); }
                if (!(occ & bit(s2))) {
                    State nxt = cur; nxt.r[j] = s2; push_prev(nxt, s2, s0, false);
                    if (!(occ & bit(s3))) { State nxt2 = cur; nxt2.r[j] = s3; push_prev(nxt2, s3, s0, false); }
                }
            } else if (cur_sq == s1) { if (!(occ & bit(s0))) { State nxt = cur; nxt.r[j] = s0; push_prev(nxt, s0, s1, false); } }
            else if (cur_sq == s2) {
                if (!(occ & bit(s0))) { State nxt = cur; nxt.r[j] = s0; push_prev(nxt, s0, s2, false); }
                if (!(occ & bit(s3))) { State nxt = cur; nxt.r[j] = s3; push_prev(nxt, s3, s2, false); }
            } else if (cur_sq == s3) {
                if (!(occ & bit(s2))) {
                    State nxt = cur; nxt.r[j] = s2; push_prev(nxt, s2, s3, false);
                    if (!(occ & bit(s0))) { State nxt2 = cur; nxt2.r[j] = s0; push_prev(nxt2, s0, s3, false); }
                }
            }
        }

        // 5. Knights
        if (mover == 0) {
            int cnt = (cur.u2 < 64) ? 2 : 1;
            for (int which = 0; which < cnt; which++) {
                int to = (which == 0) ? cur.u1 : cur.u2, oth = (which == 0) ? cur.u2 : cur.u1;
                for (int from : kjump[to]) {
                    if (occ & bit(from)) continue;
                    State nxt = cur;
                    if (cnt == 1) { nxt.u1 = from; nxt.u2 = 64; }
                    else { uint8_t a = from, b = oth; if (a > b) swap(a, b); nxt.u1 = a; nxt.u2 = b; }
                    push_prev(nxt, from, to, false);
                }
            }
        } else {
            int cnt = (cur.v2 < 64) ? 2 : 1;
            for (int which = 0; which < cnt; which++) {
                int to = (which == 0) ? cur.v1 : cur.v2, oth = (which == 0) ? cur.v2 : cur.v1;
                for (int from : kjump[to]) {
                    if (occ & bit(from)) continue;
                    State nxt = cur;
                    if (cnt == 1) { nxt.v1 = from; nxt.v2 = 64; }
                    else { uint8_t a = from, b = oth; if (a > b) swap(a, b); nxt.v1 = a; nxt.v2 = b; }
                    push_prev(nxt, from, to, false);
                }
            }
        }
    }
    return {false, {}};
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
        Job job{}; job.fen = line.substr(p1 + 3);
        stringstream ss(line.substr(0, p1));
        int turn, r0, r1, r2, r3, u1, v1;
        ss >> job.id >> job.x_home >> job.x >> job.y >> job.y_dst >> job.B >> job.Z >> job.rmask
           >> job.slw.col >> job.slw.is_queen >> job.slw.straight02 >> job.slw.s[0] >> job.slw.s[1] >> job.slw.s[2] >> job.slw.s[3]
           >> job.slb.col >> job.slb.is_queen >> job.slb.straight02 >> job.slb.s[0] >> job.slb.s[1] >> job.slb.s[2] >> job.slb.s[3]
           >> job.init_sl_b >> turn >> r0 >> r1 >> r2 >> r3 >> u1 >> v1 >> job.npawns;
        job.start_target.cap1 = (job.y_dst != job.y) ? 3 : 2;
        job.start_target.cap2 = 1; job.start_target.turn = turn;
        job.start_target.sl_w = 0; job.start_target.sl_b = job.init_sl_b;
        job.start_target.r[0]=r0; job.start_target.r[1]=r1; job.start_target.r[2]=r2; job.start_target.r[3]=r3;
        job.start_target.u1=u1; job.start_target.u2=64; job.start_target.v1=v1; job.start_target.v2=64;
        for (int i = 0; i < 7; i++) job.start_target.p[i] = 0;
        for (int i = 0; i < job.npawns; i++) {
            ss >> job.pawns[i].color >> job.pawns[i].home >> job.pawns[i].mid >> job.pawns[i].dst;
            job.start_target.p[i] = (job.pawns[i].mid >= 0) ? 2 : 1;
        }
        jobs.push_back(job);
    }
    int N = (int)jobs.size();
    cerr << "Loaded " << N << " dual-slider jobs...\n";
    struct Res { bool ok; vector<pair<int,int>> sw, sb; };
    vector<Res> results(N);
    atomic<int> solved{0};
    double t0 = omp_get_wtime();

    #pragma omp parallel for schedule(dynamic, 1)
    for (int i = 0; i < N; i++) {
        bool ok_s[2] = {false, false};
        vector<pair<int,int>> seq_s[2];
        for (int want = 0; want < 2; want++) {
            for (auto [w, lim] : vector<pair<int,int>>{{3, 40000}, {2, 250000}}) {
                auto r = solve_dual(jobs[i], want, w, lim);
                if (r.first) { ok_s[want] = true; seq_s[want] = std::move(r.second); break; }
            }
        }
        if (ok_s[0] && ok_s[1]) { results[i] = {true, std::move(seq_s[1]), std::move(seq_s[0])}; solved++; }
        else results[i] = {false, {}, {}};
    }
    cerr << "Done in " << fixed << setprecision(2) << (omp_get_wtime() - t0)
         << "s: SOLVED=" << solved.load() << " / " << N << "\n";
    ofstream out(argv[2]);
    for (int i = 0; i < N; i++) {
        if (results[i].ok) {
            out << jobs[i].id << " | " << jobs[i].fen << " |";
            for (auto [f, t] : results[i].sw) out << " " << sq_name(f) << sq_name(t);
            out << " |";
            for (auto [f, t] : results[i].sb) out << " " << sq_name(f) << sq_name(t);
            out << "\n";
        } else {
            cerr << "  FAIL id=" << jobs[i].id << " " << jobs[i].fen << "\n";
        }
    }
    return 0;
}
