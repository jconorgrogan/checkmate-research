// C++20/OpenMP 4-Knight Exact Reachability Prover for ALL 11 castling tags
// (Q01, Q02, Q10, Q11, Q12, Q20, Q21, Q22, B02, B12, B22):
//   Mode R (27 sweeps): I-preD NxR (knight takes any unreserved rook before D)
//   Mode P (44 sweeps): I-preD O×P (knight takes any advanced edge pawn a3, h3, a6, h6 before D)
//     (Note: stationary home pawns closed by A_{-P}; advanced f3/f6 checks reserved king and forces 3rd capture!)
//
// Seeds: Verified (Qd1/Bf1 + R) [3 other rights] and (Qd1/Bf1 + P) [all 4 rights] from verify_seeds.py,
// BOTH starters, BOTH turns!
// Uses exact slot-swapping bitset BFS (modeled directly on bothrooks/coverage.cpp & erasure/second.cpp)
// extended to support BOTH Q and B, ALL 11 castling tags, and permitted reserved f-steps!

#ifdef NDEBUG
#error Enable assertions
#endif
#include <bits/stdc++.h>
#include <omp.h>
using namespace std;

using B = uint64_t;
static inline B bit(int i) { return 1ULL << i; }
static inline int pop(B& z) { int i = __builtin_ctzll(z); z &= z - 1; return i; }

static const int K = 703;
static const int64_t V = (int64_t)K * K * 2; // 988,418 states per frame
static B pairmask[K], jump_sq[64];
static int pa[K], pb[K], pid[38][38];
static const int HOME[4] = {56, 63, 0, 7};
static const int MULT[4] = {1, 5, 25, 125};

static void init_global() {
    for (int i = 0; i < 64; i++)
        for (int j = 0; j < 64; j++)
            if (abs(i / 8 - j / 8) * abs(i % 8 - j % 8) == 2) jump_sq[i] |= bit(j);
    int z = 0;
    for (int i = 0; i < 38; i++) for (int j = 0; j < 38; j++) pid[i][j] = -1;
    for (int i = 0; i < 38; i++) for (int j = i + 1; j < 38; j++) {
        pid[i][j] = pid[j][i] = z;
        pairmask[z] = bit(i) | bit(j);
        pa[z] = i; pb[z] = j;
        z++;
    }
    assert(z == K);
}

struct Job {
    char mode;   // 'R' (rook 0..3) or 'P' (edge pawn dest 16=a3, 23=h3, 40=a6, 47=h6)
    char kind;   // 'Q' or 'B'
    int tu, tl;  // 0, 1, 2
    int param;   // rook index 0..3 for 'R', or pawn dest square 16/23/40/47 for 'P'
};

struct Config {
    int slot[38];
    int n[2], next[2][10], mask;
    B adj[38], ok[2], block[2][10], land;
    int kd1_partner; // frame index for e1<->d1 switch, or -1
};

struct JobResult {
    Job job;
    int frames = 0;
    long long reached = 0, candidates = 0, bad = 0;
    vector<string> miss_samples;
};

