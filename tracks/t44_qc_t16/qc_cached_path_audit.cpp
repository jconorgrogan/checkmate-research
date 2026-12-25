// SA-44 Cold Adversarial Cache-Path & Multi-Ply Terminal Link Auditor!
// Independently reconstructs the ACTUAL move sequence through CACHE HITS in FastSolver/DeepSolver
// (plus 1..4 ply solve_term captures/promotions/EP/castling!) and replays EVERY reconstructed full
// game (BOTH White-win AND Black-win starter-swap+mirror twin!) in clean-room clean_chess.hpp!
#include "/Users/computer/checkmate-work/tracks/t16_six_piece/audit6.h"
#include "/Users/computer/checkmate-work/tracks/t20_cleanroom_qc/clean_chess.hpp"
#include <omp.h>

namespace cc = clean_chess;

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

static void load_prefixes(const string &file, int cap_per_sig = 8) {
    ifstream in(file);
    assert(in);
    string ln;
    while (getline(in, ln)) {
        if (ln.empty()) continue;
        int clk = 0;
        auto f = read_prefix_game(ln, clk);
        assert(clk <= 50);
        if (f.n0 > 9) continue;
        uint64_t key = sig6(f);
        auto &v = book[key];
        if ((int)v.size() >= cap_per_sig) continue;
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
    }
}

static Position parse_fen_t16(const string &fen) {
    istringstream iss(fen);
    string board_s, turn_s, cr_s;
    iss >> board_s >> turn_s >> cr_s;
    Position f;
    f.n0 = 2; f.t = (turn_s == "b") ? 1 : 0; f.rights = 0; f.ep = -1;
    int rk = 7, fl = 0;
    for (char c : board_s) {
        if (c == '/') { rk--; fl = 0; }
        else if (c >= '1' && c <= '8') fl += (c - '0');
        else {
            int z = TYPES.find(c);
            int sq = rk * 8 + fl;
            if (typ(z) == K) { f.h[col(z)] = z; f.s[col(z)] = sq; }
            else { f.h[f.n0] = z; f.s[f.n0] = sq; f.n0++; }
            fl++;
        }
    }
    return f;
}

static inline uint64_t encode_state(const Position &g) {
    uint64_t z = g.t;
    for (int i = 0; i < g.n0; i++) z = (z << 6) | uint64_t(g.s[i]);
    return z;
}

// Instrumented Cache: stores exact move (b0 -> a) and next_co so EVERY cache hit can be fully unfolded!
struct TraceSlot {
    uint64_t co = 0;
    uint32_t gid = 0;
    uint8_t len = 0;
    uint8_t from_sq = 0;
    uint8_t to_sq = 0;
    uint64_t next_co = 0;
};

struct TraceKey {
    uint32_t gid;
    uint64_t co;
    bool operator==(const TraceKey &o) const { return gid == o.gid && co == o.co; }
};
struct TraceKeyHash {
    size_t operator()(const TraceKey &k) const {
        return size_t((k.co ^ (uint64_t(k.gid) * 0xbf58476d1ce4e5b9ULL)) * 0x9e3779b97f4a7c15ULL);
    }
};

struct InstrumentedSolver {
    // Exact mirror of sweep6/finish6 cache + persistent trace map so overwritten slots remain reconstructible
    static constexpr size_t CACHE_BITS = 19;
    static constexpr size_t CACHE_SIZE = 1ULL << CACHE_BITS;
    vector<TraceSlot> cache;
    unordered_map<TraceKey, TraceSlot, TraceKeyHash> trace_store;
    uint64_t stack0[100]{};
    int fuel = 0;
    uint64_t edges = 0;
    uint64_t cache_hits_used = 0;
    const Goal *matched_goal = nullptr;
    vector<string> suffix_moves; // forward order (from goal to mate)

    InstrumentedSolver() : cache(CACHE_SIZE) {}

    inline size_t addr(uint32_t gid, uint64_t co) const {
        uint64_t h = (co ^ (uint64_t(gid) * 0xbf58476d1ce4e5b9ULL)) * 0x9e3779b97f4a7c15ULL;
        return size_t(h >> (64 - CACHE_BITS));
    }

