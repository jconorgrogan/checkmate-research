#include "chess6.hpp"
#include <fstream>
#include <sstream>
#include <map>
#include <set>
#include <unordered_set>

using namespace c6;

struct FastBoard {
    int b[64]; int king[2]; int rights; int t; int clock;
    void init() {
        std::memset(b, 0, sizeof(b));
        const char *backW = "RNBQKBNR", *backB = "rnbqkbnr";
        for (int f = 0; f < 8; f++) {
            b[f] = TYPES.find(backW[f]); b[8 + f] = P; b[48 + f] = p; b[56 + f] = TYPES.find(backB[f]);
        }
        king[0] = 4; king[1] = 60; rights = 15; t = 0; clock = 0;
    }
    static int wing(int sq) { return sq == 0 ? 1 : sq == 7 ? 2 : sq == 56 ? 4 : sq == 63 ? 8 : 0; }
    void play(const std::string &m) {
        int s = parse_sq(m, 0), d = parse_sq(m, 2);
        int pc = b[s]; bool cap = (b[d] != 0);
        if (typ(pc) == P && (s & 7) != (d & 7) && !cap) { b[(s & 56) | (d & 7)] = 0; cap = true; }
        clock = (!cap && typ(pc) != P) ? clock + 1 : 0;
        if (typ(pc) == K && std::abs((s & 7) - (d & 7)) == 2) {
            int rf = (d > s ? 7 : 0) + (t ? 56 : 0), rt = (s + d) / 2;
            b[rt] = b[rf]; b[rf] = 0;
        }
        rights &= ~(wing(s) | wing(d));
        if (typ(pc) == K) { king[t] = d; rights &= (t ? 3 : 12); }
        if (m.size() == 5) {
            char pr = m[4];
            if (t == 0 && pr >= 'a' && pr <= 'z') pr = char(pr - 'a' + 'A');
            if (t == 1 && pr >= 'A' && pr <= 'Z') pr = char(pr - 'A' + 'a');
            pc = TYPES.find(pr);
        }
        b[s] = 0; b[d] = pc; t ^= 1;
    }
    Position to_pos() const {
        Position f; f.t = t; f.rights = rights; f.n0 = 2; f.h[0] = K; f.h[1] = k;
        f.s[0] = king[0]; f.s[1] = king[1];
        for (int sq = 0; sq < 64; sq++) if (b[sq] && typ(b[sq]) != K) { f.h[f.n0] = b[sq]; f.s[f.n0] = sq; f.n0++; }
        return f;
    }
};

// Exact canonical signature + pawn-reachability check against book!
inline int ptok(const Position &f, int j) {
    int pc = f.h[j], sq = f.s[j];
    return pc * 16 + (typ(pc) == P ? (sq & 7) : typ(pc) == B ? (((sq >> 3) + (sq & 7)) & 1) : f.locked(j) ? (sq & 7) + 1 : 0);
}
inline uint64_t psig(Position &f) {
    int tags[16];
    for (int j = 2; j < f.n0; j++) {
        tags[j] = ptok(f, j);
        for (int i = j; i > 2 && (tags[i] < tags[i - 1] || (tags[i] == tags[i - 1] && f.s[i] < f.s[i - 1])); i--) {
            std::swap(tags[i], tags[i - 1]); std::swap(f.s[i], f.s[i - 1]); std::swap(f.h[i], f.h[i - 1]);
        }
    }
    uint64_t ans = f.rights;
    for (int i = 2; i < f.n0; i++) ans = (ans << 8) + tags[i];
    return ans;
}

bool pawns_reachable_quiet(const Position &pref, const Position &targ) {
    // Both already sorted by psig! Check every pawn can advance from pref.s[j] to targ.s[j]
    // AND no two pawns on the same file cross!
    for (int j = 2; j < targ.n0; j++) {
        if (targ.h[j] == P && targ.s[j] < pref.s[j]) return false;
        if (targ.h[j] == p && targ.s[j] > pref.s[j]) return false;
    }
    // Check same-file W/B pawn relative order!
    for (int i = 2; i < targ.n0; i++) if (targ.h[i] == P)
        for (int j = 2; j < targ.n0; j++) if (targ.h[j] == p && (targ.s[i] & 7) == (targ.s[j] & 7)) {
            if ((pref.s[i] < pref.s[j]) != (targ.s[i] < targ.s[j])) return false;
        }
    return true;
}

