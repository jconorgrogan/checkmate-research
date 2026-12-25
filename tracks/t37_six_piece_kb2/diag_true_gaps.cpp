#include "chess6.hpp"
#include <fstream>
#include <sstream>
#include <map>
#include <set>
#include <unordered_map>
#include <filesystem>

using namespace c6;
namespace fs = std::filesystem;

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
bool has_quiet_rev(const Position &f) {
    if (f.ep != -1) return false;
    U occ = f.occ();
    int t = f.t, mover = 1 - t;
    for (int j = 0; j < f.n0; j++) {
        if (col(f.h[j]) != mover || f.locked(j)) continue;
        int a = f.s[j];
        U poss = (typ(f.h[j]) == P) ? ((a + (mover ? 8 : -8) >= 8 && a + (mover ? 8 : -8) < 56) ? (bit(a + (mover ? 8 : -8)) & ~occ) : 0ULL) : (att[f.h[j]][a] & ~occ);
        while (poss) {
            int b0 = pop(poss);
            if (lineTo[a][b0] & occ) continue;
            U occ2 = occ ^ bit(a) ^ bit(b0);
            Position g = f; g.s[j] = b0;
            bool bad = false;
            for (int l = 0; l < g.n0; l++) if (col(g.h[l]) == mover && hits(g.h[l], g.s[l], g.s[t], occ2)) { bad = true; break; }
            if (!bad) {
                for (int l = 0; l < g.n0; l++) if (col(g.h[l]) == t && hits(g.h[l], g.s[l], g.s[mover], occ2)) { bad = true; break; }
            }
            if (!bad) return true;
        }
    }
    return false;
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

    std::map<std::string, int> need_specs;
    int real_ok = 0, need_new = 0, impossible_4 = 0;
    std::vector<std::string> ok_samples, imp_samples;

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

                bool found_ok = false;
                std::string best_spec;
                int best_score = 9999;

                // Search up to depth 4; require cur to be NOT in check AND have >=1 quiet reverse move (so A* can actually escape!)
                std::function<void(const Position&, int, bool)> dfs = [&](const Position &cur, int d, bool top) {
                    if (found_ok || !cur.static_ok()) return;
                    if (!top && cur.ep == -1 && !cur.chk(cur.t) && !cur.chk(1 - cur.t) && has_quiet_rev(cur)) {
                        if (has_compat(cur)) { found_ok = true; return; }
                        if (cur.n0 <= 8) {
                            int pm = bishop_pocket_mask(cur);
                            int sc = (cur.n0 - 6) * 20 + (4 - d) * 3 + (pm ? 10 : 0);
                            if (sc < best_score) { best_score = sc; best_spec = make_spec(cur); }
                        }
                    }
                    if (d == 0) return;
                    cur.reverse([&](const Position &g) {
                        if (g.n0 > 8) return false;
                        if (g.n0 > cur.n0 && g.ep < 0 && typ(g.h[cur.n0]) != N && typ(g.h[cur.n0]) != R) return false;
                        dfs(g, d - 1, false);
                        return found_ok;
                    }, top);
                };
                dfs(f, 4, true);
                if (found_ok) {
                    real_ok++;
                    if (ok_samples.size() < 20) ok_samples.push_back(id + " " + f.to_fen());
                } else if (!best_spec.empty()) {
                    need_new++;
                    need_specs[best_spec]++;
                } else {
                    impossible_4++;
                    imp_samples.push_back(id + " " + f.to_fen());
                }
            }
        }
    }
    std::cout << "real_ok=" << real_ok << " need_new=" << need_new << " imp4=" << impossible_4
              << " unique_need=" << need_specs.size() << "\n";
    std::ofstream out("need_true1122.txt");
    std::vector<std::pair<int, std::string>> srt;
    for (auto &[k, v] : need_specs) srt.push_back({v, k});
    std::sort(srt.rbegin(), srt.rend());
    for (auto &[v, k] : srt) out << k << " " << v << "\n";
    std::cout << "\nALL MISSING SPECS (" << srt.size() << "):\n";
    for (auto &[v, k] : srt) std::cout << "  " << v << "  " << k << "\n";
    std::cout << "\nREAL_OK SAMPLES:\n";
    for (auto &s : ok_samples) std::cout << "  " << s << "\n";
    std::cout << "\nIMP4 SAMPLES (" << imp_samples.size() << "):\n";
    for (auto &s : imp_samples) std::cout << "  " << s << "\n";
}
