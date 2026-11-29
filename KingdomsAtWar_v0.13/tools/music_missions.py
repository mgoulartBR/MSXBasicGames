#!/usr/bin/env python3
"""Musica por missao: para cada lado (Humanos, Insepultos) e cada missao (0..7) uma faixa calma e uma de batalha, geradas por um compositor
algoritmico com semente fixa (tonalidade, andamento, progressao de acordes, escala, timbres e ritmo mudam de missao para missao).
Usado por tools/music.py (ids de musica 12..43: 12 + ((lado*8+missao)*2 + batalha))."""
import random
import music as M
NOTES=['C','C#','D','Eb','E','F','F#','G','Ab','A','Bb','B']
SCALES={'minor':[0,2,3,5,7,8,10],'harmonic':[0,2,3,5,7,8,11],'dorian':[0,2,3,5,7,9,10],'phrygdom':[0,1,4,5,7,8,10]}
# progressoes de 4 compassos (deslocamento em semitons, qualidade)
PROGS=[[(0,'m'),(8,''),(3,''),(10,'')],[(0,'m'),(5,'m'),(7,'m'),(0,'m')],[(0,'m'),(10,''),(8,''),(7,'')],
       [(0,'m'),(3,''),(10,''),(5,'m')],[(0,'m'),(5,'m'),(10,''),(3,'')],[(0,'m'),(7,'m'),(8,''),(5,'m')]]
RHYTHMS=[[1,1,1,1],[2,1,1],[1,1,2],[1.5,.5,1,1],[.5,.5,1,2],[1,.5,.5,2],[2,2],[1,1,.5,.5,1],[.5,.5,.5,.5,2],[1,3]]
def chord_names(root,prog):
    out=[]
    for rep in range(4):
        for off,q in prog:out.append(NOTES[(root+off)%12]+q)
    out[-2]=NOTES[root%12]+'m';out[-1]=NOTES[root%12]+'m'      # cadencia: termina na tonica
    return out
def chord_pcs(name):
    r,iv=M.chord(name);return {(r+i)%12 for i in iv}
def melody(rnd,names,root,scale,calm,rest_p):
    """Melodia em quatro frases de 4 compassos (A A' B A''): a frase A define motivo ritmico e contorno; as demais reaproveitam o contorno com pequenas
    trocas; tempos fortes caem em notas do acorde; registro entre MIDI 62 e 84; sem repeticao de nota seguida; ultima nota = tonica."""
    pool=[n for n in range(55,91) if (n-root)%12 in scale]
    lo=min(i for i,n in enumerate(pool) if n>=62);hi=max(i for i,n in enumerate(pool) if n<=84)
    idx=min(range(len(pool)),key=lambda i:abs(pool[i]-71));ev=[];t=0
    rh_a=rnd.choice(RHYTHMS);rh_b=rnd.choice(RHYTHMS);rhythms=[rh_a,rh_a,rh_b,[2,1,1]]
    contour={}                         # (compasso na frase, k) -> passo; reaproveitado nas frases seguintes
    for b,name in enumerate(names):
        pcs=chord_pcs(name);ph,bar=divmod(b,4)
        rh=rhythms[bar]
        if b==len(names)-1:rh=[4]
        beat=0.0
        for k,d in enumerate(rh):
            key=(bar,k)
            if ph==0 or key not in contour or rnd.random()<0.25:
                bias=(1 if bar<2 else 0) if bar!=3 else -1
                st=rnd.choice([-2,-1,-1,1,1,2]+[bias]*2 if bias else [-2,-1,-1,1,1,2])
                contour[key]=st
            st=contour[key]
            cand=max(lo,min(hi,idx+st))
            if cand==idx:cand=max(lo,min(hi,idx+rnd.choice([-1,1])))
            strong=(k==0) or (beat==int(beat) and d>=1)
            tones=[i for i,n in enumerate(pool) if n%12 in pcs and lo<=i<=hi]
            if strong:
                ex=[i for i in tones if i!=idx] or tones          # tempo forte: nota do acorde, diferente da anterior
                cand=min(ex,key=lambda i:(abs(i-cand),abs(i-idx)))
            if b==len(names)-1:cand=min([i for i in range(lo,hi+1) if pool[i]%12==root%12],key=lambda i:abs(i-idx))
            u=int(d*48)
            if k>0 and rnd.random()<rest_p and b!=len(names)-1:t+=u
            else:
                ev.append((t,u,pool[cand]));idx=cand;t+=u
            beat+=d
    return ev
