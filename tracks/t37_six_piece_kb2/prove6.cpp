#ifdef NDEBUG
#error "Assertions MUST be enabled for verification!"
#endif

#include "chess6.hpp"
#include <omp.h>
#include <atomic>
#include <chrono>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <map>
#include <set>
#include <sstream>
#include <unordered_map>

using namespace c6;
namespace fs = std::filesystem;

// ============================================================================
// INDEPENDENT FILE-MAJOR COORDINATE VERIFIER (completely separate from bitboards)
// a1 = 0, a2 = 1, ..., h8 = 63 (file * 8 + rank)
// ============================================================================
namespace audit {

inline int sgn(int x) { return (x > 0) - (x < 0); }
inline int cv(int sq_rm) { return (sq_rm & 7) * 8 + (sq_rm >> 3); }
inline int at_fm(const std::string &w, size_t i = 0) {
    int f = w.at(i) - 'a', r = w.at(i + 1) - '1';
    assert(f >= 0 && f < 8 && r >= 0 && r < 8);
    return f * 8 + r;
}
inline std::string sq_fm(int z) { return std::string(1, char('a' + z / 8)) + char('1' + z % 8); }
inline bool is_black_ch(char c) { return c >= 'a' && c <= 'z'; }
inline int wing_fm(int d) { return d == 0 ? 1 : d == 56 ? 2 : d == 7 ? 4 : d == 63 ? 8 : 0; }

inline bool geom_fm(char h, int s, int d) {
    int df = d / 8 - s / 8, dr = d % 8 - s % 8;
    if (s == d) return false;
    switch (h) {
        case 'P': return dr == 1 && std::abs(df) == 1;
        case 'p': return dr == -1 && std::abs(df) == 1;
        case 'N': case 'n': return std::abs(df * dr) == 2;
        case 'B': case 'b': return std::abs(df) == std::abs(dr);
        case 'R': case 'r': return df * dr == 0;
        case 'Q': case 'q': return df * dr == 0 || std::abs(df) == std::abs(dr);
        case 'K': case 'k': return std::max(std::abs(df), std::abs(dr)) == 1;
    }
    return false;
}

struct Board {
    char b[64] = {};
    int king[2] = {32, 39};
    int rights = 15, t = 0, clock = 0, plies = 0;

