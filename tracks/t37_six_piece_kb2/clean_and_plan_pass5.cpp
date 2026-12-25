#include "chess6.hpp"
#include <fstream>
#include <sstream>
#include <map>
#include <set>
#include <unordered_map>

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

// Check enemy-corner pocket: returns "" or "a1"/"h1"/"a8"/"h8"
std::string corner_pocket(const Position &f) {
    int bd[64] = {};
    for (int j = 0; j < f.n0; j++) bd[f.s[j]] = f.h[j];
    if (bd[0] == b && bd[9] == P) return "a1";
    if (bd[7] == b && bd[14] == P) return "h1";
    if (bd[56] == B && bd[49] == p) return "a8";
    if (bd[63] == B && bd[54] == p) return "h8";
    return "";
}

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
    for (int j = 2; j < targ.n0; j++) {
        if (targ.h[j] == P && targ.s[j] < pref.s[j]) return false;
        if (targ.h[j] == p && targ.s[j] > pref.s[j]) return false;
    }
    for (int i = 2; i < targ.n0; i++) if (targ.h[i] == P)
        for (int j = 2; j < targ.n0; j++) if (targ.h[j] == p && (targ.s[i] & 7) == (targ.s[j] & 7)) {
            if ((pref.s[i] < pref.s[j]) != (targ.s[i] < targ.s[j])) return false;
        }
    return true;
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

// Check if Black has ANY non-frozen piece that can move backward quietly (not locked king/rook, not rank-7 pawn)!
bool black_has_quiet_unmover(const Position &g) {
    if (!g.locked(1)) return true; // Black king free!
    for (int j = 2; j < g.n0; j++) {
        if (col(g.h[j]) != 1) continue;
        if (g.locked(j)) continue;
        if (g.h[j] == p && (g.s[j] >> 3) == 6) continue;
        return true;
    }
    return false;
}

int main() {
    setup_tables();
    std::unordered_map<uint64_t, std::vector<Position>> clean_book;
    std::ofstream clean_out("/Users/computer/checkmate-work/tracks/t37_six_piece_kb2/prefixes_clean.txt");
    std::ifstream pin("/Users/computer/checkmate-work/tracks/t37_six_piece_kb2/prefixes_v3.txt");
    std::string ln;
    int tot_p = 0, in_chk = 0, trapped_p = 0, kept_p = 0;
    while (std::getline(pin, ln)) {
        if (ln.empty()) continue;
        tot_p++;
        std::istringstream ss(ln);
        std::string lbl, mv; ss >> lbl;
        FastBoard fb; fb.init();
        while (ss >> mv) fb.play(mv);
        Position g = fb.to_pos();
        if (g.n0 > 7) continue;
        if (g.chk(g.t)) { in_chk++; continue; } // DROP in-check prefix endpoints!
        if (!corner_pocket(g).empty()) { trapped_p++; continue; } // DROP accidentally corner-trapped prefixes!
        kept_p++;
        clean_out << ln << "\n";
        uint64_t sg = psig(g);
        clean_book[sg].push_back(g);
    }
    std::cout << "Audited " << tot_p << " prefixes: dropped in_check=" << in_chk
              << ", accidentally_trapped=" << trapped_p << ", kept clean=" << kept_p << "\n";

    auto has_clean_match = [&](Position g) -> bool {
        if (g.n0 > 7 || g.ep != -1 || !corner_pocket(g).empty()) return false;
        uint64_t sg = psig(g);
        auto it = clean_book.find(sg);
        if (it == clean_book.end()) return false;
        for (const auto &p : it->second) if (pawns_reachable_quiet(p, g)) return true;
        return false;
    };

    std::vector<std::string> winners = {"BB", "BN", "BP"};
    std::string defs = "pnbrq";
    std::map<std::string, long long> need_specs;
    std::map<std::string, long long> already_clean_by_inv;
    long long tot_u = 0, cnt_corner = 0, cnt_need_clean = 0, cnt_already_clean = 0;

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
            tot_u++;
            for (int k0 = 0; k0 < 6; k0++) f.s[k0] = (code >> (6 * k0)) & 63;
            f.rights = (code >> 36) & 15;

            if (!corner_pocket(f).empty()) {
                cnt_corner++;
                // Check if quiet d1 works or needs +n!
                bool has_q = false;
                f.reverse([&](const Position &g) {
                    if (g.n0 == 6 && g.static_ok() && black_has_quiet_unmover(g)) { has_q = true; return true; }
                    return false;
                }, true);
                if (has_q) need_specs[make_spec(f)]++;
                else {
                    // Needs 7-piece (+n) corner prefix!
                    bool added = false;
                    f.reverse([&](const Position &g) {
                        if (g.n0 == 7 && g.h[6] == n && g.static_ok() && g.ep == -1) {
                            need_specs[make_spec(g)]++; added = true; return true;
                        }
                        return false;
                    }, true);
                    if (!added) need_specs[make_spec(f)]++;
                }
                continue;
            }

            // Not corner-trapped: check if a 1-ply retraction g WITH black_has_quiet_unmover(g) has a CLEAN match!
            bool ok = false;
            std::string first_missing;
            f.reverse([&](const Position &g) {
                if (!g.static_ok() || g.n0 > 7 || g.ep != -1) return false;
                if (g.n0 == 7 && g.h[6] != n) return false;
                if (!black_has_quiet_unmover(g)) return false;
                if (has_clean_match(g)) { ok = true; return true; }
                if (first_missing.empty()) first_missing = make_spec(g);
                return false;
            }, true);
            if (ok) {
                cnt_already_clean++;
                already_clean_by_inv[id]++;
            } else {
                cnt_need_clean++;
                if (!first_missing.empty()) need_specs[first_missing]++;
                else need_specs["SPECIAL:" + id + ":" + f.to_fen()]++;
            }
        }
    }

    std::cout << "Classified all " << tot_u << " unres4 positions:\n"
              << "  corner_pocket:  " << cnt_corner << "\n"
              << "  need_new_clean: " << cnt_need_clean << "\n"
              << "  already_clean:  " << cnt_already_clean << "\n"
              << "  total unique specs to build: " << need_specs.size() << "\n";
    std::cout << "Already-clean by inventory:\n";
    for (const auto &[k, v] : already_clean_by_inv) std::cout << "  " << k << ": " << v << "\n";

    std::vector<std::pair<long long, std::string>> vs;
    for (const auto &[k, v] : need_specs) vs.push_back({v, k});
    std::sort(vs.rbegin(), vs.rend());
    std::ofstream out("/Users/computer/checkmate-work/tracks/t37_six_piece_kb2/need_pass5_specs.txt");
    for (const auto &[v, k] : vs) out << k << " " << v << "\n";
    std::cout << "Top 25 Pass-5 specs:\n";
    for (size_t i = 0; i < std::min<size_t>(25, vs.size()); i++) std::cout << "  " << vs[i].second << " (" << vs[i].first << ")\n";
    return 0;
}
