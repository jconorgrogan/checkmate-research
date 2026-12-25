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
    return m;
}
std::string sig_str(const Position &f) {
    std::vector<std::string> toks;
    for (int j = 2; j < f.n0; j++) {
        int pc = f.h[j], sq = f.s[j];
        std::string s(1, TYPES[pc]);
        if (typ(pc) == P) s += char('a' + (sq & 7));
        else if (typ(pc) == B) s += (((sq >> 3) + (sq & 7)) & 1) ? 'L' : 'D';
        toks.push_back(s);
    }
    std::sort(toks.begin(), toks.end());
    std::string out = "r" + std::to_string(f.rights) + ":";
    for (size_t i = 0; i < toks.size(); i++) { if (i) out += ","; out += toks[i]; }
    int pm = bishop_pocket_mask(f);
    if (pm) out += "|PM:" + std::to_string(pm);
    return out;
}

int main() {
    setup_tables();
    std::vector<std::pair<std::string, std::string>> files;
    for (auto dir : {"unres_bp_p5", "unres_kpb5"}) {
        for (auto &ent : fs::directory_iterator(dir)) {
            if (ent.path().extension() != ".bin") continue;
            auto sz = fs::file_size(ent.path());
            if (sz == 0) continue;
            std::string fn = ent.path().stem().string();
            std::string id = fn.substr(3);
            files.push_back({id, ent.path().string()});
        }
    }
    std::sort(files.begin(), files.end());
    int total = 0;
    std::map<std::string, int> by_sig;
    std::map<std::string, std::string> sample_fen;
    for (auto &[id, path] : files) {
        std::ifstream in(path, std::ios::binary | std::ios::ate);
        size_t npos = in.tellg() / sizeof(uint64_t); in.seekg(0);
        std::vector<uint64_t> data(npos);
        in.read((char*)data.data(), npos * sizeof(uint64_t));
        total += npos;
        int p0 = TYPES.find(id[0]), p1 = TYPES.find(id[1]), p2 = TYPES.find(id[2]), p3 = TYPES.find(id[3]);
        std::cout << "\n=== " << id << " (" << npos << ") ===\n";
        int shown = 0;
        for (uint64_t code : data) {
            Position f; f.n0 = 6; f.t = 1;
            f.h[0] = K; f.h[1] = k; f.h[2] = p0; f.h[3] = p1; f.h[4] = p2; f.h[5] = p3;
            for (int k0 = 0; k0 < 6; k0++) f.s[k0] = (code >> (6 * k0)) & 63;
            f.rights = (code >> 36) & 15;
            std::string ss = id + " " + sig_str(f);
            by_sig[ss]++;
            if (!sample_fen.count(ss)) sample_fen[ss] = f.to_fen();
            if (shown < 4) {
                std::cout << "  " << f.to_fen() << "  [" << sig_str(f) << "]\n";
                shown++;
            }
        }
    }
    std::cout << "\nTOTAL=" << total << " unique_id_sigs=" << by_sig.size() << "\n";
    std::vector<std::pair<int, std::string>> srt;
    for (auto &[k, v] : by_sig) srt.push_back({v, k});
    std::sort(srt.rbegin(), srt.rend());
    std::cout << "\nTOP 40 SIGS:\n";
    for (size_t i = 0; i < std::min<size_t>(40, srt.size()); i++) {
        std::cout << "  " << srt[i].first << "  " << srt[i].second << "  ex: " << sample_fen[srt[i].second] << "\n";
    }
}
