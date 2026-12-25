// verify_test47_290.cpp — Clean-Room Portable C++20 + OpenMP Verification of ALL 290 Groups
// of Checkmate-47 (test.cpp), fed STRICTLY by our freshly rebuilt hole tables:
//   - rebuilt_queen-left.txt (62 rows, rebuilt from Startpos via 240 queen graphs)
//   - rebuilt_s5_g{0,1,2}.{22,30} (6 tables, rebuilt from Startpos via 6 br2 graphs)
// Uses portable standard C++20 uint64_t[11] bitrows (no GNU _Find_first/_Find_next extensions!)
// and diffs all 290 groups byte-for-byte against Checkmate-47/recount & s5/targets.log!

#include "clean_chess.hpp"

#include <algorithm>
#include <array>
#include <bit>
#include <cassert>
#include <chrono>
#include <cstdint>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <map>
#include <omp.h>
#include <set>
#include <sstream>
#include <string>
#include <tuple>
#include <vector>

using namespace clean_chess;

static const std::string ROOT = "/Users/computer/checkmate-work/extracted";
static const std::string OUT  = "/Users/computer/checkmate-work/tracks/t20_cleanroom_qc";

struct Row666 {
    static constexpr int W = 11; // 11 * 64 = 704 >= 666
    static constexpr uint64_t LAST_MASK = (1ULL << (666 - 640)) - 1ULL; // 26 bits
    std::array<uint64_t, W> w{};

    void set(int idx) noexcept { w[idx >> 6] |= (1ULL << (idx & 63)); }
    void reset(int idx) noexcept { w[idx >> 6] &= ~(1ULL << (idx & 63)); }
    bool test(int idx) const noexcept { return (w[idx >> 6] >> (idx & 63)) & 1ULL; }

    bool operator==(const Row666& o) const noexcept { return w == o.w; }
    bool operator!=(const Row666& o) const noexcept { return w != o.w; }

    Row666& operator|=(const Row666& o) noexcept {
        for (int i = 0; i < W; ++i) w[i] |= o.w[i];
        return *this;
    }
    Row666& operator&=(const Row666& o) noexcept {
        for (int i = 0; i < W; ++i) w[i] &= o.w[i];
        return *this;
    }
    Row666 operator&(const Row666& o) const noexcept {
        Row666 r;
        for (int i = 0; i < W; ++i) r.w[i] = w[i] & o.w[i];
        return r;
    }
    Row666 operator|(const Row666& o) const noexcept {
        Row666 r;
        for (int i = 0; i < W; ++i) r.w[i] = w[i] | o.w[i];
        return r;
    }
    Row666 and_not(const Row666& o) const noexcept {
        Row666 r;
        for (int i = 0; i < W; ++i) r.w[i] = w[i] & ~o.w[i];
        return r;
    }
    Row666 invert() const noexcept {
        Row666 r;
        for (int i = 0; i < W; ++i) r.w[i] = ~w[i];
        r.w[W - 1] &= LAST_MASK;
        return r;
    }
    int count() const noexcept {
        int c = 0;
        for (int i = 0; i < W; ++i) c += std::popcount(w[i]);
        return c;
    }
    template <class Fn>
    void for_each_bit(Fn&& fn) const {
        for (int i = 0; i < W; ++i) {
            uint64_t x = w[i];
            int base = i << 6;
            while (x) {
                int b = std::countr_zero(x);
                x &= x - 1;
                fn(base + b);
            }
        }
    }
};

struct GroupResult {
    std::string line;
    long long total = 0;
    long long left = 0;
    long long missing = 0;
};

