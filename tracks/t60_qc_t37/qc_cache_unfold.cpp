// SA-60 Live Cache-Unfolding & Hostile-Path Clean-Room Replay Audit
// Instruments SA-37's EXACT prove_gen.cpp caching logic (cache[i0] == key && d + len_cache[i0] <= 90)
// to store the exact cached move transition, unfolds EVERY sampled cached proof (including cache hits!)
// into a complete startpos-to-mate FIDE game, and replays BOTH White-win & Black-win games in clean_chess.hpp!
#ifdef NDEBUG
#error "Assertions MUST be enabled!"
#endif

#include "/Users/computer/checkmate-work/tracks/t20_cleanroom_qc/clean_chess.hpp"
#include "/Users/computer/checkmate-work/tracks/t37_six_piece_kb2/chess6.hpp"
#include <algorithm>
#include <fstream>
#include <iostream>
#include <map>
#include <sstream>
#include <string>
#include <unordered_map>
#include <vector>

using namespace c6;

// Reproduce prove_gen.cpp's Aim / canonical_sig / encode_pos / Goal / cache EXACTLY,
// adding ONLY a shadow table `cache_step[i0]` recording (j, b0, g.id) so we can UNFOLD live cache hits!
struct Aim { U moves[3]; int dist; };
static Aim prep[13][64][64];

static void setup_aim() {
    setup_tables();
    std::memset(prep, 0, sizeof(prep));
    for (int h = 1; h <= 12; h++) {
        for (int d = 0; d < 64; d++) {
            auto p0 = prep[h][d];
            int ds[64]; std::fill(ds, ds + 64, 99); ds[d] = 0;
            U m = bit(d);
            for (int z = 1; z < 10; z++) {
                U a = m; while (a) { int v = pop(a); m |= att[h][v]; }
                for (int i = 0; i < 64; i++) if (m & bit(i)) ds[i] = std::min(ds[i], z);
            }
            for (int i = 0; i < 64; i++) {
                if (typ(h) == P) {
                    int diff = (i - d) * (h == P ? 1 : -1);
                    p0[i].dist = (diff < 0 || (diff & 7)) ? 99 : (diff >> 3);
                    if (diff > 0 && !(diff & 7) && (bit(i) & PAWN_MASK))
                        p0[i].moves[0] = bit(i + (h == P ? -8 : 8));
                } else {
                    p0[i].dist = ds[i];
                    U z = att[h][i];
                    while (z) {
                        int v = pop(z);
                        int delta = ds[v] - ds[i] + 1;
                        if (delta >= 0 && delta <= 2) p0[i].moves[delta] |= bit(v);
                    }
                }
            }
        }
    }
}

static inline int piece_token(const Position &f, int j) {
    int pc = f.h[j], sq = f.s[j];
    return pc * 16 + (typ(pc) == P ? (sq & 7) : typ(pc) == B ? (((sq >> 3) + (sq & 7)) & 1) : f.locked(j) ? (sq & 7) + 1 : 0);
}

static inline uint64_t canonical_sig(Position &f) {
    int tags[16];
    for (int j = 2; j < f.n0; j++) {
        tags[j] = piece_token(f, j);
        for (int i = j; i > 2 && (tags[i] < tags[i - 1] || (tags[i] == tags[i - 1] && f.s[i] < f.s[i - 1])); i--) {
            std::swap(tags[i], tags[i - 1]); std::swap(f.s[i], f.s[i - 1]); std::swap(f.h[i], f.h[i - 1]);
            if (f.ep == i) f.ep = i - 1; else if (f.ep == i - 1) f.ep = i;
        }
    }
    uint64_t ans = f.rights;
    for (int i = 2; i < f.n0; i++) ans = (ans << 8) + tags[i];
    return ans;
}

static inline uint64_t encode_pos(const Position &g) {
    uint64_t z = g.t;
    for (int i = 0; i < g.n0; i++) z = (z << 6) | g.s[i];
    return z;
}

struct Goal {
    int id;
    int line_idx;
    Position f;
    Aim *a[10];
    bool frozen[10];
};

static std::vector<std::string> prefix_lines;
static std::unordered_map<uint64_t, std::vector<Goal>> book;

