#ifdef NDEBUG
#error "Assertions MUST be enabled for verification!"
#endif

#include "chess6.hpp"
#include <omp.h>
#include <chrono>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <map>
#include <queue>
#include <set>
#include <sstream>
#include <unordered_map>
#include <unordered_set>

using namespace c6;
namespace fs = std::filesystem;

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
    char b[64] = {}; int king[2] = {32, 39}; int rights = 15, t = 0, clock = 0, plies = 0;
    bool clear(int s, int d) const {
        int hop = 8 * sgn(d / 8 - s / 8) + sgn(d % 8 - s % 8);
        for (int v = s + hop; v != d; v += hop) if (b[v]) return false;
        return true;
    }
    bool attacks(int s, int d) const { return geom_fm(b[s], s, d) && (b[s] == 'n' || b[s] == 'N' || clear(s, d)); }
    bool in_check(int side) const {
        for (int j = 0; j < 64; j++) if (b[j] && is_black_ch(b[j]) != side && attacks(j, king[side])) return true;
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
        int s = at_fm(m, 0), d = at_fm(m, 2); char h = b[s];
        assert(h && is_black_ch(h) == t);
        bool is_ep_cap = ((h == 'P' || h == 'p') && !b[d] && s / 8 != d / 8);
        if (is_ep_cap) { int vic = (d / 8) * 8 + (s % 8); assert(b[vic] == (t ? 'P' : 'p')); b[vic] = 0; }
        clock = (!b[d] && !is_ep_cap && h != 'p' && h != 'P') ? clock + 1 : 0; plies++;
        assert(clock < 150 || (finalMate && clock == 150));
        if ((h == 'K' || h == 'k') && s == 32 + t * 7 && std::abs(s - d) == 16 && d % 8 == s % 8) {
            int a = (d < s ? 0 : 56) + t * 7, mid = (s + d) / 2;
            assert(b[a] == (t ? 'r' : 'R') && (rights & wing_fm(a)) && clear(a, s) && !in_check(t));
            b[s] = 0; b[mid] = h; king[t] = mid; assert(!in_check(t)); b[mid] = b[a]; b[a] = 0;
        } else if (!is_ep_cap) assert(shape(s, d));
        else assert(geom_fm(h, s, d));
        rights &= ~(wing_fm(s) | wing_fm(d));
        if (h == 'K' || h == 'k') { king[t] = d; rights &= (t ? 3 : 12); }
        if ((h == 'P' || h == 'p') && (d % 8 == 7 || d % 8 == 0)) {
            assert(m.size() == 5); char pr = m[4];
            if (t == 0 && pr >= 'a' && pr <= 'z') pr = char(pr - 'a' + 'A');
            if (t == 1 && pr >= 'A' && pr <= 'Z') pr = char(pr - 'A' + 'a');
            assert(std::string("NBRQnbrq").find(pr) != std::string::npos && is_black_ch(pr) == t);
            h = pr;
        } else assert(m.size() == 4);
        b[s] = 0; b[d] = h; assert(!in_check(t)); t ^= 1;
    }
    void initial() {
        for (int f = 0; f < 8; f++) {
            b[f * 8] = "RNBQKBNR"[f]; b[f * 8 + 1] = 'P'; b[f * 8 + 6] = 'p'; b[f * 8 + 7] = "rnbqkbnr"[f];
        }
    }
    bool operator==(const Board &o) const { return std::equal(b, b + 64, o.b) && t == o.t && rights == o.rights; }
};
Board convert(const Position &f) {
    Board w; w.t = f.t; w.rights = f.rights;
    for (int i = 0; i < f.n0; i++) { int v = cv(f.s[i]); assert(!w.b[v]); w.b[v] = TYPES[f.h[i]]; if (i < 2) w.king[i] = v; }
    return w;
}
Board replay_prefix(const std::string &line) {
    std::istringstream in(line); std::string label, m; in >> label >> m;
    Board a; a.initial(); Board d = a; d.t = 1;
    int x = at_fm(m); assert(x % 8 == 1 && m.substr(2) == sq_fm(x + 2));
    d.play("g8f6"); d.play(sq_fm(x) + sq_fm(x + 1)); d.play("f6g8"); d.play(sq_fm(x + 1) + sq_fm(x + 2));
    a.play(m); assert(a == d && a.clock == d.clock);
    while (in >> m) a.play(m);
    return a;
}
inline void ordinary(const Position &f, int j, int origin, long long &edges) {
    ++edges;
    int t = 1 - f.t, v = cv(f.s[j]), a = cv(origin); char h = TYPES[f.h[j]];
    assert(is_black_ch(h) == t);
    if (h == 'P' || h == 'p') assert(v - a == (t ? -1 : 1) && v / 8 == a / 8 && v % 8 >= 1 && v % 8 <= 6);
    else assert(geom_fm(h, a, v));
    if (h == 'K' || h == 'k') assert(!(f.rights & (3 << (t * 2))));
    assert(!(f.rights & (wing_fm(a) | wing_fm(v))));
    Board w = convert(f); assert(!w.b[a]);
    if (h != 'N' && h != 'n') assert(w.clear(a, v));
    for (int i = 0; i < f.n0; i++) if (is_black_ch(TYPES[f.h[i]]) != t) assert(!w.attacks(cv(f.s[i]), w.king[t]));
}
inline std::string link(const Position &u, const Position &v, long long &edges) {
    ++edges;
    int j = 0; while (j < v.n0 && u.s[j] == v.s[j]) j++; assert(j < v.n0);
    Board w = convert(u); int a = cv(u.s[j]), d = cv(v.s[j]);
    std::string mv = sq_name(u.s[j]) + sq_name(v.s[j]);
    if (u.h[j] != v.h[j]) { char pr = TYPES[v.h[j]]; if (pr >= 'A' && pr <= 'Z') pr = char(pr - 'A' + 'a'); mv += pr; }
    if (u.ep >= 0) {
        int victim = cv(u.s[u.ep]);
        assert(typ(u.h[j]) == P && typ(u.h[u.ep]) == P && col(u.h[u.ep]) != u.t);
        assert(victim % 8 == (u.t ? 3 : 4) && victim == d + (u.t ? 1 : -1) && !w.b[d] && w.attacks(a, d));
    }
    if (v.ep >= 0) assert(v.ep == j && typ(u.h[j]) == P && std::abs(a - d) == 2);
    w.play(mv); assert(w == convert(v));
    return mv;
}
}  // namespace audit

