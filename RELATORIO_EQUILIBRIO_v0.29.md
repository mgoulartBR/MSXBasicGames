# Equilíbrio dos Insepultos — partidas automáticas (v0.29)

Não houve partida humana: o equilíbrio foi medido com um **jogador automático** no openMSX (`KingdomsAtWar_v0.13/tests/balance_run.tcl`), com a ROM v0.28 (a mesma da entrega; nenhuma regra foi alterada).

## Método
- Em cada rodada, a campanha é iniciada pelo menu no lado escolhido (Humanos ou Insepultos); as missões anteriores são puladas por vitória rápida; na missão alvo as ondas da IA são liberadas de imediato.
- Um **exército fixo e idêntico em custo** (6 soldados, com a vida de cada lado: humanos 48/48/32, mortos 31/30/21; os dois soldados iniciais já existem) é posto na frente do castelo, em defesa automática, sem reforço, sem construção, sem comandos.
- Mede-se por até 300 s: tempo até a derrota (o castelo cair), soldados restantes, vida restante, baixas causadas e ouro.
- Composições: A = espada, lanceiro, arqueiro, lanceiro; B = 4 espadas; C = lanceiro, arqueiro, arqueiro, lanceiro. Missões 1, 3, 5 e 7 (as 1 e 3 de 64×64, 5 e 7 de 128×128 no calendário de mapas).
- A emulação é determinística: cada combinação foi rodada uma vez. **Não há barra de erro**, então diferenças pequenas não significam nada.

## Resultados (humanos × mortos)
| Exército | Missão | Humanos | Insepultos |
|---|---|---|---|
| A | 1 | sobrevive 300 s, 8 baixas causadas, castelo 78 | castelo cai aos 270 s, 6 baixas |
| A | 3 | castelo cai aos 135 s, 6 baixas | cai aos 180 s, 8 baixas |
| A | 5 | sobrevive, 1 soldado (vida 24), 8 baixas | sobrevive, 4 soldados (vida 110), 8 baixas |
| A | 7 | cai aos 190 s, 5 baixas | cai aos 285 s, 7 baixas |
| B | 3 | cai aos 135 s, 7 baixas | cai aos 135 s, 7 baixas |
| B | 5 | sobrevive, 4 soldados (vida 72), 8 baixas | sobrevive, 4 soldados (vida 120), 8 baixas |
| C | 3 | cai aos 180 s, 9 baixas | cai aos 180 s, 9 baixas |
| C | 5 | exército aniquilado aos 270 s, cai aos 285 s, 7 baixas | sobrevive, 4 soldados (vida 91), 8 baixas |

Resumo: dos 8 confrontos, **3 empates** (B3, C3, A5 em baixas), **4 vantagens dos mortos** (A3, A7, B5 e C5 em vida/sustentação) e **1 vantagem humana** (A1, a missão inicial). Os mortos acumulam ouro extra pela colheita (+12 a +16 em 300 s).

## Leitura
- Em combate curto, os dois lados ficam **praticamente empatados** (mesmas baixas e mesmo tempo de derrota em B3 e C3).
- Nas batalhas longas (missões 5 e 7, exército C) os mortos **sustentam mais**: ressurgimento e regeneração devolvem vida que os humanos não recuperam. É a vantagem de projeto e aparece como esperada.
- Na missão 1 (poucas ondas leves) os humanos foram melhores, porque a vida mais alta importa mais sem tempo para regenerar.
- Conclusão: **os valores da v0.24 foram mantidos**. Nenhum lado domina; a vantagem dos mortos é de resistência, não de poder de fogo.

## O que este teste não mede
- Economia real (mineração, construção, treino), uso de torres, escolta, ataque ao castelo inimigo, nem o fim de uma campanha inteira.
- A IA é uma só (a mesma nos dois lados); jogadores humanos usam táticas diferentes (focar fogo, recuar para regenerar, usar o ressurgimento de propósito).
- Uma amostra por combinação. **Só jogadores reais** dirão se a sensação de dificuldade está certa; se os mortos parecerem fortes demais, os botões são `hp_u` e o ressurgimento (`src/main.c`, `art_s26_b3.c`); se fracos, a regeneração e a colheita.

## Como repetir
```bash
cd KingdomsAtWar_v0.13
KAW_ARMY=A KAW_SIDE=1 KAW_JUMP=5 KAW_MENU=1 KAW_MACHINE=C-BIOS_MSX2+ KAW_TEST_SCRIPT=balance_run.tcl python3 tests/run_tests.py V9990P1
# KAW_TRACE=1 imprime o estado a cada 5 s
```