    bool clear(int s, int d) const {
        int hop = 8 * sgn(d / 8 - s / 8) + sgn(d % 8 - s % 8);
        for (int v = s + hop; v != d; v += hop) if (b[v]) return false;
        return true;
    }
    bool attacks(int s, int d) const {
        return geom_fm(b[s], s, d) && (b[s] == 'n' || b[s] == 'N' || clear(s, d));
    }
    bool in_check(int side) const {
        for (int j = 0; j < 64; j++) {
            if (b[j] && is_black_ch(b[j]) != side && attacks(j, king[side])) return true;
        }
        return false;
    }
    bool shape(int s, int d) const {
        if (s == d || !b[s]) return false;
        if (b[d] && (is_black_ch(b[s]) == is_black_ch(b[d]) || b[d] == 'k' || b[d] == 'K')) return false;
        if ((b[s] == 'P' || b[s] == 'p') && !b[d]) {
            int a = (b[s] == 'P') ? 1 : -1;
            return s / 8 == d / 8 && (d - s == a || (s % 8 == (a == 1 ? 1 : 6) && d - s == 2 * a && !b[s + a]));
        }
        return attacks(s, d);
    }
    void play(const std::string &m, bool finalMate = false) {
        int s = at_fm(m, 0), d = at_fm(m, 2);
        char h = b[s];
        assert(h && is_black_ch(h) == t);
        bool is_ep_cap = ((h == 'P' || h == 'p') && !b[d] && s / 8 != d / 8);
        if (is_ep_cap) {
            int vic = (d / 8) * 8 + (s % 8);
            assert(b[vic] == (t ? 'P' : 'p'));
            b[vic] = 0;
        }
        clock = (!b[d] && !is_ep_cap && h != 'p' && h != 'P') ? clock + 1 : 0;
        plies++;
        assert(clock < 150 || (finalMate && clock == 150));
        if ((h == 'K' || h == 'k') && s == 32 + t * 7 && std::abs(s - d) == 16 && d % 8 == s % 8) {
            int a = (d < s ? 0 : 56) + t * 7, mid = (s + d) / 2;
            assert(b[a] == (t ? 'r' : 'R') && (rights & wing_fm(a)) && clear(a, s) && !in_check(t));
            b[s] = 0; b[mid] = h; king[t] = mid;
            assert(!in_check(t));
            b[mid] = b[a]; b[a] = 0;
        } else if (!is_ep_cap) {
            assert(shape(s, d));
        } else {
            assert(geom_fm(h, s, d));
        }
        rights &= ~(wing_fm(s) | wing_fm(d));
        if (h == 'K' || h == 'k') { king[t] = d; rights &= (t ? 3 : 12); }
        if ((h == 'P' || h == 'p') && (d % 8 == 7 || d % 8 == 0)) {
            assert(m.size() == 5);
            char pr = m[4];
            if (t == 0 && pr >= 'a' && pr <= 'z') pr = char(pr - 'a' + 'A');
            if (t == 1 && pr >= 'A' && pr <= 'Z') pr = char(pr - 'A' + 'a');
            assert(std::string("NBRQnbrq").find(pr) != std::string::npos && is_black_ch(pr) == t);
            h = pr;
        } else {
            assert(m.size() == 4);
        }
        b[s] = 0; b[d] = h;
        assert(!in_check(t));
        t ^= 1;
    }
    void initial() {
        for (int f = 0; f < 8; f++) {
            b[f * 8] = "RNBQKBNR"[f];
            b[f * 8 + 1] = 'P';
            b[f * 8 + 6] = 'p';
            b[f * 8 + 7] = "rnbqkbnr"[f];
        }
    }
    bool operator==(const Board &o) const {
        return std::equal(b, b + 64, o.b) && t == o.t && rights == o.rights;
    }
};

Board convert(const Position &f) {
    Board w; w.t = f.t; w.rights = f.rights;
    for (int i = 0; i < f.n0; i++) {
        int v = cv(f.s[i]);
        assert(!w.b[v]);
        w.b[v] = TYPES[f.h[i]];
        if (i < 2) w.king[i] = v;
    }
    return w;
}

Board replay_prefix(const std::string &line, std::vector<std::string> *moves_out = nullptr) {
    std::istringstream in(line);
    std::string label, m;
    in >> label >> m;
    Board a; a.initial();
    Board d = a; d.t = 1;
    int x = at_fm(m);
    assert(x % 8 == 1 && m.substr(2) == sq_fm(x + 2));
    // Verify starter-swap lemma on move 1 (g8f6, f2f3, f6g8, f3f4 == f2f4)
    d.play("g8f6");
    d.play(sq_fm(x) + sq_fm(x + 1));
    d.play("f6g8");
    d.play(sq_fm(x + 1) + sq_fm(x + 2));
    a.play(m);
    assert(a == d && a.clock == d.clock);
    if (moves_out) moves_out->push_back(m);
    std::string last_m = m;
    while (in >> m) {
        a.play(m);
        if (moves_out) moves_out->push_back(m);
        last_m = m;
    }
    // Verify no legal en passant at endpoint: if last move was double pawn push, ensure no adjacent enemy pawn could capture legally
    int ls = at_fm(last_m, 0), ld = at_fm(last_m, 2);
    char lh = a.b[ld];
    if ((lh == 'P' || lh == 'p') && std::abs(ld - ls) == 2 && ld / 8 == ls / 8) {
        int ep_sq = (ls + ld) / 2;
        char opp_p = (lh == 'P') ? 'p' : 'P';
        for (int df : {-1, 1}) {
            int nf = ld / 8 + df;
            if (nf < 0 || nf >= 8) continue;
            int from = nf * 8 + (ld % 8);
            if (a.b[from] == opp_p) {
                Board test = a;
                test.b[from] = 0; test.b[ld] = 0; test.b[ep_sq] = opp_p;
                assert(test.in_check(a.t) && "Prefix ended with legal en passant!");
            }
        }
    }
    return a;
}

inline void ordinary(const Position &f, int j, int origin, long long &edges) {
    ++edges;
    int t = 1 - f.t, v = cv(f.s[j]), a = cv(origin);
    char h = TYPES[f.h[j]];
    assert(is_black_ch(h) == t);
    if (h == 'P' || h == 'p') assert(v - a == (t ? -1 : 1) && v / 8 == a / 8 && v % 8 >= 1 && v % 8 <= 6);
    else assert(geom_fm(h, a, v));
    if (h == 'K' || h == 'k') assert(!(f.rights & (3 << (t * 2))));
    assert(!(f.rights & (wing_fm(a) | wing_fm(v))));
    Board w = convert(f);
    assert(!w.b[a]);
    if (h != 'N' && h != 'n') assert(w.clear(a, v));
    for (int i = 0; i < f.n0; i++) {
        if (is_black_ch(TYPES[f.h[i]]) != t) assert(!w.attacks(cv(f.s[i]), w.king[t]));
    }
}

inline std::string link(const Position &u, const Position &v, long long &edges) {
    ++edges;
    int j = 0;
    while (j < v.n0 && u.s[j] == v.s[j]) j++;
    assert(j < v.n0);
    Board w = convert(u);
    int a = cv(u.s[j]), d = cv(v.s[j]);
    std::string mv = sq_name(u.s[j]) + sq_name(v.s[j]);
    if (u.h[j] != v.h[j]) {
        char pr = TYPES[v.h[j]];
        if (pr >= 'A' && pr <= 'Z') pr = char(pr - 'A' + 'a');
        mv += pr;
    }
    if (u.ep >= 0) {
        int victim = cv(u.s[u.ep]);
        assert(typ(u.h[j]) == P && typ(u.h[u.ep]) == P && col(u.h[u.ep]) != u.t);
        assert(victim % 8 == (u.t ? 3 : 4) && victim == d + (u.t ? 1 : -1) && !w.b[d] && w.attacks(a, d));
    }
    if (v.ep >= 0) assert(v.ep == j && typ(u.h[j]) == P && std::abs(a - d) == 2);
    w.play(mv);
    assert(w == convert(v));
    return mv;
}

}  // namespace audit