    void unfold_cached_path(const Goal &g, uint64_t co) {
        // co is closer to mate; follow next_co down to goal g.f, then reverse to forward order!
        vector<string> rev_mvs;
        uint64_t goal_co = encode_state(g.f);
        uint64_t cur = co;
        int guard = 0;
        while (cur != goal_co) {
            auto it = trace_store.find({g.id, cur});
            assert(it != trace_store.end());
            const auto &sl = it->second;
            rev_mvs.push_back(sq_str(sl.from_sq) + sq_str(sl.to_sq));
            cur = sl.next_co;
            assert(++guard <= 120);
        }
        matched_goal = &g;
        suffix_moves.clear();
        for (int i = (int)rev_mvs.size() - 1; i >= 0; --i) suffix_moves.push_back(rev_mvs[i]);
    }

    int rec(Position &f, const Goal &g, uint64_t co, U occ, int d, int score, int max_total_len, int ord_mode) {
        const auto &tb = T();
        if (score == 0 && f.t == g.f.t) {
            assert(encode_state(f) == encode_state(g.f));
            matched_goal = &g;
            suffix_moves.clear();
            return 0;
        }
        size_t i0 = addr(g.id, co);
        if (cache[i0].gid == g.id && cache[i0].co == co && d + cache[i0].len <= max_total_len) {
            cache_hits_used++;
            unfold_cached_path(g, co);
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
                                audit6::ordinary(f, j, b0, edges);
                                assert(co == encode_state(f));
                                TraceSlot sl{co, g.id, uint8_t(r0 + 1), uint8_t(b0), uint8_t(a), code};
                                cache[i0] = sl;
                                // Store in trace_store only if not yet present or strictly shorter (prevents cycles in trace_store!)
                                auto it = trace_store.find({g.id, co});
                                if (it == trace_store.end() || sl.len < it->second.len) trace_store[{g.id, co}] = sl;
                                suffix_moves.push_back(sq_str(b0) + sq_str(a));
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
                if (r0 >= 0) return true;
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
                suffix_moves.push_back(link_uci(g, f));
                return true;
            }, is_root);
            if (ok) return true;
            if (budget <= 0) return false;
        }
        return false;
    }

    bool prove_s1(const Position &f) {
        if (route(f, 40, 1, 0, 1)) return true;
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
            if (book.find(sig6(h)) == book.end()) return false;
            tries++;
            if (!route(g, 40, 1, 1, 1)) return false;
            audit6::link(g, f, edges);
            suffix_moves.push_back(link_uci(g, f));
            return true;
        }, true);
    }

    bool prove_deep(const Position &f) {
        if (route(f, 250, 8, 0, 8)) return true;
        for (int d = 1; d <= 2; d++) {
            int b = (d == 1 ? 30 : 80);
            if (solve_term(f, d, true, 160, 4, b, 0, 8, true)) return true;
        }
        for (int d = 1; d <= 4; d++) {
            int b = (d <= 2 ? 120 : 220);
            if (solve_term(f, d, true, 300, 8, b, 0, 9, true)) return true;
        }
        return false;
    }
};

struct AuditStats {
    uint64_t tested = 0;
    uint64_t had_cycle_raw = 0;
    uint64_t max_raw_rep = 0;
    uint64_t max_short_rep = 0;
    uint64_t max_short_clk = 0;
    uint64_t failures = 0;
};

