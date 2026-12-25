#include <iostream>
#include <fstream>
#include <string>
#include "/Users/computer/checkmate-work/tracks/t20_cleanroom_qc/clean_chess.hpp"
using namespace std;

bool clean_viable(const cc::Board &b, int d, bool root) {
    if (d == 0) return true;
    auto preds = cc::retro_predecessors(b, root);
    for (const auto &p : preds) {
        if (clean_viable(p, d - 1, false)) return true;
    }
    return false;
}
int main() {
    ifstream in("A2a2/unres_A2a2_s4.tsv");
    string inv, fen;
    while (in >> inv && getline(in, fen)) {
        if (!fen.empty() && fen[0] == '\t') fen.erase(0, 1);
        cc::Board b = cc::from_fen(fen);
        cout << inv << " | " << fen << " | mate=" << cc::is_checkmate(b) << " | clean_viable(1..6)=";
        for (int d = 1; d <= 6; d++) cout << (d>1?",":"") << clean_viable(b, d, true);
        cout << "\n";
    }
    return 0;
}
