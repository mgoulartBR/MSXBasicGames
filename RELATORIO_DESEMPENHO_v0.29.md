# Desempenho em mapas grandes — medições no emulador (v0.29)

Pendência antiga: "não medimos quadros por segundo nos mapas 64×64 e 128×128". Medido agora com `KingdomsAtWar_v0.13/tests/perf_bigmap.tcl`, na ROM v0.28 (a entregue), no openMSX a 3,58 MHz (C-BIOS MSX2+, GFX9000), minimapa ligado.

## Resultado
Quadros por segundo contando só os intervalos ≤ 100 ms (esperas ociosas ficam de fora), com 4 unidades, defesa automática e uma onda da IA.

| Cenário | Mapa 64×64 (missão 1) | Mapa 128×128 (missão 5) |
|---|---|---|
| Câmera rolando 4 s (≈110 px/s) | 20,9 fps (mediana 41 ms, p90 72 ms) | 20,2 fps (48 ms, p90 74 ms) |
| 4 unidades andando longe (rotas parciais, explorando) | 22,9 fps (p90 74 ms) | 22,0 fps (p90 88 ms) |
| Combate com a onda da IA | 22,5 fps (p90 72 ms) | 23,6 fps (p90 71 ms) |
| Parado | ≈22 fps (só redesenha o que muda) | ≈23 fps |

**Conclusão: o tamanho do mapa não pesa.** 64×64 e 128×128 rodam praticamente igual, porque o mundo fica na VRAM e só a janela visível é redesenhada. O piso observado é ~19–20 fps na rolagem, com picos de quadro de até ~100 ms (p90 ≈ 70–90 ms). Para comparação, a v0.13 (mapa 32×32, 4 unidades) media ~29 fps no cenário `perf012`: o custo do mundo na VRAM, do fog v2, do minimapa e do HUD de ícones somou ~25–30% de queda.

## O que consome o tempo (amostragem de PC durante a rolagem)
`fog_at` ≈ 14% + `fogx_get` ≈ 5% (visibilidade de cada célula redesenhada), `video_scroll_update`/`p1_cell` ≈ 15%, `video_sprites` ≈ 4–9%, `video_stream` ≈ 3–4%, simulação ≈ 3–4%. Enquanto as unidades exploram, a atualização do fog (`fog_update`/`fog_apply`, banco 12) chega a 20–25% do tempo.

## Armadilha encontrada
Uma primeira medição indicou "12 fps a rolar no mapa 128×128". Era contaminação: as unidades do cenário anterior ainda estavam explorando e o fog custava caro. Reordenado o teste (câmera antes das unidades), a diferença entre os mapas desapareceu.

## Otimização testada e descartada
Evitar a segunda chamada a `fog_at` em `p1_cell` (cada célula redesenhada chamava duas vezes): sem ganho medível (±1 fps, dentro do ruído), +100 B de código fixo. Revertida; o ROM continua o da v0.28.

## Limites
- É emulação: o hardware real tem tempos de acesso à VRAM e do OPLL diferentes. Os números servem para comparar cenários, não para prever quadros no V9990.
- **Custo da música (medido):** a máquina de teste tem MSX-Music e a música tocava (`music_cur=1`). Com tudo mudo (`P`) o mapa 128×128 ganha só +0,4 fps na rolagem (20,2 → 20,6), +1,0 andando (22,0 → 23,0) e +1,7 em combate (23,6 → 25,3): o OPLL na interrupção custa cerca de 2–7%. Em hardware real as escritas têm esperas (≈100 µs cada) e o custo pode ser maior.
- Cenário com 4 unidades; partidas com 8 unidades grandes e muitas construções devem ficar abaixo (a v0.13 chegava a ~17 fps no pior caso medido).

## Como repetir
```bash
cd KingdomsAtWar_v0.13
for j in 1 5; do KAW_JUMP=$j KAW_MENU=1 KAW_MACHINE=C-BIOS_MSX2+ KAW_TEST_SCRIPT=perf_bigmap.tcl python3 tests/run_tests.py V9990P1 2>&1 | grep -a "^PERF\|INFO scroll"; done
# KAW_MM=0 esconde o minimapa; KAW_SIDE=1 mede os Insepultos; KAW_PROF=1 imprime contagem de chamadas e amostras de PC
```
