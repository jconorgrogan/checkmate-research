#include "audit6.h"
#include <omp.h>

// Precomputed empty-board distance and move ordering tables (identical to Checkmate-Five route.h)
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
        // Keep up to 4 diverse goals per signature
        if (v.size() >= 4) continue;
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
         << " (total unique sigs: " << book.size() << ")\n" << flush;
}

inline uint64_t encode_state(const Position &g) {
    uint64_t z = g.t;
    for (int i = 0; i < g.n0; i++) z = (z << 6) | uint64_t(g.s[i]);
    return z;
}

struct CacheSlot {
    uint64_t co;
    uint32_t gid;
    uint8_t len;
};

constexpr size_t CACHE_BITS = 19; // 524,288 slots per thread (~8 MB per thread, 112 MB across 14 threads)
constexpr size_t CACHE_SIZE = 1ULL << CACHE_BITS;
constexpr size_t CACHE_MASK = CACHE_SIZE - 1;

struct ThreadSolver {
    vector<CacheSlot> cache;
    uint64_t stack0[100]{};
    int fuel = 0;
    uint64_t visits = 0;
    uint64_t edges = 0;
    int max_quiet_path = 0;

    // Optional path recording for witness export!
    bool record_path = false;
    uint32_t matched_gid = 0;
    const Goal *matched_goal = nullptr;
    vector<string> suffix_moves; // forward moves from goal.f -> target

    ThreadSolver() : cache(CACHE_SIZE, CacheSlot{0, 0, 0}) {}

    inline size_t addr(uint32_t gid, uint64_t co) const {
        uint64_t h = (co ^ (uint64_t(gid) * 0xbf58476d1ce4e5b9ULL)) * 0x9e3779b97f4a7c15ULL;
        return size_t(h >> (64 - CACHE_BITS));
    }

    int rec(Position &f, const Goal &g, uint64_t co, U occ, int d, int score, int max_total_len, int ord_mode = 0) {
        const auto &tb = T();
        if (score == 0 && f.t == g.f.t) {
            assert(encode_state(f) == encode_state(g.f));
            if (record_path) {
                matched_gid = g.id;
                matched_goal = &g;
                suffix_moves.clear();
            }
            return 0;
        }
        size_t i0 = addr(g.id, co);
        if (!record_path && cache[i0].gid == g.id && cache[i0].co == co && d + cache[i0].len <= max_total_len) {
            return cache[i0].len;
        }
        if (d >= 64 || d + score > max_total_len || fuel <= 0) return -1;
        for (int j = d - 4; j >= 0; j -= 2) if (stack0[j] == co) return -1;
        stack0[d] = co;
        --fuel;
        int t = f.t, mover = 1 - t;
        for (int kind = 0; kind < 3; kind++) {
            // On kind == 2 or ord_mode == 1, reverse piece order so King can step out of pawn-attack lanes!
            bool fwd = (ord_mode == 1) ^ (kind == 2);
            for (int x = 0; x < f.n0; x++) {
                int j = fwd ? x : (f.n0 - 1 - x);
                if (col(f.h[j]) != mover || g.frozen[j]) continue;
                int a = f.s[j];
                U poss = g.a[j][a].moves[kind] & ~occ;
                while (poss) {
                    int b0 = pop(poss);
                    if (tb.lineTo[a][b0] & occ) continue;
                    U occ2 = occ ^ bit(a) ^ bit(b0);
                    f.s[j] = b0;
                    bool good = true;
                    for (int l = 0; l < f.n0; l++) {
                        if (col(f.h[l]) == mover && hits(f.h[l], f.s[l], f.s[t], occ2)) {
                            good = false;
                            break;
                        }
                    }
                    if (good) {
                        f.t = mover;
                        uint64_t code = co ^ (uint64_t(a ^ b0) << ((f.n0 - j - 1) * 6)) ^ (1ULL << (6 * f.n0));
                        int r0 = rec(f, g, code, occ2, d + 1, score + kind - 1, max_total_len, ord_mode);
                        f.s[j] = a;
                        f.t = t;
                        if (r0 >= 0) {
                            audit6::ordinary(f, j, b0, edges);
                            assert(co == encode_state(f));
                            if (record_path) {
                                suffix_moves.push_back(sq_str(b0) + sq_str(a));
                            } else {
                                cache[i0] = CacheSlot{co, g.id, uint8_t(r0 + 1)};
                            }
                            return r0 + 1;
                        }
                        if (fuel <= 0) return -1;
                    }
                    f.s[j] = a;
                }
            }
        }
        return -1;
    }

