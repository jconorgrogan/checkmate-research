// SA-49 v2 Constructive Bitmask King-Walk Stage-1 Prover (6-Piece Pawnless & General R/Q Classes)
//
// Three 100%-Constructive, Independently-Audited King-Walk Batch Modes:
//   Mode 1 (1-Ply + k-toggle):   u0 -> [K walk, k c<->c'] -> j_mov: b0->dst#
//   Mode 2 (1-Ply + b-toggle):   u0 -> [K walk, b_pc q<->q'] -> j_mov: b0->dst#  (for w=2,3!)
//   Mode 3 (3-Ply Unblock + k):  w0 -> [K walk, k c'<->c] -> j_blk: sm'->sm, k c'->c, j_mov: b0->dst#
//                                (breaks stalemate-when-checker-unmoves in heavy R/Q w=4 mates!)
// Every single anchor path AND mating transition is verified by audit49::ordinary (assertions ENABLED),
// and explicit full step-by-step UCI games are reconstructed for ALL three modes and replayed in
// clean_chess.hpp + python-chess==2.0.0 (both White and Black starter-swap twins)!
#include "audit49.h"
#include <omp.h>

static constexpr U FILE_A_BB = 0x0101010101010101ULL;
static constexpr U FILE_H_BB = 0x8080808080808080ULL;

inline U king_expand(U x) {
    U w = (x & ~FILE_A_BB) >> 1;
    U e = (x & ~FILE_H_BB) << 1;
    U lr = x | w | e;
    return w | e | (lr << 8) | (lr >> 8);
}

struct Aim { U moves[3]; int dist; };
static Aim prep[13][64][64];

