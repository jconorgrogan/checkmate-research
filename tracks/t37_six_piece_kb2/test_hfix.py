s = open("test_solve1.cpp").read()
old = """        for (int i = 0; i < n0; i++) {
            int d = dist_tbl[p.h[i]][goal.s[i]][p.s[i]];
            if (d >= 90) return 999;
            h += d;
        }"""
new = """        U pocc = 0;
        for (int i = 2; i < n0; i++) if (typ(p.h[i]) == P && p.s[i] == goal.s[i]) pocc |= bit(p.s[i]);
        for (int i = 0; i < n0; i++) {
            int d = dist_tbl[p.h[i]][goal.s[i]][p.s[i]];
            if (d >= 90) return 999;
            if (d == 1 && (typ(p.h[i]) >= B && typ(p.h[i]) <= Q) && (lineTo[p.s[i]][goal.s[i]] & pocc)) d = 2;
            h += d;
        }"""
assert old in s
s = s.replace(old, new, 1).replace("ng + 2 * nh", "ng + 4 * nh")
open("test_solve1.cpp", "w").write(s)