static void load_prefixes_cleanroom(const std::string &path) {
    std::ifstream in(path);
    assert(in.is_open());
    std::string ln;
    int loaded = 0;
    while (std::getline(in, ln)) {
        if (ln.empty()) continue;
        std::istringstream iss(ln);
        std::string lbl, mv;
        iss >> lbl;
        clean_chess::Game cg;
        while (iss >> mv) {
            for (char &c : mv) c = (char)std::tolower((unsigned char)c);
            cg.push_uci(mv);
        }
        assert(!cg.is_automatic_game_over() && !cg.pos.has_legal_en_passant() && cg.pos.halfmove_clock <= 50);
        Position f;
        f.t = (cg.pos.turn == clean_chess::BLACK) ? 1 : 0;
        f.rights = 0;
        if (cg.pos.castling & clean_chess::CR_WQ) f.rights |= 1;
        if (cg.pos.castling & clean_chess::CR_WK) f.rights |= 2;
        if (cg.pos.castling & clean_chess::CR_BQ) f.rights |= 4;
        if (cg.pos.castling & clean_chess::CR_BK) f.rights |= 8;
        f.n0 = 2; f.h[0] = K; f.h[1] = k;
        for (int sq = 0; sq < 64; ++sq) {
            if (!cg.pos.has_piece(sq)) continue;
            auto pt = cg.pos.piece_type_at(sq);
            auto cc = cg.pos.color_at(sq);
            char ch = clean_chess::piece_char(cc, pt);
            int z = TYPES.find(ch);
            if (typ(z) == K) f.s[col(z)] = sq;
            else { f.h[f.n0] = z; f.s[f.n0] = sq; f.n0++; }
        }
        if (f.n0 > 7) continue;
        uint64_t key = canonical_sig(f);
        int line_idx = (int)prefix_lines.size();
        prefix_lines.push_back(ln);
        Goal g; g.id = ++loaded; g.line_idx = line_idx; g.f = f;
        for (int j = 0; j < f.n0; j++) { g.a[j] = prep[f.h[j]][f.s[j]]; g.frozen[j] = f.locked(j); }
        book[key].push_back(g);
    }
    std::cout << "Loaded " << loaded << " clean-room verified prefixes across " << book.size() << " sigs.\n";
}

constexpr unsigned NCACHE = 1 << 20;
static inline unsigned cache_addr(uint64_t w) { return (unsigned)((w * 0x9e3779b97f4a7c15ULL) >> (64 - 20)); }

struct UnfoldingSolver {
    std::vector<uint64_t> cache;
    std::vector<uint8_t> len_cache;
    // Shadow exact move list for EVERY cached key so we can unfold exact cached tails!
    std::unordered_map<uint64_t, std::vector<std::string>> shadow_tail;
    uint64_t stack0[98];
    int fuel = 0, effort = 0, breadth = 0;
    int matched_prefix_line = -1;
    bool hit_cache_this_solve = false;
    std::vector<std::string> full_suffix; // forward moves from matched prefix to target mate!

    UnfoldingSolver() : cache(NCACHE, 0), len_cache(NCACHE, 0) {}

