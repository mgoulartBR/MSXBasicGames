#!/usr/bin/env python3
"""Senha de progresso e opcoes (6 caracteres, 30 bits), igual ao codigo do jogo (src/banks/art_s50_b3.c).
Dados (8 bits): lado(1) missao(3) musica(1) efeitos(1) volume-1(2). V = dados<<22 | mistura(dados); senha = V*K mod 2^30 em 6 grupos de 5 bits.
uso: password.py <lado> <missao 0..7> <musica 0/1> <efeitos 0/1> <volume 1..4>   |   password.py --check SENHA"""
import sys
ALPHA='ABCDEFGHJKLMNPQRSTUVWXYZ23456789'
K=0x1D3A5B79;KI=pow(K,-1,2**30);M32=0xFFFFFFFF
def mix(w):
    m=(w*0x9E3779B1+0x7F4A7C15)&M32;m^=m>>13;m=(m*0x85EBCA6B)&M32;m^=m>>16;return m&0x3FFFFF
def make(side,mission,music,sfx,vol):
    w=(side<<7)|(mission<<4)|(music<<3)|(sfx<<2)|(vol-1)
    p=(((w<<22)|mix(w))*K)&0x3FFFFFFF
    return ''.join(ALPHA[(p>>(5*(5-i)))&31] for i in range(6))
def check(code):
    if len(code)!=6 or any(c not in ALPHA for c in code):return None
    p=0
    for c in code:p=(p<<5)|ALPHA.index(c)
    v=(p*KI)&0x3FFFFFFF;w=v>>22
    if (v&0x3FFFFF)!=mix(w):return None
    return dict(side=w>>7,mission=(w>>4)&7,music=(w>>3)&1,sfx=(w>>2)&1,vol=(w&3)+1)
if __name__=='__main__':
    if sys.argv[1]=='--check':print(check(sys.argv[2]))
    else:print(make(*map(int,sys.argv[1:6])))