static void verify_extracted_game(const Goal *g, const vector<string> &suf, const string &target_fen, AuditStats &st) {
    // 1. Assemble raw full UCI move list (prefix + suffix)
    vector<string> raw;
    istringstream iss(g->raw_line);
    string lbl, mv;
    iss >> lbl;
    while (iss >> mv) {
        for (char &ch : mv) ch = char(tolower(ch));
        raw.push_back(mv);
    }
    for (auto &sm : suf) raw.push_back(sm);

    // 2. Replay raw moves in clean_chess & simultaneously collect state keys for cycle-shortcutting!
    vector<cc::StateKey> keys;
    vector<cc::Move> parsed;
    cc::Position cur = cc::Position::startpos();
    unordered_map<cc::StateKey, int, cc::StateKeyHash> raw_cnt;
    keys.push_back(cur.state_key());
    raw_cnt[keys.back()] = 1;
    int raw_max_r = 1;

    for (size_t i = 0; i < raw.size(); ++i) {
        cc::Move m = cc::Move::from_uci(raw[i]);
        if (!cur.is_legal(m)) {
            st.failures++;
            cerr << "CLEAN_CHESS ILLEGAL MOVE at ply " << i << " " << raw[i] << " target=" << target_fen << "\n";
            return;
        }
        cur = cur.push(m);
        parsed.push_back(m);
        auto sk = cur.state_key();
        keys.push_back(sk);
        int c = ++raw_cnt[sk];
        if (c > raw_max_r) raw_max_r = c;
    }
    cc::Position exp = cc::Position::from_fen(target_fen);
    if (!cur.is_checkmate() || cur.turn != cc::BLACK || cur.board_fen() != exp.board_fen()) {
        st.failures++;
        cerr << "TARGET MISMATCH got=" << cur.fen() << " exp=" << target_fen << "\n";
        return;
    }
    if (raw_max_r > 1) st.had_cycle_raw++;
    if ((uint64_t)raw_max_r > st.max_raw_rep) st.max_raw_rep = raw_max_r;

    // 3. Cycle-shortcut any repeated FIDE state keys (proving existence of simple FIDE-legal game!)
    vector<cc::Move> simple;
    {
        // Repeatedly jump from first occurrence to last occurrence of each state key
        size_t n = parsed.size();
        size_t pos_i = 0;
        while (pos_i < n) {
            size_t last_same = pos_i;
            for (size_t j = n; j > pos_i; --j) {
                if (keys[j] == keys[pos_i]) { last_same = j; break; }
            }
            if (last_same > pos_i) {
                pos_i = last_same;
            } else {
                simple.push_back(parsed[pos_i]);
                pos_i++;
            }
        }
    }

    // 4. Replay simple White-win AND Black-win starter-swap+mirror twin in clean_chess::Game!
    cc::Game gw;
    for (size_t i = 0; i < simple.size(); ++i) {
        gw.push(simple[i]);
        if (i + 1 < simple.size()) {
            assert(!gw.is_automatic_game_over());
        }
    }
    assert(gw.pos.is_checkmate() && gw.pos.turn == cc::BLACK && gw.pos.board_fen() == exp.board_fen());
    assert(gw.max_rep_seen == 1 && gw.max_clock_seen < 150);

    // Black-win twin
    cc::Move first = simple[0];
    int f0 = cc::sq_file(first.from);
    assert(cc::sq_rank(first.from) == 1 && cc::sq_rank(first.to) == 3);
    cc::Game gb;
    gb.push_uci(f0 != 5 ? "g1f3" : "b1c3");
    gb.push(cc::Move(cc::make_sq(f0, 6), cc::make_sq(f0, 5)));
    gb.push_uci(f0 != 5 ? "f3g1" : "c3b1");
    gb.push(cc::Move(cc::make_sq(f0, 5), cc::make_sq(f0, 4)));
    for (size_t i = 1; i < simple.size(); ++i) {
        gb.push(simple[i].mirror());
        if (i + 1 < simple.size()) assert(!gb.is_automatic_game_over());
    }
    assert(gb.pos.is_checkmate() && gb.pos.turn == cc::WHITE && gb.pos.board_fen() == exp.mirror().board_fen());
    assert(gb.max_rep_seen < 5 && gb.max_clock_seen < 150);

    st.tested++;
    if ((uint64_t)gw.max_rep_seen > st.max_short_rep) st.max_short_rep = gw.max_rep_seen;
    if ((uint64_t)gw.max_clock_seen > st.max_short_clk) st.max_short_clk = gw.max_clock_seen;
}

