// C++20/OpenMP Backward A* Solver for ALL 1,904 distinct Depth-1/2 leaves of the
// 35 remaining Branch II OxP targets (targeting remove[h2] or remove[a2], BOTH turns = goal!).
// Supports arbitrary Bc8/Ra8 moves, optional moved Black piece (Qd8/Ke8/Bf8),
// optional White waiter slider (Bc1/Qd1/Bf1 1-step), and displaced pawn push (y -> y_dst)!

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
            if (abs(i / 8 - j / 8) * abs(i % 8 - j % 8) == 2) {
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

static string sq_name(int sq) { return string(1, 'a' + sq % 8) + string(1, '1' + sq / 8); }

struct PawnTask { int color, home, mid, dst; };

struct State {
    uint8_t cap;    // 0=at x_home, 1=at x (if x!=x_home), 2=at y, 3=at y_dst (if y_dst!=y)
    uint8_t turn;   // 0=Black, 1=White
    uint8_t bc8;    // Bc8 sq (58 if home)
    uint8_t ext;    // 0=ext at home, 1=ext at ext_cur
    uint8_t wsl;    // 0=wsl at wsl_home, 1=wsl at wsl_step
    uint8_t r[4];   // actual squares of a8, h8, a1, h1 rooks
    uint8_t p[7];
    uint8_t u1, u2; // Black knights
    uint8_t v1, v2; // White knights (v2=64 if cap>=2)

    bool operator==(const State& o) const {
        return cap==o.cap && turn==o.turn && bc8==o.bc8 && ext==o.ext && wsl==o.wsl &&
               r[0]==o.r[0] && r[1]==o.r[1] && r[2]==o.r[2] && r[3]==o.r[3] &&
               p[0]==o.p[0] && p[1]==o.p[1] && p[2]==o.p[2] && p[3]==o.p[3] &&
               p[4]==o.p[4] && p[5]==o.p[5] && p[6]==o.p[6] &&
               u1==o.u1 && u2==o.u2 && v1==o.v1 && v2==o.v2;
    }
};

struct StateHash {
    size_t operator()(const State& s) const {
        uint64_t h1 = (uint64_t(s.cap) << 62) | (uint64_t(s.turn) << 61) |
                      (uint64_t(s.ext) << 60) | (uint64_t(s.wsl) << 59) |
                      (uint64_t(s.bc8) << 52) | (uint64_t(s.u1) << 45) |
                      (uint64_t(s.u2) << 38) | (uint64_t(s.v1) << 31) | (uint64_t(s.v2) << 24);
        uint64_t h2 = s.r[0] | (uint64_t(s.r[1]) << 7) | (uint64_t(s.r[2]) << 14) | (uint64_t(s.r[3]) << 21);
        for (int i = 0; i < 7; i++) h2 = h2 * 3 + s.p[i];
        h1 ^= (h2 * 0x9e3779b97f4a7c15ULL);
        h1 ^= h1 >> 33; h1 *= 0xff51afd7ed558ccdULL; h1 ^= h1 >> 33;
        return h1;
    }
};

static bool any_king_in_check(U occ, int wking, int bking, U bk, U wk, U bp, U wp, U br, U wr, U bb, U wb, U bq, U wq) {
    if (kattack[wking] & bk) return true;
    if (kattack[bking] & wk) return true;
    // Kings adjacent?
    if (abs(wking/8 - bking/8) <= 1 && abs(wking%8 - bking%8) <= 1) return true;
    // Pawn attacks
    auto pawn_chk = [&](int ksq, U epawns, int opp_col) -> bool {
        int kr = ksq / 8, kf = ksq % 8;
        int pr = opp_col == 1 ? kr - 1 : kr + 1;
        if (pr >= 0 && pr < 8) {
            if (kf > 0 && (epawns & bit(pr * 8 + kf - 1))) return true;
            if (kf < 7 && (epawns & bit(pr * 8 + kf + 1))) return true;
        }
        return false;
    };
    if (pawn_chk(wking, bp, 0)) return true;
    if (pawn_chk(bking, wp, 1)) return true;

    auto ray_check = [&](int ksq, U rq, U bq_m) -> bool {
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
                if (occ & b) { if (bq_m & b) return true; break; }
                r += bdr[d]; f += bdf[d];
            }
        }
        return false;
    };
    if (ray_check(wking, br | bq, bb | bq)) return true;
    if (ray_check(bking, wr | wq, wb | wq)) return true;
    return false;
}

