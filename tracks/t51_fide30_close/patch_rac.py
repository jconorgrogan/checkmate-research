p = "/Users/computer/checkmate-work/tracks/t51_fide30_close/audit_rook_after_c.cpp"
s = open(p).read()
# Add exact unreached_legal_entry check and print sample of non-zero-prev unreached!
old = "    long long unreached_dead_traps = 0;\n    int max_clock = 0;\n};"
new = "    long long unreached_dead_traps = 0;\n    long long unreached_legal_entry = 0;\n    long long legal_entries = 0;\n    int max_clock = 0;\n};"
assert old in s
s = s.replace(old, new)

old2 = """                if (best_seed_clk < 255) {
                    size_t k = enc(m, vic_col, x, y);
                    if (best_seed_clk < dist[k]) {
                        if (dist[k] == 255) res.seeds++;
                        dist[k] = (uint8_t)best_seed_clk;
                    }
                }"""
new2 = """                bool is_legal_entry = false;
                for (int ci = 0; ci < nc; ci++) {
                    int cap_sq = cands[ci][0], oth_sq = cands[ci][1];
                    if (jump[cap_sq] & o.safe[cap_col] & ~bit(oth_sq)) is_legal_entry = true;
                }
                if (is_legal_entry) res.legal_entries++;
                if (best_seed_clk < 255) {
                    size_t k = enc(m, vic_col, x, y);
                    if (best_seed_clk < dist[k]) {
                        if (dist[k] == 255) res.seeds++;
                        dist[k] = (uint8_t)best_seed_clk;
                    }
                }"""
assert old2 in s
s = s.replace(old2, new2)

old3 = """                        if (!prev_has_quiet) res.unreached_dead_traps++;"""
new3 = """                        if (!prev_has_quiet) res.unreached_dead_traps++;
                        if (t == vic_col) {
                            bool is_le = false;
                            if (cap_col == 0) {
                                if ((o.land & bit(x)) && (jump[x] & o.safe[0] & ~bit(y))) is_le = true;
                                if (z == 1 && (o.land & bit(y)) && (jump[y] & o.safe[0] & ~bit(x))) is_le = true;
                            } else {
                                if ((o.land & bit(y)) && (jump[y] & o.safe[1] & ~bit(x))) is_le = true;
                            }
                            if (is_le) res.unreached_legal_entry++;
                        }"""
assert old3 in s
s = s.replace(old3, new3)

old4 = """                cout << "  J=" << J << " j_miss=" << j_miss << " z=" << z
                     << " | seeds=" << r.seeds << " reached=" << r.reached << "/" << r.valid_all
                     << " unreached=" << r.unreached << " (zero_prev_quiet=" << r.unreached_dead_traps << ")"
                     << " MAX_CLOCK=" << r.max_clock << "\\n";"""
new4 = """                cout << "  J=" << J << " j_miss=" << j_miss << " z=" << z
                     << " | seeds=" << r.seeds << "/" << r.legal_entries << " unr_entry=" << r.unreached_legal_entry
                     << " reached=" << r.reached << "/" << r.valid_all
                     << " unreached=" << r.unreached << " (zero_prev_quiet=" << r.unreached_dead_traps << ")"
                     << " MAX_CLOCK=" << r.max_clock << "\\n";
                assert(r.unreached_legal_entry == 0);"""
assert old4 in s
s = s.replace(old4, new4)
open(p, "w").write(s)