std::string make_spec(Position f) {
    // Full spec for build_7n_and_passed.py including exact passed-pawn rank if P > p on same file!
    std::vector<std::string> toks;
    int wp_fl = -1, wp_rk = -1;
    for (int j = 2; j < f.n0; j++) if (f.h[j] == P) { wp_fl = f.s[j] & 7; wp_rk = f.s[j] >> 3; }
    int max_bp_below = -1;
    for (int j = 2; j < f.n0; j++) {
        if (f.h[j] == p && (f.s[j] & 7) == wp_fl && (f.s[j] >> 3) < wp_rk)
            max_bp_below = std::max(max_bp_below, f.s[j] >> 3);
    }
    for (int j = 2; j < f.n0; j++) {
        int pc = f.h[j], sq = f.s[j];
        std::string s; s += TYPES[pc];
        if (typ(pc) == P) s += char('a' + (sq & 7));
        else if (typ(pc) == B) s += (((sq >> 3) + (sq & 7)) & 1) ? 'L' : 'D';
        else if (f.locked(j)) s += std::string("@") + sq_name(sq);
        toks.push_back(s);
    }
    std::sort(toks.begin(), toks.end());
    std::string out = "r" + std::to_string(f.rights) + ":";
    for (size_t i = 0; i < toks.size(); i++) { if (i) out += ","; out += toks[i]; }
    if (max_bp_below >= 0) {
        out += std::string("|PASS:") + char('a' + wp_fl) + ":" + std::to_string(max_bp_below + 1);
    }
    return out;
}

int main() {
    setup_tables();
    std::unordered_map<uint64_t, std::vector<Position>> book;
    std::ifstream pin("/Users/computer/checkmate-work/tracks/t37_six_piece_kb2/prefixes_v2.txt");
    std::string ln;
    while (std::getline(pin, ln)) {
        if (ln.empty()) continue;
        std::istringstream ss(ln);
        std::string lbl, mv; ss >> lbl;
        FastBoard fb; fb.init();
        while (ss >> mv) fb.play(mv);
        Position g = fb.to_pos();
        if (g.n0 > 7) continue;
        uint64_t sg = psig(g);
        book[sg].push_back(g);
    }

    auto has_match = [&](Position g) -> bool {
        if (g.n0 > 7 || g.ep != -1) return false;
        uint64_t sg = psig(g);
        auto it = book.find(sg);
        if (it == book.end()) return false;
        for (const auto &p : it->second) if (pawns_reachable_quiet(p, g)) return true;
        return false;
    };

    std::vector<std::string> winners = {"BB", "BN", "BP"};
    std::string defs = "pnbrq";
    long long tot = 0, already_has_d0 = 0, already_has_d1 = 0, need_new = 0;
    std::map<std::string, long long> missing_specs;

    for (const auto &w : winners)
    for (size_t i = 0; i < defs.size(); i++)
    for (size_t j = i; j < defs.size(); j++) {
        std::string id = w + defs[i] + defs[j];
        std::ifstream in("/Users/computer/checkmate-work/tracks/t37_six_piece_kb2/unres3/" + id + ".bin", std::ios::binary);
        if (!in.is_open()) continue;
        Position f; f.n0 = 6; f.t = 1;
        f.h[0] = K; f.h[1] = k;
        f.h[2] = TYPES.find(id[0]); f.h[3] = TYPES.find(id[1]);
        f.h[4] = TYPES.find(id[2]); f.h[5] = TYPES.find(id[3]);
        uint64_t code;
        while (in.read(reinterpret_cast<char *>(&code), 8)) {
            tot++;
            for (int k0 = 0; k0 < 6; k0++) f.s[k0] = (code >> (6 * k0)) & 63;
            f.rights = (code >> 36) & 15;

            if (has_match(f)) {
                // Wait: even if f has a match, it might fail d0 due to forced capture! Check d1 too!
                bool has_quiet_d1 = false;
                f.reverse([&](const Position &g) {
                    if (g.n0 == 6 && g.static_ok() && has_match(g)) { has_quiet_d1 = true; return true; }
                    return false;
                }, true);
                if (has_quiet_d1) { already_has_d0++; continue; }
            }
            bool ok1 = false;
            std::string best_missing;
            f.reverse([&](const Position &g) {
                if (!g.static_ok() || g.n0 > 7) return false;
                if (g.n0 == 7 && g.h[6] != n) return false; // prefer n!
                if (g.ep != -1) return false;
                if (has_match(g)) { ok1 = true; return true; }
                if (best_missing.empty()) best_missing = make_spec(g);
                return false;
            }, true);
            if (ok1) { already_has_d1++; continue; }
            need_new++;
            if (!best_missing.empty()) missing_specs[best_missing]++;
            else missing_specs["NO_D1_N:" + make_spec(f)]++;
        }
    }

    std::cout << "Total unres3: " << tot
              << " | already_has_d0_match=" << already_has_d0
              << " | already_has_d1_match=" << already_has_d1
              << " | need_new_prefix=" << need_new << " (" << missing_specs.size() << " unique specs)\n";

    std::vector<std::pair<long long, std::string>> vs;
    for (const auto &[k, v] : missing_specs) vs.push_back({v, k});
    std::sort(vs.rbegin(), vs.rend());
    std::ofstream out("/Users/computer/checkmate-work/tracks/t37_six_piece_kb2/need_pass4_specs.txt");
    for (const auto &[v, k] : vs) out << k << " " << v << "\n";
    for (size_t i = 0; i < std::min<size_t>(25, vs.size()); i++) {
        std::cout << "  " << vs[i].second << " (" << vs[i].first << ")\n";
    }
    return 0;
}