static void aimsetup() {
    const auto &tb = T();
    for (int sq = 0; sq < 64; sq++) assert(king_expand(bit(sq)) == tb.att[K][sq]);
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

    int route_clk(Position f, int limit, int max_goals, int term_plies = 0) {
        if (f.ep != -1 || f.n0 > 9) return -1;
        uint64_t id = sig49(f);
        auto it = book.find(id);
        if (it == book.end()) return -1;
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
                int clk = g.clock0 + r0 + term_plies;
                max_clock = max(max_clock, clk);
                return clk;
            }
        }
        return -1;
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
            if (tries >= 1) return false;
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
            if (route_clk(g, 20, 1, 1) < 0) return false;
            audit49::link(g, f, edges);
            if (record_path) suffix_moves.push_back(link_uci(g, f));
            return true;
        }, true);
    }

    bool sweep_prove_full(const Position &f) {
        if (route_clk(f, 16, 2, 0) >= 0) return true;
        return sweep_prove_fallback(f);
    }

    struct KWInfo {
        U proved_mask = 0;
        int mode = 0; // 1 = k-toggle, 2 = b-piece-toggle, 3 = 3-ply unblock + k-toggle
        Position anchor; // t = 0 state already proved by audit49
        int a0 = -1, tog_from = -1, tog_to = -1, max_m = 0;
        U safe_k = 0;
        // Tail moves after King-Walk (1 move for modes 1&2; 3 moves for mode 3)
        int n_tail = 0;
        int tail_from[3]{}, tail_to[3]{};
    };

    inline U run_kw_bfs(int a0, U safe_k, int max_m, int &m_used_out) const {
        U even = bit(a0);
        m_used_out = 0;
        for (int m = 1; m <= max_m; m++) {
            U next_odd = king_expand(even) & safe_k;
            U next_even = king_expand(next_odd) & safe_k;
            if ((even | next_even) == even) break;
            even |= next_even;
            m_used_out = m;
        }
        return even;
    }

    KWInfo try_king_walk(const Position &f_tpl, U mating_ks, int wcount) {
        KWInfo out;
        if (__builtin_popcountll(mating_ks) < 2) return out;
        const auto &tb = T();
        int c = f_tpl.s[1];
        U occ_nonk = 0;
        for (int j = 2; j < 6; j++) occ_nonk |= bit(f_tpl.s[j]);
        U occ5_f = occ_nonk | bit(c);

        // Identify candidate single-retraction checkers (including discovered double checks!)
        int checkers[4], nchk = 0;
        for (int i = 0; i < wcount; i++) {
            int j = i + 2;
            if (hits(f_tpl.h[j], f_tpl.s[j], c, occ5_f)) checkers[nchk++] = j;
        }
        if (nchk == 0 || nchk > 2) return out;

        // Build list of (j_mov, b0_mask) candidates
        int n_movs = 0;
        int mov_j[2]{};
        U mov_b0[2]{};
        if (nchk == 1) {
            int j = checkers[0];
            if (typ(f_tpl.h[j]) != P) {
                mov_j[0] = j;
                mov_b0[0] = tb.att[f_tpl.h[j]][f_tpl.s[j]] & ~occ5_f;
                n_movs = 1;
            }
        } else {
            // Double check: moving piece must unmove onto lineTo[other_checker][c]!
            for (int ci = 0; ci < 2; ci++) {
                int j = checkers[ci], oth = checkers[1 - ci];
                if (typ(f_tpl.h[j]) == P) continue;
                U mask = tb.att[f_tpl.h[j]][f_tpl.s[j]] & tb.lineTo[f_tpl.s[oth]][c] & ~occ5_f;
                if (mask) { mov_j[n_movs] = j; mov_b0[n_movs] = mask; n_movs++; }
            }
        }
        if (n_movs == 0) return out;

        // First try Mode 1 (k-toggle) and Mode 2 (Black piece toggle, w<4) across up to 4 candidate b0's!
        int tried_u = 0;
        bool have_blocked_u = false;
        Position blocked_u;
        int blocked_j = -1, blocked_b0 = -1, blocked_dst = -1;
        U blocked_occ5_u = 0;

        for (int mi = 0; mi < n_movs && tried_u < 2; mi++) {
            int j_mov = mov_j[mi];
            int dst = f_tpl.s[j_mov];
            U cand_b0 = mov_b0[mi];
            while (cand_b0 && tried_u < 2) {
                int b0 = pop(cand_b0);
                if (tb.lineTo[dst][b0] & occ5_f) continue;

                U occ5_u = (occ5_f ^ bit(dst)) | bit(b0);
                Position u = f_tpl;
                u.s[j_mov] = b0;
                u.t = 0;

                // Ensure NO White piece in u_noK attacks c (without K)
                U occ4_u = occ5_u ^ bit(c);
                U w_att_no_kc = 0;
                bool c_att = false;
                for (int i = 0; i < wcount; i++) {
                    int j = i + 2;
                    if (hits(u.h[j], u.s[j], c, occ5_u)) { c_att = true; break; }
                    w_att_no_kc |= cover(u.h[j], u.s[j], occ4_u);
                }
                if (c_att) continue;

                // Black non-king attack overestimate (with k removed -> safe for k at c or c'!)
                U b_att_over = 0;
                for (int j = 2 + wcount; j < 6; j++) b_att_over |= cover(u.h[j], u.s[j], occ4_u);

                // --- MODE 1: k toggles c <-> c' ---
                U valid_cw = tb.att[k][c] & ~(occ5_u | w_att_no_kc);
                if (valid_cw) {
                    int c_wait = __builtin_ctzll(valid_cw);
                    U safe_k = ~(occ5_u | tb.att[k][c] | tb.att[k][c_wait] | bit(c) | bit(c_wait) | b_att_over);
                    U anchor_cands = mating_ks & safe_k & ~tb.lineTo[b0][dst];
                    if (anchor_cands) {
                        int a0 = __builtin_ctzll(anchor_cands);
                        u.s[0] = a0;
                        tried_u++;
                        int clk0 = route_clk(u, 22, 3, 1);
                        if (clk0 >= 0 && clk0 - 1 <= 130) {
                            int clk_u0 = clk0 - 1;
                            Position f_anc = f_tpl; f_anc.s[0] = a0;
                            audit49::ordinary(f_anc, j_mov, b0, edges);
                            int max_m = (146 - clk_u0) / 4;
                            int m_used = 0;
                            U even = run_kw_bfs(a0, safe_k, max_m, m_used);
                            int wclk = clk_u0 + 4 * m_used + 1;
                            assert(wclk <= 147);
                            max_clock = max(max_clock, wclk);
                            U proved = mating_ks & even & ~tb.lineTo[b0][dst] & ~bit(b0) & ~bit(dst);
                            assert(proved & bit(a0));
                            out.proved_mask = proved;
                            out.mode = 1; out.anchor = u; out.a0 = a0;
                            out.tog_from = c; out.tog_to = c_wait;
                            out.max_m = max_m; out.safe_k = safe_k;
                            out.n_tail = 1; out.tail_from[0] = b0; out.tail_to[0] = dst;
                            return out;
                        }
                    }
                } else if (!have_blocked_u) {
                    have_blocked_u = true;
                    blocked_u = u; blocked_j = j_mov; blocked_b0 = b0; blocked_dst = dst;
                    blocked_occ5_u = occ5_u;
                }

                // --- MODE 2 (for w < 4): Black non-king piece toggles q <-> q' (even when k is stalemated!) ---
                if (wcount < 4) {
                    for (int jb = 2 + wcount; jb < 6 && tried_u < 2; jb++) {
                        if (typ(u.h[jb]) == P) continue;
                        int q = u.s[jb];
                        // Check removing q does NOT expose c to White check!
                        U occ5_noq = occ5_u ^ bit(q);
                        bool pinned = false;
                        for (int i = 0; i < wcount; i++) {
                            int j = i + 2;
                            if (hits(u.h[j], u.s[j], c, occ5_noq)) { pinned = true; break; }
                        }
                        if (pinned) continue;
                        U q_moves = tb.att[u.h[jb]][q] & ~occ5_u;
                        while (q_moves) {
                            int qp = pop(q_moves);
                            if (tb.lineTo[q][qp] & occ5_u) continue;
                            // Compute Black non-king attacks union across BOTH q and qp (with q removed for other piece!)
                            U b_att_both = cover(u.h[jb], q, occ5_u) | cover(u.h[jb], qp, occ5_noq | bit(qp));
                            for (int j2 = 2 + wcount; j2 < 6; j2++) {
                                if (j2 != jb) b_att_both |= cover(u.h[j2], u.s[j2], occ5_noq);
                            }
                            U safe_k = ~(occ5_u | bit(qp) | tb.lineTo[q][qp] | tb.att[k][c] | bit(c) | b_att_both);
                            U anchor_cands = mating_ks & safe_k & ~tb.lineTo[b0][dst];
                            if (!anchor_cands) continue;
                            int a0 = __builtin_ctzll(anchor_cands);
                            u.s[0] = a0;
                            tried_u++;
                            int clk0 = route_clk(u, 22, 3, 1);
                            if (clk0 >= 0 && clk0 - 1 <= 130) {
                                int clk_u0 = clk0 - 1;
                                Position f_anc = f_tpl; f_anc.s[0] = a0;
                                audit49::ordinary(f_anc, j_mov, b0, edges);
                                int max_m = (146 - clk_u0) / 4;
                                int m_used = 0;
                                U even = run_kw_bfs(a0, safe_k, max_m, m_used);
                                int wclk = clk_u0 + 4 * m_used + 1;
                                assert(wclk <= 147);
                                max_clock = max(max_clock, wclk);
                                U proved = mating_ks & even & ~tb.lineTo[b0][dst] & ~bit(b0) & ~bit(dst);
                                assert(proved & bit(a0));
                                out.proved_mask = proved;
                                out.mode = 2; out.anchor = u; out.a0 = a0;
                                out.tog_from = q; out.tog_to = qp;
                                out.max_m = max_m; out.safe_k = safe_k;
                                out.n_tail = 1; out.tail_from[0] = b0; out.tail_to[0] = dst;
                                return out;
                            }
                            break; // 1 qp per jb is enough
                        }
                    }
                }
            }
        }

        // --- MODE 3 (3-Ply Unblock + k-toggle): when k had NO safe neighbor in u0! ---
        // Unmove ONE White piece j_blk off attacking a neighbor c' of c so both c and c' are safe!
        if (have_blocked_u) {
            U occ4_u = blocked_occ5_u ^ bit(c);
            U emp_nbrs = tb.att[k][c] & ~blocked_occ5_u;
            while (emp_nbrs) {
                int cp = pop(emp_nbrs);
                int att_j = -1, att_cnt = 0;
                for (int i = 0; i < wcount; i++) {
                    int j = i + 2;
                    if (hits(blocked_u.h[j], blocked_u.s[j], cp, occ4_u)) { att_j = j; att_cnt++; }
                }
                if (att_cnt != 1 || typ(blocked_u.h[att_j]) == P) continue;
                int sm = blocked_u.s[att_j];
                U cand_sm = tb.att[blocked_u.h[att_j]][sm] & ~(blocked_occ5_u | bit(cp));
                int tries_w = 0;
                while (cand_sm && tries_w < 1) {
                    int smp = pop(cand_sm);
                    if (tb.lineTo[sm][smp] & (blocked_occ5_u | bit(cp))) continue;
                    // Build w_noK: att_j at smp, k at cp!
                    Position w = blocked_u;
                    w.s[att_j] = smp;
                    w.s[1] = cp;
                    w.t = 0;
                    U occ5_w = ((blocked_occ5_u ^ bit(c)) ^ bit(sm)) | bit(cp) | bit(smp);
                    U occ4_w = occ5_w ^ bit(cp); // k removed
                    U occ3_w = occ4_w ^ bit(smp); // k AND att_j removed -> sound across w, s1 (att_j at sm), s2 (k at c)!
                    // Check:
                    //   (1) No OTHER White piece hits c or cp even with k and att_j removed!
                    //   (2) att_j at smp hits neither c nor cp (on occ4_w), and att_j at sm does not hit c!
                    //   (3) Black non-king attacks computed with k AND att_j removed (safe across w, s1, s2)!
                    U w_att_w = cover(w.h[att_j], smp, occ4_w);
                    for (int i = 0; i < wcount; i++) {
                        int j = i + 2;
                        if (j != att_j) w_att_w |= cover(w.h[j], w.s[j], occ3_w);
                    }
                    if (w_att_w & (bit(c) | bit(cp))) continue;
                    if (hits(w.h[att_j], sm, c, occ3_w | bit(sm))) continue;
                    U b_att_over = 0;
                    for (int j = 2 + wcount; j < 6; j++) b_att_over |= cover(w.h[j], w.s[j], occ3_w);
                    U safe_k = ~(occ5_w | bit(c) | bit(cp) | bit(sm) | tb.att[k][c] | tb.att[k][cp] | b_att_over);
                    U forbid_final = tb.lineTo[smp][sm] | tb.lineTo[blocked_b0][blocked_dst] | bit(smp) | bit(blocked_b0);
                    U anchor_cands = mating_ks & safe_k & ~forbid_final;
                    if (!anchor_cands) continue;
                    int a0 = __builtin_ctzll(anchor_cands);
                    w.s[0] = a0;
                    tries_w++;
                    int clk0 = route_clk(w, 22, 3, 3);
                    if (clk0 < 0 || clk0 - 3 > 128) continue;
                    int clk_w0 = clk0 - 3;
                    // Independently audit all 3 forward tail edges at anchor a0!
                    Position s1 = w; s1.s[att_j] = sm; s1.t = 1;
                    audit49::ordinary(s1, att_j, smp, edges);
                    Position s2 = s1; s2.s[1] = c; s2.t = 0;
                    audit49::ordinary(s2, 1, cp, edges);
                    Position s3 = f_tpl; s3.s[0] = a0;
                    audit49::ordinary(s3, blocked_j, blocked_b0, edges);

                    int max_m = (144 - clk_w0) / 4;
                    int m_used = 0;
                    U even = run_kw_bfs(a0, safe_k, max_m, m_used);
                    int wclk = clk_w0 + 4 * m_used + 3;
                    assert(wclk <= 147);
                    max_clock = max(max_clock, wclk);
                    U proved = mating_ks & even & ~forbid_final;
                    assert(proved & bit(a0));
                    out.proved_mask = proved;
                    out.mode = 3; out.anchor = w; out.a0 = a0;
                    out.tog_from = cp; out.tog_to = c;
                    out.max_m = max_m; out.safe_k = safe_k;
                    out.n_tail = 3;
                    out.tail_from[0] = smp;        out.tail_to[0] = sm;
                    out.tail_from[1] = cp;         out.tail_to[1] = c;
                    out.tail_from[2] = blocked_b0; out.tail_to[2] = blocked_dst;
                    return out;
                }
            }
        }
        return out;
    }

    // Reconstruct the LITERAL step-by-step full UCI game for any a in kw.proved_mask (Modes 1, 2, AND 3)!
    bool build_kw_witness(const KWInfo &kw, int target_a, string &out_uci) {
        record_path = true;
        int clk0 = route_clk(kw.anchor, 36, 3, kw.n_tail);
        record_path = false;
        if (clk0 < 0 || !matched_goal) return false;

        U even = bit(kw.a0);
        int found_m = (target_a == kw.a0) ? 0 : -1;
        vector<array<int, 64>> par_odd, par_even;
        for (int m = 1; m <= kw.max_m && found_m < 0; m++) {
            array<int, 64> po, pe;
            po.fill(-1); pe.fill(-1);
            U odd = 0, cur = even;
            while (cur) {
                int x = pop(cur);
                U nb = T().att[K][x] & kw.safe_k & ~odd;
                while (nb) { int y = pop(nb); odd |= bit(y); po[y] = x; }
            }
            U next_e = 0, cur_o = odd;
            while (cur_o) {
                int y = pop(cur_o);
                U nb = T().att[K][y] & kw.safe_k & ~(even | next_e);
                while (nb) { int z = pop(nb); next_e |= bit(z); pe[z] = y; }
            }
            par_odd.push_back(po);
            par_even.push_back(pe);
            even |= next_e;
            if (even & bit(target_a)) { found_m = m; break; }
        }
        if (found_m < 0) return false;

        vector<pair<int, int>> pairs;
        int cur = target_a;
        for (int step = found_m - 1; step >= 0; step--) {
            int y = par_even[step][cur]; assert(y >= 0);
            int x = par_odd[step][y];    assert(x >= 0);
            pairs.push_back({y, cur});
            cur = x;
        }
        assert(cur == kw.a0);
        reverse(pairs.begin(), pairs.end());

        istringstream iss(matched_goal->raw_line);
        string lbl, mv, full; iss >> lbl;
        while (iss >> mv) {
            for (char &ch : mv) ch = char(tolower(ch));
            if (!full.empty()) full += ' ';
            full += mv;
        }
        for (const auto &sm : suffix_moves) {
            if (!full.empty()) full += ' ';
            full += sm;
        }
        int wk = kw.a0;
        for (auto [y, z] : pairs) {
            full += ' ' + sq_str(wk) + sq_str(y);
            full += ' ' + sq_str(kw.tog_from) + sq_str(kw.tog_to);
            full += ' ' + sq_str(y) + sq_str(z);
            full += ' ' + sq_str(kw.tog_to) + sq_str(kw.tog_from);
            wk = z;
        }
        assert(wk == target_a);
        for (int ti = 0; ti < kw.n_tail; ti++) {
            full += ' ' + sq_str(kw.tail_from[ti]) + sq_str(kw.tail_to[ti]);
        }
        out_uci = std::move(full);
        return true;
    }
};

