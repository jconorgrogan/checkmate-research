// SA-49 Stage-2 Escalating Residual Constructive Prover (compact binary .bin OR .tsv input)
// Reads compact 64-bit packed residuals per inventory from <in_unres_dir> (or a single .tsv),
// proves them with multi-mode quiet routing + 1..4 ply terminal search + full audit49 assertions,
// writing remaining compact .bin (and .tsv FENs when <= 50,000 total) + verified witnesses!
#include "audit49.h"
#include <omp.h>

struct Aim { U moves[3]; int dist; };
static Aim prep[13][64][64];

static void aimsetup() {
    const auto &tb = T();
    for (int h = 1; h <= 12; h++) {
        for (int d = 0; d < 64; d++) {
            auto p0 = prep[h][d];
            int ds[64];
            fill(ds, ds + 64, 99);
            ds[d] = 0;
            U m = bit(d);
            for (int z = 1; z < 10; z++) {
                U a = m;
                while (a) { int v = pop(a); m |= tb.att[h][v]; }
                for (int i = 0; i < 64; i++) if (m & bit(i)) ds[i] = min(ds[i], z);
            }
            for (int i = 0; i < 64; i++) {
                p0[i].moves[0] = p0[i].moves[1] = p0[i].moves[2] = 0;
                if (typ(h) == P) {
                    int diff = (i - d) * (h == P ? 1 : -1);
                    p0[i].dist = (diff < 0 || diff % 8) ? 99 : (diff / 8);
                    if (diff > 0 && diff % 8 == 0 && (bit(i) & PAWN_MASK)) {
                        p0[i].moves[0] = bit(i + (h == P ? -8 : 8));
                    }
                } else {
                    p0[i].dist = ds[i];
                    U z = tb.att[h][i];
                    while (z) { int v = pop(z); p0[i].moves[ds[v] - ds[i] + 1] |= bit(v); }
                }
            }
        }
    }
}

struct Goal {
    uint32_t id;
    int clock0;
    Position f;
    Aim *a[10];
    bool frozen[10];
    string raw_line;
};

static unordered_map<uint64_t, vector<Goal>> book;
static uint32_t next_goal_id = 0;

static void load_prefixes(const string &file) {
    ifstream in(file);
    assert(in && "Cannot open prefix file");
    string ln;
    int loaded = 0;
    while (getline(in, ln)) {
        if (ln.empty()) continue;
        int clk = 0;
        auto f = read_prefix_game(ln, clk);
        assert(clk <= 50);
        if (f.n0 > 9) continue;
        uint64_t key = sig49(f);
        auto &v = book[key];
        if (v.size() >= 8) continue;
        Goal g;
        g.id = ++next_goal_id;
        g.clock0 = clk;
        g.f = f;
        g.raw_line = ln;
        for (int j = 0; j < f.n0; j++) {
            g.a[j] = prep[f.h[j]][f.s[j]];
            g.frozen[j] = f.locked(j);
        }
        v.push_back(std::move(g));
        loaded++;
    }
    cout << "Loaded " << loaded << " verified prefixes from " << file
         << " (unique sigs: " << book.size() << ")\n" << flush;
}

inline uint64_t encode_state(const Position &g) {
    uint64_t z = g.t;
    for (int i = 0; i < g.n0; i++) z = (z << 6) | uint64_t(g.s[i]);
    return z;
}

struct CacheSlot { uint64_t co; uint32_t gid; uint8_t len; };
constexpr size_t CACHE_BITS = 19;
constexpr size_t CACHE_SIZE = 1ULL << CACHE_BITS;

struct DeepSolver {
    vector<CacheSlot> cache;
    uint64_t stack0[100]{};
    int fuel = 0;
    uint64_t edges = 0;
    int max_clock = 0;
    bool record_path = false;
    const Goal *matched_goal = nullptr;
    vector<string> suffix_moves;

    DeepSolver() : cache(CACHE_SIZE, CacheSlot{0, 0, 0}) {}

    inline size_t addr(uint32_t gid, uint64_t co) const {
        uint64_t h = (co ^ (uint64_t(gid) * 0xbf58476d1ce4e5b9ULL)) * 0x9e3779b97f4a7c15ULL;
        return size_t(h >> (64 - CACHE_BITS));
    }

