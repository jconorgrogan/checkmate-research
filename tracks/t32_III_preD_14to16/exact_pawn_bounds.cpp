// Exact TDD Pawn-Layout Counter at 30 Pieces (0..16 pawns)
// Reuses the exact verified TDD quiet-closure engine from Checkmate-Four-Diagonals/model4/fast.hpp!
// Reads a list of 48-character 2-capture pawn words from stdin, computes their exact quiet closure Q(S),
// compacts the TDD, prints exact pawn-count histogram (0..16 pawns) and saves the TDD for independent
// Python polynomial recount verification (exact same method as model4/tablecheck.py!).

#ifdef NDEBUG
#error Enable assertions
#endif
#include "fast.hpp"

using Dist = array<I, 17>;

static Dist profile(TDD& g, int t) {
    vector<Dist> p(t + 1);
    p[1][0] = 1;
    for (int a = 2; a <= t; a++) {
        Node x = g.v[a];
        for (int j = 0; j <= 16; j++)
            p[a][j] = p[x[0]][j] + (j ? p[x[1]][j - 1] + p[x[2]][j - 1] : 0);
    }
    return p[t];
}

int main(int argc, char** argv) {
    assert(argc >= 2);
    string out_tdd = argv[1];
    TDD g(48);
    int root = 0;
    string w;
    long long n_words = 0;
    while (cin >> w) {
        assert(w.size() == 48);
        int t = 1;
        for (int h = 47; h >= 0; h--) {
            Node n{{}, h};
            n[w[h] - '0'] = t;
            t = g.put(n);
        }
        root = g.join(root, t);
        n_words++;
    }
    int z = g.close(root);
    Roots r;
    r[Key{}] = z;
    compact(g, r);
    z = r.begin()->second;
    save(g, r, out_tdd);
    Dist p = profile(g, z);
    assert(accumulate(p.begin(), p.end(), I(0)) == g.count(z));
    cout << "WORDS=" << n_words << " NODES=" << g.v.size() << " TOTAL=" << g.count(z) << "\n";
    for (int j = 0; j <= 16; j++) {
        if (p[j] > 0 || j >= 12) cout << "  pawns=" << j << " : " << p[j] << "\n";
    }
    return 0;
}