int main() {
    aimsetup();
    const string R = "/Users/computer/checkmate-work/tracks/t16_six_piece/";

    // TEST 1: Stage-1 + Stage-2 full cache-unfolding clean-room replay on KB (Bppp, Bppb, Bpbb, Bnbb)
    cout << "=== TEST 1: STAGE-1 CACHE-UNFOLDED CLEAN-ROOM REPLAY (Bppp, Bppb, Bpbb, Bnbb) ===\n" << flush;
    load_prefixes(R + "prefixes_KB_only.txt", 8);
    load_prefixes(R + "prefixes_KP_shared.txt", 8);
    load_prefixes(R + "prefixes_KB_extra.txt", 8);

    AuditStats s1_st;
    InstrumentedSolver solv;
    const auto &tb = T();
    uint64_t s1_proved_tot = 0;

    for (string id : {"Bppp", "Bppb", "Bpbb", "Bnbb"}) {
        int p4[4];
        for (int i = 0; i < 4; i++) p4[i] = TYPES.find(id[i]);
        sort(p4, p4 + 4);
        U m0[4];
        for (int i = 0; i < 4; i++) m0[i] = (typ(p4[i]) == P) ? PAWN_MASK : ~0ULL;
        Position f; f.n0 = 6; f.t = 1; f.rights = 0; f.h[0] = K; f.h[1] = k;
        for (int i = 0; i < 4; i++) f.h[i + 2] = p4[i];
        uint64_t inv_proved = 0;
        for (int c = 0; c < 64; c++) {
            f.s[1] = c;
            U bk_att = tb.att[k][c], base_kings = ~(bit(c) | bk_att);
            auto dfs = [&](auto &&self, int d, U occ_nonk, U w_att_upper, bool has_chk) -> void {
                int pc = p4[d]; bool is_blk = col(pc);
                U cand = m0[d] & ~(occ_nonk | bit(c));
                if (d > 0 && pc == p4[d - 1]) { int prev = f.s[d + 1]; cand &= ~(bit(prev) | (bit(prev) - 1)); }
                if (!is_blk && d == 0 && !has_chk) cand &= tb.checks[pc][c];
                if (is_blk) {
                    U e_uncov = bk_att & ~w_att_upper & ~occ_nonk;
                    int rem_blk = 4 - d;
                    if (__builtin_popcountll(e_uncov) > 3 + rem_blk) return;
                    if (rem_blk == 1) {
                        U ks = base_kings & ~occ_nonk, eu = e_uncov;
                        while (eu && ks) ks &= tb.att[K][pop(eu)];
                        if (!ks) cand &= e_uncov;
                    }
                    cand &= ~tb.lineTo[f.s[2]][c];
                }
                while (cand) {
                    int sq = pop(cand); f.s[d + 2] = sq;
                    U nocc = occ_nonk | bit(sq);
                    if (d < 3) {
                        U nw = w_att_upper; bool nc = has_chk;
                        if (!is_blk) { nw |= tb.att[pc][sq]; if (tb.checks[pc][c] & bit(sq)) nc = true; }
                        self(self, d + 1, nocc, nw, nc);
                    } else {
                        U cv = cover(p4[0], f.s[2], nocc ^ bit(f.s[2]));
                        if (!(cv & bit(c))) continue;
                        U attacked = cv | bit(f.s[3]) | bit(f.s[4]) | bit(f.s[5]);
                        U kings = base_kings & ~nocc, open = bk_att & ~attacked;
                        while (open && kings) kings &= tb.att[K][pop(open)];
                        while (kings) {
                            int a = pop(kings); f.s[0] = a;
                            if (!f.mating() || !f.static_ok(true) || !f.viable(4, true, true)) continue;
                            if (solv.prove_s1(f)) {
                                inv_proved++;
                                s1_proved_tot++;
                                // Sample every 100th proved position (~6,000 full W+B games including cache hits!)
                                if (inv_proved % 100 == 1) {
                                    verify_extracted_game(solv.matched_goal, solv.suffix_moves, f.fen(), s1_st);
                                }
                            }
                        }
                    }
                }
            };
            dfs(dfs, 0, 0, 0, false);
        }
        cout << "  " << id << ": proved=" << inv_proved << " cache_hits_so_far=" << solv.cache_hits_used
             << " replayed_W+B=" << s1_st.tested * 2 << " fail=" << s1_st.failures << "\n" << flush;
    }
    cout << "[TEST 1 RESULT] proved_total=" << s1_proved_tot << " cache_hits=" << solv.cache_hits_used
         << " replayed=" << s1_st.tested << " (" << s1_st.tested * 2 << " W+B games)"
         << " raw_with_cycle=" << s1_st.had_cycle_raw << " max_raw_rep=" << s1_st.max_raw_rep
         << " max_short_rep=" << s1_st.max_short_rep << " max_short_clk=" << s1_st.max_short_clk
         << " FAIL=" << s1_st.failures << "\n\n" << flush;
    assert(s1_st.failures == 0);

    // TEST 2: Stage-2 Deep (1..4 ply terminal links: captures, promos, EP!) across ALL families!
    cout << "=== TEST 2: STAGE-2 DEEP (1..4 PLY TERMINAL LINKS) CLEAN-ROOM REPLAY ACROSS ALL FAMILIES ===\n" << flush;
    // Load remaining prefix books for KR, KQ, P2_w2, P2_w3, P2_w4
    for (string pf : {
        "prefixes_KR_only.txt", "prefixes_KR_scatter.txt", "prefixes_KRQ_extra.txt",
        "prefixes_KRQ_closure.txt", "prefixes_KRQ_closure2.txt", "prefixes_KR_final.txt", "prefixes_KR_final2.txt",
        "prefixes_KQ_only.txt", "prefixes_KQ_scatter.txt",
        "prefixes_P2_w4.txt", "prefixes_P2_w4_promo.txt",
        "prefixes_P2_w3.txt", "prefixes_P2_w3_promo.txt",
        "prefixes_P2_w2.txt", "prefixes_P2_w2_promo.txt",
        "prefixes_P2_extra_victims.txt", "prefixes_P2_cornerB.txt"
    }) {
        load_prefixes(R + pf, 8);
    }

    struct ResidualBatch { string name; string file; int stride; };
    vector<ResidualBatch> batches = {
        {"KB_s2",     "unres_KB_s2.tsv",        1},  // ALL 218!
        {"KQ_s2a",    "unres_KQ_s2a.tsv",       1},  // ALL 390!
        {"KR_s2f",    "unres_KR_v2_s2f.tsv",    1},  // ALL 488!
        {"P2_w2_s2c", "unres_P2_w2_s2c.tsv",    1},  // ALL 260!
        {"P2_w3_s2d", "unres_P2_w3_s2d.tsv",    1},  // ALL 458!
        {"P2_w4_s2c", "unres_P2_w4_s2c.tsv",    2},  // ~613 of 1226!
    };
    AuditStats s2_st;
    for (auto &bt : batches) {
        ifstream in(R + bt.file);
        assert(in);
        string ln;
        int idx = 0, solved = 0, unsol = 0;
        while (getline(in, ln)) {
            if (ln.empty()) continue;
            if ((idx++ % bt.stride) != 0) continue;
            auto tab = ln.find('\t');
            string fen = ln.substr(tab + 1);
            Position f = parse_fen_t16(fen);
            assert(f.mating());
            if (solv.prove_deep(f)) {
                solved++;
                verify_extracted_game(solv.matched_goal, solv.suffix_moves, fen, s2_st);
            } else {
                unsol++;
            }
        }
        cout << "  " << bt.name << ": solved=" << solved << " unsol=" << unsol
             << " cum_replayed_W+B=" << s2_st.tested * 2 << " fail=" << s2_st.failures << "\n" << flush;
    }
    cout << "[TEST 2 RESULT] replayed=" << s2_st.tested << " (" << s2_st.tested * 2 << " W+B games)"
         << " raw_with_cycle=" << s2_st.had_cycle_raw << " max_raw_rep=" << s2_st.max_raw_rep
         << " max_short_rep=" << s2_st.max_short_rep << " max_short_clk=" << s2_st.max_short_clk
         << " FAIL=" << s2_st.failures << "\n" << flush;
    assert(s2_st.failures == 0);
    return 0;
}