static bool ray_clear(U occ, int a, int b) {
    int r1 = a/8, f1 = a%8, r2 = b/8, f2 = b%8;
    int dr = (r2 > r1) ? 1 : (r2 < r1 ? -1 : 0);
    int df = (f2 > f1) ? 1 : (f2 < f1 ? -1 : 0);
    int r = r1 + dr, f = f1 + df;
    while (r != r2 || f != f2) {
        if (occ & bit(r * 8 + f)) return false;
        r += dr; f += df;
    }
    return true;
}

struct Job {
    int id, v_rem, x_home, x, y, y_dst, rmask, is_bxp, bc8_init;
    int ext_type, ext_home, ext_cur;
    int wsl_type, wsl_home, wsl_step;
    int npawns;
    PawnTask pawns[7];
    State start_target;
    string fen;
};

static tuple<bool, int, vector<pair<int,int>>> solve_job(const Job& job, int weight, int max_exp) {
    U w_home_pawns = 0x000000000000ff00ULL & ~bit(job.v_rem);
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

    auto build_boards = [&](const State& s, U& occ, int& wk_sq, int& bk_sq,
                            U& bk, U& wk, U& bp, U& wp, U& br, U& wr, U& bb, U& wb, U& bq, U& wq) {
        wk_sq = 4;
        bk_sq = (job.ext_type == 6 && s.ext == 1) ? job.ext_cur : 60;
        wq = (job.wsl_type == 5 && s.wsl == 1) ? bit(job.wsl_step) : bit(3);
        bq = (job.ext_type == 5 && s.ext == 1) ? bit(job.ext_cur) : bit(59);
        wb = bit(2) | bit(5);
        if (job.wsl_type == 3 && s.wsl == 1) { wb ^= bit(job.wsl_home); wb |= bit(job.wsl_step); }
        bb = bit(s.bc8) | ((job.ext_type == 3 && s.ext == 1) ? bit(job.ext_cur) : bit(61));

        wp = w_home_pawns;
        bp = b_home_pawns;
        int cs = (s.cap == 0) ? job.x_home : (s.cap == 1 ? job.x : (s.cap == 2 ? job.y : job.y_dst));
        bp |= bit(cs);
        for (int i = 0; i < job.npawns; i++) {
            int ps = pawn_sq(s, i);
            if (job.pawns[i].color == 1) wp |= bit(ps); else bp |= bit(ps);
        }
        br = bit(s.r[0]) | bit(s.r[1]);
        wr = bit(s.r[2]) | bit(s.r[3]);
        bk = bit(s.u1) | bit(s.u2);
        wk = bit(s.v1) | (s.v2 < 64 ? bit(s.v2) : 0);
        occ = bit(wk_sq) | bit(bk_sq) | wq | bq | wb | bb | wp | bp | br | wr | bk | wk;
    };

    auto heuristic = [&](const State& s) -> int {
        int h = (int)s.cap + (int)s.ext + (int)s.wsl + (s.bc8 != 58 ? 2 : 0);
        for (int j = 0; j < 4; j++) if (s.r[j] != H[j]) h += (j == 0 && !job.is_bxp ? 2 : 1);
        for (int i = 0; i < job.npawns; i++) h += (s.p[i] > 0 ? 1 : 0);
        int du = min(kdist[s.u1][57] + kdist[s.u2][62], kdist[s.u1][62] + kdist[s.u2][57]);
        int dv = (s.cap < 2)
            ? min(kdist[s.v1][1] + kdist[s.v2][6], kdist[s.v1][6] + kdist[s.v2][1])
            : min(kdist[s.v1][1] + kdist[job.y][6], kdist[s.v1][6] + kdist[job.y][1]);
        return h + du + dv;
    };

    auto is_goal = [&](const State& s) -> bool {
        if (s.cap != 0 || s.bc8 != 58 || s.ext != 0 || s.wsl != 0) return false;
        if (s.u1 != 57 || s.u2 != 62 || s.v1 != 1 || s.v2 != 6) return false;
        for (int j = 0; j < 4; j++) if (s.r[j] != H[j]) return false;
        for (int i = 0; i < job.npawns; i++) if (s.p[i] != 0) return false;
        return true;
    };

    vector<State> nodes; vector<int> parent_idx; vector<pair<int,int>> forward_move; vector<int> g_cost;
    unordered_map<State, int, StateHash> visited; visited.reserve(8192);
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
            return {true, int(cur.turn), seq};
        }
        expansions++;
        U occ, bk, wk, bp, wp, br, wr, bb, wb, bq, wq;
        int wk_sq, bk_sq;
        build_boards(cur, occ, wk_sq, bk_sq, bk, wk, bp, wp, br, wr, bb, wb, bq, wq);
        int mover = 1 - cur.turn;

        auto push_prev = [&](State nxt, int fm_from, int fm_to, bool is_double_push) {
            if (idx == 0 && is_double_push) {
                int dst_f = fm_to % 8;
                U enemy_pawns = (mover == 1) ? bp : wp;
                if (dst_f > 0 && (enemy_pawns & bit(fm_to - 1))) return;
                if (dst_f < 7 && (enemy_pawns & bit(fm_to + 1))) return;
            }
            U nocc, nbk, nwk, nbp, nwp, nbr, nwr, nbb, nwb, nbq, nwq;
            int nwk_sq, nbk_sq;
            build_boards(nxt, nocc, nwk_sq, nbk_sq, nbk, nwk, nbp, nwp, nbr, nwr, nbb, nwb, nbq, nwq);
            if (any_king_in_check(nocc, nwk_sq, nbk_sq, nbk, nwk, nbp, nwp, nbr, nwr, nbb, nwb, nbq, nwq)) return;
            nxt.turn = mover;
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

        // 1. Reverse cap pawn (y_dst -> y -> x -> x_home)
        // Guard against dead-ending Bc8 (BxP), Ra8 (RxP), or ext (Qd8/Ke8/Bf8)!
        bool allow_c1 = true;
        if (job.is_bxp && cur.bc8 != 58) allow_c1 = false;
        if (!job.is_bxp && cur.r[0] != 56 && cur.r[0] != 57) allow_c1 = false;
        if (job.ext_type != 0 && cur.ext != 0 && job.is_bxp) allow_c1 = false; // Qd8/Ke8 uses d7!
        if (mover == 0 && cur.cap == 3 && !(occ & bit(job.y))) {
            State nxt = cur; nxt.cap = 2; push_prev(nxt, job.y, job.y_dst, false);
        }
        if (allow_c1 && mover == 0 && cur.cap == 2 && !(occ & bit(job.x))) {
            State nxt = cur; nxt.cap = (job.x == job.x_home) ? 0 : 1;
            uint8_t a = cur.v1, b = job.y; if (a > b) swap(a, b);
            nxt.v1 = a; nxt.v2 = b;
            push_prev(nxt, job.x, job.y, false);
        }
        if (allow_c1 && mover == 0 && cur.cap == 1 && !(occ & bit(job.x_home))) {
            State nxt = cur; nxt.cap = 0; push_prev(nxt, job.x_home, job.x, false);
        }

        // 2. Reverse extra Black piece (ext_cur -> ext_home)
        if (job.ext_type != 0 && mover == 0 && cur.ext == 1) {
            if (!(occ & bit(job.ext_home)) && (job.ext_type == 6 || ray_clear(occ, job.ext_cur, job.ext_home))) {
                State nxt = cur; nxt.ext = 0; push_prev(nxt, job.ext_home, job.ext_cur, false);
            }
        }

        // 3. Reverse White waiter slider (wsl_home <-> wsl_step)
        if (job.wsl_type != 0 && mover == 1) {
            int from = (cur.wsl == 0) ? job.wsl_step : job.wsl_home;
            int to   = (cur.wsl == 0) ? job.wsl_home : job.wsl_step;
            if (!(occ & bit(from))) {
                State nxt = cur; nxt.wsl = 1 - cur.wsl; push_prev(nxt, from, to, false);
            }
        }

        // 4. Reverse Bc8 (full bishop diagonal rays in BxP!)
        if (job.is_bxp && mover == 0) {
            int br0 = cur.bc8 / 8, bf0 = cur.bc8 % 8;
            const int bdr[4] = {1,1,-1,-1}, bdf[4] = {1,-1,1,-1};
            for (int d = 0; d < 4; d++) {
                int r = br0 + bdr[d], f = bf0 + bdf[d];
                while (r >= 0 && r < 8 && f >= 0 && f < 8) {
                    int nsq = r * 8 + f;
                    if (occ & bit(nsq)) break;
                    State nxt = cur; nxt.bc8 = nsq; push_prev(nxt, nsq, cur.bc8, false);
                    r += bdr[d]; f += bdf[d];
                }
            }
        }

        // 5. Reverse other pawns
        for (int i = 0; i < job.npawns; i++) {
            if (job.pawns[i].color != mover || cur.p[i] == 0) continue;
            const auto& pt = job.pawns[i];
            if (job.wsl_type != 0 && cur.wsl == 1 && pt.home == job.wsl_step) continue;
            if (pt.mid < 0) {
                if (!(occ & bit(pt.home))) { State nxt = cur; nxt.p[i] = 0; push_prev(nxt, pt.home, pt.dst, false); }
            } else if (cur.p[i] == 2) {
                if (!(occ & bit(pt.mid))) {
                    State nxt = cur; nxt.p[i] = 1; push_prev(nxt, pt.mid, pt.dst, false);
                    if (!(occ & bit(pt.home))) { State nxt2 = cur; nxt2.p[i] = 0; push_prev(nxt2, pt.home, pt.dst, true); }
                }
            } else {
                if (!(occ & bit(pt.home))) { State nxt = cur; nxt.p[i] = 0; push_prev(nxt, pt.home, pt.mid, false); }
            }
        }

        // 6. Reverse unreserved rooks (full rook rays for Ra8 in RxP!)
        for (int j = 0; j < 4; j++) {
            int rcol = (j < 2) ? 0 : 1;
            if (rcol != mover || (job.rmask & (1 << j))) continue;
            int cur_sq = cur.r[j];
            if (j == 0 && !job.is_bxp) {
                // Full rook rays for Ra8!
                int r0 = cur_sq / 8, f0 = cur_sq % 8;
                const int rdr[4] = {1,-1,0,0}, rdf[4] = {0,0,1,-1};
                for (int d = 0; d < 4; d++) {
                    int r = r0 + rdr[d], f = f0 + rdf[d];
                    while (r >= 0 && r < 8 && f >= 0 && f < 8) {
                        int nsq = r * 8 + f;
                        if (occ & bit(nsq)) break;
                        State nxt = cur; nxt.r[0] = nsq; push_prev(nxt, nsq, cur_sq, false);
                        r += rdr[d]; f += rdf[d];
                    }
                }
            } else {
                int h = H[j];
                if (cur_sq == h) {
                    for (int nsq : {h ^ 1, h ^ 8}) {
                        if (!(occ & bit(nsq))) { State nxt = cur; nxt.r[j] = nsq; push_prev(nxt, nsq, h, false); }
                    }
                } else {
                    if (!(occ & bit(h))) { State nxt = cur; nxt.r[j] = h; push_prev(nxt, h, cur_sq, false); }
                }
            }
        }

        // 7. Reverse knights
        if (mover == 0) {
            for (int which : {0, 1}) {
                int to = (which == 0) ? cur.u1 : cur.u2;
                int oth = (which == 0) ? cur.u2 : cur.u1;
                for (int from : kjump[to]) {
                    if (occ & bit(from)) continue;
                    State nxt = cur; uint8_t a = from, b = oth; if (a > b) swap(a, b);
                    nxt.u1 = a; nxt.u2 = b; push_prev(nxt, from, to, false);
                }
            }
        } else {
            int cnt = (cur.v2 < 64) ? 2 : 1;
            for (int which = 0; which < cnt; which++) {
                int to = (which == 0) ? cur.v1 : cur.v2;
                int oth = (which == 0) ? cur.v2 : cur.v1;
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
        Job job{};
        job.fen = line.substr(p1 + 3);
        stringstream ss(line.substr(0, p1));
        int turn, r0, r1, r2, r3, u1, u2, v1;
        ss >> job.id >> job.v_rem >> job.x_home >> job.x >> job.y >> job.y_dst >> job.rmask
           >> job.is_bxp >> job.bc8_init >> job.ext_type >> job.ext_home >> job.ext_cur
           >> job.wsl_type >> job.wsl_home >> job.wsl_step
           >> turn >> r0 >> r1 >> r2 >> r3 >> u1 >> u2 >> v1 >> job.npawns;
        job.start_target.cap = (job.y_dst != job.y) ? 3 : 2;
        job.start_target.turn = turn;
        job.start_target.bc8 = job.bc8_init;
        job.start_target.ext = (job.ext_type != 0) ? 1 : 0;
        job.start_target.wsl = 0;
        job.start_target.r[0]=r0; job.start_target.r[1]=r1; job.start_target.r[2]=r2; job.start_target.r[3]=r3;
        job.start_target.u1=u1; job.start_target.u2=u2; job.start_target.v1=v1; job.start_target.v2=64;
        for (int i = 0; i < 7; i++) job.start_target.p[i] = 0;
        for (int i = 0; i < job.npawns; i++) {
            ss >> job.pawns[i].color >> job.pawns[i].home >> job.pawns[i].mid >> job.pawns[i].dst;
            job.start_target.p[i] = (job.pawns[i].mid >= 0) ? 2 : 1;
        }
        jobs.push_back(job);
    }
    int N = (int)jobs.size();
    cerr << "Loaded " << N << " OxP-35 Depth-1/2 jobs...\n";

    struct Res { bool ok; int v_rem, iturn; vector<pair<int,int>> seq; };
    vector<Res> results(N);
    atomic<int> solved{0};
    double t0 = omp_get_wtime();

    #pragma omp parallel for schedule(dynamic, 8)
    for (int i = 0; i < N; i++) {
        bool done = false;
        for (auto [w, lim] : vector<pair<int,int>>{{3, 25000}, {2, 150000}}) {
            auto r = solve_job(jobs[i], w, lim);
            if (get<0>(r)) {
                results[i] = {true, jobs[i].v_rem, get<1>(r), std::move(get<2>(r))};
                done = true; break;
            }
        }
        if (done) solved++;
        else results[i] = {false, -1, -1, {}};
    }
    cerr << "Done in " << fixed << setprecision(2) << (omp_get_wtime() - t0)
         << "s: SOLVED=" << solved.load() << " / " << N << " (FAIL=" << (N - solved.load()) << ")\n";

    ofstream out(argv[2]);
    for (int i = 0; i < N; i++) {
        if (results[i].ok) {
            out << jobs[i].id << " | " << jobs[i].fen << " | " << results[i].v_rem << " " << results[i].iturn << " |";
            for (auto [f, t] : results[i].seq) out << " " << sq_name(f) << sq_name(t);
            out << "\n";
        }
    }
    if (solved.load() < N) {
        int shown = 0;
        for (int i = 0; i < N && shown < 20; i++) {
            if (!results[i].ok) {
                cerr << "  FAIL id=" << jobs[i].id << " v=" << jobs[i].v_rem << " bxp=" << jobs[i].is_bxp
                     << " ext=" << jobs[i].ext_type << " wsl=" << jobs[i].wsl_type << " " << jobs[i].fen << "\n";
                shown++;
            }
        }
    }
    return 0;
}
