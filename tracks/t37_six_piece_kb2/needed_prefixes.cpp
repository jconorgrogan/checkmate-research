#include "chess6.hpp"
#include <fstream>
#include <sstream>
#include <map>
#include <set>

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

std::string desc_pos_sig(Position f, bool include_passed_ranks = false) {
    // Describe non-kings canonically: rights + sorted tokens
    std::vector<std::string> toks;
    int wp_file = -1, wp_rank = -1;
    for (int j = 2; j < f.n0; j++) if (f.h[j] == P) { wp_file = f.s[j] & 7; wp_rank = f.s[j] >> 3; }

    for (int j = 2; j < f.n0; j++) {
        int pc = f.h[j], sq = f.s[j];
        std::string s;
        s += TYPES[pc];
        if (typ(pc) == P) {
            s += char('a' + (sq & 7));
            if (include_passed_ranks) s += char('1' + (sq >> 3));
        } else if (typ(pc) == B) {
            s += (((sq >> 3) + (sq & 7)) & 1) ? 'L' : 'D';
        } else if (f.locked(j)) {
            s += std::string("@") + sq_name(sq);
        }
        toks.push_back(s);
    }
    std::sort(toks.begin(), toks.end());
    std::string out = "r" + std::to_string(f.rights) + ":";
    for (size_t i = 0; i < toks.size(); i++) {
        if (i) out += ",";
        out += toks[i];
    }
    return out;
}

// Check if a prefix position g can QUIETLY reach target f's pawn ranks!
bool pawn_ranks_home(const Position &g) {
    // Check if every White pawn is at rank 2 (index 1) and every Black pawn is at rank 7 (index 6)
    // (or doubled Black pawn at 6 and 5).
    int bp_cnt[8] = {};
    for (int j = 2; j < g.n0; j++) if (g.h[j] == p) bp_cnt[g.s[j] & 7]++;
    for (int j = 2; j < g.n0; j++) {
        if (g.h[j] == P && (g.s[j] >> 3) != 1) return false;
        if (g.h[j] == p) {
            int fl = g.s[j] & 7, rk = g.s[j] >> 3;
            if (bp_cnt[fl] == 1 && rk != 6) return false;
            if (bp_cnt[fl] == 2 && rk != 6 && rk != 5) return false;
        }
    }
    return true;
}

