"""Shared C15-only routines for the local ledger audits."""
from verify_closure_master import *
from functools import lru_cache

require(chess.__version__ == "2.0.0", chess.__version__)

def folder(i):
    path, = (ROOT / 'tracks/closure').glob(f'c{i:02}_*/')
    return path

def out(i):
    return folder(i) / 'out'

def read(p):
    return load(p.read_text())

@lru_cache(None)
def move(s):
    m = chess.Move.from_uci(s)
    require(m and not m.drop and m.uci()==s, s)
    return m

def push(b, s):
    m = move(s)
    require(b.is_legal(m) and (not b.is_castling(m) or b.uci(m)==s), s)
    b.push(m)

def replay(b, line):
    for s in line.split():
        push(b, s)
    return b

def segment(fen, line, dst):
    b = board(fen, 'legal')
    play(b, line)
    require(key(b,'legal')==dst,(fen,line,dst,key(b,'legal')))
    return b

