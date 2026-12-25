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
    for (int fl = 0; fl < 8; fl++) {
        std::vector<int> wr, br;
        for (int j = 2; j < f.n0; j++) {
            if (f.h[j] == P && (f.s[j] & 7) == fl) wr.push_back(f.s[j] >> 3);
            if (f.h[j] == p && (f.s[j] & 7) == fl) br.push_back(f.s[j] >> 3);
        }
        if (wr.empty() || br.empty()) continue;
        std::sort(wr.begin(), wr.end()); std::sort(br.begin(), br.end());
        if (wr.back() > br.front()) {
            int max_b_below = -1;
            for (int r : br) if (r < wr.back()) max_b_below = std::max(max_b_below, r);
            bool has_b_above = (br.back() > wr.front());
            bool has_w_below = (wr.front() < br.front());
            out += std::string("|PASS:") + char('a' + fl) + ":" + std::to_string(max_b_below + 1);
            if (has_b_above) out += ":S";
            if (has_w_below) out += ":W";
        }
    }
    std::string pk = bishop_pocket(f);
    if (!pk.empty()) out += "|CORNER:" + pk;
    return out;
}

int main() {
    setup_tables();
    std::unordered_map<uint64_t, std::vector<Position>> book;
    std::ifstream pin("/Users/computer/checkmate-work/tracks/t37_six_piece_kb2/prefixes_kpb_v3.txt");
    std::string ln;
    while (std::getline(pin, ln)) {
        if (ln.empty()) continue;
        std::istringstream ss(ln); std::string lbl, mv; ss >> lbl;
        FastBoard fb; fb.init();
        while (ss >> mv) fb.play(mv);
        Position g = fb.to_pos();
        if (g.n0 > 8 || g.chk(g.t)) continue;
        uint64_t sg = psig(g);
        book[sg].push_back(g);
    }
    auto has_match = [&](Position g) -> bool {
        if (g.n0 > 8 || g.ep != -1) return false;
        std::string pk = bishop_pocket(g);
        uint64_t sg = psig(g);
        auto it = book.find(sg);
        if (it == book.end()) return false;
        for (const auto &p : it->second) if (bishop_pocket(p) == pk && pawns_ok_quiet(p, g)) return true;
        return false;
    };

    std::vector<std::pair<std::string, std::string>> sources = {
        {"BPpb", "/Users/computer/checkmate-work/tracks/t37_six_piece_kb2/unres_bp_p4/w2_BPpb.bin"},
        {"BPpp", "/Users/computer/checkmate-work/tracks/t37_six_piece_kb2/unres_bp_p4/w2_BPpp.bin"},
    };
    std::vector<std::string> kpb21 = {
        "PPBp", "PPBn", "PPBb", "PPBr", "PPBq",
        "PNBp", "PNBn", "PNBb", "PNBr", "PNBq",
        "PBBp", "PBBn", "PBBb", "PBBr", "PBBq",
        "PPPB", "PPNB", "PPBB", "PNNB", "PNBB", "PBBB"
    };
    for (const auto &id : kpb21) {
        int nw = 0; for (char ch : id) if (ch >= 'A' && ch <= 'Z') nw++;
        sources.push_back({id, "/Users/computer/checkmate-work/tracks/t37_six_piece_kb2/unres_kpb4/w" + std::to_string(nw) + "_" + id + ".bin"});
    }

    long long tot = 0, cnt_pocket = 0, cnt_need_8p = 0, cnt_already_7p = 0, cnt_need_7p = 0, cnt_fail7 = 0;
    std::map<std::string, long long> need_specs;

    for (const auto &[id, path] : sources) {
        std::ifstream in(path, std::ios::binary);
        if (!in.is_open()) continue;
        Position f; f.n0 = 6; f.t = 1; f.rights = 0;
        f.h[0] = K; f.h[1] = k;
        for (int q = 0; q < 4; q++) f.h[2 + q] = TYPES.find(id[q]);
        uint64_t code;
        while (in.read(reinterpret_cast<char *>(&code), 8)) {
            for (int k0 = 0; k0 < 6; k0++) f.s[k0] = (code >> (6 * k0)) & 63;
            tot++;

            // Depth-7 check!
            if (!f.chain_with_static(7, true)) {
                cnt_fail7++;
                std::cout << "FAIL_DEPTH_7: " << id << " " << f.to_fen() << "\n";
                continue;
            }

            if (!bishop_pocket(f).empty()) {
                cnt_pocket++;
                if (!has_match(f)) need_specs[make_spec(f)]++;
                continue;
            }

            // Check if a 2-ply chain stays <= 7 pieces AND NOT in check at ply 2!
            bool has_quiet_d2_7p = false;
            std::string first_7p_miss, first_8p_miss;
            f.reverse([&](const Position &g1) {
                if (!g1.static_ok() || g1.n0 > 7) return false;
                if (g1.n0 == 7 && g1.ep < 0 && g1.h[6] != n) return false;
                g1.reverse([&](const Position &g2) {
                    if (!g2.static_ok() || g2.n0 > 8 || g2.ep != -1) return false;
                    if (g2.n0 == 8 && typ(g2.h[7]) != N) return false;
                    // Prefer g2 where side to move is NOT in check!
                    if (g2.chk(g2.t)) return false;
                    if (g2.n0 <= 7) {
                        has_quiet_d2_7p = true;
                        if (has_match(g2)) return true;
                        if (first_7p_miss.empty()) first_7p_miss = make_spec(g2);
                    } else {
                        if (first_8p_miss.empty()) first_8p_miss = make_spec(g2);
                    }
                    return false;
                }, false);
                return false;
            }, true);

            if (has_quiet_d2_7p) {
                if (first_7p_miss.empty()) cnt_already_7p++;
                else { cnt_need_7p++; need_specs[first_7p_miss]++; }
            } else {
                cnt_need_8p++;
                if (!first_8p_miss.empty()) need_specs[first_8p_miss]++;
                else {
                    // Try ply-3!
                    need_specs["DEEP3:" + id + ":" + f.to_fen()]++;
                }
            }
        }
    }

    std::cout << "Total 5,219 analyzed:\n"
              << "  fail_depth7:    " << cnt_fail7 << "\n"
              << "  bishop_pocket:  " << cnt_pocket << "\n"
              << "  need_8p (+N+n): " << cnt_need_8p << "\n"
              << "  need_7p_spec:   " << cnt_need_7p << "\n"
              << "  already_7p_ok:  " << cnt_already_7p << "\n"
              << "  unique specs:   " << need_specs.size() << "\n";
    std::vector<std::pair<long long, std::string>> vs;
    for (const auto &[k, v] : need_specs) vs.push_back({v, k});
    std::sort(vs.rbegin(), vs.rend());
    std::ofstream out("/Users/computer/checkmate-work/tracks/t37_six_piece_kb2/need_kpb_8p.txt");
    for (const auto &[v, k] : vs) out << k << " " << v << "\n";
    for (size_t i = 0; i < std::min<size_t>(30, vs.size()); i++) std::cout << "  " << vs[i].second << " (" << vs[i].first << ")\n";
    return 0;
}