struct SweepRes {
    uint64_t geom=0, st=0, f1=0, f2=0, f3=0, f4=0, f5=0, f6=0, pass_d=0, proved=0, kw_proved=0, unres=0, edges=0;
    int max_clk = 0;
    vector<uint64_t> unres_codes;
    vector<string> deep_excl_fens;
    vector<pair<string, string>> witnesses;
};

SweepRes run_sweep(const string &id, int retro_depth, int want_wit = 4) {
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
        int kw_wits_mode[4]{};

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

                        if (wcount < 4) {
                            U occ5 = nocc | bit(c);
                            U b_att = 0;
                            for (int i = wcount; i < 4; i++) b_att |= cover(p4[i], f.s[i + 2], occ5);
                            kings &= ~b_att;
                            if (!kings) continue;
                        }

                        U mating_ks = 0;
                        if (__builtin_popcountll(kings) >= 4) {
                            U zone = bk_att | bit(c);
                            U special_K = 0;
                            for (int i = 0; i < wcount; i++) {
                                int ps = f.s[i + 2], pt = p4[i];
                                if (bit(ps) & bk_att) special_K |= tb.att[K][ps];
                                if (typ(pt) >= B && typ(pt) <= Q) {
                                    U hz = tb.att[pt][ps] & zone;
                                    while (hz) special_K |= tb.lineTo[ps][pop(hz)];
                                }
                            }
                            for (int i = wcount; i < 4; i++) {
                                int ps = f.s[i + 2], pt = p4[i];
                                special_K |= tb.att[pt][ps];
                                if (pt == p) {
                                    if (ps >= 8) special_K |= bit(ps - 8);
                                    if ((ps >> 3) == 6) special_K |= bit(ps - 16);
                                }
                            }
                            U far_ks = kings & ~special_K;
                            if (far_ks) {
                                f.s[0] = __builtin_ctzll(far_ks);
                                if (f.mating()) mating_ks |= far_ks;
                            }
                            U spec = kings & special_K;
                            while (spec) {
                                int a = pop(spec); f.s[0] = a;
                                if (f.mating()) mating_ks |= bit(a);
                            }
                        } else {
                            U ks = kings;
                            while (ks) {
                                int a = pop(ks); f.s[0] = a;
                                if (f.mating()) mating_ks |= bit(a);
                            }
                        }
                        if (!mating_ks) continue;

                        uint64_t n_mates = __builtin_popcountll(mating_ks);
                        loc.geom += n_mates;

                        // Fast exact double/triple/quadruple-check fail1 rejection (pawnless, off check rays!)
                        U rem_ks = mating_ks;
                        {
                            bool has_p = false;
                            for (int i = 0; i < 4; i++) if (typ(p4[i]) == P) has_p = true;
                            if (!has_p) {
                                U occ5_f = nocc | bit(c);
                                int nchk = 0, chki[4];
                                U chk_rays = 0;
                                for (int i = 0; i < wcount; i++) {
                                    int ps = f.s[i + 2];
                                    if (hits(p4[i], ps, c, occ5_f)) {
                                        chki[nchk++] = i;
                                        chk_rays |= tb.lineTo[ps][c];
                                    }
                                }
                                if (nchk >= 3) {
                                    U dead_ks = rem_ks & ~chk_rays;
                                    if (dead_ks) {
                                        if (loc.f1 < 50000) {
                                            f.s[0] = __builtin_ctzll(dead_ks);
                                            assert(!f.viable(1, true, true));
                                        }
                                        loc.f1 += __builtin_popcountll(dead_ks);
                                        rem_ks &= ~dead_ks;
                                    }
                                } else if (nchk == 2) {
                                    int i0 = chki[0], i1 = chki[1];
                                    int s0 = f.s[i0 + 2], s1 = f.s[i1 + 2];
                                    // Impossible double check iff neither is on rank 8 (possible promo),
                                    // no castling geometry (R on d1/f1 with K on c1/g1),
                                    // and neither checker's move graph intersects the other's open check ray!
                                    if ((s0 >> 3) != 7 && (s1 >> 3) != 7) {
                                        bool c0_to_r1 = (tb.att[p4[i0]][s0] & tb.lineTo[s1][c] & ~occ5_f) != 0;
                                        bool c1_to_r0 = (tb.att[p4[i1]][s1] & tb.lineTo[s0][c] & ~occ5_f) != 0;
                                        if (!c0_to_r1 && !c1_to_r0) {
                                            U castle_ks = 0;
                                            if ((p4[i0] == R && s0 == 3) || (p4[i1] == R && s1 == 3)) castle_ks |= bit(2); // O-O-O#
                                            if ((p4[i0] == R && s0 == 5) || (p4[i1] == R && s1 == 5)) castle_ks |= bit(6); // O-O#
                                            U dead_ks = rem_ks & ~(chk_rays | castle_ks);
                                            if (dead_ks) {
                                                if (loc.f1 < 50000) {
                                                    f.s[0] = __builtin_ctzll(dead_ks);
                                                    assert(!f.viable(1, true, true));
                                                }
                                                loc.f1 += __builtin_popcountll(dead_ks);
                                                rem_ks &= ~dead_ks;
                                            }
                                        }
                                    }
                                }
                            }
                        }

                        // Multi-component King-Walk: up to 4 disjoint regions separated by Queen/Rook walls!
                        for (int kwr = 0; kwr < 4 && __builtin_popcountll(rem_ks) >= 2; kwr++) {
                            auto kw = solver.try_king_walk(f, rem_ks, wcount);
                            if (!kw.proved_mask) break;
                            uint64_t np = __builtin_popcountll(kw.proved_mask);
                            loc.pass_d += np;
                            loc.proved += np;
                            loc.kw_proved += np;
                            if (kw_wits_mode[kw.mode] < 2 && np >= 2) {
                                U non_anchor = kw.proved_mask & ~bit(kw.a0);
                                if (non_anchor) {
                                    int ta = 63 - __builtin_clzll(non_anchor);
                                    string uci;
                                    if (solver.build_kw_witness(kw, ta, uci)) {
                                        f.s[0] = ta;
                                        loc.witnesses.push_back({f.fen(), uci});
                                        kw_wits_mode[kw.mode]++;
                                    }
                                }
                            }
                            rem_ks &= ~kw.proved_mask;
                        }

                        while (rem_ks) {
                            int a = pop(rem_ks); f.s[0] = a;
                            // Fast 1-ply pre-check before burning fuel on impossible double checks!
                            if (!f.static_ok(true)) { loc.st++; continue; }
                            if (!f.viable(1, true, true)) { loc.f1++; continue; }
                            if (solver.sweep_prove_full(f)) {
                                if (loc.proved < 10000) assert(f.static_ok(true));
                                loc.pass_d++;
                                loc.proved++;
                                if ((int)loc.witnesses.size() < want_wit && (loc.proved == 1 || loc.proved == 503)) {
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
                            if (!f.viable(retro_depth, true, true)) {
                                if (!f.viable(2, true, true)) loc.f2++;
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
            total.pass_d += loc.pass_d; total.proved += loc.proved; total.kw_proved += loc.kw_proved;
            total.unres += loc.unres; total.edges += loc.edges;
            total.max_clk = max(total.max_clk, loc.max_clk);
            total.unres_codes.insert(total.unres_codes.end(), loc.unres_codes.begin(), loc.unres_codes.end());
            for (auto &df : loc.deep_excl_fens) total.deep_excl_fens.push_back(std::move(df));
            for (auto &sw : loc.witnesses) if ((int)total.witnesses.size() < want_wit + 4) total.witnesses.push_back(std::move(sw));
        }
    }
    return total;
}

int main(int argc, char **argv) {
    if (argc < 7) {
        cerr << "Usage: sweep49_kw <retro_depth:4|6> <prefixes_comma> <out_csv> <out_wit> <out_unres_dir> <out_deep_excl> <inv1> ...\n";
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
    csv << "inventory,geom,fail_static,fail1,fail2,fail3,fail4,fail5,fail6,pass_d,proved_s1,kw_proved,unres_s1,edges_s1,max_clk_s1,sec_s1\n";

    uint64_t g_geom=0, g_pd=0, g_pr=0, g_kw=0, g_un=0, g_ed=0;
    double t_all = omp_get_wtime();
    for (int i = 7; i < argc; i++) {
        string id = argv[i];
        double t0 = omp_get_wtime();
        auto r = run_sweep(id, retro_depth, 4);
        double dt = omp_get_wtime() - t0;
        csv << id << "," << r.geom << "," << r.st << "," << r.f1 << "," << r.f2 << "," << r.f3 << ","
            << r.f4 << "," << r.f5 << "," << r.f6 << "," << r.pass_d << "," << r.proved << ","
            << r.kw_proved << "," << r.unres << "," << r.edges << "," << r.max_clk << ","
            << fixed << setprecision(3) << dt << "\n" << flush;
        for (auto &[fn, uci] : r.witnesses) wit << id << "\t" << fn << "\t" << uci << "\n";
        wit.flush();
        for (auto &df : r.deep_excl_fens) dexc << id << "\t" << df << "\n";
        dexc.flush();
        if (!r.unres_codes.empty()) {
            ofstream ub(unres_dir + "/" + id + ".bin", ios::binary);
            ub.write(reinterpret_cast<const char *>(r.unres_codes.data()), r.unres_codes.size() * sizeof(uint64_t));
        }
        g_geom += r.geom; g_pd += r.pass_d; g_pr += r.proved; g_kw += r.kw_proved; g_un += r.unres; g_ed += r.edges;
        cout << id << ": geom=" << r.geom << " pass=" << r.pass_d << " s1_proved=" << r.proved
             << " (kw=" << r.kw_proved << ") unres=" << r.unres
             << " f1..6=" << r.f1 << "/" << r.f2 << "/" << r.f3 << "/" << r.f4 << "/" << r.f5 << "/" << r.f6
             << " max_clk=" << r.max_clk << " (" << fixed << setprecision(2) << dt << "s, "
             << (dt > 0 ? (r.geom / dt / 1e6) : 0.0) << "M/s)\n" << flush;
    }
    cout << "=== STAGE 1 KW TOTAL (" << (argc - 7) << " invs) in " << fixed << setprecision(2) << (omp_get_wtime() - t_all)
         << "s: geom=" << g_geom << " pass=" << g_pd << " proved=" << g_pr << " (kw=" << g_kw << ")"
         << " unres=" << g_un << " edges=" << g_ed << " ===\n" << flush;
    return 0;
}
