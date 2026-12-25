#include "chess6.hpp"
#include <fstream>
#include <filesystem>
#include <vector>
#include <algorithm>

using namespace c6;
namespace fs = std::filesystem;

int main() {
    setup_tables();
    int tot = 0;
    for (auto &ent : fs::directory_iterator("unres_kpb6")) {
        if (ent.path().extension() != ".bin" || fs::file_size(ent.path()) == 0) continue;
        std::string id = ent.path().stem().string().substr(3);
        std::ifstream in(ent.path(), std::ios::binary | std::ios::ate);
        size_t npos = in.tellg() / sizeof(uint64_t); in.seekg(0);
        std::vector<uint64_t> data(npos);
        in.read((char*)data.data(), npos * sizeof(uint64_t));
        int p0 = TYPES.find(id[0]), p1 = TYPES.find(id[1]), p2 = TYPES.find(id[2]), p3 = TYPES.find(id[3]);
        std::cout << "\n=== " << id << " (" << npos << ") ===\n";
        for (uint64_t code : data) {
            Position f; f.n0 = 6; f.t = 1;
            f.h[0] = K; f.h[1] = k; f.h[2] = p0; f.h[3] = p1; f.h[4] = p2; f.h[5] = p3;
            for (int k0 = 0; k0 < 6; k0++) f.s[k0] = (code >> (6 * k0)) & 63;
            f.rights = (code >> 36) & 15;
            std::cout << "  " << f.to_fen() << "\n";
            tot++;
        }
    }
    std::cout << "\nTOTAL = " << tot << "\n";
}
