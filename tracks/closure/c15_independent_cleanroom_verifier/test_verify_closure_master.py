import unittest
import tempfile
from pathlib import Path
from copy import deepcopy
import chess
import verify_closure_master as v


def pair(w,b,kind='paired'):
    def side(white,text):
        return {'start':v.key(v.start(white)),'moves':text,
                'tau':text.translate(str.maketrans('12345678','87654321'))}
    return {'kind':kind,'target':v.key(v.play(v.start(True),w)),'W':side(True,w),'B':side(False,b)}


def castle(first='d'):
    suffix=' g1f3 b8c6 f1e2 g8f6 e1g1'
    return pair(f'e2e4 {first}7{first}5'+suffix,f'{first}7{first}6 e2e4 {first}6{first}5'+suffix)


def graphs():
    src,proof=[],[]
    strip='b1c3 b8c6 a1b1 a8b8 b1a1 b8a8 c3b1 c6b8 '
    other='b8c6 b1c3 a8b8 a1b1 b8a8 b1a1 c6b8 c3b1 '
    for i,branch in enumerate(('A','B1','B2'),1):
        if branch=='A':
            w=pair(strip+'g1f3 g8f6 h1g1 h8g8 g1h1 g8h8 f3g1 f6g8 e2e4 a7a5',
                   other+'g8f6 g1f3 h8g8 h1g1 g8h8 g1h1 f6g8 f3g1 a7a6 e2e4 a6a5')
        else:
            pre=strip
            opp=other
            if branch=='B2':
                pre+='b1c3 g8f6 c3b1 h8g8 b1c3 g8h8 c3b1 f6g8 '
                opp+='g8f6 b1c3 h8g8 c3b1 g8h8 b1c3 f6g8 c3b1 '
            w=pair(pre+castle()['W']['moves'],opp+castle()['B']['moves'])
        line,m=w['W']['moves'].rsplit(' ',1)
        parent=v.key(v.play(v.start(True),line))
        src.append(dict(id=i,branch=branch,anchor='',flag='0',source=parent,move=m,target=w['target']))
        proof.append(dict(id=i,witness=w))
    return src,proof,{},dict(A=1,B1=1,B2=1)


class Replay(unittest.TestCase):
    def setUp(self):
        self.r=castle()

    def test_dual_castle(self):
        v.dual(self.r)

    def test_dual_mate(self):
        v.dual(pair('f2f3 e7e5 g2g4 d8h4','e7e6 f2f3 e6e5 g2g4 d8h4','mate'))

    def test_false_mate(self):
        self.r['kind']='mate'
        self.assertRaises(ValueError,v.dual,self.r)

    def test_illegal(self):
        self.r['B']['moves']='e7e4'
        self.r['B']['tau']='e2e5'
        self.assertRaisesRegex(ValueError,'illegal',v.dual,self.r)

    def test_null(self):
        self.assertRaises(ValueError,v.play,v.start(True),'0000')

    def test_wrong_start(self):
        self.r['B']['start']=self.r['W']['start']
        self.assertRaises(ValueError,v.dual,self.r)

    def test_wrong_rights(self):
        self.r['target']=self.r['target'].replace(' kq ',' - ')
        self.assertRaises(ValueError,v.dual,self.r)

    def test_missing_black(self):
        del self.r['B']
        self.assertRaises(ValueError,v.dual,self.r)

    def test_mirror_alone_not_pair(self):
        self.r['B']['moves'],self.r['B']['tau']=self.r['W']['tau'],self.r['W']['moves']
        self.assertRaises(ValueError,v.dual,self.r)

    def test_tampered_tau(self):
        self.r['W']['tau']=self.r['W']['tau'].replace('e7e5','d7d5')
        self.assertRaises(ValueError,v.dual,self.r)

    def test_null_tau(self):
        self.r['W']['tau']=None
        self.assertRaises(ValueError,v.dual,self.r)

    def test_promotion(self):
        v.play(v.board('7k/P7/8/8/8/8/8/K7 w - -'),'a7a8n','a2a1n')

    def test_ep_pinned(self):
        b=v.board('k3r3/8/8/3pP3/8/8/8/4K3 w - d6')
        self.assertTrue(v.key(b,'legal').endswith(' -'))
        self.assertTrue(v.key(b).endswith(' d6'))
        self.assertRaises(ValueError,v.play,b,'e5d6')

    def test_pinned_ep_loss_in_replay(self):
        self.assertRaises(ValueError,v.edge,'k3r3/3p4/8/4P3/8/8/8/4K3 b - -','d7d5',
                          'k3r3/8/8/3pP3/8/8/8/4K3 w - -')

    def test_phantom_ep(self):
        b=v.play(v.start(True),'e2e4')
        self.assertEqual(v.key(b).split()[-1],'-')
        self.assertRaises(ValueError,v.board,v.key(b,'raw'))

    def test_missing_ep_column(self):
        self.r['target']=self.r['target'].rsplit(' ',1)[0]
        self.assertRaises(ValueError,v.dual,self.r)

    def test_ep_wrong_square(self):
        moves='e2e4 a7a6 e4e5 d7d5'
        b=v.play(v.start(True),moves)
        self.assertRaises(ValueError,v.game,True,moves,v.key(b).replace('d6','f6'))