int main() {
    setup_tables();
    // 1) Scan existing prefixes_master.txt for home-rank 6p and 7p signatures
    std::set<std::string> have_home;
    std::set<std::string> have_any;
    std::ifstream pin("/Users/computer/checkmate-work/tracks/t37_six_piece_kb2/prefixes_master.txt");
    std::string ln;
    while (std::getline(pin, ln)) {
        if (ln.empty()) continue;
        std::istringstream ss(ln);
        std::string lbl, mv;
        ss >> lbl;
        FastBoard fb; fb.init();
        while (ss >> mv) fb.play(mv);
        Position g = fb.to_pos();
        if (g.n0 > 7) continue;
        std::string ds = desc_pos_sig(g, false);
        have_any.insert(ds);
        if (pawn_ranks_home(g)) have_home.insert(ds);
    }

    // 2) Scan all unres2/*.bin and classify every single residual!
    std::vector<std::string> winners = {"BB", "BN", "BP"};
    std::string defs = "pnbrq";
    std::map<std::string, long long> need6_home;
    std::map<std::string, long long> need7_n;
    std::map<std::string, long long> need6_passed;
    long long tot_unres = 0, passed_cnt = 0, forced_cap_cnt = 0, locked_all_black = 0;

    for (const auto &w : winners)
    for (size_t i = 0; i < defs.size(); i++)
    for (size_t j = i; j < defs.size(); j++) {
        std::string id = w + defs[i] + defs[j];
        std::ifstream in("/Users/computer/checkmate-work/tracks/t37_six_piece_kb2/unres2/" + id + ".bin", std::ios::binary);
        if (!in.is_open()) continue;
        Position f; f.n0 = 6; f.t = 1;
        f.h[0] = K; f.h[1] = k;
        f.h[2] = TYPES.find(id[0]); f.h[3] = TYPES.find(id[1]);
        f.h[4] = TYPES.find(id[2]); f.h[5] = TYPES.find(id[3]);
        uint64_t code;
        while (in.read(reinterpret_cast<char *>(&code), 8)) {
            tot_unres++;
            for (int k0 = 0; k0 < 6; k0++) f.s[k0] = (code >> (6 * k0)) & 63;
            f.rights = (code >> 36) & 15;

            std::string ds6 = desc_pos_sig(f, false);
            if (!have_home.count(ds6)) need6_home[ds6]++;

            // Check if P and p are passed on same file!
            bool is_passed = false;
            int wp_sq = -1;
            for (int q = 2; q < 6; q++) if (f.h[q] == P) wp_sq = f.s[q];
            if (wp_sq >= 0) {
                for (int q = 2; q < 6; q++) {
                    if (f.h[q] == p && (f.s[q] & 7) == (wp_sq & 7) && wp_sq > f.s[q]) {
                        is_passed = true;
                    }
                }
            }
            if (is_passed) {
                passed_cnt++;
                // Need passed prefix with p at its rank (or r_p) and P at r_p+1!
                Position fp = f;
                // Record canonical passed requirement: exact file & rank of same-file pawns!
                int fl = wp_sq & 7;
                int min_bp_rk = 7, max_bp_below = -1;
                for (int q = 2; q < 6; q++) {
                    if (f.h[q] == p && (f.s[q] & 7) == fl && f.s[q] < wp_sq) {
                        max_bp_below = std::max(max_bp_below, f.s[q] >> 3);
                        min_bp_rk = std::min(min_bp_rk, f.s[q] >> 3);
                    }
                }
                // Create spec: same-file p at max_bp_below, P at max_bp_below+1 (and if another p on same file above P, at 7; if below, at max_bp_below-1)
                std::string pspec = ds6 + "|PASS:" + char('a' + fl) + ":" + std::to_string(max_bp_below + 1);
                need6_passed[pspec]++;
            }

            // Check if every 1-ply retraction is a capture (n0==7)!
            bool has_quiet_rev = false;
            f.reverse([&](const Position &g) {
                if (g.n0 == 6 && g.static_ok()) { has_quiet_rev = true; return true; }
                return false;
            }, true);
            if (!has_quiet_rev) forced_cap_cnt++;

            // Record the 7-piece (+n) signature!
            Position f7 = f;
            f7.h[6] = n; f7.s[6] = 0; f7.n0 = 7;
            std::string ds7 = desc_pos_sig(f7, false);
            if (!have_home.count(ds7)) need7_n[ds7]++;

            if (f.rights == 12) locked_all_black++;
        }
    }

    std::cout << "Total unres2: " << tot_unres << "\n"
              << "  passed P>p same-file: " << passed_cnt << " (" << need6_passed.size() << " specs)\n"
              << "  forced capture on ply 1: " << forced_cap_cnt << "\n"
              << "  missing 6-piece HOME-rank sigs: " << need6_home.size() << "\n"
              << "  missing 7-piece (+n) HOME-rank sigs: " << need7_n.size() << "\n";

    std::ofstream o1("/Users/computer/checkmate-work/tracks/t37_six_piece_kb2/need_home6.txt");
    for (const auto &[k, v] : need6_home) o1 << k << " " << v << "\n";
    std::ofstream o2("/Users/computer/checkmate-work/tracks/t37_six_piece_kb2/need_home7n.txt");
    for (const auto &[k, v] : need7_n) o2 << k << " " << v << "\n";
    std::ofstream o3("/Users/computer/checkmate-work/tracks/t37_six_piece_kb2/need_passed6.txt");
    for (const auto &[k, v] : need6_passed) o3 << k << " " << v << "\n";

    std::cout << "Top missing 6-piece HOME sigs:\n";
    std::vector<std::pair<long long, std::string>> v6;
    for (const auto &[k, v] : need6_home) v6.push_back({v, k});
    std::sort(v6.rbegin(), v6.rend());
    for (size_t i = 0; i < std::min<size_t>(10, v6.size()); i++) std::cout << "  " << v6[i].second << " (" << v6[i].first << ")\n";

    std::cout << "Top missing 7-piece (+n) HOME sigs:\n";
    std::vector<std::pair<long long, std::string>> v7;
    for (const auto &[k, v] : need7_n) v7.push_back({v, k});
    std::sort(v7.rbegin(), v7.rend());
    for (size_t i = 0; i < std::min<size_t>(10, v7.size()); i++) std::cout << "  " << v7[i].second << " (" << v7[i].first << ")\n";
    return 0;
}