    int rec(Position &f, const Goal &g, uint64_t co, U occ, int d, int score, int max_total_len, int ord_mode) {
        const auto &tb = T();
        if (score == 0 && f.t == g.f.t) {
            assert(encode_state(f) == encode_state(g.f));
            if (record_path) { matched_goal = &g; suffix_moves.clear(); }
            return 0;
        }
        size_t i0 = addr(g.id, co);
        if (!record_path && cache[i0].gid == g.id && cache[i0].co == co && d + cache[i0].len <= max_total_len) {
            return cache[i0].len;
        }
        if (d >= 72 || d + score > max_total_len || fuel <= 0) return -1;
        for (int j = d - 4; j >= 0; j -= 2) if (stack0[j] == co) return -1;
        stack0[d] = co;
        --fuel;
        int t = f.t, mover = 1 - t;
        bool fwd = (ord_mode & 1) != 0;
        bool rev_bits = (ord_mode & 2) != 0;
        bool delay_pawns = (ord_mode & 4) != 0;
        for (int ppass = 0; ppass <= (delay_pawns ? 1 : 0); ppass++) {
            for (int kind = 0; kind < 3; kind++) {
                if (delay_pawns && ppass == 0 && kind == 2) continue;
                bool f_ord = fwd ^ (kind == 2);
                for (int x = 0; x < f.n0; x++) {
                    int j = f_ord ? x : (f.n0 - 1 - x);
                    if (col(f.h[j]) != mover || g.frozen[j]) continue;
                    if (delay_pawns) {
                        if (ppass == 0 && typ(f.h[j]) == P) continue;
                        if (ppass == 1 && kind < 2 && typ(f.h[j]) != P) continue;
                    }
                    int a = f.s[j];
                    U poss = g.a[j][a].moves[kind] & ~occ;
                    while (poss) {
                        int b0 = rev_bits ? (63 - __builtin_clzll(poss)) : __builtin_ctzll(poss);
                        poss &= ~bit(b0);
                        if (tb.lineTo[a][b0] & occ) continue;
                        U occ2 = occ ^ bit(a) ^ bit(b0);
                        f.s[j] = b0;
                        bool good = true;
                        for (int l = 0; l < f.n0; l++) {
                            if (col(f.h[l]) == mover && hits(f.h[l], f.s[l], f.s[t], occ2)) { good = false; break; }
                        }
                        if (good) {
                            f.t = mover;
                            uint64_t code = co ^ (uint64_t(a ^ b0) << ((f.n0 - j - 1) * 6)) ^ (1ULL << (6 * f.n0));
                            int r0 = rec(f, g, code, occ2, d + 1, score + kind - 1, max_total_len, ord_mode);
                            f.s[j] = a; f.t = t;
                            if (r0 >= 0) {
                                audit49::ordinary(f, j, b0, edges);
                                assert(co == encode_state(f));
                                if (record_path) suffix_moves.push_back(sq_str(b0) + sq_str(a));
                                else cache[i0] = CacheSlot{co, g.id, uint8_t(r0 + 1)};
                                return r0 + 1;
                            }
                            if (fuel <= 0) return -1;
                        }
                        f.s[j] = a;
                    }
                }
            }
        }
        return -1;
    }