class Frames(unittest.TestCase):
    def setUp(self):
        self.shards={i:[] for i in range(7,11)}
        self.ref={}
        for i in range(v.N):
            n=1 if i else v.WHITE-v.N+1
            row=[0,1,1,0,n,0,0,0,0,0,n,0,0,0,0]
            self.shards[7+i%4].append((i,row))
            self.ref[i]=tuple(row[:10])+(0,)

    def reject(self):
        self.assertRaises(ValueError,v.partition,self.shards,self.ref)

    def test_good(self):
        self.assertEqual(v.partition(self.shards,self.ref)['both'],56122368930)

    def test_gap(self):
        self.shards[8].pop()
        self.reject()

    def test_overlap(self):
        self.shards[8].append(self.shards[7][2])
        self.reject()

    def test_black_overlap_with_complete_white_ids(self):
        self.shards[7][2][1].append(1)
        self.reject()

    def test_unverified(self):
        self.shards[9][0][1][14]=1
        self.reject()

    def test_per_frame_drift(self):
        self.shards[10][0][1][4]+=1
        self.shards[10][1][1][4]-=1
        self.reject()

    def test_one_off_white(self):
        self.assertRaises(ValueError,v.totals,v.WHITE+1,v.BOTH)

    def test_one_off_both(self):
        self.assertRaises(ValueError,v.totals,v.WHITE,v.BOTH-1)


class Graph(unittest.TestCase):
    def test_complete(self):
        v.graph(*graphs())

    def test_unclosed(self):
        o,p,a,c=graphs()
        self.assertRaises(ValueError,v.graph,o,p[:-1],a,c)

    def test_dropped_ep(self):
        o,p,a,c=graphs()
        o[0]['source']=o[0]['source'].rsplit(' ',1)[0]
        self.assertRaises(ValueError,v.graph,o,p,a,c)

    def test_sampling(self):
        o,p,a,c=graphs()
        self.assertRaises(ValueError,v.graph,o[:-1],p[:-1],a,c)

    def test_missing_checkpoint(self):
        o,p,a,c=graphs()
        self.assertRaises(ValueError,v.graph,o,p,{'S3node/17':()},c)

    def test_assumed(self):
        o,p,a,c=graphs()
        p[0]['assumed']=True
        self.assertRaises(ValueError,v.graph,o,p,a,c)

    def test_wrong_branch(self):
        o,p,a,c=graphs()
        o[1]['branch']='A'
        self.assertRaises(ValueError,v.graph,o,p,a,c)


class Boundary(unittest.TestCase):
    def setUp(self):
        # Strip all four rights and use two schedules for the same pawn diagram.
        prefix='b1c3 b8c6 a1b1 a8b8 b1a1 b8a8 c3b1 c6b8 g1f3 g8f6 h1g1 h8g8 g1h1 g8h8 f3g1 f6g8 '
        other=prefix.translate(str.maketrans('12345678','87654321'))
        self.p=pair(prefix+'e2e4 a7a5',other+'a7a6 e2e4 a6a5','exit')
        self.p['id']=1
        self.r=['0','0',v.key(v.play(v.start(True),prefix+'e2e4')),'a7a5',self.p['target']]

    def test_parent_bound(self):
        v.exit_proof(self.r,self.p,1)

    def test_missing_root(self):
        self.assertRaises(ValueError,v.audit_roots,[self.r],[])

    def test_wrong_parent(self):
        self.r[2]=v.key(v.play(v.start(True),'e2e4'))
        self.assertRaises(ValueError,v.exit_proof,self.r,self.p,1)

    def test_short_boundary(self):
        self.assertRaisesRegex(ValueError,'incomplete frame',v.boundary,[self.r],[self.p],{0:[0,0,0,0,0,2]})


class Lock(unittest.TestCase):
    def test_lean_local(self):
        output=v.lean_probe('theorem c15ok : True := trivial',['c15ok'],build=False)
        self.assertEqual(output['c15ok']['signature'],'c15ok : True')
        with self.assertRaisesRegex(ValueError,'forbidden axioms'):
            v.lean_probe('axiom c15bad : False\ntheorem dependency : False := c15bad',['dependency'],build=False)

    def test_standard(self):
        v.axioms('T',"'T' depends on axioms: [propext, Classical.choice, Quot.sound]")

    def test_forbidden(self):
        for name in ['sorryAx','Lean.ofReduceBool','Lean.trustCompiler','My.axiom']:
            with self.subTest(name=name):
                self.assertRaises(ValueError,v.axioms,'T',f"'T' depends on axioms: [propext, {name}]")

    def test_no_output(self):
        self.assertRaises(ValueError,v.axioms,'T','')

    def test_signature(self):
        self.assertRaises(ValueError,v.signature,'T : P','T : H → P','```lean-signature\nT : P\n```')

    def test_prose(self):
        self.assertRaises(ValueError,v.signature,'T : H → P','T : H → P','T : P')

    def test_truncated(self):
        with tempfile.TemporaryDirectory(dir=v.HERE) as d:
            f=Path(d)/'file'
            f.write_text('a\tb\n1\t2')
            with self.assertRaises(ValueError):
                list(v.rows(f,'a b'))

    def test_duplicate_key(self):
        self.assertRaises(ValueError,v.load,'{"W":1,"W":2}')

    def test_missing_file(self):
        self.assertRaises(ValueError,v.checked,dict(path='nonexistent-c15-input',sha256='0'*64))


if __name__=='__main__':
    unittest.main()
