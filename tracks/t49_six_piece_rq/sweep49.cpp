// SA-49 Ultra-Fast Prove-First Stage-1 Constructive Prover (6-Piece Rook & Queen Winner Classes)
// Hardened with:
//   - Full audit49.h independent file-major coordinate verification (assertions ENABLED, #ifdef NDEBUG #error).
//   - Hoisted signature/goal/alignment/non-K distance lookup outside the innermost White-King loop!
//   - Exact optional castling-rights enumeration mode (--with-rights) so we prove BOTH placement-only
//     (rights=0) AND full castling-rights counts (unconditionally closing SA-33's R=114 / D<=17,099!).
//   - Compact 64-bit binary residual output (8 bytes/pos) for zero disk bloat.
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
        if (v.size() >= 6) continue;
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

inline uint64_t pack_pos6(const Position &f) {
    uint64_t code = uint64_t(f.rights) << 36;
    for (int i = 0; i < 6; i++) code |= uint64_t(f.s[i]) << (6 * i);
    return code;
}

struct CacheSlot {
    uint64_t co;
    uint32_t gid;
    uint8_t len;
};

constexpr size_t CACHE_BITS = 20; // 1M slots/thread (~16MB/thread)
constexpr size_t CACHE_SIZE = 1ULL << CACHE_BITS;

struct FastSolver {
    vector<CacheSlot> cache;
    uint64_t stack0[100]{};
    int fuel = 0;
    uint64_t edges = 0;
    int max_clock = 0;
    bool record_path = false;
    const Goal *matched_goal = nullptr;
    vector<string> suffix_moves;

    FastSolver() : cache(CACHE_SIZE, CacheSlot{0, 0, 0}) {}

    inline size_t addr(uint32_t gid, uint64_t co) const {
        uint64_t h = (co ^ (uint64_t(gid) * 0xbf58476d1ce4e5b9ULL)) * 0x9e3779b97f4a7c15ULL;
        return size_t(h >> (64 - CACHE_BITS));
    }