    void align_identical(Position &f, const Goal &g) const {
        for (int i = 2; i < f.n0; i++) {
            int j = i + 1;
            while (j < f.n0 && token49(f, j) == token49(f, i)) j++;
            if (j - i >= 2) {
                if (typ(f.h[i]) == P) {
                    int cnt = j - i;
                    int fs[8], gs[8], gidx[8];
                    for (int k = 0; k < cnt; k++) { fs[k] = f.s[i + k]; gs[k] = g.f.s[i + k]; gidx[k] = k; }
                    sort(fs, fs + cnt);
                    sort(gidx, gidx + cnt, [&](int a, int b) { return gs[a] < gs[b]; });
                    for (int k = 0; k < cnt; k++) f.s[i + gidx[k]] = fs[k];
                } else if (j - i == 2) {
                    int d_keep = g.a[i][f.s[i]].dist + g.a[i + 1][f.s[i + 1]].dist;
                    int d_swap = g.a[i][f.s[i + 1]].dist + g.a[i + 1][f.s[i]].dist;
                    if (d_swap < d_keep) swap(f.s[i], f.s[i + 1]);
                } else if (j - i == 3) {
                    int best_p[3] = {0, 1, 2}, p[3] = {0, 1, 2}, best_d = 9999;
                    int orig[3] = {f.s[i], f.s[i + 1], f.s[i + 2]};
                    do {
                        int dd = g.a[i][orig[p[0]]].dist + g.a[i + 1][orig[p[1]]].dist + g.a[i + 2][orig[p[2]]].dist;
                        if (dd < best_d) { best_d = dd; copy(p, p + 3, best_p); }
                    } while (next_permutation(p, p + 3));
                    for (int k = 0; k < 3; k++) f.s[i + k] = orig[best_p[k]];
                } else if (j - i == 4) {
                    int best_p[4] = {0, 1, 2, 3}, p[4] = {0, 1, 2, 3}, best_d = 9999;
                    int orig[4] = {f.s[i], f.s[i + 1], f.s[i + 2], f.s[i + 3]};
                    do {
                        int dd = g.a[i][orig[p[0]]].dist + g.a[i + 1][orig[p[1]]].dist
                               + g.a[i + 2][orig[p[2]]].dist + g.a[i + 3][orig[p[3]]].dist;
                        if (dd < best_d) { best_d = dd; copy(p, p + 4, best_p); }
                    } while (next_permutation(p, p + 4));
                    for (int k = 0; k < 4; k++) f.s[i + k] = orig[best_p[k]];
                }
            }
            i = j - 1;
        }
    }

    bool route(Position f, int limit, int max_goals, int term_plies, int max_modes = 4) {
        if (f.ep != -1 || f.n0 > 9) return false;
        uint64_t id = sig49(f);
        auto it = book.find(id);
        if (it == book.end()) return false;
        int tried = 0;
        for (const auto &g : it->second) {
            if (tried++ >= max_goals) break;
            assert(f.n0 == g.f.n0 && f.rights == g.f.rights && equal(f.h, f.h + f.n0, g.f.h));
            align_identical(f, g);
            int score = 0; bool inf = false;
            for (int i = 0; i < f.n0; i++) {
                int dd = g.a[i][f.s[i]].dist;
                if (dd >= 90) { inf = true; break; }
                score += dd;
            }
            if (inf) continue;
            int max_ord = min(92, 148 - g.clock0 - term_plies);
            if (score > max_ord) continue;
            for (int om = 0; om < max_modes; om++) {
                fuel = limit;
                int r0 = rec(f, g, encode_state(f), f.occ(), 0, score, max_ord, om);
                if (r0 >= 0) {
                    max_clock = max(max_clock, g.clock0 + r0 + term_plies);
                    return true;
                }
            }
        }
        return false;
    }

    string link_uci(const Position &u, const Position &v) const {
        int j = 0;
        while (j < v.n0 && u.s[j] == v.s[j]) j++;
        assert(j < v.n0);
        string mv = sq_str(u.s[j]) + sq_str(v.s[j]);
        if (u.h[j] != v.h[j]) mv += char(tolower(TYPES[v.h[j]]));
        return mv;
    }

    bool solve_term(const Position &f, int d, bool is_root, int rfuel, int mgoals, int &budget, int tused, int max_n0, bool any_cap) {
        if (budget <= 0 || !f.static_ok(true)) return false;
        if (d == 0) {
            if (f.ep != -1) return false;
            Position h = f;
            if (book.find(sig49(h)) == book.end()) return false;
            --budget;
            return route(f, rfuel, mgoals, tused, any_cap ? 8 : 4);
        }
        int p_start = is_root ? 0 : 1;
        for (int step = 0; step < 2; step++) {
            int pass = p_start ^ step;
            bool ok = f.reverse([&](const Position &g) -> bool {
                if (budget <= 0 || g.n0 > max_n0) return false;
                bool cap = (g.n0 > f.n0);
                if (cap && !any_cap && g.ep < 0 && typ(g.h[f.n0]) != N && typ(g.h[f.n0]) != R) return false;
                bool primary = cap || g.rights != f.rights || f.ep >= 0;
                if (!primary) for (int j = 2; j < f.n0; j++) if (g.h[j] != f.h[j]) { primary = true; break; }
                if (primary != (pass == 0)) return false;
                if (!solve_term(g, d - 1, false, rfuel, mgoals, budget, tused + 1, max_n0, any_cap)) return false;
                audit49::link(g, f, edges);
                if (record_path) suffix_moves.push_back(link_uci(g, f));
                return true;
            }, is_root);
            if (ok) return true;
            if (budget <= 0) return false;
        }
        return false;
    }

