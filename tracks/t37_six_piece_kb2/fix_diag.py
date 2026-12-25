s = open("diag_true_gaps.cpp").read()
old = """            bool bad = false;
            for (int l = 0; l < g.n0; l++) if (col(g.h[l]) == mover && hits(g.h[l], g.s[l], g.s[t], occ2)) { bad = true; break; }
            if (!bad) return true;"""
new = """            bool bad = false;
            for (int l = 0; l < g.n0; l++) if (col(g.h[l]) == mover && hits(g.h[l], g.s[l], g.s[t], occ2)) { bad = true; break; }
            if (!bad) {
                for (int l = 0; l < g.n0; l++) if (col(g.h[l]) == t && hits(g.h[l], g.s[l], g.s[mover], occ2)) { bad = true; break; }
            }
            if (!bad) return true;"""
assert old in s
open("diag_true_gaps.cpp", "w").write(s.replace(old, new, 1))