static GroupResult run_group(const std::string& tag, int d,
                             const std::string& rebuilt_ql_path,
                             const std::string& s5_dir) {
    const int t = (d < 32) ? 1 : 0;
    const int s = (t ? 8 : 48) + (d % 8);
    const int fl = s % 8;
    const int keep[2] = {tag[1] - '0', tag[2] - '0'};
    const int home[4] = {56, 63, 0, 7};
    const int base[4] = {1, 5, 25, 125};
    const bool q = (tag[0] == 'Q');
    auto val = [&](int n, int j) { return (n / base[j]) % 5; };

    int bridge = (fl == 1) ? 2 * t : (fl == 6) ? (2 * t + 1) : -1;
    if (bridge >= 0 && keep[t] == (bridge % 2) + 1) bridge = -1;
    int slide = -1;
    if (fl == 1 || fl == 3) slide = t ? 2 : 58;
    if (fl == 2 && (!t || !q)) slide = t ? 3 : 59;
    if (fl == 4) slide = t ? (q ? 5 : 3) : 59;
    if (fl == 6 && (!t || q)) slide = t ? 5 : 61;

    std::array<int, 666> one{}, two{};
    std::array<std::array<int, 37>, 37> index{};
    std::array<Row666, 37> hits{};
    int z = 0;
    for (int i = 0; i < 37; ++i) {
        for (int j = 0; j < i; ++j) {
            one[z] = i; two[z] = j;
            index[i][j] = index[j][i] = z;
            hits[i].set(z); hits[j].set(z);
            ++z;
        }
    }
    assert(z == 666);

    struct Step { int from, empty; };
    struct Board {
        int raw = 0, flags = 0;
        int cell[37]{}, king[2]{60, 4};
        int ix[64]{};
        int bridge = -1;
        std::vector<Step> moves[2];
        Row666 pairs[2]{};
        std::array<Row666, 666> reach[2]{};
        std::array<Row666, 666> valid{};
        std::array<uint64_t, 666> physical{};
        std::array<std::vector<int>, 666> adj{};
    };

    std::map<int, Board> all;
    std::map<int, std::vector<Board*>> buckets;
    for (int n = 0; n < 5000; ++n) {
        bool ok = (n < 2500) || (q && !keep[1]);
        for (int j = 0; j < 4; ++j) {
            int a = val(n, j);
            if ((keep[j / 2] == (j % 2) + 1 && a != 0 && a != 2) || ((home[j] ^ 8) == s && a < 2)) ok = false;
        }
        for (int k : {0, 1}) {
            if (((n / 625) >> k & 1) && (!keep[k] || (fl == 5 && k == t))) ok = false;
        }
        if (!ok) continue;
        for (int extra : {0, 5000, 10000}) {
            if (extra == 5000 && (bridge < 0 || val(n, bridge) % 2 == 0)) continue;
            if (extra == 10000 && slide < 0) continue;
            auto& b = all[n + extra];
            b.raw = n + extra;
            b.king[1] = (n < 2500) ? 4 : 3;
            b.cell[4] = q ? (7 - b.king[1]) : 5;
            for (int i = 16; i <= 47; ++i) b.cell[i - 11] = i;
            b.cell[d - 11] = s;
            for (int j = 0; j < 4; ++j) {
                int h = home[j], v = val(n, j);
                b.cell[j] = (v % 2) ? h : (h ^ 1);
                if (v >= 2) {
                    int slot = ((h ^ 8) == s) ? (d - 11) : ((h ^ 16) - 11);
                    b.cell[slot] = (v == 4) ? h : (h ^ 8);
                    if ((h ^ 8) != s) b.flags += (1 << j);
                }
            }
            if ((n / 625) & 1) { b.cell[45 - 11] = 53; b.flags += 16; }
            if ((n / 1250) % 2) { b.cell[21 - 11] = 13; b.flags += 32; }
            if (extra == 5000) b.cell[d - 11] = home[bridge] ^ 1;
            if (extra == 10000) b.cell[d - 11] = slide;
            buckets[b.flags].push_back(&b);

            uint64_t cells = 0;
            std::fill(std::begin(b.ix), std::end(b.ix), -1);
            for (int i = 0; i < 37; ++i) { cells |= bb_sq(b.cell[i]); b.ix[b.cell[i]] = i; }
            assert(std::popcount(cells) == 37);

            for (int r = 0; r < 666; ++r) {
                int u = one[r], v = two[r], a = b.cell[u], a2 = b.cell[v];
                b.physical[r] = bb_sq(a) | bb_sq(a2);
                for (int side : {0, 1}) {
                    uint64_t ka = knight_attacks(b.king[1 - side]);
                    if (!(ka & bb_sq(a)) && !(ka & bb_sq(a2))) b.pairs[side].set(r);
                }
                uint64_t ka1 = knight_attacks(a), ka2 = knight_attacks(a2);
                for (int h = 0; h < 37; ++h) {
                    if (h == u || h == v) continue;
                    if (ka1 & bb_sq(b.cell[h])) b.adj[r].push_back(index[h][v]);
                    if (ka2 & bb_sq(b.cell[h])) b.adj[r].push_back(index[h][u]);
                }
            }
            for (int r = 0; r < 666; ++r) {
                if (b.pairs[0].test(r)) {
                    b.valid[r] = b.pairs[1].and_not(hits[one[r]] | hits[two[r]]);
                }
            }
        }
    }

    auto edge = [&](int src, int dst, int side, int a, int bsq) {
        auto& p = all.at(src);
        auto& r = all.at(dst);
        assert((p.flags & r.flags) == p.flags);
        int k = p.ix[bsq];
        assert(k != -1 && r.ix[a] != -1 && p.ix[a] == -1 && r.ix[bsq] == -1);
        bool simple = true;
        for (int h = 0; h < 37; ++h) if (h != k && p.cell[h] != r.cell[h]) { simple = false; break; }
        if (simple) r.moves[side].push_back({src, k});
        else { assert(r.bridge == -1 && side == t); r.bridge = src; }
    };

    for (auto& [id, p] : all) {
        int n = id % 5000, extra = id - n;
        for (int j = 0; j < 4; ++j) {
            int h = home[j], power = base[j], v = val(n, j);
            if (v < 2 && (h ^ 8) != s) edge(id, id + 2 * power, j / 2, h ^ 8, h ^ 16);
            if (keep[j / 2] == (j % 2) + 1) continue;
            if (extra == 5000 && j == bridge) {
                edge(id, n, t, s, h ^ 1);
                if (v == 3) edge(id, n + power, t, s, h ^ 8);
                continue;
            }
            if (v == 0 || v == 2) edge(id, id + power, j / 2, h, h ^ 1);
            if (v == 1 || v == 3) edge(id, id - power, j / 2, h ^ 1, h);
            if (v == 2) edge(id, id + 2 * power, j / 2, h, h ^ 8);
            if (v == 4) edge(id, id - 2 * power, j / 2, h ^ 8, h);
            if (!extra && j == bridge) {
                if (v == 1 || v == 3) edge(id, id + 5000, t, h ^ 1, s);
                if (v == 4) edge(id, id + 5000 - power, t, h ^ 8, s);
            }
        }
        for (int k : {0, 1}) {
            if (keep[k] && !((n / 625) >> k & 1) && !(fl == 5 && k == t)) {
                edge(id, id + (625 << k), k, k ? 13 : 53, k ? 21 : 45);
            }
        }
        if (q && !keep[1]) edge(id, extra + (n + 2500) % 5000, 1, p.king[1], 7 - p.king[1]);
        if (!extra && slide >= 0) edge(id, id + 10000, t, slide, s);
        if (extra == 10000) edge(id, n, t, s, slide);
    }

    uint64_t mid = (std::abs(d - s) == 16) ? bb_sq((d + s) / 2) : 0ULL;
    uint64_t orig = bb_sq(s) | mid;
    uint64_t finish = (mid && (fl == 0 || fl == 7 || (fl == 5 && keep[t]))) ? mid : orig;

    // Read ONLY our freshly rebuilt hole tables!
    std::set<std::tuple<int, uint64_t, uint64_t>> holes;
    if (q) {
        std::ifstream old(rebuilt_ql_path);
        std::string a, f; int dd, j; uint64_t u, v;
        while (old >> a >> dd >> j >> u >> v >> f) {
            if (tag.substr(1) == a && dd == d) holes.emplace(j, u, v);
        }
    } else if (d == 22 || d == 30) {
        std::ifstream old(OUT + "/rebuilt_s5_g" + std::to_string(keep[0]) + "." + std::to_string(d));
        int j, a, bsq, x, y;
        while (old >> j >> a >> bsq >> x >> y) holes.emplace(j, bb_sq(a) | bb_sq(bsq), bb_sq(x) | bb_sq(y));
    }

    for (auto p : buckets[0]) {
        int m = p->raw;
        if (m >= 5000) continue;
        int r = (m >= 2500) * 16;
        bool allowed = true;
        for (int j = 0; j < 4; ++j) {
            if (val(m, j) == 4) allowed = false;
            if (val(m, j) % 2) r |= (1 << j);
        }
        if (!allowed) continue;
        Row666 ban{};
        for (int j = 0; j < 37; ++j) if (orig & bb_sq(p->cell[j])) ban |= hits[j];
        for (int u = 0; u < 666; ++u) if (!ban.test(u)) p->reach[1 - t][u] = p->valid[u].and_not(ban);
        for (auto [a, x, y] : holes) {
            if (a != r) continue;
            int u = static_cast<int>(std::find(p->physical.begin(), p->physical.end(), x) - p->physical.begin());
            int v = static_cast<int>(std::find(p->physical.begin(), p->physical.end(), y) - p->physical.begin());
            assert(u < 666 && v < 666 && p->reach[1 - t][u].test(v));
            p->reach[1 - t][u].reset(v);
        }
    }

    std::ifstream leftovers(s5_dir + "/" + tag + "." + std::to_string(d) + ".out");
    std::string line_tag; int dd, k; uint64_t a, bsq;
    std::map<int, std::set<std::pair<uint64_t, uint64_t>>> lost;
    while (leftovers >> line_tag >> dd >> k >> a >> bsq) lost[k].emplace(a, bsq);

    long long total = 0, missing = 0, left = 0;
    for (auto& [mask, bucket] : buckets) {
        bool changed;
        do {
            changed = false;
            for (int side : {1 - t, t}) {
                for (auto p : bucket) {
                    for (int i = 0; i < 666; ++i) {
                        auto& dst = p->reach[1 - side][i];
                        const Row666& ok = p->valid[i];
                        if (dst == ok) continue;
                        Row666 work = dst;
                        for (auto [src, kk] : p->moves[side]) {
                            if (kk != one[i] && kk != two[i]) {
                                work |= all.at(src).reach[side][i].and_not(hits[kk]);
                            }
                        }
                        if (!side) {
                            for (int j : p->adj[i]) work |= p->reach[0][j];
                        }
                        work &= ok;
                        if (work != ok) {
                            Row666 rem = ok.and_not(work);
                            rem.for_each_bit([&](int v) {
                                if (side) {
                                    for (int j : p->adj[v]) {
                                        if (p->reach[1][i].test(j)) { work.set(v); return; }
                                    }
                                }
                                if (p->bridge >= 0 && side == t) {
                                    auto& src = all.at(p->bridge);
                                    auto enc = [&](int j) {
                                        int u = src.ix[p->cell[one[j]]], w = src.ix[p->cell[two[j]]];
                                        return (u < 0 || w < 0) ? -1 : index[u][w];
                                    };
                                    int r2 = enc(i), s2 = enc(v);
                                    if (r2 >= 0 && s2 >= 0 && src.reach[t][r2].test(s2)) work.set(v);
                                }
                            });
                        }
                        if (dst != work) { dst = work; changed = true; }
                    }
                }
            }
        } while (changed);

        for (auto p : bucket) {
            if (p->raw >= 5000) continue;
            Row666 ban{};
            for (int i = 0; i < 37; ++i) if (bb_sq(p->cell[i]) & finish) ban |= hits[i];
            for (int u = 0; u < 666; ++u) {
                if (ban.test(u)) continue;
                Row666 r = p->valid[u].and_not(ban);
                total += r.count();
                r = r.and_not(p->reach[1 - t][u]);
                r.for_each_bit([&](int v) {
                    ++left;
                    if (!lost[p->raw].count({p->physical[u], p->physical[v]})) ++missing;
                });
            }
        }
    }
    std::ostringstream oss;
    oss << tag << " " << d << " " << total << " " << left << " " << missing;
    return {oss.str(), total, left, missing};
}