    bool prove_s2fast(const Position &f) {
        if (route(f, 32, 2, 0, 2)) return true;
        return false;
    }

    bool prove_s2a(const Position &f) {
        if (route(f, 100, 4, 0, 8)) return true;
        int b1 = 10;
        if (solve_term(f, 1, true, 80, 3, b1, 0, 8, false)) return true;
        return false;
    }

    bool prove_fast(const Position &f) {
        if (route(f, 140, 6, 0, 8)) return true;
        int b1 = 18;
        if (solve_term(f, 1, true, 100, 4, b1, 0, 8, false)) return true;
        int b2 = 28;
        if (solve_term(f, 2, true, 100, 3, b2, 0, 8, false)) return true;
        int b3 = 48;
        if (solve_term(f, 3, true, 100, 3, b3, 0, 8, false)) return true;
        return false;
    }

    uint64_t pos_hash(const Position &g) const {
        uint64_t h = (uint64_t(g.n0) << 56) ^ (uint64_t(g.t) << 52) ^ (uint64_t(g.rights) << 48) ^ (uint64_t(g.ep + 1) << 40);
        for (int i = 0; i < g.n0; i++) {
            uint64_t x = uint64_t(g.h[i]) * 67ULL + uint64_t(g.s[i]) + 1ULL;
            h ^= (x * 0x9e3779b97f4a7c15ULL) ^ (h << 7) ^ (h >> 3);
        }
        return h;
    }

    bool solve_term_ultra(const Position &f, int d, bool is_root, int rfuel, int mgoals, int &budget, int tused, int max_n0, unordered_set<uint64_t> &vis) {
        if (budget <= 0 || !f.static_ok(true)) return false;
        if (d == 0) {
            if (f.ep != -1) return false;
            Position h = f;
            if (book.find(sig49(h)) == book.end()) return false;
            --budget;
            return route(f, rfuel, mgoals, tused, 8);
        }
        uint64_t key = pos_hash(f) ^ (uint64_t(d) * 0xbf58476d1ce4e5b9ULL);
        if (!is_root && !vis.insert(key).second) return false;

        struct Cand { int prio; Position g; };
        vector<Cand> cands;
        cands.reserve(64);
        int bk_sq = f.s[1];
        int bkf = bk_sq & 7, bkr = bk_sq >> 3;
        f.reverse([&](const Position &g) -> bool {
            if (g.n0 > max_n0) return false;
            bool cap = (g.n0 > f.n0);
            bool promo = false;
            for (int j = 2; j < f.n0; j++) if (g.h[j] != f.h[j]) { promo = true; break; }
            bool primary = cap || promo || g.rights != f.rights || f.ep >= 0;
            int pr = 50;
            if (is_root) {
                pr = primary ? (promo ? 0 : 1) : 2;
            } else {
                bool bk_moved = (g.s[1] != f.s[1]);
                if (!primary) {
                    if (bk_moved) pr = 0;
                    else {
                        // check if moved piece is near bk or is a pawn
                        int dist = 8; bool is_p = false;
                        for (int j = 0; j < f.n0; j++) if (g.s[j] != f.s[j]) {
                            int df = abs((f.s[j] & 7) - bkf), dr = abs((f.s[j] >> 3) - bkr);
                            dist = min(dist, max(df, dr));
                            if (typ(g.h[j]) == P) is_p = true;
                        }
                        if (dist <= 2 || is_p) pr = 1;
                        else pr = 2;
                    }
                } else {
                    pr = bk_moved ? 3 : (promo ? 4 : 5);
                }
            }
            cands.push_back({pr, g});
            return false; // collect all
        }, is_root);
        stable_sort(cands.begin(), cands.end(), [](const Cand &a, const Cand &b) { return a.prio < b.prio; });

        for (const auto &c : cands) {
            if (budget <= 0) return false;
            if (solve_term_ultra(c.g, d - 1, false, rfuel, mgoals, budget, tused + 1, max_n0, vis)) {
                audit49::link(c.g, f, edges);
                if (record_path) suffix_moves.push_back(link_uci(c.g, f));
                return true;
            }
        }
        return false;
    }