static JobResult run_job(const Job& jb) {
    JobResult res;
    res.job = jb;

    bool is_q = (jb.kind == 'Q');
    bool allow_kd1 = is_q && (jb.tl == 0);
    bool allow_fu = (jb.tu != 0);
    bool allow_fl = (jb.tl != 0);

    // Raw code encoding: r = w0 + 5*w1 + 25*w2 + 125*w3 + 625*fu + 1250*fl + 2500*kd1 (0..4999)
    int indexof[5000], raw[5000];
    fill(indexof, indexof + 5000, -1);
    int M = 0;

    int pawn_wing = -1;
    int pawn_src = -1;
    if (jb.mode == 'P') {
        pawn_src = (jb.param < 32 ? 8 : 48) + jb.param % 8;
        for (int j = 0; j < 4; j++) if ((HOME[j] ^ 8) == pawn_src) pawn_wing = j;
        assert(pawn_wing >= 0);
    }

    for (int kd1 = 0; kd1 < (allow_kd1 ? 2 : 1); kd1++)
    for (int fl = 0; fl < (allow_fl ? 2 : 1); fl++)
    for (int fu = 0; fu < (allow_fu ? 2 : 1); fu++)
    for (int r0 = 0; r0 < 625; r0++) {
        int d[4] = {r0 % 5, (r0 / 5) % 5, (r0 / 25) % 5, (r0 / 125) % 5};
        // Check reservations
        if (jb.tu == 1 && d[0] != 0 && d[0] != 2) continue;
        if (jb.tu == 2 && d[1] != 0 && d[1] != 2) continue;
        if (jb.tl == 1 && d[2] != 0 && d[2] != 2) continue;
        if (jb.tl == 2 && d[3] != 0 && d[3] != 2) continue;
        if (jb.mode == 'R') {
            // Victim rook wing only tracks pawn home vs stepped (digits 0 and 2)
            if (d[jb.param] != 0 && d[jb.param] != 2) continue;
        } else {
            // Deleted advanced edge pawn: its wing must have d[pawn_wing] >= 2 (pawn left h^8!)
            if (d[pawn_wing] < 2) continue;
        }
        int r = r0 + 625 * fu + 1250 * fl + 2500 * kd1;
        indexof[r] = M;
        raw[M++] = r;
    }
    res.frames = M;

    vector<Config> w(M);
    for (int m = 0; m < M; m++) {
        Config& o = w[m];
        memset(&o, 0, sizeof(o));
        o.kd1_partner = -1;
        int r = raw[m];
        int r0 = r % 625;
        int fu = (r / 625) & 1;
        int fl = (r / 1250) & 1;
        int kd1 = r / 2500;
        int d[4] = {r0 % 5, (r0 / 5) % 5, (r0 / 25) % 5, (r0 / 125) % 5};

        auto edge = [&](int t, int rr, int x) {
            int di = indexof[rr];
            assert(di >= 0);
            int k = o.n[t]++;
            assert(k < 10);
            o.next[t][k] = di;
            o.block[t][k] = bit(x);
        };

        // Base 32 central squares: slots 0..31 = squares 16..47
        for (int i = 0; i < 32; i++) o.slot[i] = i + 16;
        // Slot 36: vacated d1 (3) / e1 (4 if kd1) for Q, or vacated f1 (5) for B!
        o.slot[36] = is_q ? (3 + kd1) : 5;
        // Slot 37: vacated victim rook corner (mode R) or vacated victim pawn home square (mode P)!
        o.slot[37] = (jb.mode == 'R') ? HOME[jb.param] : pawn_src;

        if (jb.mode == 'P') o.land = bit(jb.param - 16);

        // Process 4 wings
        for (int j = 0; j < 4; j++) {
            int h = HOME[j], x = h ^ 16, v = d[j], k = MULT[j], side = j / 2;
            int f_slot = x - 16; // slot of h^16 in 0..31
            o.slot[32 + j] = h ^ 1;
            if (jb.mode == 'P' && j == pawn_wing) {
                // Edge pawn on this wing is DELETED! Slot 37 holds h^8 (its home square), slot (jb.param-16) stays h^16!
                f_slot = 37;
            } else {
                if (v >= 2) { o.slot[f_slot] = h ^ 8; o.mask |= 1 << j; }
                else edge(side, r + 2 * k, f_slot);
            }
            if (jb.mode == 'R' && j == jb.param) {
                o.land = bit(37) | bit(32 + j);
                if (v >= 2) o.land |= bit(f_slot);
                continue;
            }
            // Rook moves (ONLY if wing is NOT reserved!)
            bool reserved = (side == 0 && jb.tu == j + 1) || (side == 1 && jb.tl == (j - 2) + 1);
            if (!reserved) {
                if (v == 0 || v == 2) edge(side, r + k, 32 + j);
                if (v == 1 || v == 3) { o.slot[32 + j] = h; edge(side, r - k, 32 + j); }
                if (v == 2) edge(side, r + 2 * k, f_slot);
                if (v == 4) { o.slot[f_slot] = h; edge(side, r - 2 * k, f_slot); }
            }
        }
        // Process f-pawns (f7=53 -> f6=45 slot 29; f2=13 -> f3=21 slot 5)
        if (fu) { o.slot[45 - 16] = 53; o.mask |= 1 << 4; }
        else if (allow_fu) edge(0, r + 625, 45 - 16);
        if (fl) { o.slot[21 - 16] = 13; o.mask |= 1 << 5; }
        else if (allow_fl) edge(1, r + 1250, 21 - 16);

        if (allow_kd1) {
            o.kd1_partner = indexof[kd1 ? r - 2500 : r + 2500];
            assert(o.kd1_partner >= 0);
        }

        // Verify 38 distinct slots and build adj/ok masks!
        B distinct = 0;
        int lking = is_q ? (4 - kd1) : 4;
        for (int i = 0; i < 38; i++) {
            distinct |= bit(o.slot[i]);
            for (int j = 0; j < 38; j++) if (jump_sq[o.slot[i]] & bit(o.slot[j])) o.adj[i] |= bit(j);
            // ok[0] = safe for Upper (Black) knights (doesn't check lking)
            // ok[1] = safe for Lower (White) knights (doesn't check e8=60)
            if (!(jump_sq[lking] & bit(o.slot[i]))) o.ok[0] |= bit(i);
            if (!(jump_sq[60] & bit(o.slot[i]))) o.ok[1] |= bit(i);
        }
        assert(__builtin_popcountll(distinct) == 38);
    }

    // Bit-packed visited array
    vector<uint64_t> seen(((int64_t)M * V + 63) / 64, 0);
    auto mark = [&](int64_t p) -> bool {
        uint64_t& x = seen[p >> 6];
        uint64_t msk = 1ULL << (p & 63);
        if (x & msk) return false;
        x |= msk;
        return true;
    };
    auto has = [&](int64_t p) -> bool { return (seen[p >> 6] >> (p & 63)) & 1; };
    auto pos = [&](int m, int t, int u, int v) -> int64_t { return (int64_t)m * V + (int64_t)t * K * K + (int64_t)u * K + v; };

    // Seed frame: all unremoved pawns home, all surviving rooks at corners, Ke1, Ke8!
    // In mode 'R', raw=0 (index 0). In mode 'P', raw = 2 * MULT[pawn_wing] (index 0 since d[pawn_wing] >= 2!).
    int seed_raw = (jb.mode == 'R') ? 0 : (2 * MULT[pawn_wing]);
    int seed_m = indexof[seed_raw];
    assert(seed_m == 0);
    // In seed_m, slots 32,33 are b8,g8 and slots 34,35 are b1,g1!
    assert(w[0].slot[32] == 57 && w[0].slot[33] == 62 && w[0].slot[34] == 1 && w[0].slot[35] == 6);
    mark(pos(0, 0, pid[32][33], pid[34][35]));
    mark(pos(0, 1, pid[32][33], pid[34][35]));

    long long total_reached = 0;
    for (int mask = 0; mask < 64; mask++) {
        deque<int64_t> q;
        for (int m = 0; m < M; m++) if (w[m].mask == mask) {
            int64_t base = (int64_t)m * V;
            // Scan words quickly!
            int64_t end = base + V;
            for (int64_t p = base; p < end; ) {
                if ((p & 63) == 0 && p + 64 <= end && seen[p >> 6] == 0) { p += 64; continue; }
                if (has(p)) q.push_back(p);
                p++;
            }
        }
        while (!q.empty()) {
            int64_t p = q.front(); q.pop_front();
            total_reached++;
            int m = (int)(p / V);
            int64_t rem = p - (int64_t)m * V;
            int t = (int)(rem / (K * K));
            int rem2 = (int)(rem - (int64_t)t * K * K);
            int u = rem2 / K, v = rem2 % K;
            int y = t ? v : u;
            const Config& o = w[m];
            B occ = pairmask[u] | pairmask[v];
            for (int x : {pa[y], pb[y]}) {
                B dest = o.adj[x] & o.ok[t] & ~occ;
                int other = x ^ pa[y] ^ pb[y];
                while (dest) {
                    int j = pid[other][pop(dest)];
                    int64_t np = t ? pos(m, 0, u, j) : pos(m, 1, j, v);
                    if (mark(np)) q.push_back(np);
                }
            }
            if (t && o.kd1_partner >= 0 && !(occ & bit(36))) {
                int mm = o.kd1_partner;
                if (!(pairmask[u] & ~w[mm].ok[0])) {
                    int64_t np = pos(mm, 0, u, v);
                    if (mark(np)) q.push_back(np);
                }
            }
            for (int j = 0; j < o.n[t]; j++) if (!(occ & o.block[t][j])) {
                int mm = o.next[t][j];
                int64_t np = pos(mm, 1 - t, u, v);
                if (mark(np)) {
                    if (w[mm].mask == mask) q.push_back(np);
                    else assert(w[mm].mask > mask);
                }
            }
        }
    }
    res.reached = total_reached;

    // Scan ALL valid post-capture targets!
    int attacker = (jb.mode == 'R') ? (1 - jb.param / 2) : (jb.param < 32 ? 0 : 1);
    int target_turn = 1 - attacker; // side that LOST the rook/pawn moves next!
    long long cands = 0, bad = 0;
    for (int m = 0; m < M; m++) {
        const Config& o = w[m];
        for (int u = 0; u < K; u++) if (!(pairmask[u] & ~o.ok[0]))
        for (int v = 0; v < K; v++) if (!(pairmask[v] & (pairmask[u] | ~o.ok[1]))) {
            B land_k = (attacker ? pairmask[v] : pairmask[u]) & o.land;
            if (!land_k) continue;
            B occupied = pairmask[u] | pairmask[v];
            // Origin check: capturing knight must have an empty non-checking origin!
            bool has_orig = false;
            B tmp = land_k;
            while (tmp) {
                int x = pop(tmp);
                if (o.adj[x] & o.ok[attacker] & ~occupied) { has_orig = true; break; }
            }
            if (!has_orig) continue;
            cands++;
            if (!has(pos(m, target_turn, u, v))) {
                bad++;
                if (res.miss_samples.size() < 5) {
                    B bu = bit(o.slot[pa[u]]) | bit(o.slot[pb[u]]);
                    B bv = bit(o.slot[pa[v]]) | bit(o.slot[pb[v]]);
                    res.miss_samples.push_back(to_string(raw[m]) + " " + to_string(bu) + " " + to_string(bv));
                }
            }
        }
    }
    res.candidates = cands;
    res.bad = bad;
    return res;
}

