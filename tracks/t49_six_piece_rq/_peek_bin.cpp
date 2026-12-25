#include "audit49.h"
int main(int argc, char **argv) {
    for (int i = 1; i < argc; i++) {
        string path = argv[i];
        string id = filesystem::path(path).stem().string();
        int p4[4]; for (int k=0;k<4;k++) p4[k] = TYPES.find(id[k]); sort(p4, p4+4);
        ifstream in(path, ios::binary);
        uint64_t code; int n = 0;
        cout << "=== " << id << " ===\n";
        while (n < 6 && in.read(reinterpret_cast<char*>(&code), sizeof(code))) {
            Position f = unpack_pos6(code, p4);
            cout << "  " << f.fen() << "\n";
            n++;
        }
    }
}