    bool prove_ultra(const Position &f) {
        if (route(f, 300, 10, 0, 8)) return true;
        // Pass 1: 7-piece max up to depth 5 (solves pinned rank-8 corner rooks cleanly!)
        for (int d = 1; d <= 5; d++) {
            unordered_set<uint64_t> vis; vis.reserve(512);
            int b = (d <= 2 ? 60 : (d <= 4 ? 300 : 500));
            if (solve_term_ultra(f, d, true, 220, 8, b, 0, 7, vis)) return true;
        }
        // Pass 2: 8-piece max up to depth 4 (double-cap, P+nn, sac+cap, b2xa1=n!)
        for (int d = 1; d <= 4; d++) {
            unordered_set<uint64_t> vis; vis.reserve(1024);
            int b = (d <= 2 ? 120 : (d == 3 ? 350 : 600));
            if (solve_term_ultra(f, d, true, 260, 8, b, 0, 8, vis)) return true;
        }
        // Pass 3: 9-piece max up to depth 4 + 8-piece depth 5
        for (int d = 1; d <= 4; d++) {
            unordered_set<uint64_t> vis; vis.reserve(1024);
            int b = (d <= 2 ? 120 : 400);
            if (solve_term_ultra(f, d, true, 300, 8, b, 0, 9, vis)) return true;
        }
        {
            unordered_set<uint64_t> vis; vis.reserve(2048);
            int b = 600;
            if (solve_term_ultra(f, 5, true, 260, 8, b, 0, 8, vis)) return true;
        }
        return false;
    }

    bool prove_deep(const Position &f) {
        if (route(f, 250, 8, 0, 8)) return true;
        // Pass 1: 7-piece max (at most 1 capture!) up to depth 4 -> skips 8/9-piece branch explosion!
        for (int d = 1; d <= 4; d++) {
            int b = (d <= 2 ? 40 : 120);
            if (solve_term(f, d, true, 160, 6, b, 0, 7, true)) return true;
        }
        // Pass 2: 8-piece max up to depth 3 (sac+cap, sac+promo, b2xa1=n!)
        for (int d = 1; d <= 3; d++) {
            int b = (d <= 2 ? 80 : 180);
            if (solve_term(f, d, true, 200, 6, b, 0, 8, true)) return true;
        }
        // Pass 3: full 9-piece max up to depth 4
        for (int d = 1; d <= 4; d++) {
            int b = (d <= 2 ? 120 : 280);
            if (solve_term(f, d, true, 300, 8, b, 0, 9, true)) return true;
        }
        return false;
    }
};

