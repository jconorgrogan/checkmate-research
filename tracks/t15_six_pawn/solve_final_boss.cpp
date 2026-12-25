
#include "planner_fast.h"
using namespace std; using namespace ce; using namespace pl;
int main() {
    // Final boss 3v3: 1k6/PP6/1Kp5/ppP5/8/8/8/8 b - - 0 1
    // wk=b6(41), bk=b8(57), chkp=a7(48), wp_o=b7(49)|c5(34), bp=c6(42)|a5(32)|b5(33)
    // 4-ply tail: 1... Nb3-c5 (17->34), 2. d4xc5 (27->34), 2... d7xRc6 (51->42), 3. a6-a7# (40->48)
    int wk=41, bk=57, chkp=48; U wp_o=bit(49)|bit(34), bp=bit(42)|bit(32)|bit(33);
    TargetPre tp;
    tp.wk = wk; tp.bk = bk;
    tp.wp = bit(40) | bit(49) | bit(27); // a6, b7, d4
    tp.bp = bit(51) | bit(32) | bit(33); // d7, a5, b5
    tp.extras[0] = {42, WR}; // Rc6
    tp.extras[1] = {17, BN}; // nb3 (attacks c5(34), does not check b6(41)!)
    tp.n_extras = 2; tp.stm = 1;
    tp.tail[0] = {17, 34, 0};
    tp.tail[1] = {27, 34, 0};
    tp.tail[2] = {51, 42, 0};
    tp.tail[3] = {40, 48, 0};
    tp.n_tail = 4;

    BaseSpec bs; int mq=0, mp=0; vector<Move> mv;
    bool ok = false;
    for (int st = 0; st <= 60 && !ok; st++) {
        ok = solve_via_target(tp, wk, bk, wp_o | bit(chkp), bp, bs, mq, mp, st, &mv, true);
        if (ok) {
            cout << "SOLVED FINAL BOSS 1k6/PP6/1Kp5/ppP5/8/8/8/8 at st=" << st
                 << " bs=" << bs.code() << " mq=" << mq << " mp=" << mp << endl;
            ofstream bf("bases_rescue_6p_3v3_finalboss.txt");
            bf << bs.code() << " " << (int)bs.hw << " " << (int)bs.hb << " "
               << (int)bs.offW << " " << (int)bs.offB << " "
               << (int)bs.extra_wp << " " << (int)bs.extra_bp << "\n";
            ofstream sf("samples_rescue_6p_3v3_finalboss.txt");
            string ms; for (size_t i=0;i<mv.size();i++){ if(i) ms+=" "; ms+=mv[i].uci(); }
            sf << "3 3 " << bs.code() << " " << mq << " | 1k6/PP6/1Kp5/ppP5/8/8/8/8 b - - 0 1 | " << ms << "\n";
        }
    }
    if (!ok) cout << "NOT YET SOLVED\n";
}