int main() {
    auto t0 = std::chrono::steady_clock::now();
    const std::string s5_dir = ROOT + "/Knight-Defense/mirror/Checkmate-47/Checkmate-31-Equality/s5";
    const std::string c47_dir = ROOT + "/Knight-Defense/mirror/Checkmate-47";

    std::vector<std::pair<std::string, int>> jobs;
    std::vector<std::string> expected_from_targets;
    {
        std::ifstream in(s5_dir + "/targets.log");
        std::string tag; int d; long long c1, c2, c3;
        while (in >> tag >> d >> c1 >> c2 >> c3) {
            jobs.emplace_back(tag, d);
            std::ostringstream oss;
            oss << tag << " " << d << " " << c2 << " " << c3 << " 0";
            expected_from_targets.push_back(oss.str());
        }
    }
    assert(jobs.size() == 290);

    std::vector<GroupResult> results(jobs.size());
    #pragma omp parallel for schedule(dynamic)
    for (size_t i = 0; i < jobs.size(); ++i) {
        results[i] = run_group(jobs[i].first, jobs[i].second, OUT + "/rebuilt_queen-left.txt", s5_dir);
    }

    std::vector<std::string> got_lines, recount_lines;
    long long grand_total = 0, grand_left = 0, grand_missing = 0;
    for (const auto& r : results) {
        got_lines.push_back(r.line);
        grand_total += r.total;
        grand_left += r.left;
        grand_missing += r.missing;
    }
    {
        std::ifstream in(c47_dir + "/recount");
        std::string ln;
        while (std::getline(in, ln)) {
            while (!ln.empty() && (ln.back() == '\r' || ln.back() == '\n')) ln.pop_back();
            if (!ln.empty()) recount_lines.push_back(ln);
        }
    }
    std::sort(got_lines.begin(), got_lines.end());
    std::sort(expected_from_targets.begin(), expected_from_targets.end());
    std::sort(recount_lines.begin(), recount_lines.end());

    bool m_recount = (got_lines == recount_lines);
    bool m_targets = (got_lines == expected_from_targets);

    std::ofstream out(OUT + "/rebuilt_test47_290.log");
    for (const auto& l : got_lines) out << l << "\n";

    auto t1 = std::chrono::steady_clock::now();
    double sec = std::chrono::duration<double>(t1 - t0).count();
    std::cout << "=== CLEAN-ROOM PORTABLE 290-GROUP CHECKMATE-47 VERIFICATION ===\n"
              << "Groups verified: " << jobs.size() << " / 290\n"
              << "Total geometric targets: " << grand_total << "\n"
              << "Total leftovers:         " << grand_left << "\n"
              << "Total missing:           " << grand_missing << "\n"
              << "Diff vs Checkmate-47/recount:   " << (m_recount ? "EXACT MATCH (290/290)" : "DIFFERS") << "\n"
              << "Diff vs s5/targets.log:         " << (m_targets ? "EXACT MATCH (290/290)" : "DIFFERS") << "\n"
              << "Elapsed: " << std::fixed << std::setprecision(3) << sec << " s\n";
    return (m_recount && m_targets && grand_missing == 0) ? 0 : 1;
}