int main(int argc, char **argv) {
    if (argc < 6) {
        cerr << "Usage: finish49 <prefixes_comma> <in_bin_dir> <out_bin_dir> <out_tsv> <out_wit> [s2a|fast|deep]\n";
        return 1;
    }
    string mode = (argc >= 7) ? string(argv[6]) : "fast";
    aimsetup();
    stringstream ss(argv[1]); string pf;
    while (getline(ss, pf, ',')) if (!pf.empty()) load_prefixes(pf);

    string in_dir = argv[2], out_dir = argv[3];
    filesystem::create_directories(out_dir);
    ofstream out_tsv(argv[4]), out_wit(argv[5]);

    vector<string> invs;
    for (auto &e : filesystem::directory_iterator(in_dir)) {
        if (e.path().extension() == ".bin") invs.push_back(e.path().stem().string());
    }
    sort(invs.begin(), invs.end());

    uint64_t g_in = 0, g_sol = 0, g_rem = 0, g_ed = 0;
    int g_mclk = 0;
    double t_all = omp_get_wtime();

    for (const auto &id : invs) {
        string p = in_dir + "/" + id + ".bin";
        ifstream in(p, ios::binary | ios::ate);
        size_t bytes = in.tellg();
        in.seekg(0);
        size_t n = bytes / sizeof(uint64_t);
        if (n == 0) continue;
        vector<uint64_t> data(n);
        in.read(reinterpret_cast<char *>(data.data()), bytes);

        int p4[4];
        for (int i = 0; i < 4; i++) p4[i] = TYPES.find(id[i]);
        sort(p4, p4 + 4);

        vector<uint8_t> solved(n, 0);
        uint64_t loc_ed = 0;
        int loc_clk = 0;
        vector<tuple<string, string, string>> lwits_all;
        double t0 = omp_get_wtime();

        #pragma omp parallel
        {
            DeepSolver solver;
            vector<tuple<string, string, string>> lwits;
            Position f; f.n0 = 6; f.t = 1; f.h[0] = K; f.h[1] = k;
            for (int i = 0; i < 4; i++) f.h[i + 2] = p4[i];

            #pragma omp for schedule(dynamic, 128)
            for (size_t idx = 0; idx < n; idx++) {
                uint64_t code = data[idx];
                for (int k0 = 0; k0 < 6; k0++) f.s[k0] = (code >> (6 * k0)) & 63;
                f.rights = (code >> 36) & 15;
                f.ep = -1;
                assert(f.mating());
                auto run_one = [&]() {
                    if (mode == "s2fast") return solver.prove_s2fast(f);
                    if (mode == "s2a") return solver.prove_s2a(f);
                    if (mode == "fast") return solver.prove_fast(f);
                    if (mode == "ultra") return solver.prove_ultra(f);
                    return solver.prove_deep(f);
                };
                if (run_one()) {
                    solved[idx] = 1;
                    if (lwits.size() < 2) {
                        solver.record_path = true;
                        bool ok2 = run_one();
                        solver.record_path = false;
                        if (ok2 && solver.matched_goal) {
                            istringstream iss(solver.matched_goal->raw_line);
                            string lbl, mv, full; iss >> lbl;
                            while (iss >> mv) {
                                for (char &ch : mv) ch = char(tolower(ch));
                                if (!full.empty()) full += ' ';
                                full += mv;
                            }
                            for (const auto &sm : solver.suffix_moves) {
                                if (!full.empty()) full += ' ';
                                full += sm;
                            }
                            lwits.push_back({id, f.fen(), full});
                        }
                    }
                }
            }
            #pragma omp critical
            {
                loc_ed += solver.edges;
                loc_clk = max(loc_clk, solver.max_clock);
                for (auto &w : lwits) if (lwits_all.size() < 4) lwits_all.push_back(std::move(w));
            }
        }

        vector<uint64_t> rem_codes;
        for (size_t idx = 0; idx < n; idx++) if (!solved[idx]) rem_codes.push_back(data[idx]);
        if (!rem_codes.empty()) {
            ofstream ub(out_dir + "/" + id + ".bin", ios::binary);
            ub.write(reinterpret_cast<const char *>(rem_codes.data()), rem_codes.size() * sizeof(uint64_t));
            if (rem_codes.size() <= 5000) {
                Position f; f.n0 = 6; f.t = 1; f.h[0] = K; f.h[1] = k;
                for (int i = 0; i < 4; i++) f.h[i + 2] = p4[i];
                for (uint64_t code : rem_codes) {
                    for (int k0 = 0; k0 < 6; k0++) f.s[k0] = (code >> (6 * k0)) & 63;
                    f.rights = (code >> 36) & 15;
                    out_tsv << id << "\t" << f.fen() << "\n";
                }
                out_tsv.flush();
            }
        }
        for (auto &[inv, fen, uci] : lwits_all) out_wit << inv << "\t" << fen << "\t" << uci << "\n";
        out_wit.flush();

        uint64_t sol = n - rem_codes.size();
        g_in += n; g_sol += sol; g_rem += rem_codes.size(); g_ed += loc_ed; g_mclk = max(g_mclk, loc_clk);
        cout << id << ": in=" << n << " solved=" << sol << " rem=" << rem_codes.size()
             << " edges=" << loc_ed << " max_clk=" << loc_clk
             << " (" << fixed << setprecision(2) << (omp_get_wtime() - t0) << "s)\n" << flush;
    }
    cout << "=== FINISH49 (" << mode << ") DONE in " << fixed << setprecision(2) << (omp_get_wtime() - t_all)
         << "s: in=" << g_in << " solved=" << g_sol << " STILL_UNRESOLVED=" << g_rem
         << " audited_edges=" << g_ed << " max_clk=" << g_mclk << " ===\n" << flush;
    return 0;
}