    int rec(Position &f, const Goal &g, uint64_t co, U occ, int d, int score, bool king_first,
            std::vector<std::string> &path_out) {
        if (score == 0 && f.t == g.f.t) {
            assert(encode_pos(f) == encode_pos(g.f));
            matched_prefix_line = g.line_idx;
            path_out.clear();
            return 0;
        }
        int shift = 6 * f.n0 + 1;
        uint64_t key = (uint64_t(g.id) << shift) | co;
        unsigned i0 = cache_addr(key);
        if (cache[i0] == key && d + len_cache[i0] <= 90) {
            hit_cache_this_solve = true;
            matched_prefix_line = g.line_idx;
            auto it = shadow_tail.find(key);
            assert(it != shadow_tail.end() && (int)it->second.size() == len_cache[i0]);
            path_out = it->second;
            return len_cache[i0];
        }
        if (d >= 64 || fuel <= 0) return -1;
        for (int j = d - 4; j >= 0; j -= 2) if (stack0[j] == co) return -1;
        stack0[d] = co;
        --fuel;
        int t = f.t, mover = 1 - t;
        for (int kind = 0; kind < 3; kind++) {
            for (int step_j = 0; step_j < f.n0; step_j++) {
                int j = king_first ? step_j : (f.n0 - 1 - step_j);
                if (col(f.h[j]) != mover || g.frozen[j]) continue;
                int a = f.s[j];
                U poss = g.a[j][a].moves[kind] & ~occ;
                while (poss) {
                    int b0 = pop(poss);
                    if (lineTo[a][b0] & occ) continue;
                    U occ2 = occ ^ bit(a) ^ bit(b0);
                    f.s[j] = b0;
                    bool good = true;
                    for (int l = 0; l < f.n0; l++) {
                        if (col(f.h[l]) == mover && hits(f.h[l], f.s[l], f.s[t], occ2)) { good = false; break; }
                    }
                    if (good) {
                        f.t = mover;
                        uint64_t code = co ^ (uint64_t(a ^ b0) << ((f.n0 - j - 1) * 6)) ^ (1ULL << (6 * f.n0));
                        int r0 = rec(f, g, code, occ2, d + 1, score + kind - 1, king_first, path_out);
                        f.s[j] = a; f.t = t;
                        if (r0 >= 0) {
                            path_out.push_back(sq_name(b0) + sq_name(a));
                            cache[i0] = key;
                            len_cache[i0] = (uint8_t)(r0 + 1);
                            shadow_tail[key] = path_out;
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

    bool route(Position f, int limit, int tries) {
        if (f.ep != -1 || f.n0 > 7) return false;
        uint64_t id = canonical_sig(f);
        auto it = book.find(id);
        if (it == book.end()) return false;
        const auto &vec = it->second;
        int cands[64], scores[64], nc = 0;
        for (size_t k0 = 0; k0 < vec.size() && nc < 64; k0++) {
            const auto &g = vec[k0];
            int sc = 0;
            for (int i = 0; i < f.n0; i++) sc += g.a[i][f.s[i]].dist;
            if (sc >= 90) continue;
            cands[nc] = (int)k0; scores[nc] = sc; nc++;
        }
        int take = std::min(nc, tries);
        for (int a = 0; a < take; a++) {
            int best = a;
            for (int b = a + 1; b < nc; b++) if (scores[b] < scores[best]) best = b;
            std::swap(cands[a], cands[best]); std::swap(scores[a], scores[best]);
            const auto &g = vec[cands[a]];
            fuel = limit;
            if (rec(f, g, encode_pos(f), f.occ(), 0, scores[a], false, full_suffix) >= 0) return true;
            fuel = limit;
            if (rec(f, g, encode_pos(f), f.occ(), 0, scores[a], true, full_suffix) >= 0) return true;
        }
        return false;
    }

    static std::string make_link_uci(const Position &u, const Position &v) {
        int j = 0;
        while (j < v.n0 && u.s[j] == v.s[j]) j++;
        assert(j < v.n0);
        std::string mv = sq_name(u.s[j]) + sq_name(v.s[j]);
        if (u.h[j] != v.h[j]) {
            char pr = TYPES[v.h[j]];
            if (pr >= 'A' && pr <= 'Z') pr = char(pr - 'A' + 'a');
            mv += pr;
        }
        return mv;
    }

    bool findit(const Position &f, int d, bool top, int limit, int tries, bool allow_all_caps) {
        if (--breadth <= 0 || effort <= 0 || !f.static_ok()) return false;
        if (d == 0) {
            if (f.ep != -1) return false;
            Position h = f;
            if (book.find(canonical_sig(h)) == book.end()) return false;
            --effort;
            return route(f, limit, tries);
        }
        for (int pass = 0; pass <= 1; pass++) {
            bool ok = f.reverse([&](const Position &g) {
                if (breadth <= 0 || effort <= 0 || g.n0 > 7) return false;
                int goal = 0;
                if (g.n0 > f.n0) {
                    if (!allow_all_caps && typ(g.h[f.n0]) != N && g.ep < 0) return false;
                    goal = 1;
                    for (int j = 2; j < f.n0; j++) if (g.s[j] != f.s[j] && typ(g.h[j]) == P) goal = 0;
                }
                if (goal != pass) return false;
                if (!findit(g, d - 1, false, limit, tries, allow_all_caps)) return false;
                full_suffix.push_back(make_link_uci(g, f));
                return true;
            }, top);
            if (ok) return true;
            if (effort <= 0) return false;
        }
        return false;
    }

    bool prove_one(const Position &f, int max_dep, int limit, int tries, int budget, bool allow_all_caps) {
        for (int d = 0; d <= max_dep; d++) {
            effort = budget; breadth = 100000;
            hit_cache_this_solve = false;
            matched_prefix_line = -1;
            full_suffix.clear();
            if (findit(f, d, true, limit, tries, allow_all_caps)) return true;
        }
        return false;
    }
};

// Cycle-shortcutting on FIDE StateKey (preserving move 1 starter-swap!)
static std::vector<std::string> shortcut_cycles(const std::vector<std::string> &moves, int &raw_max_rep, int &raw_max_hm) {
    clean_chess::Game g;
    raw_max_rep = 1; raw_max_hm = 0;
    std::vector<clean_chess::StateKey> keys;
    std::vector<std::string> kept;
    keys.push_back(g.pos.state_key());
    for (const auto &u : moves) {
        g.push_uci(u);
        raw_max_rep = std::max(raw_max_rep, g.max_rep_seen);
        raw_max_hm = std::max(raw_max_hm, (int)g.pos.halfmove_clock);
        auto k = g.pos.state_key();
        // Check if k already in keys[1..] (never shortcut past move 0)
        auto it = std::find(keys.begin() + 1, keys.end(), k);
        if (it != keys.end()) {
            size_t idx = (size_t)(it - keys.begin());
            keys.resize(idx + 1);
            kept.resize(idx);
        } else {
            keys.push_back(k);
            kept.push_back(u);
        }
    }
    return kept;
}

static bool verify_wb_in_clean_chess(const std::vector<std::string> &moves, const std::string &exp_fen,
                                     int &out_hm, int &out_rep) {
    auto replay = [&](const std::vector<std::string> &seq, clean_chess::Game &g) -> bool {
        g = clean_chess::Game();
        for (size_t i = 0; i < seq.size(); ++i) {
            if (g.is_automatic_game_over()) return false;
            auto m = clean_chess::Move::from_uci(seq[i]);
            if (!g.pos.is_legal(m)) return false;
            g.push(m);
            if (i + 1 < seq.size()) {
                if (g.is_automatic_game_over() || g.pos.halfmove_clock >= 150 || g.current_repetition_count() >= 5)
                    return false;
            }
        }
        return g.pos.is_checkmate() && g.pos.halfmove_clock <= 150;
    };
    clean_chess::Game gw, gb;
    if (!replay(moves, gw)) return false;
    auto exp = clean_chess::Position::from_fen(exp_fen);
    if (gw.pos.board_fen() != exp.board_fen() || gw.pos.turn != exp.turn || gw.pos.castling != exp.castling) return false;
    char f0 = moves[0][0];
    std::vector<std::string> bm = {"g1f3", std::string(1, f0) + "7" + f0 + "6", "f3g1", std::string(1, f0) + "6" + f0 + "5"};
    for (size_t i = 1; i < moves.size(); ++i) bm.push_back(clean_chess::Move::from_uci(moves[i]).mirror().to_uci());
    if (!replay(bm, gb)) return false;
    auto mir = gb.pos.mirror();
    if (gb.pos.turn != clean_chess::WHITE || mir.board_fen() != gw.pos.board_fen() || mir.castling != gw.pos.castling) return false;
    out_hm = std::max(gw.max_clock_seen, gb.max_clock_seen);
    out_rep = std::max(gw.max_rep_seen, gb.max_rep_seen);
    return true;
}

int main() {
    setup_aim();
    const std::string t37 = "/Users/computer/checkmate-work/tracks/t37_six_piece_kb2/";
    load_prefixes_cleanroom(t37 + "prefixes_kpb_clean_verified.txt");

    UnfoldingSolver solver;
    std::vector<std::pair<std::string, std::string>> test_bins = {
        {"PPPB", t37 + "surv_kpb21/w4_PPPB.bin"},
        {"PPBp", t37 + "surv_kpb21/w3_PPBp.bin"},
        {"BPpp", t37 + "surv/BPpp.bin"},
        {"BPrr", t37 + "surv/BPrr.bin"}
    };

    long long total_proved = 0, total_cache_hits = 0, total_unfolded = 0, total_fail = 0;
    long long raw_cycles = 0;
    int max_raw_rep = 0, max_raw_hm = 0, max_short_rep = 0, max_short_hm = 0;

    for (const auto &[id, path] : test_bins) {
        std::ifstream in(path, std::ios::binary | std::ios::ate);
        size_t bytes = in.tellg(); in.seekg(0);
        size_t npos = bytes / sizeof(uint64_t);
        std::vector<uint64_t> data(npos);
        in.read(reinterpret_cast<char *>(data.data()), bytes);

        int p0 = TYPES.find(id[0]), p1 = TYPES.find(id[1]), p2 = TYPES.find(id[2]), p3 = TYPES.find(id[3]);
        Position f; f.n0 = 6; f.t = 1;
        f.h[0] = K; f.h[1] = k; f.h[2] = p0; f.h[3] = p1; f.h[4] = p2; f.h[5] = p3;

        // Run first 25,000 positions (or all if smaller) to warm cache heavily, and unfold every 10th proved + ALL cache hits up to 1,500 per inventory!
        size_t lim = std::min<size_t>(npos, 25000);
        long long inv_proved = 0, inv_hits = 0, inv_unfold = 0, inv_fail = 0;
        for (size_t idx = 0; idx < lim; ++idx) {
            uint64_t code = data[idx];
            for (int k0 = 0; k0 < 6; k0++) f.s[k0] = (code >> (6 * k0)) & 63;
            f.rights = (code >> 36) & 15;
            if (!solver.prove_one(f, 2, 120, 4, 16, false)) continue;
            inv_proved++;
            if (solver.hit_cache_this_solve) inv_hits++;
            // Unfold & clean-room replay first 1500 cache hits + every 50th proved (and ALL retained-rights mates!)
            bool should_check = (f.rights != 0) || (solver.hit_cache_this_solve && inv_unfold < 1500) || (inv_proved % 50 == 0);
            if (!should_check) continue;

            std::vector<std::string> full_moves;
            std::istringstream ps(prefix_lines[solver.matched_prefix_line]);
            std::string lbl, mv; ps >> lbl;
            while (ps >> mv) {
                for (char &ch : mv) ch = (char)std::tolower((unsigned char)ch);
                full_moves.push_back(mv);
            }
            for (const auto &wm : solver.full_suffix) full_moves.push_back(wm);

            int rrep = 0, rhm = 0;
            auto sc_moves = shortcut_cycles(full_moves, rrep, rhm);
            if (sc_moves.size() < full_moves.size()) raw_cycles++;
            max_raw_rep = std::max(max_raw_rep, rrep);
            max_raw_hm = std::max(max_raw_hm, rhm);

            int shm = 0, srep = 0;
            bool ok = verify_wb_in_clean_chess(sc_moves, f.to_fen(), shm, srep);
            max_short_hm = std::max(max_short_hm, shm);
            max_short_rep = std::max(max_short_rep, srep);
            inv_unfold++;
            if (!ok) {
                inv_fail++;
                std::cout << "  UNFOLD FAIL in " << id << " idx=" << idx << " fen=" << f.to_fen() << "\n";
            }
        }
        total_proved += inv_proved; total_cache_hits += inv_hits;
        total_unfolded += inv_unfold; total_fail += inv_fail;
        std::cout << "UNFOLD [" << id << "]: scanned=" << lim << " proved=" << inv_proved
                  << " cache_hits=" << inv_hits << " unfolded_replayed=" << inv_unfold
                  << " (W+B=" << (2 * inv_unfold) << ") FAIL=" << inv_fail << "\n";
    }
    std::cout << "=== LIVE CACHE-UNFOLDING SUMMARY ===\n"
              << "total_proved=" << total_proved << " total_cache_hits=" << total_cache_hits
              << " total_unfolded=" << total_unfolded << " (W+B=" << (2 * total_unfolded) << " games)"
              << " FAIL=" << total_fail << " raw_cycles=" << raw_cycles
              << " max_raw_rep=" << max_raw_rep << " max_raw_hm=" << max_raw_hm
              << " max_short_rep=" << max_short_rep << " max_short_hm=" << max_short_hm << "\n";
    return total_fail ? 1 : 0;
}
