// Stage 2: Deep 14-thread residual constructive prover + independent audit6 verifier.
// Reads the tiny residual from sweep6, runs escalating multi-ply terminal search + multi-mode
// quiet routing (and forward-path auditing) to drive unresolved count to EXACTLY ZERO!
#include "audit6.h"
#include <omp.h>

struct Aim { U moves[3]; int dist; };
Aim prep[13][64][64];

void aimsetup() {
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

unordered_map<uint64_t, vector<Goal>> book;
uint32_t next_goal_id = 0;

void load_prefixes(const string &file) {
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
        uint64_t key = sig6(f);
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

Position parse_fen(const string &fen) {
    istringstream iss(fen);
    string board_s, turn_s, cr_s;
    iss >> board_s >> turn_s >> cr_s;
    Position f;
    f.n0 = 2;
    f.t = (turn_s == "b") ? 1 : 0;
    f.rights = 0;
    f.ep = -1;
    int rk = 7, fl = 0;
    for (char c : board_s) {
        if (c == '/') { rk--; fl = 0; }
        else if (c >= '1' && c <= '8') fl += (c - '0');
        else {
            int z = TYPES.find(c);
            assert(z != (int)string::npos);
            int sq = rk * 8 + fl;
            if (typ(z) == K) { f.h[col(z)] = z; f.s[col(z)] = sq; }
            else { f.h[f.n0] = z; f.s[f.n0] = sq; f.n0++; }
            fl++;
        }
    }
    return f;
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
        // When delay_pawns is active, try moving non-pawns (kind=0,1) BEFORE pawns (kind=0) so bishops
        // escape rank-8 pockets before pawns retract back to rank 7!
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
                                audit6::ordinary(f, j, b0, edges);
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
            while (j < f.n0 && token6(f, j) == token6(f, i)) j++;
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
        uint64_t id = sig6(f);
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
            if (book.find(sig6(h)) == book.end()) return false;
            --budget;
            return route(f, rfuel, mgoals, tused, any_cap ? 8 : 4);
        }
        // At root try primary (promo/cap/ep/castle) first; below root try QUIET first so 2-3 ply cross-checks don't burn budget on captures!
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
                audit6::link(g, f, edges);
                if (record_path) suffix_moves.push_back(link_uci(g, f));
                return true;
            }, is_root);
            if (ok) return true;
            if (budget <= 0) return false;
        }
        return false;
    }

    bool prove_s2a(const Position &f) {
        // Ultra-fast Stage 2a for multi-million residuals: multi-goal route (8 modes) + 1-ply cap/promo!
        if (route(f, 100, 4, 0, 8)) return true;
        int b1 = 10;
        if (solve_term(f, 1, true, 80, 3, b1, 0, 8, false)) return true;
        return false;
    }

    bool prove_fast(const Position &f) {
        // Fast Stage 2a: direct route with all 8 ordering modes + 1..3 ply terminal (catches 3-ply cross-check promos!)
        if (route(f, 120, 6, 0, 8)) return true;
        int b1 = 16;
        if (solve_term(f, 1, true, 100, 4, b1, 0, 8, false)) return true;
        int b2 = 24;
        if (solve_term(f, 2, true, 100, 3, b2, 0, 8, false)) return true;
        int b3 = 40;
        if (solve_term(f, 3, true, 100, 3, b3, 0, 8, false)) return true;
        return false;
    }

    bool prove_any(const Position &f) {
        if (route(f, 160, 6, 0, 8)) return true;
        for (int d = 1; d <= 3; d++) {
            int b = (d == 1 ? 24 : (d == 2 ? 48 : 80));
            if (solve_term(f, d, true, 120, 4, b, 0, 8, true)) return true;
        }
        return false;
    }

    bool prove_deep(const Position &f) {
        // Pass A: Direct with all 8 ordering modes and higher fuel
        if (route(f, 250, 8, 0, 8)) return true;
        // Pass B: 1..2 plies fast with all victims in book
        for (int d = 1; d <= 2; d++) {
            int b = (d == 1 ? 30 : 80);
            if (solve_term(f, d, true, 160, 4, b, 0, 8, true)) return true;
        }
        // Pass C: 1..4 plies deep (including any victim if matching a prefix in book!)
        for (int d = 1; d <= 4; d++) {
            int b = (d <= 2 ? 120 : 220);
            if (solve_term(f, d, true, 300, 8, b, 0, 9, true)) return true;
        }
        return false;
    }
};

int main(int argc, char **argv) {
    if (argc < 5) { cerr << "Usage: finish6 <prefixes_comma> <in_unres> <out_unres> <out_wit> [s2a|fast|deep]\n"; return 1; }
    string mode = (argc >= 6) ? string(argv[5]) : "deep";
    aimsetup();
    stringstream ss(argv[1]); string pf;
    while (getline(ss, pf, ',')) if (!pf.empty()) load_prefixes(pf);

    vector<pair<string, string>> items;
    ifstream in(argv[2]);
    string ln;
    while (getline(in, ln)) {
        if (ln.empty()) continue;
        auto tab = ln.find('\t');
        items.push_back({ln.substr(0, tab), ln.substr(tab + 1)});
    }
    cout << "Stage 2 finish6 (" << mode << "): solving " << items.size()
         << " residual positions across " << omp_get_max_threads() << " threads...\n" << flush;

    vector<uint8_t> solved(items.size(), 0);
    uint64_t total_edges = 0;
    int max_clk = 0;
    vector<tuple<string, string, string>> extra_wits;
    double t0 = omp_get_wtime();

    #pragma omp parallel
    {
        DeepSolver solver;
        vector<tuple<string, string, string>> lwits;
        #pragma omp for schedule(dynamic, 256)
        for (size_t i = 0; i < items.size(); i++) {
            Position f = parse_fen(items[i].second);
            assert(f.mating());
            auto run_one = [&]() {
                if (mode == "s2a") return solver.prove_s2a(f);
                if (mode == "fast") return solver.prove_fast(f);
                if (mode == "any") return solver.prove_any(f);
                return solver.prove_deep(f);
            };
            bool ok = run_one();
            if (ok) {
                solved[i] = 1;
                if (lwits.size() < 5) {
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
                        lwits.push_back({items[i].first, items[i].second, full});
                    }
                }
            }
        }
        #pragma omp critical
        {
            total_edges += solver.edges;
            max_clk = max(max_clk, solver.max_clock);
            for (auto &w : lwits) extra_wits.push_back(std::move(w));
        }
    }

    ofstream out_unr(argv[3]), out_wit(argv[4]);
    size_t n_solved = 0, n_rem = 0;
    map<string, size_t> rem_by_inv;
    for (size_t i = 0; i < items.size(); i++) {
        if (solved[i]) n_solved++;
        else {
            n_rem++;
            rem_by_inv[items[i].first]++;
            out_unr << items[i].first << "\t" << items[i].second << "\n";
        }
    }
    for (auto &[inv, fen, uci] : extra_wits) out_wit << inv << "\t" << fen << "\t" << uci << "\n";

    cout << "=== STAGE 2 DONE in " << fixed << setprecision(2) << (omp_get_wtime() - t0) << "s ===\n"
         << "input=" << items.size() << " solved=" << n_solved << " STILL_UNRESOLVED=" << n_rem
         << " audited_edges=" << total_edges << " max_clk=" << max_clk << "\n";
    for (auto &[k, v] : rem_by_inv) cout << "  rem " << k << ": " << v << "\n";
    return 0;
}
