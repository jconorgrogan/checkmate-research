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

// Check if any bishop is sealed in a back-rank pocket (enemy corner OR own c1/f1 behind 2 home pawns!)
std::string bishop_pocket(const Position &f) {
    int bd[64] = {};
    for (int j = 0; j < f.n0; j++) bd[f.s[j]] = f.h[j];
    if (bd[0] == b && bd[9] == P) return "a1";
    if (bd[7] == b && bd[14] == P) return "h1";
    if (bd[56] == B && bd[49] == p) return "a8";
    if (bd[63] == B && bd[54] == p) return "h8";
    if (bd[2] == B && bd[9] == P && bd[11] == P) return "c1";
    if (bd[5] == B && bd[12] == P && bd[14] == P) return "f1";
    return "";
}

inline int ptok(const Position &f, int j) {
    int pc = f.h[j], sq = f.s[j];
    return pc * 16 + (typ(pc) == P ? (sq & 7) : typ(pc) == B ? (((sq >> 3) + (sq & 7)) & 1) : 0);
}
inline uint64_t psig(Position &f) {
    int tags[16];
    for (int j = 2; j < f.n0; j++) {
        tags[j] = ptok(f, j);
        for (int i = j; i > 2 && (tags[i] < tags[i - 1] || (tags[i] == tags[i - 1] && f.s[i] < f.s[i - 1])); i--) {
            std::swap(tags[i], tags[i - 1]); std::swap(f.s[i], f.s[i - 1]); std::swap(f.h[i], f.h[i - 1]);
        }
    }
    uint64_t ans = 0;
    for (int i = 2; i < f.n0; i++) ans = (ans << 8) + tags[i];
    return ans;
}

bool pawns_ok_quiet(const Position &pref, const Position &targ) {
    for (int j = 2; j < targ.n0; j++) {
        if (targ.h[j] == P && targ.s[j] < pref.s[j]) return false;
        if (targ.h[j] == p && targ.s[j] > pref.s[j]) return false;
    }
    for (int i = 2; i < targ.n0; i++) if (targ.h[i] == P)
        for (int j = 2; j < targ.n0; j++) if (targ.h[j] == p && (targ.s[i] & 7) == (targ.s[j] & 7))
            if ((pref.s[i] < pref.s[j]) != (targ.s[i] < targ.s[j])) return false;
    return true;
}

std::string make_spec(Position f) {
    std::vector<std::string> toks;
    int bp_fl = -1, bp_rk = -1;
    for (int j = 2; j < f.n0; j++) if (f.h[j] == p) { bp_fl = f.s[j] & 7; bp_rk = f.s[j] >> 3; }
    int min_wp_above = 99;
    if (bp_fl >= 0) {
        for (int j = 2; j < f.n0; j++) {
            if (f.h[j] == P && (f.s[j] & 7) == bp_fl && (f.s[j] >> 3) > bp_rk)
                min_wp_above = std::min(min_wp_above, f.s[j] >> 3);
        }
    }
    for (int j = 2; j < f.n0; j++) {
        int pc = f.h[j], sq = f.s[j];
        std::string s(1, TYPES[pc]);
        if (typ(pc) == P) s += char('a' + (sq & 7));
        else if (typ(pc) == B) s += (((sq >> 3) + (sq & 7)) & 1) ? 'L' : 'D';
        toks.push_back(s);
    }
    std::sort(toks.begin(), toks.end());
    std::string out = "r0:";
    for (size_t i = 0; i < toks.size(); i++) { if (i) out += ","; out += toks[i]; }
    if (min_wp_above < 99) out += std::string("|PASS:") + char('a' + bp_fl) + ":" + std::to_string(bp_rk + 1);
    std::string pk = bishop_pocket(f);
    if (!pk.empty()) out += "|CORNER:" + pk;
    return out;
}