int main(int argc, char** argv) {
    init_global();
    double t0 = omp_get_wtime();

    struct Tag { char kind; int tu, tl; };
    vector<Tag> tags = {
        {'Q',0,1}, {'Q',0,2}, {'Q',1,0}, {'Q',1,1}, {'Q',1,2}, {'Q',2,0}, {'Q',2,1}, {'Q',2,2},
        {'B',0,2}, {'B',1,2}, {'B',2,2}
    };

    string which = (argc > 1) ? string(argv[1]) : string("ALL");
    vector<Job> jobs;
    if (which == "R" || which == "ALL") {
        for (auto t : tags) {
            for (int r = 0; r < 4; r++) {
                // Skip reserved rooks!
                if (r == 0 && t.tu == 1) continue;
                if (r == 1 && t.tu == 2) continue;
                if (r == 2 && t.tl == 1) continue;
                if (r == 3 && t.tl == 2) continue;
                jobs.push_back({'R', t.kind, t.tu, t.tl, r});
            }
        }
    }
    if (which == "P" || which == "ALL") {
        for (auto t : tags) {
            for (int d : {16, 23, 40, 47}) {
                jobs.push_back({'P', t.kind, t.tu, t.tl, d});
            }
        }
    }

    cout << "Launching " << jobs.size() << " 4-knight sweeps on " << omp_get_max_threads() << " threads...\n" << flush;
    vector<JobResult> results(jobs.size());
    // Run up to 6 sweeps in parallel (each sweep ~60MB RAM -> <400MB RAM total, super cache-friendly!)
    #pragma omp parallel for schedule(dynamic) num_threads(7)
    for (int i = 0; i < (int)jobs.size(); i++) {
        results[i] = run_job(jobs[i]);
        #pragma omp critical
        {
            const auto& r = results[i];
            if (r.bad > 0 || i % 10 == 0) {
                cout << "  [" << (i+1) << "/" << jobs.size() << "] mode=" << r.job.mode
                     << " " << r.job.kind << r.job.tu << r.job.tl << " param=" << r.job.param
                     << " frames=" << r.frames << " cands=" << r.candidates << " BAD=" << r.bad << "\n" << flush;
            }
        }
    }

    long long r_cands = 0, r_bad = 0, p_cands = 0, p_bad = 0;
    int r_cnt = 0, p_cnt = 0;
    for (const auto& r : results) {
        if (r.job.mode == 'R') { r_cnt++; r_cands += r.candidates; r_bad += r.bad; }
        else { p_cnt++; p_cands += r.candidates; p_bad += r.bad; }
    }
    cout << "========================================================================\n";
    cout << "DONE in " << fixed << setprecision(2) << (omp_get_wtime() - t0) << "s\n";
    cout << "  Mode R (I-preD NxR): " << r_cnt << " sweeps, candidates=" << r_cands << ", BAD=" << r_bad << "\n";
    cout << "  Mode P (I-preD O×P): " << p_cnt << " sweeps, candidates=" << p_cands << ", BAD=" << p_bad << "\n";
    cout << "========================================================================\n";
    for (const auto& r : results) {
        if (r.bad > 0) {
            cout << "  BAD DETAIL: mode=" << r.job.mode << " " << r.job.kind << r.job.tu << r.job.tl
                 << " param=" << r.job.param << " BAD=" << r.bad;
            if (!r.miss_samples.empty()) cout << " sample=(" << r.miss_samples[0] << ")";
            cout << "\n";
        }
    }
    return 0;
}