int dist_tbl[13][64][64];
void setup_dist() {
    setup_tables();
    for (int h = 1; h <= 12; h++) {
        for (int d = 0; d < 64; d++) {
            int ds[64]; std::fill(ds, ds + 64, 99); ds[d] = 0;
            U m = bit(d);
            for (int z = 1; z < 10; z++) {
                U a = m; while (a) { int v = pop(a); m |= att[h][v]; }
                for (int i = 0; i < 64; i++) if (m & bit(i)) ds[i] = std::min(ds[i], z);
            }
            for (int i = 0; i < 64; i++) {
                if (typ(h) == P) {
                    int diff = (i - d) * (h == P ? 1 : -1);
                    dist_tbl[h][d][i] = (diff < 0 || (diff & 7)) ? 99 : (diff >> 3);
                } else {
                    dist_tbl[h][d][i] = ds[i];
                }
            }
        }
    }
}

inline int ptok(const Position &f, int j) {
    int pc = f.h[j], sq = f.s[j];
    return pc * 16 + (typ(pc) == P ? (sq & 7) : typ(pc) == B ? (((sq >> 3) + (sq & 7)) & 1) : f.locked(j) ? (sq & 7) + 1 : 0);
}
inline uint64_t canonical_sig(Position &f) {
    int tags[16];
    for (int j = 2; j < f.n0; j++) {
        tags[j] = ptok(f, j);
        for (int i = j; i > 2 && (tags[i] < tags[i - 1] || (tags[i] == tags[i - 1] && f.s[i] < f.s[i - 1])); i--) {
            std::swap(tags[i], tags[i - 1]); std::swap(f.s[i], f.s[i - 1]); std::swap(f.h[i], f.h[i - 1]);
            if (f.ep == i) f.ep = i - 1; else if (f.ep == i - 1) f.ep = i;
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
    int line_idx;
    int pocket;
    Position f;
    uint64_t goal_code;
};

inline int bishop_pocket_mask(const Position &f) {
    int bd[64] = {};
    for (int j = 0; j < f.n0; j++) bd[f.s[j]] = f.h[j];
    int m = 0;
    if (bd[0] == b && bd[9] == P) m |= 1;
    if (bd[7] == b && bd[14] == P) m |= 2;
    if (bd[56] == B && bd[49] == p) m |= 4;
    if (bd[63] == B && bd[54] == p) m |= 8;
    if (bd[2] == B && bd[9] == P && bd[11] == P) m |= 16;
    if (bd[5] == B && bd[12] == P && bd[14] == P) m |= 32;
    if (bd[58] == b && bd[49] == p && bd[51] == p) m |= 64;
    if (bd[61] == b && bd[52] == p && bd[54] == p) m |= 128;
    if (bd[57] == B && bd[48] == p && bd[50] == p) m |= 256;
    if (bd[62] == B && bd[53] == p && bd[55] == p) m |= 512;
    if (bd[1] == b && bd[8] == P && bd[10] == P) m |= 1024;
    if (bd[6] == b && bd[13] == P && bd[15] == P) m |= 2048;
    return m;
}

std::vector<std::string> prefix_lines;
std::unordered_map<uint64_t, std::vector<Goal>> book;

void load_prefixes(const std::string &path) {
    std::ifstream in(path); assert(in.is_open());
    std::string ln; int loaded = 0;
    while (std::getline(in, ln)) {
        if (ln.empty()) continue;
        auto b = audit::replay_prefix(ln);
        assert(b.clock <= 50);
        Position f; f.t = b.t; f.rights = b.rights; f.n0 = 2; f.h[0] = K; f.h[1] = k;
        for (int i = 0; i < 64; i++) {
            if (!b.b[i]) continue;
            int z = TYPES.find(b.b[i]); int sq_rm = (i % 8) * 8 + (i / 8);
            if (typ(z) == K) f.s[col(z)] = sq_rm;
            else { f.h[f.n0] = z; f.s[f.n0] = sq_rm; f.n0++; }
        }
        assert(!f.chk(1 - f.t));
        if (f.n0 > 8) continue;
        uint64_t key = canonical_sig(f);
        int lidx = (int)prefix_lines.size();
        prefix_lines.push_back(ln);
        Goal g; g.line_idx = lidx; g.pocket = bishop_pocket_mask(f); g.f = f; g.goal_code = encode_pos(f);
        book[key].push_back(g);
        loaded++;
    }
    std::cout << "A* Finisher loaded " << loaded << " prefixes across " << book.size() << " sigs.\n";
}

// Weighted A* quiet router from `start` backward to `goal.f`, max_plies <= 84, max_expansions nodes!
// Independently audits EVERY single move on the reconstructed path via audit::ordinary!
struct AStarNode {
    int prio;
    int g;
    int idx;
    bool operator>(const AStarNode &o) const { return prio > o.prio; }
};

struct StoredState {
    uint64_t code;
    int parent;
    uint8_t moved_j;
    uint8_t orig_sq; // square piece moved FROM going backward (so forward move is orig_sq -> cur_sq!)
};

bool astar_route(Position start, const Goal &goal, int max_exp, long long &audit_edges,
                 std::vector<std::string> *moves_out = nullptr) {
    if (start.ep != -1 || start.n0 != goal.f.n0) return false;
    int n0 = start.n0;
    auto heuristic = [&](const Position &p) -> int {
        U pocc = 0;
        for (int i = 2; i < n0; i++) if (typ(p.h[i]) == P && p.s[i] == goal.f.s[i]) pocc |= bit(p.s[i]);
        int h = 0;
        for (int i = 0; i < n0; i++) {
            int d = dist_tbl[p.h[i]][goal.f.s[i]][p.s[i]];
            if (d >= 90) return 999;
            if (d == 1 && typ(p.h[i]) >= B && typ(p.h[i]) <= Q && (lineTo[p.s[i]][goal.f.s[i]] & pocc)) d = 2;
            h += d;
        }
        return h;
    };
    int h0 = heuristic(start);
    if (h0 >= 90) return false;

    uint64_t start_code = encode_pos(start);
    if (start_code == goal.goal_code) return true;

    std::vector<StoredState> states;
    states.reserve(std::min(max_exp * 4, 60000));
    states.push_back({start_code, -1, 0, 0});

    std::unordered_map<uint64_t, int> best_g;
    best_g.reserve(std::min(max_exp * 4, 60000));
    best_g[start_code] = 0;

    std::priority_queue<AStarNode, std::vector<AStarNode>, std::greater<AStarNode>> pq;
    pq.push({2 * h0, 0, 0});

    Position cur = start;
    int exp = 0;

    while (!pq.empty() && exp < max_exp) {
        auto top = pq.top(); pq.pop();
        uint64_t co = states[top.idx].code;
        auto itg = best_g.find(co);
        if (itg == best_g.end() || top.g > itg->second) continue;
        if (top.g >= 84) continue;
        exp++;

        // Unpack `co` into `cur`
        uint64_t tmp = co;
        for (int i = n0 - 1; i >= 0; i--) { cur.s[i] = tmp & 63; tmp >>= 6; }
        cur.t = (int)(tmp & 1);
        U occ = cur.occ();
        int t = cur.t, mover = 1 - t;

        for (int j = 0; j < n0; j++) {
            if (col(cur.h[j]) != mover || cur.locked(j)) continue;
            int a = cur.s[j];
            U poss;
            if (typ(cur.h[j]) == P) {
                int back = mover ? 8 : -8;
                int b0 = a + back;
                if (b0 < 8 || b0 >= 56) continue;
                if (dist_tbl[cur.h[j]][goal.f.s[j]][b0] >= 90) continue;
                poss = bit(b0) & ~occ;
            } else {
                poss = att[cur.h[j]][a] & ~occ;
            }
            while (poss) {
                int b0 = pop(poss);
                if (lineTo[a][b0] & occ) continue;
                U occ2 = occ ^ bit(a) ^ bit(b0);
                cur.s[j] = b0;
                bool good = true;
                for (int l = 0; l < n0; l++) {
                    if (col(cur.h[l]) == mover && hits(cur.h[l], cur.s[l], cur.s[t], occ2)) { good = false; break; }
                }
                if (good) {
                    cur.t = mover;
                    uint64_t nco = encode_pos(cur);
                    int ng = top.g + 1;
                    if (nco == goal.goal_code) {
                        // Reconstruct and INDEPENDENTLY AUDIT every edge forward!
                        int cur_idx = top.idx;
                        std::vector<std::tuple<uint64_t, uint8_t, uint8_t>> chain;
                        chain.push_back({co, (uint8_t)j, (uint8_t)b0});
                        while (states[cur_idx].parent != -1) {
                            int p = states[cur_idx].parent;
                            chain.push_back({states[p].code, states[cur_idx].moved_j, states[cur_idx].orig_sq});
                            cur_idx = p;
                        }
                        // Audit from goal.f -> ... -> start (chain is in order closest-to-goal -> closest-to-start!)
                        for (const auto &[after_code, mj, from_sq] : chain) {
                            Position after_p = start;
                            uint64_t tc = after_code;
                            for (int i = n0 - 1; i >= 0; i--) { after_p.s[i] = tc & 63; tc >>= 6; }
                            after_p.t = (int)(tc & 1);
                            audit::ordinary(after_p, mj, from_sq, audit_edges);
                            if (moves_out) moves_out->push_back(sq_name(from_sq) + sq_name(after_p.s[mj]));
                        }
                        return true;
                    }
                    int nh = heuristic(cur);
                    if (ng + nh <= 84) {
                        auto it2 = best_g.find(nco);
                        if (it2 == best_g.end() || ng < it2->second) {
                            best_g[nco] = ng;
                            int nidx = (int)states.size();
                            states.push_back({nco, top.idx, (uint8_t)j, (uint8_t)b0});
                            pq.push({ng + 4 * nh, ng, nidx});
                        }
                    }
                    cur.t = t;
                }
                cur.s[j] = a;
            }
        }
    }
    return false;
}

bool astar_route_any(Position f, int tries, int max_exp, long long &audit_edges,
                     int *matched_line = nullptr, std::vector<std::string> *moves_out = nullptr) {
    if (f.ep != -1 || f.n0 > 8) return false;
    uint64_t sg = canonical_sig(f);
    auto it = book.find(sg);
    if (it == book.end()) return false;
    int my_pocket = bishop_pocket_mask(f);
    const auto &vec = it->second;
    std::vector<std::pair<int, int>> cands;
    for (size_t k0 = 0; k0 < vec.size(); k0++) {
        const auto &g = vec[k0];
        if (g.pocket != my_pocket) continue;
        int sc = 0;
        for (int i = 0; i < f.n0; i++) sc += dist_tbl[f.h[i]][g.f.s[i]][f.s[i]];
        if (sc >= 90) continue;
        bool pawn_cross = false;
        for (int i = 2; i < f.n0 && !pawn_cross; i++) if (f.h[i] == P) {
            for (int j = 2; j < f.n0; j++) if (f.h[j] == p && (f.s[i] & 7) == (f.s[j] & 7)) {
                if ((g.f.s[i] < g.f.s[j]) != (f.s[i] < f.s[j])) { pawn_cross = true; break; }
            }
        }
        if (pawn_cross) continue;
        cands.push_back({sc, (int)k0});
    }
    std::sort(cands.begin(), cands.end());
    int take = std::min<int>(cands.size(), tries);
    for (int a = 0; a < take; a++) {
        const auto &g = vec[cands[a].second];
        if (moves_out) moves_out->clear();
        if (astar_route(f, g, max_exp, audit_edges, moves_out)) {
            if (matched_line) *matched_line = g.line_idx;
            return true;
        }
    }
    return false;
}

bool solve_pos(const Position &f, int max_dep, int tries, int max_exp, long long &audit_edges,
               int &matched_line, std::vector<std::string> &full_suffix) {
    // Try depth 0, 1, 2, ... up to max_dep!
    for (int dep = 0; dep <= max_dep; dep++) {
        int calls_left = (dep <= 2) ? 160 : (dep == 3 ? 120 : 80);
        std::function<bool(const Position &, int, bool)> dfs = [&](const Position &cur, int d, bool top) -> bool {
            if (!cur.static_ok() || calls_left <= 0) return false;
            if (d == 0) {
                if (cur.ep != -1) return false;
                Position h = cur;
                if (book.find(canonical_sig(h)) == book.end()) return false;
                calls_left--;
                return astar_route_any(cur, tries, max_exp, audit_edges, &matched_line, &full_suffix);
            }
            std::vector<Position> q_list, n_list, r_list;
            cur.reverse([&](const Position &g) {
                if (g.n0 > 8) return false;
                if (g.n0 == cur.n0) {
                    q_list.push_back(g);
                } else if (g.ep >= 0) {
                    n_list.push_back(g);
                } else {
                    int vt = typ(g.h[cur.n0]);
                    if (d == 1) {
                        Position h = g;
                        if (book.find(canonical_sig(h)) != book.end()) {
                            if (vt == N) n_list.push_back(g);
                            else r_list.push_back(g);
                        }
                    } else {
                        if (vt == N) n_list.push_back(g);
                        else if (vt == R) r_list.push_back(g);
                    }
                }
                return false;
            }, top);
            auto try_list = [&](const std::vector<Position> &lst, int min_keep) -> bool {
                for (const auto &g : lst) {
                    if (calls_left <= min_keep) return false;
                    if (dfs(g, d - 1, false)) {
                        std::string mv = audit::link(g, cur, audit_edges);
                        full_suffix.push_back(mv);
                        return true;
                    }
                }
                return false;
            };
            int reserve_nr = (!n_list.empty() || !r_list.empty()) ? (calls_left / 2) : 0;
            if (try_list(q_list, reserve_nr)) return true;
            if (try_list(n_list, r_list.empty() ? 0 : (calls_left / 4))) return true;
            if (try_list(r_list, 0)) return true;
            return false;
        };
        full_suffix.clear();
        matched_line = -1;
        if (dfs(f, dep, true)) return true;
    }
    return false;
}

std::string case_safe_name(const std::string &id) {
    int nw = 0; for (char ch : id) if (ch >= 'A' && ch <= 'Z') nw++;
    return "w" + std::to_string(nw) + "_" + id;
}

int main(int argc, char **argv) {
    setup_dist();
    std::string pref_path = argv[1];
    std::string in_dir = argv[2];
    std::string out_dir = argv[3];
    int max_dep = atoi(argv[4]);
    int tries = atoi(argv[5]);
    int max_exp = atoi(argv[6]);
    std::string wit_path = argv[7];
    std::string inv_str = argv[8];
    std::string used_path = (argc > 9) ? argv[9] : "";

    fs::create_directories(out_dir);
    load_prefixes(pref_path);
    std::vector<uint8_t> used_pref(prefix_lines.size(), 0);

    std::vector<std::string> invs;
    if (inv_str == "KPB21") {
        invs = {
            "PPBp", "PPBn", "PPBb", "PPBr", "PPBq",
            "PNBp", "PNBn", "PNBb", "PNBr", "PNBq",
            "PBBp", "PBBn", "PBBb", "PBBr", "PBBq",
            "PPPB", "PPNB", "PPBB", "PNNB", "PNBB", "PBBB"
        };
    } else {
        std::istringstream ss(inv_str); std::string tok;
        while (std::getline(ss, tok, ',')) if (!tok.empty()) invs.push_back(tok);
    }

    std::ofstream wit_out(wit_path);
    long long g_in = 0, g_ok = 0, g_miss = 0, g_edges = 0;
    auto t_all = std::chrono::steady_clock::now();

    for (const auto &id : invs) {
        std::string fn = case_safe_name(id);
        std::string in_path = in_dir + "/" + fn + ".bin";
        if (!fs::exists(in_path)) in_path = in_dir + "/" + id + ".bin";
        if (!fs::exists(in_path)) continue;

        std::ifstream in(in_path, std::ios::binary | std::ios::ate);
        size_t bytes = in.tellg(); in.seekg(0);
        size_t npos = bytes / sizeof(uint64_t);
        std::vector<uint64_t> data(npos);
        if (npos > 0) in.read(reinterpret_cast<char *>(data.data()), bytes);
        if (npos == 0) {
            std::ofstream out(out_dir + "/" + fn + ".bin", std::ios::binary);
            continue;
        }

        auto t0 = std::chrono::steady_clock::now();
        int p0 = TYPES.find(id[0]), p1 = TYPES.find(id[1]), p2 = TYPES.find(id[2]), p3 = TYPES.find(id[3]);
        int nt = omp_get_max_threads();
        std::vector<std::vector<uint64_t>> t_miss(nt);
        std::vector<std::vector<std::string>> t_wits(nt);
        long long inv_ok = 0, inv_miss = 0, inv_edges = 0;

        #pragma omp parallel reduction(+:inv_ok,inv_miss,inv_edges)
        {
            int tid = omp_get_thread_num();
            Position f; f.n0 = 6; f.t = 1;
            f.h[0] = K; f.h[1] = k; f.h[2] = p0; f.h[3] = p1; f.h[4] = p2; f.h[5] = p3;
            std::vector<std::string> suffix;
            int mline = -1;

            #pragma omp for schedule(dynamic, 4)
            for (size_t idx = 0; idx < npos; idx++) {
                uint64_t code = data[idx];
                for (int k0 = 0; k0 < 6; k0++) f.s[k0] = (code >> (6 * k0)) & 63;
                f.rights = (code >> 36) & 15;
                if (solve_pos(f, max_dep, tries, max_exp, inv_edges, mline, suffix)) {
                    inv_ok++;
                    if (mline >= 0) used_pref[mline] = 1;
                    if (t_wits[tid].size() < 2) {
                        std::istringstream ps(prefix_lines[mline]);
                        std::string lbl, mv; ps >> lbl;
                        std::ostringstream os;
                        os << id << "\t" << f.to_fen() << "\t";
                        bool first = true;
                        while (ps >> mv) {
                            for (char &ch : mv) if (ch >= 'A' && ch <= 'Z') ch = char(ch - 'A' + 'a');
                            if (!first) os << ' '; os << mv; first = false;
                        }
                        for (const auto &wm : suffix) os << ' ' << wm;
                        t_wits[tid].push_back(os.str());
                    }
                } else {
                    inv_miss++;
                    t_miss[tid].push_back(code);
                }
            }
        }

        std::ofstream out(out_dir + "/" + fn + ".bin", std::ios::binary);
        for (const auto &v : t_miss)
            if (!v.empty()) out.write(reinterpret_cast<const char *>(v.data()), v.size() * sizeof(uint64_t));
        for (const auto &v : t_wits)
            for (const auto &s : v) wit_out << s << "\n";

        double secs = std::chrono::duration<double>(std::chrono::steady_clock::now() - t0).count();
        g_in += npos; g_ok += inv_ok; g_miss += inv_miss; g_edges += inv_edges;
        std::cout << id << " in=" << npos << " proved=" << inv_ok << " miss=" << inv_miss
                  << " (" << std::fixed << std::setprecision(2) << (100.0 * inv_ok / npos) << "%, " << secs << "s)" << std::endl;
    }

    if (!used_path.empty()) {
        std::ofstream uo(used_path);
        int uc = 0;
        for (size_t i = 0; i < prefix_lines.size(); i++) if (used_pref[i]) { uo << prefix_lines[i] << "\n"; uc++; }
        std::cout << "Wrote " << uc << " used prefixes -> " << used_path << "\n";
    }
    double tot_secs = std::chrono::duration<double>(std::chrono::steady_clock::now() - t_all).count();
    std::cout << "=== A* FINISHER SUMMARY ===\n"
              << "in=" << g_in << " proved=" << g_ok << " miss=" << g_miss
              << " (" << std::fixed << std::setprecision(4) << (g_in ? 100.0 * g_ok / g_in : 100.0) << "%)"
              << " audit_edges=" << g_edges << " wall=" << std::setprecision(2) << tot_secs << "s\n";
    return 0;
}