// ============================================================================
// QUIET ROUTER + MULTI-PLY RETRACTION PROVER
// ============================================================================
struct Aim {
    U moves[3];
    int dist;
};
Aim prep[13][64][64];

void setup_aim() {
    setup_tables();
    std::memset(prep, 0, sizeof(prep));
    for (int h = 1; h <= 12; h++) {
        for (int d = 0; d < 64; d++) {
            auto p0 = prep[h][d];
            int ds[64];
            std::fill(ds, ds + 64, 99);
            ds[d] = 0;
            U m = bit(d);
            for (int z = 1; z < 10; z++) {
                U a = m;
                while (a) { int v = pop(a); m |= att[h][v]; }
                for (int i = 0; i < 64; i++) if (m & bit(i)) ds[i] = std::min(ds[i], z);
            }
            for (int i = 0; i < 64; i++) {
                if (typ(h) == P) {
                    int diff = (i - d) * (h == P ? 1 : -1);
                    p0[i].dist = (diff < 0 || (diff & 7)) ? 99 : (diff >> 3);
                    if (diff > 0 && !(diff & 7) && (bit(i) & PAWN_MASK)) {
                        p0[i].moves[0] = bit(i + (h == P ? -8 : 8));
                    }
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

inline int piece_token(const Position &f, int j) {
    int pc = f.h[j], sq = f.s[j];
    return pc * 16 + (typ(pc) == P ? (sq & 7) : typ(pc) == B ? (((sq >> 3) + (sq & 7)) & 1) : f.locked(j) ? (sq & 7) + 1 : 0);
}

// Canonical sort with square tie-break so identical same-file pawns NEVER cross!
inline uint64_t canonical_sig(Position &f) {
    int tags[16];
    for (int j = 2; j < f.n0; j++) {
        tags[j] = piece_token(f, j);
        for (int i = j; i > 2 && (tags[i] < tags[i - 1] || (tags[i] == tags[i - 1] && f.s[i] < f.s[i - 1])); i--) {
            std::swap(tags[i], tags[i - 1]);
            std::swap(f.s[i], f.s[i - 1]);
            std::swap(f.h[i], f.h[i - 1]);
            if (f.ep == i) f.ep = i - 1;
            else if (f.ep == i - 1) f.ep = i;
        }
    }
    uint64_t ans = f.rights;
    for (int i = 2; i < f.n0; i++) ans = (ans << 8) + tags[i];
    return ans;
}

inline uint64_t encode_pos(const Position &g) {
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

std::vector<std::string> prefix_lines;
std::unordered_map<uint64_t, std::vector<Goal>> book;

void load_prefixes(const std::string &path) {
    std::ifstream in(path);
    assert(in.is_open());
    std::string ln;
    int loaded = 0;
    while (std::getline(in, ln)) {
        if (ln.empty()) continue;
        auto b = audit::replay_prefix(ln);
        assert(b.clock <= 50);
        Position f;
        f.t = b.t; f.rights = b.rights; f.n0 = 2;
        f.h[0] = K; f.h[1] = k;
        for (int i = 0; i < 64; i++) {
            if (!b.b[i]) continue;
            int z = TYPES.find(b.b[i]);
            int sq_rm = (i % 8) * 8 + (i / 8);
            if (typ(z) == K) f.s[col(z)] = sq_rm;
            else {
                f.h[f.n0] = z;
                f.s[f.n0] = sq_rm;
                f.n0++;
            }
        }
        assert(!f.chk(1 - f.t));
        if (f.n0 > 7) continue;
        uint64_t key = canonical_sig(f);
        int line_idx = (int)prefix_lines.size();
        prefix_lines.push_back(ln);
        Goal g;
        g.id = ++loaded;
        assert(g.id < (1 << 20)); // safely fits in 21 bits even for 7-piece positions!
        g.line_idx = line_idx;
        g.f = f;
        for (int j = 0; j < f.n0; j++) {
            g.a[j] = prep[f.h[j]][f.s[j]];
            g.frozen[j] = f.locked(j);
        }
        book[key].push_back(g);
    }
    std::cout << "Loaded & audit-replayed " << loaded << " verified prefixes across " << book.size() << " signatures.\n";
}

constexpr unsigned NCACHE = 1 << 20;  // 1M slots per thread (~9 MB/thread)
inline unsigned cache_addr(uint64_t w) { return (unsigned)((w * 0x9e3779b97f4a7c15ULL) >> (64 - 20)); }

struct ThreadState {
    std::vector<uint64_t> cache;
    std::vector<uint8_t> len_cache;
    uint64_t stack0[98];
    long long visits = 0;
    long long audit_edges = 0;
    int fuel = 0;
    int effort = 0;
    int breadth = 0;
    bool record_path = false;
    int matched_prefix_line = -1;
    std::vector<std::string> witness_moves; // forward order after prefix!
    std::vector<uint8_t> prefix_used;

    ThreadState(size_t npref) : cache(NCACHE, 0), len_cache(NCACHE, 0), prefix_used(npref, 0) {}

    int rec(Position &f, const Goal &g, uint64_t co, U occ, int d, int score) {
        if (score == 0 && f.t == g.f.t) {
            assert(encode_pos(f) == encode_pos(g.f));
            matched_prefix_line = g.line_idx;
            prefix_used[g.line_idx] = 1;
            return 0;
        }
        int shift = 6 * f.n0 + 1;
        assert(shift <= 43);
        uint64_t key = (uint64_t(g.id) << shift) | co;
        unsigned i0 = cache_addr(key);
        if (!record_path && cache[i0] == key && d + len_cache[i0] <= 90) {
            prefix_used[g.line_idx] = 1;
            return len_cache[i0];
        }
        if (d >= 64 || fuel <= 0) return -1;
        for (int j = d - 4; j >= 0; j -= 2) if (stack0[j] == co) return -1;
        stack0[d] = co;
        --fuel;
        int t = f.t, mover = 1 - t;
        for (int kind = 0; kind < 3; kind++) {
            for (int j = f.n0 - 1; j >= 0; j--) {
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
                        if (col(f.h[l]) == mover && hits(f.h[l], f.s[l], f.s[t], occ2)) {
                            good = false;
                            break;
                        }
                    }
                    if (good) {
                        f.t = mover;
                        uint64_t code = co ^ (uint64_t(a ^ b0) << ((f.n0 - j - 1) * 6)) ^ (1ULL << (6 * f.n0));
                        int r0 = rec(f, g, code, occ2, d + 1, score + kind - 1);
                        f.s[j] = a;
                        f.t = t;
                        if (r0 >= 0) {
                            audit::ordinary(f, j, b0, audit_edges);
                            assert(co == encode_pos(f));
                            if (record_path) {
                                witness_moves.push_back(sq_name(b0) + sq_name(a));
                            } else {
                                cache[i0] = key;
                                len_cache[i0] = (uint8_t)(r0 + 1);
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

    bool route(Position f, int limit, int tries) {
        if (f.ep != -1 || f.n0 > 7) return false;
        uint64_t id = canonical_sig(f);
        auto it = book.find(id);
        if (it == book.end()) return false;
        // Skip unreachable pawn-rank goals (score >= 90) WITHOUT burning tries!
        // Also prioritize smallest heuristic distance!
        const auto &vec = it->second;
        int cands[64];
        int scores[64];
        int nc = 0;
        for (size_t k0 = 0; k0 < vec.size() && nc < 64; k0++) {
            const auto &g = vec[k0];
            assert(f.n0 == g.f.n0 && f.rights == g.f.rights && std::equal(f.h, f.h + f.n0, g.f.h));
            int sc = 0;
            for (int i = 0; i < f.n0; i++) sc += g.a[i][f.s[i]].dist;
            if (sc >= 90) continue;
            cands[nc] = (int)k0;
            scores[nc] = sc;
            nc++;
        }
        // Partial selection sort for best `tries` candidates
        int take = std::min(nc, tries);
        for (int a = 0; a < take; a++) {
            int best = a;
            for (int b = a + 1; b < nc; b++) if (scores[b] < scores[best]) best = b;
            std::swap(cands[a], cands[best]);
            std::swap(scores[a], scores[best]);
            const auto &g = vec[cands[a]];
            fuel = limit;
            int r0 = rec(f, g, encode_pos(f), f.occ(), 0, scores[a]);
            visits += limit - fuel;
            if (r0 >= 0) return true;
        }
        return false;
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
                    for (int j = 2; j < f.n0; j++) {
                        if (g.s[j] != f.s[j] && typ(g.h[j]) == P) goal = 0;
                    }
                }
                if (goal != pass) return false;
                if (!findit(g, d - 1, false, limit, tries, allow_all_caps)) return false;
                std::string mv = audit::link(g, f, audit_edges);
                if (record_path) witness_moves.push_back(mv);
                return true;
            }, top);
            if (ok) return true;
            if (effort <= 0) return false;
        }
        return false;
    }

    bool prove_one(const Position &f, int max_dep, int limit, int tries, int budget, bool allow_all_caps) {
        for (int d = 0; d <= max_dep; d++) {
            effort = budget;
            breadth = 100000;
            if (record_path) {
                witness_moves.clear();
                matched_prefix_line = -1;
            }
            if (findit(f, d, true, limit, tries, allow_all_caps)) return true;
        }
        return false;
    }
};

int main(int argc, char **argv) {
    setup_aim();
    std::string pref_path = (argc > 1) ? argv[1] : "/Users/computer/checkmate-work/tracks/t37_six_piece_kb2/prefixes_master.txt";
    std::string in_dir = (argc > 2) ? argv[2] : "/Users/computer/checkmate-work/tracks/t37_six_piece_kb2/surv";
    std::string out_dir = (argc > 3) ? argv[3] : "/Users/computer/checkmate-work/tracks/t37_six_piece_kb2/unres1";
    int max_dep = (argc > 4) ? atoi(argv[4]) : 2;
    int limit = (argc > 5) ? atoi(argv[5]) : 60;
    int tries = (argc > 6) ? atoi(argv[6]) : 2;
    int budget = (argc > 7) ? atoi(argv[7]) : 8;
    bool all_caps = (argc > 8) ? (atoi(argv[8]) != 0) : false;
    std::string witness_out_path = (argc > 9) ? argv[9] : "";

    fs::create_directories(out_dir);
    load_prefixes(pref_path);

    std::vector<std::string> winners = {"BB", "BN", "BP"};
    std::string defs = "pnbrq";
    std::vector<std::string> invs;
    for (const auto &w : winners)
        for (size_t i = 0; i < defs.size(); i++)
            for (size_t j = i; j < defs.size(); j++)
                invs.push_back(w + defs[i] + defs[j]);

    int nthreads = omp_get_max_threads();
    std::vector<ThreadState *> workers(nthreads);
    for (int t = 0; t < nthreads; t++) workers[t] = new ThreadState(prefix_lines.size());

    std::ofstream wit_file;
    if (!witness_out_path.empty()) wit_file.open(witness_out_path);

    long long grand_in = 0, grand_proved = 0, grand_miss = 0, grand_edges = 0;
    auto t_start = std::chrono::steady_clock::now();

    for (const auto &id : invs) {
        std::string in_path = in_dir + "/" + id + ".bin";
        if (!fs::exists(in_path)) continue;
        auto t0 = std::chrono::steady_clock::now();

        std::ifstream in(in_path, std::ios::binary | std::ios::ate);
        size_t bytes = in.tellg();
        in.seekg(0);
        size_t npos = bytes / sizeof(uint64_t);
        std::vector<uint64_t> data(npos);
        if (npos > 0) in.read(reinterpret_cast<char *>(data.data()), bytes);
        if (npos == 0) {
            std::ofstream out(out_dir + "/" + id + ".bin", std::ios::binary);
            continue;
        }

        int w1 = TYPES.find(id[0]), w2 = TYPES.find(id[1]);
        int d1 = TYPES.find(id[2]), d2 = TYPES.find(id[3]);

        std::vector<std::vector<uint64_t>> thread_miss(nthreads);
        long long inv_proved = 0, inv_miss = 0;

        #pragma omp parallel reduction(+:inv_proved,inv_miss)
        {
            int tid = omp_get_thread_num();
            ThreadState &ts = *workers[tid];
            auto &my_miss = thread_miss[tid];
            ts.record_path = false;

            Position f;
            f.n0 = 6; f.t = 1;
            f.h[0] = K; f.h[1] = k;
            f.h[2] = w1; f.h[3] = w2;
            f.h[4] = d1; f.h[5] = d2;

            #pragma omp for schedule(dynamic, 512)
            for (size_t idx = 0; idx < npos; idx++) {
                uint64_t code = data[idx];
                for (int k0 = 0; k0 < 6; k0++) f.s[k0] = (code >> (6 * k0)) & 63;
                f.rights = (code >> 36) & 15;
                if (ts.prove_one(f, max_dep, limit, tries, budget, all_caps)) {
                    inv_proved++;
                } else {
                    inv_miss++;
                    my_miss.push_back(code);
                }
            }
        }

        // Write unresolved binary
        std::ofstream out(out_dir + "/" + id + ".bin", std::ios::binary);
        for (const auto &v : thread_miss) {
            if (!v.empty()) out.write(reinterpret_cast<const char *>(v.data()), v.size() * sizeof(uint64_t));
        }

        // Extract sample full end-to-end witnesses for Python chess==2.0.0 replay!
        if (wit_file.is_open() && inv_proved > 0) {
            ThreadState &ts = *workers[0];
            ts.record_path = true;
            Position f;
            f.n0 = 6; f.t = 1;
            f.h[0] = K; f.h[1] = k;
            f.h[2] = w1; f.h[3] = w2;
            f.h[4] = d1; f.h[5] = d2;
            // Pick up to 4 diverse proved samples (0-rights, retained-rights, same-color BB if BB)
            std::vector<size_t> picks;
            picks.push_back(0);
            picks.push_back(npos / 2);
            for (size_t idx = 0; idx < npos && picks.size() < 6; idx += std::max<size_t>(1, npos / 5000)) {
                uint64_t code = data[idx];
                int r = (code >> 36) & 15;
                if (r > 0) { picks.push_back(idx); break; }
            }
            if (w1 == B && w2 == B) {
                for (size_t idx = 0; idx < npos; idx += std::max<size_t>(1, npos / 5000)) {
                    uint64_t code = data[idx];
                    int s2 = (code >> 12) & 63, s3 = (code >> 18) & 63;
                    if ((((s2 >> 3) + (s2 & 7)) & 1) == (((s3 >> 3) + (s3 & 7)) & 1)) {
                        picks.push_back(idx);
                        break;
                    }
                }
            }
            std::set<size_t> uniq_picks(picks.begin(), picks.end());
            for (size_t idx : uniq_picks) {
                uint64_t code = data[idx];
                for (int k0 = 0; k0 < 6; k0++) f.s[k0] = (code >> (6 * k0)) & 63;
                f.rights = (code >> 36) & 15;
                if (ts.prove_one(f, max_dep, limit, tries, budget, all_caps)) {
                    // Combine prefix moves + witness_moves
                    std::istringstream ps(prefix_lines[ts.matched_prefix_line]);
                    std::string lbl, mv;
                    ps >> lbl;
                    wit_file << id << "\t" << f.to_fen() << "\t";
                    bool first = true;
                    while (ps >> mv) {
                        for (char &ch : mv) if (ch >= 'A' && ch <= 'Z') ch = char(ch - 'A' + 'a');
                        if (!first) wit_file << ' ';
                        wit_file << mv;
                        first = false;
                    }
                    for (const auto &wm : ts.witness_moves) {
                        wit_file << ' ' << wm;
                    }
                    wit_file << "\n";
                }
            }
            ts.record_path = false;
        }

        double secs = std::chrono::duration<double>(std::chrono::steady_clock::now() - t0).count();
        grand_in += npos;
        grand_proved += inv_proved;
        grand_miss += inv_miss;
        std::cout << id << " in=" << npos << " proved=" << inv_proved << " miss=" << inv_miss
                  << " (" << std::fixed << std::setprecision(2) << (100.0 * inv_proved / npos) << "%, " << secs << "s)" << std::endl;
    }

    // Aggregate used prefixes and audit edges
    std::vector<uint8_t> any_used(prefix_lines.size(), 0);
    for (int t = 0; t < nthreads; t++) {
        grand_edges += workers[t]->audit_edges;
        for (size_t i = 0; i < prefix_lines.size(); i++) {
            if (workers[t]->prefix_used[i]) any_used[i] = 1;
        }
        delete workers[t];
    }
    int used_cnt = 0;
    std::ofstream uout(out_dir + "/used_prefixes.txt");
    for (size_t i = 0; i < prefix_lines.size(); i++) {
        if (any_used[i]) {
            uout << prefix_lines[i] << "\n";
            used_cnt++;
        }
    }

    double tot_secs = std::chrono::duration<double>(std::chrono::steady_clock::now() - t_start).count();
    std::cout << "=== PASS SUMMARY ===\n"
              << "in=" << grand_in << " proved=" << grand_proved << " miss=" << grand_miss
              << " (" << std::fixed << std::setprecision(4) << (grand_in ? 100.0 * grand_proved / grand_in : 100.0) << "%)"
              << " audit_edges=" << grand_edges << " used_prefixes=" << used_cnt
              << " wall=" << std::setprecision(2) << tot_secs << "s\n";
    return 0;
}
