#include "chess6.hpp"
#include <fstream>
#include <sstream>
#include <map>
#include <set>
#include <unordered_map>
#include <filesystem>

using namespace c6;
namespace fs = std::filesystem;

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
std::string pocket_name(int m) {
    if (m & 1) return "a1"; if (m & 2) return "h1";
    if (m & 4) return "a8"; if (m & 8) return "h8";
    if (m & 16) return "c1"; if (m & 32) return "f1";
    if (m & 64) return "c8"; if (m & 128) return "f8";
    if (m & 256) return "b8"; if (m & 512) return "g8";
    if (m & 1024) return "b1"; if (m & 2048) return "g1";
    return "";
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
            bool has_b_above = (br.back() > wr.front() && br.size() >= 2);
            bool has_w_below = (wr.front() < br.front() && wr.size() >= 2);
            out += std::string("|PASS:") + char('a' + fl) + ":" + std::to_string(max_b_below + 1);
            if (has_b_above) out += ":S";
            if (has_w_below) out += ":W";
        }
    }
    int pm = bishop_pocket_mask(f);
    if (pm) out += "|CORNER:" + pocket_name(pm);
    return out;
}

int main() {
    setup_tables();
    std::unordered_map<uint64_t, std::vector<Position>> book;
    std::ifstream pin("prefixes_kpb_v5.txt");
    std::string ln;
    while (std::getline(pin, ln)) {
        if (ln.empty()) continue;
        std::istringstream ss(ln); std::string lbl, mv; ss >> lbl;
        int bd[64] = {}; const char *bw = "RNBQKBNR", *bb = "rnbqkbnr";
        for (int i = 0; i < 8; i++) { bd[i] = TYPES.find(bw[i]); bd[8+i]=P; bd[48+i]=p; bd[56+i]=TYPES.find(bb[i]); }
        int t = 0, rights = 15, king[2] = {4, 60};
        while (ss >> mv) {
            int s = parse_sq(mv, 0), d = parse_sq(mv, 2), pc = bd[s];
            if (typ(pc) == P && (s & 7) != (d & 7) && !bd[d]) bd[(s & 56) | (d & 7)] = 0;
            if (typ(pc) == K && std::abs((s & 7) - (d & 7)) == 2) {
                int rf = (d > s ? 7 : 0) + (t ? 56 : 0), rt = (s + d) / 2;
                bd[rt] = bd[rf]; bd[rf] = 0;
            }
            if (s == 0 || d == 0) rights &= ~1; if (s == 7 || d == 7) rights &= ~2;
            if (s == 56 || d == 56) rights &= ~4; if (s == 63 || d == 63) rights &= ~8;
            if (typ(pc) == K) { king[t] = d; rights &= (t ? 3 : 12); }
            if (mv.size() == 5) { char pr = mv[4]; if (t == 0 && pr >= 'a') pr -= 32; if (t == 1 && pr < 'a') pr += 32; pc = TYPES.find(pr); }
            bd[s] = 0; bd[d] = pc; t ^= 1;
        }
        Position f; f.t = t; f.rights = rights; f.n0 = 2; f.h[0] = K; f.h[1] = k; f.s[0] = king[0]; f.s[1] = king[1];
        for (int i = 0; i < 64; i++) if (bd[i] && typ(bd[i]) != K) { f.h[f.n0] = bd[i]; f.s[f.n0] = i; f.n0++; }
        if (f.n0 <= 8) book[canonical_sig(f)].push_back(f);
    }

    std::map<std::string, int> miss_specs;
    int has_book = 0, no_book = 0;
    for (auto &ent : fs::directory_iterator("unres_kpb6")) {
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

            // Check depth 1..3 for compat vs missing spec!
            std::set<std::string> found_compat, found_missing;
            std::function<void(const Position&, int, bool)> dfs = [&](const Position &cur, int d, bool top) {
                if (!cur.static_ok()) return;
                if (!top && cur.ep == -1 && !cur.chk(cur.t) && !cur.chk(1 - cur.t)) {
                    Position h = cur;
                    uint64_t sg = canonical_sig(h);
                    auto it = book.find(sg);
                    bool ok = false;
                    if (it != book.end()) for (const auto &g : it->second) if (compat(g, h)) { ok = true; break; }
                    if (ok) found_compat.insert(make_spec(cur) + "@d" + std::to_string(3 - d));
                    else found_missing.insert(make_spec(cur));
                }
                if (d == 0) return;
                cur.reverse([&](const Position &g) {
                    if (g.n0 > 8) return false;
                    if (g.n0 > cur.n0 && g.ep < 0 && typ(g.h[cur.n0]) != N && typ(g.h[cur.n0]) != R) return false;
                    dfs(g, d - 1, false);
                    return false;
                }, top);
            };
            dfs(f, 3, true);
            if (!found_compat.empty()) {
                has_book++;
                std::cout << "HAS_BOOK " << id << " " << f.to_fen() << " -> " << *found_compat.begin() << "\n";
            } else {
                no_book++;
                std::string sp = found_missing.empty() ? "NONE_D3" : *found_missing.begin();
                std::cout << "NO_BOOK  " << id << " " << f.to_fen() << " -> " << sp << "\n";
                if (!found_missing.empty()) miss_specs[sp]++;
            }
        }
    }
    std::cout << "\nhas_book=" << has_book << " no_book=" << no_book << "\n";
    for (auto &[k, v] : miss_specs) std::cout << "  MISS: " << v << " " << k << "\n";
}