def build(side,mission,battle,P):
    rnd=random.Random(1000*side+10*mission+battle)
    c=P['battle' if battle else 'calm']
    root=c['root'];names=chord_names(root,PROGS[c['prog']])
    s=M.Song(('u' if side else 'h')+('b' if battle else 'c')+str(mission),c['bpm'])
    patt='drive' if battle else 'slow'
    total=M.accompaniment(s,names,2,3,4,pattern=patt,bass_inst=c.get('bass',14),arp_inst=c['arp'],arp_vol=7 if battle else 7,
                          bass_vol=12 if battle else 12,pad_inst=c['pad'],pad_vol=7 if battle else 6)
    ev=melody(rnd,names,root,SCALES[c['scale']],not battle,0.04 if battle else 0.12)
    s.melodic(0,c['lead'],13 if battle else 11,ev,0.85 if battle else 0.92)
    # contramelodia em terceiras sustentadas na segunda metade
    if c.get('counter'):
        pad=[]
        for b,nm in enumerate(names):
            if b>=8:
                r_,iv=M.chord(nm);pad.append((b*192,192,12*5+r_+iv[1]-12*(1 if r_>=6 else 0)))
        s.melodic(1,c['counter'],8,pad,0.97)
    if side==0:
        dr=M.drums_pattern(16,'battle' if battle else 'calm')
        vol=(5,9,5,6,10) if battle else (5,8,6,6,6)
    else:
        dr=' '.join(('B8 t8 S8 t8 B8 B8 S8 t8' if b%2==0 else 'B8 h8 S8 t8 t8 t8 S8 c8') if battle else ('t4 r4 r4 t8 t8' if b%2==0 else 'b4 r4 r4 r4') for b in range(16))
        vol=(4,9,5,5,10) if battle else (6,8,8,9,10)
    s.drum(dr,vol);s.total=total
    return s
# lado -> missao -> {calm:{...}, battle:{...}}
def P(cb,cr,cp,cs,cl,ca,cpd,bb,br,bp,bs,bl,ba,bpd,cc=None):
    return dict(calm=dict(bpm=cb,root=cr,prog=cp,scale=cs,lead=cl,arp=ca,pad=cpd,counter=cc),battle=dict(bpm=bb,root=br,prog=bp,scale=bs,lead=bl,arp=ba,pad=bpd,counter=7 if bl!=7 else 6))
HUMAN=[P(80,2,0,'minor',4,2,8,140,2,2,'minor',7,15,9),P(84,9,1,'dorian',4,3,8,148,9,3,'minor',7,15,9,6),P(76,4,2,'minor',5,2,8,152,4,0,'dorian',6,15,9),
       P(88,7,3,'dorian',11,2,4,150,7,4,'minor',7,15,9),P(72,0,4,'minor',6,12,8,156,0,2,'minor',7,15,9,4),P(64,5,5,'minor',5,3,9,160,5,1,'dorian',6,15,9),
       P(78,11,0,'minor',4,11,8,164,11,3,'minor',9,15,8),P(68,2,2,'dorian',6,12,9,168,2,5,'minor',7,15,9,5)]
UNDEAD=[P(60,9,0,'harmonic',6,12,8,138,9,2,'harmonic',6,15,9),P(62,4,1,'phrygdom',5,12,8,144,4,3,'harmonic',6,15,9),P(58,1,2,'harmonic',6,3,8,150,1,0,'phrygdom',7,15,9),
        P(66,6,3,'phrygdom',4,12,5,152,6,4,'harmonic',6,15,9),P(56,10,4,'harmonic',6,12,8,156,10,2,'harmonic',7,15,9,5),P(52,7,5,'phrygdom',5,3,8,162,7,1,'harmonic',6,15,9),
        P(64,2,0,'harmonic',6,12,9,166,2,3,'phrygdom',7,15,9,5),P(60,11,2,'harmonic',6,12,8,170,11,5,'phrygdom',6,15,9,7)]
def all_songs():
    out=[]
    for side,tab in ((0,HUMAN),(1,UNDEAD)):
        for m in range(8):
            for battle in (0,1):out.append(build(side,m,battle,tab[m]))
    return out
