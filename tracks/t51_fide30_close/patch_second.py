p = "/Users/computer/checkmate-work/tracks/t51_fide30_close/audit_second_freerook.cpp"
s = open(p).read()
old = """        auto can_ext_wait = [&](int t, B occ) -> bool {
            if (t == r_col) return false;
            int kt = (t == 0) ? kb : kw;
            if (kt > 0) return false;
            if (t == 0) {
                if (!a7_pushed && !h7_pushed && (occ & bit(idx_b6)) && (occ & bit(idx_g6))) return false;
            } else {
                if (!a2_pushed && !h2_pushed && (occ & bit(idx_b3)) && (occ & bit(idx_g3))) return false;
            }
            return true;
        };"""
new = """        auto can_ext_wait = [&](int t, B occ) -> bool {
            // 100% Pigeonhole-proved external corner-rook waits:
            // (1) If t != r_col, side t owns 2 corner rooks on distinct wings.
            //     Whenever kb + kw >= 3, at most 1 knight sits outside O -> >= 1 of t's 2 rooks is 100% unblocked!
            if (t != r_col && (kb + kw >= 3)) return true;
            // (2) If t == r_col, side t owns 1 other corner rook outside O.
            //     Whenever kb + kw == 4, 0 knights sit outside O -> t's other corner rook is 100% unblocked!
            if (t == r_col && (kb + kw == 4)) return true;
            // (3) If t != r_col and k_t == 0 (both of t's knights are outside O):
            //     Only blocked if BOTH of t's wings could be deadlocked (!p1 && !p2 && both exits occupied in O).
            if (t != r_col && ((t == 0 ? kb : kw) == 0)) {
                if (t == 0) return !(!a7_pushed && !h7_pushed && (occ & bit(idx_b6)) && (occ & bit(idx_g6)));
                else        return !(!a2_pushed && !h2_pushed && (occ & bit(idx_b3)) && (occ & bit(idx_g3)));
            }
            return false;
        };"""
assert old in s
s = s.replace(old, new)
open(p, "w").write(s)