    // Optimize permutation of identical-token pieces to minimize empty-board distance to goal
    // CRITICAL: For same-file pawns, preserve monotonic square order (pawns on the same file cannot pass each other!)
    void align_identical(Position &f, const Goal &g) const {
        for (int i = 2; i < f.n0; i++) {
            int j = i + 1;
            while (j < f.n0 && token6(f, j) == token6(f, i)) j++;
            if (j - i >= 2) {
                if (typ(f.h[i]) == P) {
                    // Sort f.s[i..j) in same order as g.f.s[i..j) (matching top-to-top, bottom-to-bottom!)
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
                    int best_p[3] = {0, 1, 2}, p[3] = {0, 1, 2};
                    int best_d = 9999;
                    int orig[3] = {f.s[i], f.s[i + 1], f.s[i + 2]};
                    do {
                        int dd = g.a[i][orig[p[0]]].dist + g.a[i + 1][orig[p[1]]].dist + g.a[i + 2][orig[p[2]]].dist;
                        if (dd < best_d) { best_d = dd; copy(p, p + 3, best_p); }
                    } while (next_permutation(p, p + 3));
                    for (int k = 0; k < 3; k++) f.s[i + k] = orig[best_p[k]];
                }
            }
            i = j - 1;
        }
    }

    bool route(Position f, int limit, int max_goals, int term_plies = 0) {
        if (f.ep != -1 || f.n0 > 9) return false;
        uint64_t id = sig6(f);
        auto it = book.find(id);
        if (it == book.end()) return false;
        int tried = 0;
        for (const auto &g : it->second) {
            if (tried++ >= max_goals) break;
            assert(f.n0 == g.f.n0 && f.rights == g.f.rights && equal(f.h, f.h + f.n0, g.f.h));
            align_identical(f, g);
            int score = 0;
            for (int i = 0; i < f.n0; i++) score += g.a[i][f.s[i]].dist;
            // Ensure prefix_clock + ordinary_plies + term_plies <= 148 < 150!
            int max_ord = min(88, 148 - g.clock0 - term_plies);
            if (score > max_ord) continue;
            for (int om = 0; om < (limit >= 80 ? 2 : 1); om++) {
                fuel = limit;
                int r0 = rec(f, g, encode_state(f), f.occ(), 0, score, max_ord, om);
                visits += uint64_t(limit - fuel);
                if (r0 >= 0) {
                    max_quiet_path = max(max_quiet_path, g.clock0 + r0 + term_plies);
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

    // Terminal search: undo up to `max_d` moves (captures, promotions, castling, EP, un-doubling!)
    bool solve_terminal(const Position &f, int d, bool is_root, int route_fuel, int max_goals, int &budget, int term_used, int max_n0) {
        if (budget <= 0 || !f.static_ok(true)) return false;
        if (d == 0) {
            if (f.ep != -1) return false;
            Position h = f;
            if (book.find(sig6(h)) == book.end()) return false;
            --budget;
            return route(f, route_fuel, max_goals, term_used);
        }
        // Two passes: prefer primary moves (capture/promo/castle/ep/pawn-uncapture) first, then quiet moves
        for (int pass = 0; pass <= 1; pass++) {
            bool ok = f.reverse([&](const Position &g) -> bool {
                if (budget <= 0 || g.n0 > max_n0) return false;
                bool cap = (g.n0 > f.n0);
                // Restrict restored captures to N/n (or P/p for EP) to avoid pointless branching over B/R/Q victims
                if (cap && g.ep < 0 && typ(g.h[f.n0]) != N) return false;
                bool primary = cap || g.rights != f.rights || f.ep >= 0;
                if (!primary) {
                    for (int j = 2; j < f.n0; j++) if (g.h[j] != f.h[j]) { primary = true; break; }
                }
                if (primary != (pass == 0)) return false;
                if (!solve_terminal(g, d - 1, false, route_fuel, max_goals, budget, term_used + 1, max_n0)) return false;
                audit6::link(g, f, edges);
                if (record_path) suffix_moves.push_back(link_uci(g, f));
                return true;
            }, is_root);
            if (ok) return true;
            if (budget <= 0) return false;
        }
        return false;
    }

    bool prove(const Position &f) {
        // Pass 1: Direct fast quiet route (0 terminal plies)
        if (route(f, 55, 2, 0)) return true;
        // Pass 2: 1..2 terminal plies (captures of N/n, promotions, castling, un-doubling)
        for (int d = 1; d <= 2; d++) {
            int b = (d == 1 ? 12 : 30);
            if (solve_terminal(f, d, true, 70, 2, b, 0, 8)) return true;
        }
        // Pass 3: Deeper 1..4 terminal plies (tripled pawns, double un-capture, EP, tight corners)
        for (int d = 0; d <= 4; d++) {
            int b = (d <= 2 ? 60 : 120);
            if (solve_terminal(f, d, true, 160, 4, b, 0, 9)) return true;
        }
        return false;
    }
};

struct ProveResult {
    uint64_t geom = 0, fail_static = 0, fail1 = 0, fail2 = 0, fail3 = 0, fail4 = 0;
    uint64_t pass4 = 0, proved = 0, unresolved = 0;
    uint64_t audited_edges = 0;
    int max_clock = 0;
    vector<string> unresolved_fens;
    vector<pair<string, string>> sample_witnesses; // (fen, full_uci_moves)
};

ProveResult prove_inventory(const string &id, int want_samples = 3) {
    const auto &tb = T();
    int p4[4];
    for (int i = 0; i < 4; i++) p4[i] = TYPES.find(id[i]);
    sort(p4, p4 + 4);
    int wcount = 0;
    for (int i = 0; i < 4; i++) if (!col(p4[i])) wcount++;
    assert(wcount >= 1);

    U m0[4];
    for (int i = 0; i < 4; i++) m0[i] = (typ(p4[i]) == P) ? PAWN_MASK : ~0ULL;

    ProveResult total;
    int sample_grabbed = 0;

    #pragma omp parallel
    {
        ThreadSolver solver;
        ProveResult loc;
        Position f;
        f.n0 = 6; f.t = 1; f.rights = 0; f.h[0] = K; f.h[1] = k;
        for (int i = 0; i < 4; i++) f.h[i + 2] = p4[i];

        #pragma omp for schedule(dynamic, 1)
        for (int c = 0; c < 64; c++) {
            f.s[1] = c;
            U bk_att = tb.att[k][c];
            U base_kings = ~(bit(c) | bk_att);

            auto dfs = [&](auto &&self, int d, U occ_nonk, U w_att_upper, bool has_chk) -> void {
                int pc = p4[d];
                bool is_blk = col(pc);
                U cand = m0[d] & ~(occ_nonk | bit(c));
                if (d > 0 && pc == p4[d - 1]) {
                    int prev = f.s[d + 1];
                    cand &= ~(bit(prev) | (bit(prev) - 1));
                }
                if (!is_blk && d == wcount - 1 && !has_chk) cand &= tb.checks[pc][c];
                if (is_blk) {
                    U e_uncov = bk_att & ~w_att_upper & ~occ_nonk;
                    int rem_blk = 4 - d;
                    int n_unc = __builtin_popcountll(e_uncov);
                    if (n_unc > 3 + rem_blk) return;
                    if (rem_blk == 1) {
                        U ks = base_kings & ~occ_nonk;
                        U eu = e_uncov;
                        while (eu && ks) ks &= tb.att[K][pop(eu)];
                        if (!ks) cand &= e_uncov;
                    }
                    if (wcount == 1) cand &= ~tb.lineTo[f.s[2]][c];
                }
                while (cand) {
                    int sq = pop(cand);
                    f.s[d + 2] = sq;
                    U nocc = occ_nonk | bit(sq);
                    if (d < 3) {
                        U nw_att = w_att_upper;
                        bool nchk = has_chk;
                        if (!is_blk) {
                            nw_att |= tb.att[pc][sq];
                            if (tb.checks[pc][c] & bit(sq)) nchk = true;
                        }
                        self(self, d + 1, nocc, nw_att, nchk);
                    } else {
                        U attacked = 0;
                        bool chk_ok = false;
                        for (int i = 0; i < wcount; i++) {
                            U cv = cover(p4[i], f.s[i + 2], nocc ^ bit(f.s[i + 2]));
                            attacked |= cv;
                            if (cv & bit(c)) chk_ok = true;
                        }
                        if (!chk_ok) continue;
                        for (int i = wcount; i < 4; i++) attacked |= bit(f.s[i + 2]);
                        U kings = base_kings & ~nocc;
                        U open = bk_att & ~attacked;
                        while (open && kings) kings &= tb.att[K][pop(open)];
                        while (kings) {
                            int a = pop(kings);
                            f.s[0] = a;
                            if (!f.mating()) continue;
                            loc.geom++;
                            if (!f.static_ok(true)) { loc.fail_static++; continue; }
                            if (!f.viable(4, true, true)) {
                                if (!f.viable(1, true, true)) loc.fail1++;
                                else if (!f.viable(2, true, true)) loc.fail2++;
                                else if (!f.viable(3, true, true)) loc.fail3++;
                                else loc.fail4++;
                                continue;
                            }
                            loc.pass4++;
                            if (solver.prove(f)) {
                                loc.proved++;
                                // Grab a few full explicit proof-game witnesses per inventory!
                                if (loc.sample_witnesses.size() < (size_t)want_samples && (loc.proved == 1 || loc.proved == 137 || loc.proved == 1009)) {
                                    solver.record_path = true;
                                    bool ok2 = solver.prove(f);
                                    solver.record_path = false;
                                    if (ok2 && solver.matched_goal) {
                                        // Strip label from raw_line + append suffix_moves
                                        istringstream iss(solver.matched_goal->raw_line);
                                        string lbl, mv, full;
                                        iss >> lbl;
                                        while (iss >> mv) {
                                            for (char &ch : mv) ch = char(tolower(ch));
                                            if (!full.empty()) full += ' ';
                                            full += mv;
                                        }
                                        for (const auto &sm : solver.suffix_moves) {
                                            if (!full.empty()) full += ' ';
                                            full += sm;
                                        }
                                        loc.sample_witnesses.push_back({f.fen(), full});
                                    }
                                }
                            } else {
                                loc.unresolved++;
                                if (loc.unresolved_fens.size() < 2000) {
                                    loc.unresolved_fens.push_back(f.fen());
                                }
                            }
                        }
                    }
                }
            };
            dfs(dfs, 0, 0, 0, false);
        }

        loc.audited_edges = solver.edges;
        loc.max_clock = solver.max_quiet_path;

        #pragma omp critical
        {
            total.geom += loc.geom; total.fail_static += loc.fail_static;
            total.fail1 += loc.fail1; total.fail2 += loc.fail2;
            total.fail3 += loc.fail3; total.fail4 += loc.fail4;
            total.pass4 += loc.pass4; total.proved += loc.proved; total.unresolved += loc.unresolved;
            total.audited_edges += loc.audited_edges;
            total.max_clock = max(total.max_clock, loc.max_clock);
            for (auto &uf : loc.unresolved_fens) {
                if (total.unresolved_fens.size() < 2000) total.unresolved_fens.push_back(uf);
            }
            for (auto &sw : loc.sample_witnesses) {
                if ((int)total.sample_witnesses.size() < want_samples) total.sample_witnesses.push_back(sw);
            }
        }
    }
    return total;
}

int main(int argc, char **argv) {
    if (argc < 5) {
        cerr << "Usage: prove6 <prefix_files_comma> <out_csv> <out_witnesses> <out_unresolved> <inv1> [inv2 ...]\n";
        return 1;
    }
    aimsetup();
    string pfiles = argv[1];
    string out_csv = argv[2];
    string out_wit = argv[3];
    string out_unr = argv[4];

    // Load comma-separated prefix files
    stringstream ss(pfiles);
    string pf;
    while (getline(ss, pf, ',')) {
        if (!pf.empty()) load_prefixes(pf);
    }

    ofstream csv(out_csv), wit(out_wit), unr(out_unr);
    csv << "inventory,geom,fail_static,fail1,fail2,fail3,fail4,pass4,proved,unresolved,audited_edges,max_clock,seconds\n";

    uint64_t g_geom = 0, g_st = 0, g_f1 = 0, g_f2 = 0, g_f3 = 0, g_f4 = 0, g_p4 = 0, g_pr = 0, g_unr = 0, g_ed = 0;
    int g_clk = 0;
    double t_all = omp_get_wtime();

    for (int i = 5; i < argc; i++) {
        string id = argv[i];
        double t0 = omp_get_wtime();
        auto r = prove_inventory(id, 3);
        double dt = omp_get_wtime() - t0;
        csv << id << "," << r.geom << "," << r.fail_static << "," << r.fail1 << "," << r.fail2 << ","
            << r.fail3 << "," << r.fail4 << "," << r.pass4 << "," << r.proved << "," << r.unresolved << ","
            << r.audited_edges << "," << r.max_clock << "," << fixed << setprecision(3) << dt << "\n" << flush;
        for (auto &[fen, uci] : r.sample_witnesses) {
            wit << id << "\t" << fen << "\t" << uci << "\n";
        }
        wit.flush();
        for (auto &uf : r.unresolved_fens) {
            unr << id << "\t" << uf << "\n";
        }
        unr.flush();

        g_geom += r.geom; g_st += r.fail_static; g_f1 += r.fail1; g_f2 += r.fail2;
        g_f3 += r.fail3; g_f4 += r.fail4; g_p4 += r.pass4; g_pr += r.proved; g_unr += r.unresolved;
        g_ed += r.audited_edges; g_clk = max(g_clk, r.max_clock);
        cout << id << ": pass4=" << r.pass4 << " proved=" << r.proved << " unres=" << r.unresolved
             << " edges=" << r.audited_edges << " maxclk=" << r.max_clock
             << " (" << fixed << setprecision(2) << dt << "s)\n" << flush;
    }
    cout << "=== TOTAL (" << (argc - 5) << " inventories) in " << fixed << setprecision(2) << (omp_get_wtime() - t_all) << "s ===\n"
         << "geom=" << g_geom << " st=" << g_st << " f1..4=" << g_f1 << "," << g_f2 << "," << g_f3 << "," << g_f4
         << " pass4=" << g_p4 << " proved=" << g_pr << " unresolved=" << g_unr
         << " audited_edges=" << g_ed << " max_clock=" << g_clk << "\n" << flush;
    return 0;
}