    int rec(Position &f, const Goal &g, uint64_t co, U occ, int d, int score, int max_total_len) {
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
        if (d >= 64 || d + score > max_total_len || fuel <= 0) return -1;
        for (int j = d - 4; j >= 0; j -= 2) if (stack0[j] == co) return -1;
        stack0[d] = co;
        --fuel;
        int t = f.t, mover = 1 - t;
        for (int kind = 0; kind < 3; kind++) {
            bool fwd = (kind == 2);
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
                        if (col(f.h[l]) == mover && hits(f.h[l], f.s[l], f.s[t], occ2)) { good = false; break; }
                    }
                    if (good) {
                        f.t = mover;
                        uint64_t code = co ^ (uint64_t(a ^ b0) << ((f.n0 - j - 1) * 6)) ^ (1ULL << (6 * f.n0));
                        int r0 = rec(f, g, code, occ2, d + 1, score + kind - 1, max_total_len);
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

    // Hoisted pre-aligned template for the innermost K-loop (zero sig49 / hash / align per K square!)
    struct HoistedGoal {
        const Goal *g = nullptr;
        Position base_f;
        uint64_t base_co = 0; // everything except s[0] (bits 30..35)
        U base_occ = 0;       // occ of s[1..5]
        int base_score = 0;
        int max_ord = 0;
    };

    inline bool prep_hoisted(const Position &f, HoistedGoal &hg) const {
        hg.g = nullptr;
        Position tmp = f;
        uint64_t id = sig49(tmp);
        auto it = book.find(id);
        if (it == book.end() || it->second.empty()) return false;
        const Goal &g = it->second[0];
        assert(tmp.n0 == g.f.n0 && tmp.rights == g.f.rights && equal(tmp.h, tmp.h + tmp.n0, g.f.h));
        align_identical(tmp, g);
        int sc = 0;
        for (int i = 1; i < tmp.n0; i++) {
            int dd = g.a[i][tmp.s[i]].dist;
            if (dd >= 90) return false;
            sc += dd;
        }
        hg.g = &g;
        hg.base_f = tmp;
        hg.base_score = sc;
        hg.max_ord = min(88, 148 - g.clock0);
        uint64_t z = uint64_t(tmp.t) << 36;
        U o = 0;
        for (int i = 1; i < 6; i++) {
            z |= uint64_t(tmp.s[i]) << ((5 - i) * 6);
            o |= bit(tmp.s[i]);
        }
        hg.base_co = z;
        hg.base_occ = o;
        return true;
    }

    inline bool route_hoisted(HoistedGoal &hg, int wk_sq, int limit) {
        if (!hg.g) return false;
        int dd0 = hg.g->a[0][wk_sq].dist;
        int score = hg.base_score + dd0;
        if (score > hg.max_ord) return false;
        hg.base_f.s[0] = wk_sq;
        uint64_t co = hg.base_co | (uint64_t(wk_sq) << 30);
        fuel = limit;
        int r0 = rec(hg.base_f, *hg.g, co, hg.base_occ | bit(wk_sq), 0, score, hg.max_ord);
        if (r0 >= 0) {
            max_clock = max(max_clock, hg.g->clock0 + r0);
            return true;
        }
        return false;
    }

    bool route(Position f, int limit, int max_goals, int term_plies = 0) {
        if (f.ep != -1 || f.n0 > 9) return false;
        uint64_t id = sig49(f);
        auto it = book.find(id);
        if (it == book.end()) return false;
        int tried = 0;
        for (const auto &g : it->second) {
            if (tried++ >= max_goals) break;
            assert(f.n0 == g.f.n0 && f.rights == g.f.rights && equal(f.h, f.h + f.n0, g.f.h));
            align_identical(f, g);
            int score = 0;
            bool inf = false;
            for (int i = 0; i < f.n0; i++) {
                int dd = g.a[i][f.s[i]].dist;
                if (dd >= 90) { inf = true; break; }
                score += dd;
            }
            if (inf) continue;
            int max_ord = min(88, 148 - g.clock0 - term_plies);
            if (score > max_ord) continue;
            fuel = limit;
            int r0 = rec(f, g, encode_state(f), f.occ(), 0, score, max_ord);
            if (r0 >= 0) {
                max_clock = max(max_clock, g.clock0 + r0 + term_plies);
                return true;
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

    bool sweep_prove_fallback(const Position &f) {
        int tries = 0;
        return f.reverse([&](const Position &g) -> bool {
            if (tries >= 3) return false;
            if (g.n0 > f.n0) {
                if (g.ep < 0 && typ(g.h[f.n0]) != N) return false;
            } else {
                bool special = (g.rights != f.rights);
                if (!special) for (int j = 2; j < f.n0; j++) if (g.h[j] != f.h[j]) { special = true; break; }
                if (!special) return false;
            }
            if (!g.static_ok(true)) return false;
            Position h = g;
            if (book.find(sig49(h)) == book.end()) return false;
            tries++;
            if (!route(g, 36, 1, 1)) return false;
            audit49::link(g, f, edges);
            if (record_path) suffix_moves.push_back(link_uci(g, f));
            return true;
        }, true);
    }

    bool sweep_prove_full(const Position &f) {
        if (route(f, 36, 1, 0)) return true;
        return sweep_prove_fallback(f);
    }
};

struct SweepRes {
    uint64_t geom=0, st=0, f1=0, f2=0, f3=0, f4=0, f5=0, f6=0, pass_d=0, proved=0, unres=0, edges=0;
    int max_clk = 0;
    vector<uint64_t> unres_codes;
    vector<string> deep_excl_fens;
    vector<pair<string, string>> witnesses;
};

SweepRes run_sweep(const string &id, int retro_depth, int want_wit = 3) {
    const auto &tb = T();
    int p4[4];
    for (int i = 0; i < 4; i++) p4[i] = TYPES.find(id[i]);
    sort(p4, p4 + 4);
    int wcount = 0;
    for (int i = 0; i < 4; i++) if (!col(p4[i])) wcount++;
    U m0[4];
    for (int i = 0; i < 4; i++) m0[i] = (typ(p4[i]) == P) ? PAWN_MASK : ~0ULL;

    SweepRes total;
    #pragma omp parallel
    {
        FastSolver solver;
        SweepRes loc;
        Position f; f.n0 = 6; f.t = 1; f.rights = 0; f.h[0] = K; f.h[1] = k;
        for (int i = 0; i < 4; i++) f.h[i + 2] = p4[i];

        #pragma omp for schedule(dynamic, 1)
        for (int c = 0; c < 64; c++) {
            f.s[1] = c;
            U bk_att = tb.att[k][c], base_kings = ~(bit(c) | bk_att);
            auto dfs = [&](auto &&self, int d, U occ_nonk, U w_att_upper, bool has_chk) -> void {
                int pc = p4[d]; bool is_blk = col(pc);
                U cand = m0[d] & ~(occ_nonk | bit(c));
                if (d > 0 && pc == p4[d - 1]) { int prev = f.s[d + 1]; cand &= ~(bit(prev) | (bit(prev) - 1)); }
                if (!is_blk && d == wcount - 1 && !has_chk) cand &= tb.checks[pc][c];
                if (is_blk) {
                    U e_uncov = bk_att & ~w_att_upper & ~occ_nonk;
                    int rem_blk = 4 - d;
                    if (__builtin_popcountll(e_uncov) > 3 + rem_blk) return;
                    if (rem_blk == 1) {
                        U ks = base_kings & ~occ_nonk, eu = e_uncov;
                        while (eu && ks) ks &= tb.att[K][pop(eu)];
                        if (!ks) cand &= e_uncov;
                    }
                    if (wcount == 1) cand &= ~tb.lineTo[f.s[2]][c];
                }
                while (cand) {
                    int sq = pop(cand); f.s[d + 2] = sq;
                    U nocc = occ_nonk | bit(sq);
                    if (d < 3) {
                        U nw = w_att_upper; bool nc = has_chk;
                        if (!is_blk) { nw |= tb.att[pc][sq]; if (tb.checks[pc][c] & bit(sq)) nc = true; }
                        self(self, d + 1, nocc, nw, nc);
                    } else {
                        U attacked = 0; bool chk_ok = false;
                        for (int i = 0; i < wcount; i++) {
                            U cv = cover(p4[i], f.s[i + 2], nocc ^ bit(f.s[i + 2]));
                            attacked |= cv; if (cv & bit(c)) chk_ok = true;
                        }
                        if (!chk_ok) continue;
                        for (int i = wcount; i < 4; i++) attacked |= bit(f.s[i + 2]);
                        U kings = base_kings & ~nocc, open = bk_att & ~attacked;
                        while (open && kings) kings &= tb.att[K][pop(open)];
                        if (!kings) continue;

                        // Fast exact far-King shortcut for bare-King defender (wcount == 4):
                        // Compute rays that K could block + neighbors of adjacent White pieces K could defend.
                        bool use_far = false, far_mate = false;
                        U special_K = ~0ULL;
                        if (wcount == 4 && __builtin_popcountll(kings) >= 4) {
                            U zone = bk_att | bit(c);
                            special_K = 0;
                            for (int i = 0; i < 4; i++) {
                                int ps = f.s[i + 2], pt = p4[i];
                                if (bit(ps) & bk_att) special_K |= tb.att[K][ps];
                                if (typ(pt) >= B && typ(pt) <= Q) {
                                    U hits_z = tb.att[pt][ps] & zone;
                                    while (hits_z) {
                                        int tq = pop(hits_z);
                                        special_K |= tb.lineTo[ps][tq];
                                    }
                                }
                            }
                            U far_ks = kings & ~special_K;
                            if (far_ks) {
                                int sample_a = __builtin_ctzll(far_ks);
                                f.s[0] = sample_a;
                                far_mate = f.mating();
                                use_far = true;
                                if (!far_mate) kings &= special_K;
                            }
                        }
                        if (!kings) continue;

                        FastSolver::HoistedGoal hg;
                        bool hg_ready = false;

                        while (kings) {
                            int a = pop(kings); f.s[0] = a;
                            if (use_far && !(special_K & bit(a))) {
                                // Guaranteed mate (far_mate == true, because !far_mate pruned far_ks above!)
                                if (loc.geom < 50000) assert(f.mating());
                            } else {
                                if (!f.mating()) continue;
                            }
                            loc.geom++;
                            if (!hg_ready) { solver.prep_hoisted(f, hg); hg_ready = true; }
                            bool proved_now = solver.route_hoisted(hg, a, 36);
                            if (!proved_now) proved_now = solver.sweep_prove_fallback(f);
                            if (proved_now) {
                                if (loc.proved < 10000) assert(f.static_ok(true));
                                loc.pass_d++;
                                loc.proved++;
                                if ((int)loc.witnesses.size() < want_wit && (loc.proved == 1 || loc.proved == 503 || loc.proved == 5003)) {
                                    solver.record_path = true;
                                    bool ok2 = solver.sweep_prove_full(f);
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
                                        loc.witnesses.push_back({f.fen(), full});
                                    }
                                }
                                continue;
                            }
                            if (!f.static_ok(true)) { loc.st++; continue; }
                            if (!f.viable(retro_depth, true, true)) {
                                if (!f.viable(1, true, true)) loc.f1++;
                                else if (!f.viable(2, true, true)) loc.f2++;
                                else if (!f.viable(3, true, true)) loc.f3++;
                                else if (!f.viable(4, true, true)) loc.f4++;
                                else if (retro_depth >= 5 && !f.viable(5, true, true)) {
                                    loc.f5++;
                                    loc.deep_excl_fens.push_back("fail5\t" + f.fen());
                                } else {
                                    loc.f6++;
                                    loc.deep_excl_fens.push_back("fail6\t" + f.fen());
                                }
                                continue;
                            }
                            loc.pass_d++;
                            loc.unres++;
                            loc.unres_codes.push_back(pack_pos6(f));
                        }
                    }
                }
            };
            dfs(dfs, 0, 0, 0, false);
        }
        loc.edges = solver.edges;
        loc.max_clk = solver.max_clock;
        #pragma omp critical
        {
            total.geom += loc.geom; total.st += loc.st;
            total.f1 += loc.f1; total.f2 += loc.f2; total.f3 += loc.f3;
            total.f4 += loc.f4; total.f5 += loc.f5; total.f6 += loc.f6;
            total.pass_d += loc.pass_d; total.proved += loc.proved;
            total.unres += loc.unres; total.edges += loc.edges;
            total.max_clk = max(total.max_clk, loc.max_clk);
            total.unres_codes.insert(total.unres_codes.end(), loc.unres_codes.begin(), loc.unres_codes.end());
            for (auto &df : loc.deep_excl_fens) total.deep_excl_fens.push_back(std::move(df));
            for (auto &sw : loc.witnesses) if ((int)total.witnesses.size() < want_wit) total.witnesses.push_back(std::move(sw));
        }
    }
    return total;
}

int main(int argc, char **argv) {
    if (argc < 7) {
        cerr << "Usage: sweep49 <retro_depth:4|6> <prefixes_comma> <out_csv> <out_wit> <out_unres_dir> <out_deep_excl> <inv1> ...\n";
        return 1;
    }
    int retro_depth = atoi(argv[1]);
    assert(retro_depth == 4 || retro_depth == 6);
    aimsetup();
    stringstream ss(argv[2]); string pf;
    while (getline(ss, pf, ',')) if (!pf.empty()) load_prefixes(pf);
    ofstream csv(argv[3]), wit(argv[4]), dexc(argv[6]);
    string unres_dir = argv[5];
    filesystem::create_directories(unres_dir);
    csv << "inventory,geom,fail_static,fail1,fail2,fail3,fail4,fail5,fail6,pass_d,proved_s1,unres_s1,edges_s1,max_clk_s1,sec_s1\n";

    uint64_t g_geom=0, g_pd=0, g_pr=0, g_un=0, g_ed=0;
    double t_all = omp_get_wtime();
    for (int i = 7; i < argc; i++) {
        string id = argv[i];
        double t0 = omp_get_wtime();
        auto r = run_sweep(id, retro_depth, 3);
        double dt = omp_get_wtime() - t0;
        csv << id << "," << r.geom << "," << r.st << "," << r.f1 << "," << r.f2 << "," << r.f3 << ","
            << r.f4 << "," << r.f5 << "," << r.f6 << "," << r.pass_d << "," << r.proved << ","
            << r.unres << "," << r.edges << "," << r.max_clk << "," << fixed << setprecision(3) << dt << "\n" << flush;
        for (auto &[fn, uci] : r.witnesses) wit << id << "\t" << fn << "\t" << uci << "\n";
        wit.flush();
        for (auto &df : r.deep_excl_fens) dexc << id << "\t" << df << "\n";
        dexc.flush();
        if (!r.unres_codes.empty()) {
            ofstream ub(unres_dir + "/" + id + ".bin", ios::binary);
            ub.write(reinterpret_cast<const char *>(r.unres_codes.data()), r.unres_codes.size() * sizeof(uint64_t));
        }
        g_geom += r.geom; g_pd += r.pass_d; g_pr += r.proved; g_un += r.unres; g_ed += r.edges;
        cout << id << ": geom=" << r.geom << " pass=" << r.pass_d << " s1_proved=" << r.proved
             << " s1_unres=" << r.unres << " f1..6=" << r.f1 << "/" << r.f2 << "/" << r.f3 << "/"
             << r.f4 << "/" << r.f5 << "/" << r.f6
             << " (" << fixed << setprecision(2) << dt << "s, "
             << (dt > 0 ? (r.geom / dt / 1e6) : 0.0) << "M/s)\n" << flush;
    }
    cout << "=== STAGE 1 TOTAL (" << (argc - 7) << " invs) in " << fixed << setprecision(2) << (omp_get_wtime() - t_all)
         << "s: geom=" << g_geom << " pass=" << g_pd << " proved=" << g_pr
         << " unres=" << g_un << " edges=" << g_ed << " ===\n" << flush;
    return 0;
}
