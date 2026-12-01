# REINOS / Kingdoms at War — relatório de entrega v0.23

Branch `claude/trusting-dirac-x9z16y` (repositório `mgoulartBR/MSXBasicGames`). ROM: `KingdomsAtWar_v0.13/entrega/KAW9990P1.ROM` (V9990 em modo P1, ROM ASCII8 de 1 MiB).

| Item | Valor |
|---|---|
| SHA-256 da ROM | `0690cf65b6733af98455e13c87009fdd20956eda4885545d95819fc897d9e01e` |
| Tamanho | 1 048 576 B (128 segmentos de 8 KB; usados até o 107) |
| Código fixo | termina em 93D1 contando a biblioteca e os valores iniciais (limite A000: sobram ~3 KB) |
| RAM | termina em EA44 (limite F380: sobram ~2,3 KB) |
| Carga inicial | ~33,5 s no openMSX; ~5 s para carregar uma missão |
| Tag pendente | `git tag v0.13-final 3b6414d && git push origin v0.13-final` (precisa ser feito por você) |

**Estado honesto:** tudo foi verificado **apenas no emulador** (openMSX com C-BIOS e GFX9000). Nenhuma parte desta entrega foi testada em V9990 real, em OPLL real nem por uma pessoa jogando. A seção 5 diz exatamente o que o hardware precisa confirmar.

---

## 1. O que mudou desde a v0.13

### Motor (v0.15)
- **Mapas de 64×64 e 128×128.** O mundo (terreno, arte, estoque das minas, flags de explorado, arte lembrada) mora na VRAM; a RAM guarda só uma janela de 32×32 usada pela navegação.
- **Fog v2:** visível = octógono ao redor de cada fonte de visão; lembrado = flag na VRAM; só o anel que mudou é redesenhado.
- **Camada B como janela deslizante** (torus 32×32 células) que segue a câmera.
- **Navegação por janelas** (BFS 32×32) com rotas parciais para destinos longe.
- **Formato de mapa em ROM** (`tools/maps.py`): 3 camadas comprimidas + rota de waypoints da onda inimiga; a rota desvia das áreas onde a IA constrói.

### Campanha (v0.14–v0.15b)
- Estados do jogo: título → menu → briefing → jogo → vitória/derrota → fim da campanha.
- Texto em 4 idiomas (PT, EN, ES, JA só em kana), fonte 8×8 com acentos e kana.
- Objetivos: destruir a fortaleza, sobreviver N minutos, derrotar N inimigos, juntar ouro, construir, **segurar uma bandeira** e **escoltar o mensageiro** (v0.30).
- **8 missões por lado**, todas em mapas grandes (quatro 64×64 e quatro 128×128).

### Áudio FM (v0.16, v0.21)
- Música e efeitos no **MSX-MUSIC (OPLL)**: detecção do chip interno ou FM-PAC, motor na interrupção do V9990 (um quadro = um tick), partituras compiladas de MML (`tools/music.py`) para fluxos de escritas no OPLL.
- **44 faixas:** 12 gerais (6 de cada lado: título, calma, batalha, vitória, derrota, fim) e **32 por missão** (calma e batalha de cada uma das 8 missões de cada lado, v0.27, geradas por um compositor algorítmico) e **12 efeitos** num canal reservado.
- A música muda com a situação (batalha quando há inimigo à vista).

### Interface (v0.17–v0.19)
- **Minimapa** (Tab): clique move a câmera, clique direito envia a seleção. Custo medido: ~2% parado, ~4% com exploração.
- **Grupos de controle** 1–5 (Ctrl+n guarda), **B** vai ao castelo, **P** é mudo geral.
- **HUD com ícones de comando** 16×16, dica de nome e custo ao passar o ponteiro, barra de progresso fina.
- **Menu de opções:** música ON/OFF, efeitos ON/OFF, volume da música 1–4.

### Insepultos (v0.20–v0.23)
- NOVO JOGO → HUMANOS / INSEPULTOS. Cada lado tem 8 missões, texto próprio e briefing próprio.
- **Arte por facção:** o jogador usa as unidades, prédios, ícones e nomes dos mortos; a IA joga com a arte dos humanos.
- **Regras dos mortos** (só para o jogador; a campanha humana não mudou): colheita de almas (+2 de ouro por inimigo), ressurgimento único de soldados com metade da vida, regeneração de 1 de vida a cada 3 s fora de combate, túmulos com 3 vagas e custo 12 de madeira, vidas e custos próprios.
- Tela de briefing dos mortos derivada do pergaminho existente (espelhada, papiro esverdeado).

Detalhes por versão: `KingdomsAtWar_v0.13/CHANGELOG.md`. Roteiro: `PLANO_v1.md`.

## 2. Controles

