#include "chess6.hpp"
#include <fstream>
#include <sstream>
#include <map>
#include <set>
#include <unordered_map>
#include <filesystem>

using namespace c6;
namespace fs = std::filesystem;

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
    if (bd[57] == B && bd[48] == p && bd[50] == p) m |= 256; // b8!
    if (bd[62] == B && bd[53] == p && bd[55] == p) m |= 512; // g8!
    if (bd[1] == b && bd[8] == P && bd[10] == P) m |= 1024; // b1!
    if (bd[6] == b && bd[13] == P && bd[15] == P) m |= 2048; // g1!
    return m;
}
std::string pocket_name(int m) {
    if (m & 1) return "a1"; if (m & 2) return "h1";
    if (m & 4) return "a8"; if (m & 8) return "h8";
    if (m & 16) return "c1"; if (m & 32) return "f1";
    if (m & 64) return "c8"; if (m & 128) return "f8";
    if (m & 256) return "b8"; if (m & 512) return "g8";
    if (m & 1024) return "b1"; if (m & 2048) return "g1";
    return "";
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
        }
    }
    uint64_t ans = f.rights;
    for (int i = 2; i < f.n0; i++) ans = (ans << 8) + tags[i];
    return ans;
}
bool compat(const Position &pref, const Position &targ) {
    if (bishop_pocket_mask(pref) != bishop_pocket_mask(targ)) return false;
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
    int pm = bishop_pocket_mask(f);
    if (pm) out += "|CORNER:" + pocket_name(pm);
    return out;
}

std::unordered_map<uint64_t, std::vector<Position>> book;
bool has_compat(Position f) {
    if (f.ep != -1) return false;
    uint64_t sg = canonical_sig(f);
    auto it = book.find(sg);
    if (it == book.end()) return false;
    for (const auto &g : it->second) if (compat(g, f)) return true;
    return false;
}

int main() {
    setup_tables();
    std::ifstream pin("prefixes_kpb_v4.txt");
    std::string ln;
    while (std::getline(pin, ln)) {
        if (ln.empty()) continue;
        std::istringstream ss(ln); std::string lbl, mv; ss >> lbl;
        FastBoard b; b.init(); while (ss >> mv) b.play(mv);
        Position f = b.to_pos();
        if (f.n0 > 8) continue;
        uint64_t sg = canonical_sig(f);
        book[sg].push_back(f);
    }

    std::map<std::string, int> need_specs;
    int already_ok = 0, need_new = 0, no_4ply = 0;
    std::vector<std::string> sample_ok, sample_no4;

    for (auto dir : {"unres_bp_p5", "unres_kpb5"}) {
        for (auto &ent : fs::directory_iterator(dir)) {
            if (ent.path().extension() != ".bin" || fs::file_size(ent.path()) == 0) continue;
            std::string id = ent.path().stem().string().substr(3);
            std::ifstream in(ent.path(), std::ios::binary | std::ios::ate);
            size_t npos = in.tellg() / sizeof(uint64_t); in.seekg(0);
            std::vector<uint64_t> data(npos);
            in.read((char*)data.data(), npos * sizeof(uint64_t));
            int p0 = TYPES.find(id[0]), p1 = TYPES.find(id[1]), p2 = TYPES.find(id[2]), p3 = TYPES.find(id[3]);
            for (uint64_t code : data) {
                Position f; f.n0 = 6; f.t = 1;
                f.h[0] = K; f.h[1] = k; f.h[2] = p0; f.h[3] = p1; f.h[4] = p2; f.h[5] = p3;
                for (int k0 = 0; k0 < 6; k0++) f.s[k0] = (code >> (6 * k0)) & 63;
                f.rights = (code >> 36) & 15;

                // Check up to depth 4 for ANY compatible prefix OR best missing spec!
                bool found_ok = false;
                std::string best_spec;
                int best_score = 999;

                std::function<void(const Position&, int, bool)> dfs = [&](const Position &cur, int d, bool top) {
                    if (found_ok || !cur.static_ok()) return;
                    if (cur.ep == -1 && !cur.chk(cur.t) && !cur.chk(1 - cur.t)) {
                        if (has_compat(cur)) { found_ok = true; return; }
                        if (cur.n0 <= 8) {
                            int pm = bishop_pocket_mask(cur);
                            int sc = (cur.n0 - 6) * 10 + (pm ? 5 : 0) + (4 - d);
                            if (sc < best_score) { best_score = sc; best_spec = make_spec(cur); }
                        }
                    }
                    if (d == 0) return;
                    cur.reverse([&](const Position &g) {
                        if (g.n0 > 8) return false;
                        if (g.n0 > cur.n0 && g.ep < 0 && typ(g.h[cur.n0]) != N) return false;
                        dfs(g, d - 1, false);
                        return found_ok;
                    }, top);
                };
                dfs(f, 4, true);
                if (found_ok) {
                    already_ok++;
                    if (sample_ok.size() < 25) sample_ok.push_back(id + " " + f.to_fen());
                } else if (!best_spec.empty()) {
                    need_new++;
                    need_specs[best_spec]++;
                } else {
                    no_4ply++;
                    if (sample_no4.size() < 25) sample_no4.push_back(id + " " + f.to_fen());
                }
            }
        }
    }
    std::cout << "already_ok=" << already_ok << " need_new=" << need_new << " no_4ply=" << no_4ply
              << " unique_need=" << need_specs.size() << "\n";
    std::ofstream out("need_final1122.txt");
    std::vector<std::pair<int, std::string>> srt;
    for (auto &[k, v] : need_specs) srt.push_back({v, k});
    std::sort(srt.rbegin(), srt.rend());
    for (auto &[v, k] : srt) out << k << " " << v << "\n";
    std::cout << "\nTOP 30 MISSING SPECS:\n";
    for (size_t i = 0; i < std::min<size_t>(30, srt.size()); i++)
        std::cout << "  " << srt[i].first << "  " << srt[i].second << "\n";
    std::cout << "\nSAMPLE ALREADY_OK (routing/depth failed even though prefix exists):\n";
    for (auto &s : sample_ok) std::cout << "  " << s << "\n";
    std::cout << "\nSAMPLE NO_4PLY (need >4 plies or non-N capture):\n";
    for (auto &s : sample_no4) std::cout << "  " << s << "\n";
}
