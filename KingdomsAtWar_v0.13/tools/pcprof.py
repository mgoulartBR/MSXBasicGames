#!/usr/bin/env python3
"""Resolve amostras 'PCS <fase> <pc> <banco>' (tests/prof_play.tcl) em funcoes usando build/V9990P1/KAW9990P1.map. Uso: pcprof.py log.txt"""
import re,sys,bisect,collections
from pathlib import Path
r=Path(__file__).resolve().parents[1]
syms=[]
for l in (r/'build/V9990P1/KAW9990P1.map').read_text(errors='ignore').splitlines():
    m=re.match(r'\s*([0-9A-F]{8})\s+(_\w+)\s',l)
    if m:syms.append((int(m[1],16),m[2]))
syms.sort();keys=[a for a,_ in syms]
def name(pc,bank):
    cands=[pc] if pc<0x8000 else [(bank<<16)|pc,pc]
    for a in cands:
        i=bisect.bisect_right(keys,a)-1
        if i>=0 and (a>>16)==(keys[i]>>16):return syms[i][1]
    return '?%04X/%d'%(pc,bank)
ph=collections.defaultdict(collections.Counter);callers=collections.defaultdict(collections.Counter)
for l in open(sys.argv[1],errors='ignore'):
    m=re.match(r'PCS (\w+) (\d+) (\d+)(?: (\d+) (\d+))?',l)
    if m:
        f=name(int(m[2]),int(m[3]));ph[m[1]][f]+=1
        if m[4]:
            cal=[name(int(m[4]),int(m[3])),name(int(m[5]),int(m[3]))]
            callers[(m[1],f)][cal[0]]+=1
for p,c in ph.items():
    n=sum(c.values());print('==',p,n,'amostras')
    for k,v in c.most_common(int(__import__("os").environ.get("TOP","12"))):print('  %5.1f%%  %s'%(100*v/n,k))

if len(sys.argv)>2:
    for (p,f),c in callers.items():
        if f==sys.argv[2]:print('chamadores de',f,'em',p,c.most_common(6))
