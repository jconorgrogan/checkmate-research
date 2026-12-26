from verify import *
with open('out/roots.tsv','w') as f, open('out/children.tsv','w') as g:
 for i,(_,bit,_,k) in enumerate(rows(S/'out/open.tsv'),1):
    b=board(k)
    for a in list(b.generate_castling_moves()):
        b.push(a);print('frontier',int(bit)-1,k,a.uci(),key(b),'open','','',sep='\t',file=f);b.pop()
    for a in list(b.legal_moves):
        b.push(a)
        if cr(b)==9:
            for m in b.generate_castling_moves():
                x=key(b);b.push(m);print(i,a.uci(),x,m.uci(),key(b),sep='\t',file=g);b.pop()
        b.pop()