| Ação | Mouse | Teclado |
|---|---|---|
| Cursor | movimento | I/J/K/L |
| Selecionar | esquerdo | Z |
| Ordem (mover/coletar/atacar) | direito | X |
| Selecionar todos | — | A |
| Parar / manter posição | ícones | S / H |
| Construir (camponês) / treinar | ícones do rodapé | Q / R |
| Cancelar obra ou produção | direito na faixa de ícones | C |
| Câmera | borda da tela | setas |
| Minimapa liga/desliga | — | Tab |
| Câmera ao castelo | — | B |
| Grupos 1–5 | — | Ctrl+n guarda, n chama (duas vezes centraliza) |
| Som liga/desliga | — | P |
| Reiniciar após fim | — | Enter |

## 3. Como foi verificado

- **Suíte de regressão** (`bash tests/suite012.sh V9990P1`, ~40 min no openMSX): ~65 scripts, entre eles `bigmap`, `bigmap_ai`, `bigmap128`, `allmaps` (as 8 missões, com `KAW_SIDE=1` as dos mortos), `campaign_flow`, `menu_flow`, `options_menu`, `ui_polish`, `ui_hud`, `music`, `undead_campaign`, `undead_rules`, além dos testes antigos de combate, fog, economia e mouse. Última rodada completa, com o ROM final v0.32 (SHA acima): código de saída 0, nenhuma falha de jogo; o teste `ui_hud` (clique no ícone do castelo) falhou duas vezes dentro da suíte, passou isolado em todas as tentativas e foi reforçado, o restante da suíte (`options_menu`, `verify_fog_p1`) foi rodado à mão e passou.
- Os testes de música usam a máquina `C-BIOS_MSX2+` (traz MSX-Music); os demais, `C-BIOS_MSX2` com `gfx9000`.
- Gravações de referência do áudio (feitas do emulador): `entrega/trilha_FM_v0.28.mp3` (humanos e efeitos), `entrega/trilha_FM_insepultos_v0.28.mp3` e `entrega/trilha_missoes_v0.28.mp3` (18 s de cada faixa por missão).
- **Testes instáveis conhecidos:** `box011` (arrasto rápido do mouse) falha de vez em quando e é repetido até 3 vezes na suíte; cliques de teclado em `ui_hud` e `ui_polish` têm repetição por causa disso.

## 4. Limites e coisas que ficaram como estão

- Regras dos mortos só para o jogador; a IA nunca as usa. Os valores foram calibrados por um modelo de duelo (v0.24: vida dos mortos ≈ 2/3 da humana, custos iguais exceto o escravo), mas **nunca foram jogados para equilibrar**.
- Não há unidades novas dos mortos (dependem de arte). A IA ainda é abstrata (economia simples, 2 soldados pesados + reforços).
- Ícones de prédios e unidades foram reduzidos da arte de referência e ficam toscos em 16×16; os ícones não ficam "apagados" quando falta recurso (o custo aparece na dica).
- **Salvamento por senha (v0.25):** o cartucho ROM não tem memória de salvamento, então progresso e opções (música, efeitos, volume) vão numa senha de 6 caracteres, mostrada nas telas de vitória/derrota e no menu de opções e aplicada em CONTINUAR. O idioma não entra na senha. O menu de opções só existe no título. **Salvamento em SRAM (v0.26):** se o cartucho tiver SRAM no mapper ASCII8 (valor de banco 0x80 seleciona a SRAM de 8 KB em A000h), opções, idioma e o progresso de cada campanha são gravados sozinhos e CONTINUAR os carrega; sem SRAM vale a senha. Só foi testado no openMSX (`ASCII8SRAM8`); falta confirmar em hardware.
- O andamento da música assume 60 quadros/s (tick = quadro da V9990).
- Revisão dos kanas por um falante nativo continua pendente (glifos desenhados à mão).
- O castelo da IA, quando ela é humana, ainda é chamado de "fortaleza inimiga".

## 5. Lista de teste no hardware (para o seu colega)

Equipamento: MSX2 ou superior com GFX9000 (V9990), cartucho flash ou emulador de ROM que aceite **ASCII8 de 1 MiB**, mouse (opcional) e, para o som, MSX-Music interno ou FM-PAC.

**A — Boot e ROM (bloqueia tudo o resto)**
1. A ROM de 1 MiB sobe e mostra o título durante a carga (~35 s esperados). Se falhar, anotar onde trava.
2. O menu aparece; as opções e o idioma mudam o texto.
3. Iniciar uma campanha carrega a missão em poucos segundos sem tela corrompida.

