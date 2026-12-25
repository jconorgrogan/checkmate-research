#include "chess6.hpp"
#include <fstream>
#include <map>
#include <set>

using namespace c6;

std::string corner_pocket(const Position &f) {
    int bd[64] = {};
    for (int j = 0; j < f.n0; j++) bd[f.s[j]] = f.h[j];
    if (bd[0] == b && bd[9] == P) return "a1";
    if (bd[7] == b && bd[14] == P) return "h1";
    if (bd[56] == B && bd[49] == p) return "a8";
    if (bd[63] == B && bd[54] == p) return "h8";
    return "";
}

bool black_has_quiet_unmover(const Position &g) {
    if (!g.locked(1)) return true;
    for (int j = 2; j < g.n0; j++) {
        if (col(g.h[j]) != 1 || g.locked(j)) continue;
        if (g.h[j] == p && (g.s[j] >> 3) == 6) continue;
        return true;
    }
    return false;
}

std::string make_spec(Position f) {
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
    if (max_bp_below >= 0) out += std::string("|PASS:") + char('a' + wp_fl) + ":" + std::to_string(max_bp_below + 1);
    std::string cp = corner_pocket(f);
    if (!cp.empty()) out += "|CORNER:" + cp;
    return out;
}

int main() {
    setup_tables();
    std::vector<std::string> winners = {"BB", "BN", "BP"};
    std::string defs = "pnbrq";
    std::map<std::string, long long> all_specs;

    for (const auto &w : winners)
    for (size_t i = 0; i < defs.size(); i++)
    for (size_t j = i; j < defs.size(); j++) {
        std::string id = w + defs[i] + defs[j];
        std::ifstream in("/Users/computer/checkmate-work/tracks/t37_six_piece_kb2/unres4/" + id + ".bin", std::ios::binary);
        if (!in.is_open()) continue;
        Position f; f.n0 = 6; f.t = 1;
        f.h[0] = K; f.h[1] = k;
        f.h[2] = TYPES.find(id[0]); f.h[3] = TYPES.find(id[1]);
        f.h[4] = TYPES.find(id[2]); f.h[5] = TYPES.find(id[3]);
        uint64_t code;
        while (in.read(reinterpret_cast<char *>(&code), 8)) {
            for (int k0 = 0; k0 < 6; k0++) f.s[k0] = (code >> (6 * k0)) & 63;
            f.rights = (code >> 36) & 15;
            // Collect ALL distinct valid 6p and 7p(+n) 1-ply predecessor specs (preferring 6p if black mobile, AND always adding 7p+n)!
            std::set<std::string> local_specs;
            f.reverse([&](const Position &g) {
                if (!g.static_ok() || g.n0 > 7 || g.ep != -1) return false;
                if (g.n0 == 7 && g.h[6] != n) return false;
                if (!black_has_quiet_unmover(g)) return false;
                local_specs.insert(make_spec(g));
                return false;
            }, true);
            // Pick at most 2 cleanest specs per position (one 6p if any, one 7p+n if any)
            bool got6 = false, got7 = false;
            for (const auto &sp : local_specs) {
                int commas = std::count(sp.begin(), sp.end(), ',');
                if (commas == 3 && !got6) { all_specs[sp]++; got6 = true; }
                if (commas == 4 && !got7) { all_specs[sp]++; got7 = true; }
            }
        }
    }

    std::ofstream out("/Users/computer/checkmate-work/tracks/t37_six_piece_kb2/fresh_pass5_specs.txt");
    for (const auto &[k, v] : all_specs) out << k << " " << v << "\n";
    std::cout << "Total fresh clean specs to build for ALL 5,613 unres4 positions: " << all_specs.size() << "\n";
    return 0;
}
