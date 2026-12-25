// Stage-3 Clean-Room Gate-1 Audit of ALL 612 III-preD N x R Trees (t48 `nxr_612.cert`)!
// Replays EVERY leaf certificate in nxr_612.cert and walks EVERY legal move of all 612 roots
// directly in clean_chess.hpp, asserting 0 uncovered leaves, 0 castling drops, and recording
// exact (nb_after, lp_after, blocked_mask, triple_mask) on EVERY capture & forced-check exit!

#ifdef NDEBUG
#error Assertions required
#endif

#include "/Users/computer/checkmate-work/tracks/t38_domino_29_27/stage3/audit_stats.hpp"
#include <bits/stdc++.h>
using namespace std;
using namespace clean_chess;
using namespace stage3_audit;

static uint8_t req_cr(const string& tag) {
    uint8_t cr = CR_NONE;
    if (tag[0] == '1') cr |= CR_BQ;
    if (tag[0] == '2') cr |= CR_BK;
    if (tag[1] == '1') cr |= CR_WQ;
    if (tag[1] == '2') cr |= CR_WK;
    return cr;
}

int main() {
    ifstream in("/Users/computer/checkmate-work/tracks/t48_30p_15_16_closer/nxr_612.txt");
    assert(in);
    struct Root { int id; string tag; string fen; };
    vector<Root> roots;
    string line;
    while (getline(in, line)) {
        if (line.empty()) continue;
        auto bar = line.find('|');
        istringstream iss(line.substr(0, bar));
        string tag; iss >> tag;
        roots.push_back({(int)roots.size(), tag, line.substr(bar + 2)});
    }
    assert(roots.size() == 612);

    // Load exact cert paths per root_id from nxr_612.cert
    vector<unordered_set<string>> cert_paths(612);
    ifstream cin_f("/Users/computer/checkmate-work/tracks/t48_30p_15_16_closer/nxr_612.cert");
    assert(cin_f);
    int total_cert_lines = 0;
    while (getline(cin_f, line)) {
        if (line.empty()) continue;
        auto b1 = line.find('|'), b2 = line.find('|', b1 + 1);
        istringstream hss(line.substr(0, b1));
        int rid; hss >> rid;
        string p = line.substr(b1 + 1, b2 - b1 - 1);
        size_t a = p.find_first_not_of(" \t"), b = p.find_last_not_of(" \t");
        cert_paths[rid].insert(p.substr(a, b - a + 1));
        total_cert_lines++;
    }
    cout << "Loaded " << total_cert_lines << " cert leaf paths across 612 nxr roots.\n" << flush;

    ExitAudit audit;
    long long joins = 0, lose = 0, chk_forced = 0;

    for (const auto& r : roots) {
        Position root = Position::from_fen(r.fen);
        uint8_t req = req_cr(r.tag);
        unordered_set<string> used;
        function<void(const Position&, int, const string&)> walk = [&](const Position& cur, int depth, const string& path) {
            assert(depth <= 4);
            for (const Move& mv : cur.legal_moves()) {
                if (cur.is_capture(mv)) {
                    audit.record_capture(cur, mv, "nxr:" + to_string(r.id) + ":" + path);
                    continue;
                }
                if (cur.is_castling(mv)) {
                    audit.lose_castles++;
                    assert(false && "Unexpected castling in nxr_612!");
                }
                Position nxt = cur.push(mv);
                if ((nxt.castling & req) != req) { lose++; continue; }
                assert(!nxt.is_checkmate());
                if (nxt.in_check()) {
                    bool has_q = false;
                    for (const Move& mr : nxt.legal_moves()) {
                        if (nxt.is_capture(mr)) continue;
                        if ((nxt.push(mr).castling & req) == req) { has_q = true; break; }
                    }
                    if (!has_q) {
                        chk_forced++;
                        audit.record_forced_check(nxt, req, "nxr:" + to_string(r.id) + ":" + path + " " + mv.to_uci());
                        continue;
                    }
                }
                string npath = path.empty() ? mv.to_uci() : (path + " " + mv.to_uci());
                if (cert_paths[r.id].count(npath)) {
                    used.insert(npath);
                    joins++;
                    if (nxt.has_legal_en_passant()) audit.ep_on_quiet++;
                    continue;
                }
                walk(nxt, depth + 1, npath);
            }
        };
        walk(root, 1, "");
        assert(used.size() == cert_paths[r.id].size());
    }
    assert(joins == total_cert_lines);
    cout << "nxr_612 tree walk complete: joins=" << joins << " lose=" << lose << " chk_forced=" << chk_forced << "\n";
    audit.print_summary("T48_NXR_612", "/Users/computer/checkmate-work/tracks/t38_domino_29_27/stage3/sigs_nxr612.txt");
    assert(audit.lose_castles == 0);
    return 0;
}