**B — Vídeo / V9990 (maior risco)**
4. Mapas grandes: rolar a câmera por todo o mapa (missões 5–8 são 128×128) sem faixas erradas, sem cortes de tiles; o fog (preto, lembrado, visível) está correto.
5. O jogo lê a VRAM em blocos (minimapa, fog, acessores do mundo). Se aparecer lixo, mapa trocado ou o minimapa vazio, é isto.
6. **Minimapa** (Tab): desenha no canto inferior direito, o retângulo da câmera acompanha, o clique move a câmera. Verificar também que desligar apaga a região sem sobras.
7. **HUD com ícones:** os 16 ícones aparecem nítidos; a barra de progresso aparece só como uma linha fina na última linha da tela (4 pixels visíveis).
8. **Insepultos:** unidades e prédios do jogador com a arte dos mortos e cores certas (paleta própria); a IA com a arte humana. Se as cores dos sprites vierem trocadas entre os lados, é a regra de paleta por facção.
9. Desempenho: com 4 unidades andando, ≥ 20 quadros/s; em mapa 128×128 sem queda forte. Anotar quadros/s aproximados em combate com 8 unidades.

**C — Áudio FM**
10. Com MSX-Music: a música do título toca nos tempos certos (compasso estável, sem engasgos) e muda na campanha; efeitos soam ao clicar, bater, construir. Sem MSX-Music o jogo deve rodar mudo, sem travar.
11. **P** silencia tudo; **Opções** → música/efeitos/volume funcionam (o volume reinicia a faixa atual).
12. Observar se o jogo perde quadros quando há música (o motor escreve no OPLL dentro da interrupção, com esperas). Comparar com P desligado.
13. Em máquina PAL (50 Hz), anotar se a música sai mais lenta: o andamento assume 60 Hz.

**D — Entrada**
14. Mouse e teclado: Tab, B, P, Ctrl+1..5, 1..5 respondem; arrastar uma caixa de seleção; borda da tela rola a câmera; clique nos ícones do rodapé.

**D2 — Salvamento (se o cartucho tiver SRAM)**
- Mudar uma opção, desligar e ligar: a opção volta. Vencer a missão 1, desligar e ligar: CONTINUAR mostra HUMANOS 2/8. Sem SRAM no cartucho, CONTINUAR pede a senha (verificar também isso).

**E — Jogo**
15. Jogar a missão 1 de cada lado até o fim (vitória e derrota) e a tela final; conferir que Enter volta ao menu.
16. Nos mortos: ouro sobe ao derrotar inimigos, soldado ressurge uma vez ("ELE RESSURGIU!"), unidades paradas se curam.

**O que anotar em cada falha:** número do item, o que aparece na tela, modelo do MSX, versão do GFX9000 e do cartucho, e se usou mouse. Uma foto da tela ajuda muito.

## 6. Pendências e próximos passos

1. **Você:** ouvir as duas trilhas (MP3) e dizer o que mudar em melodia, timbre e volume; criar a tag `v0.13-final`.
2. **Colega:** executar a seção 5 em hardware real.
3. **Jogar e equilibrar:** primeira onda, intervalo, ouro, vidas e custos dos mortos.
4. **Arte:** unidades novas dos mortos, briefing próprio (se quiser substituir o derivado), ícones melhores.
5. **Revisão por falante nativo** dos kanas e dos textos novos.
6. **Opcionais:** mais objetivos (capturar vários pontos, chefe); mais objetivos (escolta, capturar ponto).

## 7. Como reconstruir e testar

```bash
export MSXGL_ROOT=/home/user/aoineko-fr/msxgl   # caminho do MSXgl
cd KingdomsAtWar_v0.13
bash build.sh                                   # 7–10 min; confira a linha "PASS V9990P1 fixed_end=… RAM_end=…"
bash tests/suite012.sh V9990P1                  # ~40 min, para no primeiro erro
```

Geradores: `tools/maps.py` (mapas), `tools/campaign.py` + `tools/i18n.py` (missões e textos), `tools/music.py` (música e efeitos), `tools/hud_icons.py` (ícones), `tools/integrate_screens.py` (telas). Cada um grava os bancos de ROM correspondentes.

Mapa aproximado dos bancos da ROM: até ~31 código e arte de unidades e prédios; 50–55 e 70 código do menu, textos, boot, mapas e interface; 51–52 e 73 textos e fonte; 56–62 mapas; 71–72 ícones; 74–86 música e efeitos; 87–107 telas (a lista exata está nos cabeçalhos gerados em `src/`).


## Atualização v0.31 - missões mais longas
Ouro 1200, 3 quartéis na missão 1, escolta com mensageiro lento e posse de 60 s no destino (a 90% do caminho), captura de 300 s, ondas mais seguidas nas missões de destruir base. Detalhes e ressalvas em `CHANGELOG.md` (v0.31). **Tempos reais de ouro, construir e destruir base não foram medidos**: confirmar jogando.


## Atualização v0.32 - desempenho e ritmo
Desempenho: rolagem ~24 fps e andar ~24 fps (antes ~20 e ~22), com bem menos quadros acima de 100 ms; ainda não é 30 fps firme. Ritmo: construção e treino 3x mais lentos, tempo mínimo por missão (6 a 10 min nas missões de construir, ouro, captura e escolta), metas maiores. Suíte completa: saída 0, 88 blocos, nenhuma falha. Durações reais de ouro, construir e destruir base não foram medidas.