int main() {
    setup_tables();
    std::unordered_map<uint64_t, std::vector<Position>> clean_book;
    std::ofstream clean_out("/Users/computer/checkmate-work/tracks/t37_six_piece_kb2/prefixes_kpb_clean.txt");
    std::ifstream pin("/Users/computer/checkmate-work/tracks/t37_six_piece_kb2/prefixes_kpb_all.txt");
    std::string ln;
    int dropped_pocket = 0, kept = 0;
    while (std::getline(pin, ln)) {
        if (ln.empty()) continue;
        std::istringstream ss(ln); std::string lbl, mv; ss >> lbl;
        FastBoard fb; fb.init();
        while (ss >> mv) fb.play(mv);
        Position g = fb.to_pos();
        if (g.n0 > 7 || g.chk(g.t)) continue;
        if (!bishop_pocket(g).empty()) { dropped_pocket++; continue; }
        clean_out << ln << "\n";
        kept++;
        uint64_t sg = psig(g);
        clean_book[sg].push_back(g);
    }
    std::cout << "Cleaned KPB book: kept=" << kept << " dropped_pocket=" << dropped_pocket << "\n";

    auto has_clean = [&](Position g) -> bool {
        if (g.n0 > 7 || g.ep != -1 || !bishop_pocket(g).empty()) return false;
        uint64_t sg = psig(g);
        auto it = clean_book.find(sg);
        if (it == clean_book.end()) return false;
        for (const auto &p : it->second) if (pawns_ok_quiet(p, g)) return true;
        return false;
    };

    std::vector<std::string> invs = {
        "PPBp", "PPBn", "PPBb", "PPBr", "PPBq",
        "PNBp", "PNBn", "PNBb", "PNBr", "PNBq",
        "PBBp", "PBBn", "PBBb", "PBBr", "PBBq",
        "PPPB", "PPNB", "PPBB", "PNNB", "PNBB", "PBBB"
    };

    std::map<std::string, long long> need_specs;
    long long tot = 0, has0 = 0, has1 = 0, need = 0;

    for (const auto &id : invs) {
        int nw = 0; for (char ch : id) if (ch >= 'A' && ch <= 'Z') nw++;
        std::string fname = "w" + std::to_string(nw) + "_" + id;
        std::ifstream in("/Users/computer/checkmate-work/tracks/t37_six_piece_kb2/unres_kpb1/" + fname + ".bin", std::ios::binary);
        if (!in.is_open()) continue;
        Position f; f.n0 = 6; f.t = 1; f.rights = 0;
        f.h[0] = K; f.h[1] = k;
        for (int q = 0; q < 4; q++) f.h[2 + q] = TYPES.find(id[q]);
        std::vector<uint64_t> buf(1 << 16);
        while (in) {
            in.read(reinterpret_cast<char *>(buf.data()), buf.size() * sizeof(uint64_t));
            size_t got = in.gcount() / sizeof(uint64_t);
            for (size_t idx = 0; idx < got; idx++) {
                uint64_t code = buf[idx];
                for (int k0 = 0; k0 < 6; k0++) f.s[k0] = (code >> (6 * k0)) & 63;
                tot++;
                if (!bishop_pocket(f).empty()) {
                    need++;
                    need_specs[make_spec(f)]++;
                    continue;
                }
                bool ok_q = false;
                f.reverse([&](const Position &g) {
                    if (g.n0 == 6 && g.static_ok() && has_clean(g)) { ok_q = true; return true; }
                    return false;
                }, true);
                if (ok_q) { has0++; continue; }

                bool ok1 = false;
                std::string best_miss;
                f.reverse([&](const Position &g) {
                    if (!g.static_ok() || g.n0 > 7 || g.ep != -1) return false;
                    if (g.n0 == 7 && g.h[6] != n) return false;
                    if (has_clean(g)) { ok1 = true; return true; }
                    if (best_miss.empty()) best_miss = make_spec(g);
                    return false;
                }, true);
                if (ok1) { has1++; continue; }
                need++;
                if (!best_miss.empty()) need_specs[best_miss]++;
                else need_specs["NO_D1:" + make_spec(f)]++;
            }
        }
    }

    std::cout << "Total unres_kpb1: " << tot << " | has_quiet_clean=" << has0
              << " | has_d1_clean=" << has1 << " | need_new=" << need
              << " (" << need_specs.size() << " unique specs)\n";

    std::vector<std::pair<long long, std::string>> vs;
    for (const auto &[k, v] : need_specs) vs.push_back({v, k});
    std::sort(vs.rbegin(), vs.rend());
    std::ofstream out("/Users/computer/checkmate-work/tracks/t37_six_piece_kb2/need_kpb_pass2.txt");
    for (const auto &[v, k] : vs) out << k << " " << v << "\n";
    for (size_t i = 0; i < std::min<size_t>(25, vs.size()); i++) std::cout << "  " << vs[i].second << " (" << vs[i].first << ")\n";
    return 0;
}
