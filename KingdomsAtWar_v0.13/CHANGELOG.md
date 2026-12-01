# v0.13 — Desempenho (novembro de 2026)

- **KAW9990P1.ROM** (novo): V9990 em modo P1, com mapa de tiles e scroll por registrador, Fog como escolha de padrão, HUD em camada própria, unidades, barras de vida, setas, anéis, ponteiro e oclusão por prédios como sprites, e caixa de arrastar, barras de construção e fantasma de construção pintados pelo blitter no vertical blank. 4 unidades andando: cerca de 19 quadros/s (v0.12: cerca de 3,5).
- V9990 (modo bitmap): apresentação por interrupção, scroll incremental, Fog gravado no mundo residente, comandos do blitter em Z80. 4 unidades: cerca de 9,6 quadros/s.
- V9968: poses guardadas sem compressão, envio de poses em Z80, scroll incremental, composição por linha de peças. 4 unidades: cerca de 4,2 quadros/s.
- Comum: rotas com mapa de busca persistente e restauração em Z80, busca de alvos e subsistemas ociosos puláveis, Fog (`fog_merge`) sem varreduras redundantes, entrada por uma varredura de teclado por quadro.
- Removido: `KAW68PV.ROM` (PREVIEW V9958).
- **Desempenho P1:** ordenação dos atores e o laço de emissão de sprites (envio de pose, oclusão, barra de vida, bloco, anel) em Z80. 4 unidades andando: ≈29 quadros/s medidos sem as esperas ociosas do teste (`tests/fps_active.py`); o `perf012` bruto inclui essas esperas e dá ≈22.
- **Cenários pesados (`tests/heavy012.tcl`, `tests/fps_heavy.py`):** 8 unidades grandes (cavaleiros/aríetes de 48 px) andando e luta em grupo; o teste escreve ouro/unidades/tipos pelo depurador só para medir. Antes: 17,8 e 16,6 quadros/s; agora: 20,8 e 19,0. Mudanças: barra de vida, anel, preparo de unidades não-trabalhadoras e corte de visibilidade em Z80; largura das barras de prédios em cache; **a interrupção deixa de acionar a varredura de teclado da BIOS** (`SCNCNT`=255 a cada vertical blank; o jogo lê a matriz direto), que custava ≈4% do tempo. Cenário de 4 unidades: ≈30 quadros/s.
- **Vitória e derrota.** Uma vez por segundo `end_check` (em `art_s23_b3.c`): se o castelo humano (prédio 0) cai, derrota; se o castelo inimigo (prédio 1) cai, vitória (a derrota vence o empate). `game_over` (1 vitória, 2 derrota) congela a simulação (`simulate` sai no início; tempo, unidades, IA e ondas param), zera os clarões de ataque e mostra na faixa do HUD "VICTORY: ENEMY KEEP DESTROYED" ou "DEFEAT: YOUR KEEP DESTROYED" e, na linha de ações, "PRESS ENTER TO PLAY AGAIN". Seleção, câmera e mouse continuam funcionando. Chave `end_enabled` (ligada em `combat_init`); `tests/helpers.tcl` a desliga nos testes antigos (o `combat011` destrói o castelo inimigo e segue testando) salvo `KAW_END=1`. Teste `tests/endgame.tcl` (vitória, congelamento, prioridade da derrota, chave desligada). RAM +2 B (EF9A).
- **Tentativa descartada: lista de sprites incremental (redesenhar só os atores que mudaram).** O buffer de atributos de sprite (`sattr`) era mantido de um quadro para o outro e, para cada ator, a emissão era pulada quando sua assinatura (posição, chave de pose exibida/pendente, bloco, tipo, vida, clarão de dano) e o deslocamento no buffer não mudavam; atores com oclusores nunca entravam no cache; mudança de câmera, caixas de prédios, seleção ou `draw_opt` invalidava tudo. Equivalência provada: para sete estados (base, dano, ataque, movimento, morte, volta à vida, seleção) a tabela de atributos saiu idêntica à reconstrução completa. **Mas não paga:** em estado estável todos os atores acertam o cache, porém na luta, que é o pior caso, só **24%** das emissões acertam (134 acertos contra 414 erros em 6 s; 53% depois do contato), porque cada ator muda várias vezes por quadro (clarão de ataque, clarão de dano e troca de pose, num quadro de 70 a 110 ms). O custo de montar e comparar a assinatura em C (~2100 ciclos por ator que erra, contra ~4500 da emissão) deu prejuízo líquido: contato com 2 inimigos 69,1 → 76,5 ms, com 4 inimigos 99,2 → 111,3 ms, 4 unidades andando 29,7 → 26,8 quadros/s, luta em grupo 22,9 → 21,5. Código e teste revertidos; a ROM `30605462…` segue a entregue. Dois defeitos achados no caminho valem de lição: chamar uma função em C de dentro de uma rotina em Z80 que depois soma `DE` a bases de arrays exige restaurar `D` (a chamada o destrói), e comparar o estado exibido com o estado pedido sem incluí-lo na assinatura deixa o cache escondendo uploads de pose. Para ganhar mais na luta resta reduzir o custo fixo por ator da emissão (`ae_run`, ~4500 ciclos), não pular atores.
- **Quatro soldados inimigos ao mesmo tempo (`RN` 10 → 12).** Dois atores novos (10 e 11), reforços leves que só usam poses de 32 px (espadachim ou arqueiro). O limite de 10 atores vinha da folha de sprites (240 células úteis: dois blocos 3×3 por ator mais barras, setas, oclusores, ponteiro e anel). Novo layout de células: os atores 10 e 11 dividem **um bloco 2×2 de buffer único** (células 208, 209, 224, 225 e 210, 211, 226, 227; sem buffer duplo, risco pequeno de um quadro rasgado ao trocar de pose); barras aliadas 192..200, setas 201..204, cruz 205, ponteiro 206, anel 207, barras inimigas 212..220, barras brancas 228..236; os 14 oclusores passam a uma tabela `occ_cell[]` com as sobras (221..223, 237..239 e a coluna 15 das fileiras de poses). `RN` aparecia em dois lugares (`shared.h` e uma cópia em `main.c`: o descompasso corrompeu `ord_cur` e travou `ord_sort` na primeira tentativa) e como `10` fixo em oito trechos de Z80 (`cell_tab` com passo `RN`, ordenação, `ae_run`, varreduras de combate, preparo e `occ_scan`). **IA:** `ai_state/timer/stuck/dir/kind` ganharam 4 posições; os reforços começam mortos, treinam depois dos pesados (que são pagos primeiro) só com quartel pronto, esperam no ponto de reunião (5,23) e (6,23) e saem na onda quando prontos (tabela `extra_kind`: espadachim e arqueiro). Chave de compilação `AI_EXTRAS` (1 liga, 0 só os dois pesados). `tools/ai_timeline.py` inclui os reforços: com um jogador que vence cada onda em 35 s as três primeiras ondas saem com 4 soldados e o ouro passa a limitar (5ª onda aos 7:07 em vez de 5:23); com 60 s por onda o ritmo é o mesmo com mais soldados. **Custo medido no contato (wave_perf):** 2 inimigos com `RN=12` 69,1 ms (14,5 quadros/s; eram 66,2 com `RN=10`, o excesso é da varredura de 12 atores); 4 inimigos **99,2 ms (10,1 quadros/s)**; depois do contato 50,5 ms (19,8 quadros/s). Os outros cenários: 4 unidades 29,7 quadros/s, misto 26,4, 8 andando 23,4, luta em grupo 22,9. `kernel012` injetava código em 0xF000 e pilha em 0xF2F0, mas a RAM do jogo agora passa de 0xF000 (RAM_end F15B): o código foi para 0xF280. Testes novos: `enemy_extras` (cena com 4 inimigos e comparação de pixels entre um arqueiro de buffer duplo e outro de buffer único) e `ai_extras` (reforços treinados, na onda, marcham e voltam a treinar). Código fixo 98DD, RAM +172 B (F15B, 549 B de margem até F380). Suíte: 206 verificações sem falhas.
- **Custo da luta reduzido (contato de uma onda: 74,1 → 66,2 ms por quadro, 13,5 → 15,1 quadros/s).** Cenário `tests/wave_perf.tcl` (8 unidades humanas grandes com defesa automática contra cavaleiro e arqueiro inimigos, primeiros 6 s de contato), resultado idêntico entre rodadas. Quatro cortes sem mudar nenhuma regra: (1) o HUD só é marcado sujo quando o alvo atingido é a unidade ou o prédio mostrado nele (`combat_impact`; antes todo golpe e todo impacto redesenhavam o HUD); (2) durante a recarga da arma o teste de alcance/linha de tiro de cada combatente é reaproveitado enquanto as posições dele e do alvo não mudam (`cc_a/cc_b/cc_r`, 50 B de RAM), e a direção do olhar só é recalculada quando o teste é refeito; (3) `sim_flags` (varredura de trabalhadores, obras e torres) roda a cada 4 ticks em vez de todo tick; (4) `ae_occ` não consulta o mapa de tiles inimigo para prédios humanos prontos. Medido depois: 4 unidades andando 30,1 quadros/s (antes 29,6), misto 26,7, luta em grupo 23,5, 8 andando 22,6 (19 quadros, dentro do ruído). Sobra no contato: desenho de sprites ~40% (ae_run, video_sprites, emit_block, ae_occ, preparo e ordenação dos atores), combate ~14%, simulação ~8%; cortar mais exigiria desenhar só os atores que mudaram. Suíte: 206 verificações sem falhas. RAM +51 B (F0E5).
- **Carga inicial de 60,0 s para 31,5 s emulados.** Perfil de PC do boot (`tests/boot_prof.tcl`): a carga gastava ~29% nas escritas na VRAM (uma chamada `V9_WriteVRAM` com aritmética de endereço de 32 bits por linha de 4 ou 8 bytes, ~47 mil linhas), ~19% na descompressão LZ e o resto em divisões por tile e laços em C. Mudanças: (1) `vram_rows` (Z80): escreve várias linhas com passo de 128 bytes numa só chamada, selecionando o registrador de endereço do V9990 a cada linha; usada por `tile_patterns`, `pat_write`, os tiles crus de oclusão e o banco de poses (60,0→43,0 s); (2) `lz_decode`: janela de 256 bytes alinhada a uma página dentro de `p1_shared` (agora 756 bytes) para um registrador fixo guardar o byte alto, cópias com destino em IY e contador em E (~75 ciclos por byte contra ~190; 74% dos bytes das poses vêm de cópias) (43,0→38,5 s); (3) `tile_fix` e `tile_dither` em Z80 no lugar dos laços em C, posição da pose calculada uma vez por pose e contadores no lugar de divisão/resto por tile (38,5→31,5 s). **Verificação:** `tests/vram_dump.tcl` despeja os bancos de poses/oclusão, os padrões da camada B e os tiles inimigos crus; os três despejos têm o **mesmo MD5** antes e depois (a carga produz exatamente os mesmos bytes). Código fixo 9867, RAM +258 B (F0B2, 718 B de margem até F380). Os testes voltaram a esperar 45 s (`delay 45`) em vez de 65 s. Suíte: 206 verificações sem falhas.
- **Canteiro de obras dos humanos.** Arte do autor (`reference/mumia/canteiro_humano.png`: armação de madeira clara, pilha de pedra cinza e bege, tábuas, carrinho de mão, corda, pano azul) limpa por `tools/clean_canteiro.py` (remove o xadrez de 2 tons gravado nos pixels pelos tons mais frequentes da borda, tira as emendas finas escuras e preenche só os buracos fechados pequenos, deixando o vão aberto da armação transparente) e convertida pelo mapeamento direto em 64 e 48 px (`hsite_idx.npy`, `hsite3_idx.npy`). O mapa de tiles inimigo virou um mapa geral de 192 entradas (0..127 prédios inimigos prontos, 128..159 canteiro dos mortos, 160..191 canteiro humano); `enemy_tile_of` escolhe pelo dono e pelo estado, e prédios humanos prontos continuam com a arte original (retorno 255). O canteiro procedural antigo não é mais usado. A chave do cache de oclusores passou a 16 bits (`occ_key`, 0xFFFF = vaga livre). 136 tiles no pool (bancos 22 e 24, 104 + 32). **Custo:** a carga inicial subiu de 58,0 para 60,0 s emulados (54,5 s antes dos canteiros). Código fixo 99C5 (limite A000), RAM +14 B (EFA8). `tests/human_site.tcl` (capturas) e `tests/enemy_site.tcl` entram na suíte; 206 verificações sem falhas.
- **Canteiro de obras dos mortos.** Arte do autor (`reference/mumia/canteiro.png`: armação de madeira escura, pilha de pedra clara, osso, corda, pano) com o fundo xadrez removido por máscara de cores neutras e convertida duas vezes pelo mapeamento direto (`convert_buildings.py`, MAP=nearest, contraste 1,3): 64×64 para os prédios 4×4 e 48×48 para a casa (`site_idx.npy`, `site3_idx.npy` em `reference/mumia/pred_final/`). `enemy_tile_map` ganhou as entradas 128..159 (canteiro 4×4 e 3×3; 255 = canteiro humano) e `enemy_tile_of` as escolhe pelo estado do prédio; o Fog lembrado e a oclusão valem para o canteiro também. Os tiles inimigos agora são 113 e não cabem mais num banco: ficam nos bancos 22 (104 tiles) e 24 (9 tiles), carregados por dois ativos (`enemy_tiles_asset`, `enemy_tiles_asset2`); a chave de cache do oclusor passou a `OCC_ENEMY+e` com `OCC_ENEMY`=141 (e ≤ 112, abaixo do 255 que marca vaga livre). **Custo:** a carga inicial subiu de 54,5 para 58,0 s emulados (`tests/boot_time.tcl`); por isso os testes passaram a esperar 65 s (`delay 65`) em vez de 55 s, que já era uma folga de meio segundo. Código fixo 9963 (limite A000), RAM igual. `tests/enemy_site.tcl` (capturas). Suíte: 206 verificações sem falhas.
- **Limites visuais dos prédios inimigos corrigidos.** (1) Fog lembrado: os 92 tiles inimigos ganham a versão tracejada (`ENEMY_DITH`, patterns 1936..2303) com a mesma regra dos tiles humanos; `p1_cell` escolhe pelo estado do Fog. A sonda `tests/patlimit_probe.tcl` mostrou que o V9990 aceita números de pattern bem acima de 2047 (3000 funciona), então o espaço não é limite. (2) Oclusão: antes o sprite oclusor de uma unidade ao lado de um prédio inimigo colava o tile do prédio *humano* de mesmo índice semântico; agora `ae_occ` usa o tile inimigo (`enemy_tile_map`), guardado cru na VRAM a partir da linha 3072 (0x60000, `EOV_Y`), 16 por fileira, chave de cache `OCC_ENEMY+e`; tiles vazios não geram oclusor. Código fixo +446 B (98D9, limite A000), RAM igual. `tests/enemy_visual.tcl` (capturas de oclusão e do tracejado). Pendente: canteiro de obras próprio dos mortos.
- **Equilíbrio da IA (ajuste por modelo, sem partidas reais).** Constantes no topo de `art_s23_b3.c`: primeira onda 200→150 s (`AI_FIRST_WAVE`), intervalo entre lançamentos 60→40 s (`AI_WAVE_GAP`), treino 20/30→15/25 s (`AI_TRAIN_LIGHT/HEAVY`), ouro +1 a cada 2 s → +2 a cada 3 s, tabela de ondas um degrau mais forte (guardas esqueleto, lanceiro+arqueiro, cavaleiro+espadachim, cavaleiro+arqueiro, dois cavaleiros, aríete+cavaleiro, repetindo dois cavaleiros). `tools/ai_timeline.py` simula a linha do tempo: com um jogador que vence cada onda em 35 s, os cavaleiros passam de 6:26 para 4:22 e há uma onda por minuto (antes, uma a cada ~1:06 após a primeira, aos 3:20); contra um jogador que demora 60 s por onda, cavaleiros aos 5:12 (antes 7:33). Limite estrutural: a IA só tem 2 soldados ao mesmo tempo, então a pressão vem do ritmo e da qualidade, não da quantidade; um jogador competente com 8 unidades e torres ainda deve vencer sempre. Ajustar depois de partidas reais. `tests/ai_waves.tcl` atualizado para a nova tabela.
- **Reinício dentro do jogo.** Depois da vitória ou derrota, Enter (`poll_input` → `game_restart` em `video.h`) desliga a interrupção do V9990 e salta para o vetor de reset da BIOS (`jp 0`): o cartucho sobe de novo do zero, como ao ligar o MSX (carga de ~45 s no openMSX). Mais seguro que reinicializar à mão mapa, fog, IA e vídeo. `tests/endgame.tcl` cobre derrota → Enter → novo jogo com relógio e castelos no estado inicial. Código fixo +29 B (971B), RAM igual.
- **Desempenho com a IA ativa (`tests/wave_perf.tcl`, `tests/fps_wave.py`).** Dois defeitos achados e corrigidos: (1) `init_world` não zerava `training`/`time` dos prédios; com a IA, `building_count` sobe até 12 e `sim_flags` lia lixo nos ids 2..10, ligando `production()` em todo tick (6% da CPU); (2) `sim_flags` não ignorava canteiros de obra inimigos (a IA cronometra as obras sozinha). Medidas (openMSX, 3,58 MHz, 8 unidades humanas grandes): código novo com a IA desligada = ROM anterior ±1 quadro/s (4 unidades 29,2→29,6; misto 27,4→26,6; 8 andando 24,3→23,5; luta em grupo 24,4→23,2). Com a IA e a defesa ligadas: marcha da onda ~26 quadros/s, primeiros 6 s de contato (8 unidades grandes + cavaleiro e arqueiro inimigos) 13,5 quadros/s (mediana 69 ms, p90 103 ms), depois ~22,5 quadros/s. O custo no contato se divide entre desenho de sprites (~35%), combate (~15%), simulação (~8%) e HUD (~3%), sem ponto único dominante.
- **Limite de perseguição.** O soldado em defesa automática guarda o posto (`auto_hx/auto_hy`, 255 = sem posto) no momento em que escolhe um alvo sozinho. Se o alvo o levar a mais de 8 células (`LEASH`, em qualquer eixo) do posto, a perseguição é abandonada (`work_stop`) e ele volta ao posto; depois da luta (alvo morto, fora de vista ou abandonado) também volta, parando quando chega a 1 célula do posto ou após 6 tentativas bloqueadas (`auto_try`). Novos inimigos dentro de 5 células ainda são enfrentados antes de voltar, mas só se o soldado estiver a até 8 células do posto. Ordens do jogador (mover, atacar, parar, segurar) apagam o posto. RAM +24 B (EF98). `tests/defend011.tcl` cobre a volta ao posto e o inimigo que foge (o soldado vai a 9 células, desiste e volta).
- **Torre inimiga testada.** `tests/enemy_tower.tcl`: torre pronta de dono 1 atira em soldado humano a 2 células (8 flechas, 6 de dano cada, o mata), não toca o soldado a 9 células nem unidades inimigas e para de atirar sem alvos. Nenhuma mudança de código: `tower_tick` já era independente do dono.
- **Defesa automática.** Soldado humano parado (sem ordem, fora de "segurar posição") escolhe sozinho um inimigo visível a até 5 células (`AGGRO` em `art_s26_b3.c`, via o mesmo `cand_scan` do combate) e o persegue pela navegação já existente; aríete nunca persegue unidades. "Segurar posição" continua só revidando no alcance. Chave `auto_defend` (RAM, ligada em `combat_init`); `tests/helpers.tcl` a desliga nos testes antigos (salvo `KAW_DEF=1`). Teste `tests/defend011.tcl` (parado ataca, em "segurar" não persegue). RAM +1 B, código fixo igual. O limite de perseguição vem no item seguinte.
- **IA inimiga: expansão e ondas (`src/banks/art_s23_b3.c`).** Economia abstrata (sem camponeses simulados: +1 madeira/s, +1 ouro a cada 2 s, +1 madeira/s com serraria), ordem de construção fixa dentro da base (quartel, serraria, casa, torre, estábulo, oficina, casa, torre), um prédio por vez com 15 s de obra (canteiro como o dos humanos), custos iguais aos dos humanos. Os dois soldados inimigos (slots 8 e 9) são treinados de novo quando morrem (20 s, 30 s para cavaleiro/aríete, com custo) e saem em onda quando os dois estão vivos e `game_seconds >= ai_launch` (1ª onda aos 200 s: os guardas esqueleto; depois espadachins, lanceiro+arqueiro, cavaleiro+espadachim, cavaleiro+arqueiro, dois cavaleiros, aríete+cavaleiro, repetindo a última). Movimento próprio (passo de 1 célula, 75 px/s, parado entre as células para o `combat_tick` escolher alvos), alvo = unidade ou prédio humano mais próximo, ponto de passagem (5,21) para atravessar a base. A base deixa livre o corredor x=4..7; as árvores de x=0 e x=10 (y=15..19) são removidas. RAM +24 B (`ai_*` em `main.c`), código fixo igual. Testes: `tests/ai_enemy.tcl` (expansão em ≤130 s, onda marcha até a base humana) e `tests/ai_waves.tcl` (baixas, treino, retorno com a composição seguinte, 3 ondas). `ai_enabled` desliga a IA; `tests/helpers.tcl` a desliga nos testes antigos (que supõem a base inimiga vazia) salvo `KAW_AI=1`. Limites conhecidos: só 2 soldados inimigos ao mesmo tempo (limite de atores `RN=10`); soldados humanos parados não revidam sozinhos (regra anterior do jogo); torres inimigas ainda não testadas contra unidades humanas.
- **Facção inimiga: prédios (primeira etapa).** Os 8 prédios dos Mortos (castelo, casa, quartel, serraria, forja, estábulo, torre, oficina de cerco) viram tiles extras da camada B: 92 tiles únicos (banco 22, LZ, 7,5 KB), padrões a partir de 1568 (depois do bloco dither), tabela `enemy_tile_map[tipo*16+deslocamento]`; `p1_cell` escolhe o tile inimigo quando a célula pertence a um prédio com `building_owner`. Conversão pela rampa de luminosidade (`tools/convert_ramp.py`, 5 tons de arenito + rampa cinza para metal) na paleta do terreno, sem custo em tempo de execução. Teste `tests/enemy_buildings.tcl` (capturas). Fog lembrado e oclusão dos prédios inimigos vêm no item seguinte; o canteiro de obras continua o dos humanos.
- **Legibilidade da facção inimiga:** contorno de 1 px só nas bordas de baixo e da direita (sombra) no segundo tom mais escuro da paleta + curva de contraste; o contorno completo foi descartado por ficar forte demais frente aos humanos (`tools/style_variants.py contorno suave sombra contraste`; variantes testadas: médio, sombra, tracejado em `reference/mumia/final/contorno_variantes.png`). Antes: contorno externo completo + curva de contraste na paleta (`tools/style_variants.py contorno suave contraste`), aplicados às seis unidades (`reference/mumia/final/`). Sem custo em jogo (suíte e desempenho iguais; dados nos bancos 16–21).
- **Facção inimiga no estilo realista dos humanos.** As seis unidades dos mortos foram refeitas (folhas geradas com a referência humana em anexo; prompts em `PROMPTS_FACCAO_MORTOS.md`) e convertidas com `convert_units.py --realista` (moda por bloco, sem contorno preferido, cotas de matiz para vermelho, verde-azulado, aço e ouro; paleta única de 15 cores). Poses integradas por `integrate_units.py`; arte e conversões em `reference/mumia/realista/`. As versões cartoon ficam em `reference/mumia/unidades/` só como registro.
- **Facção inimiga: unidades completas.** Camponês-múmia (24 poses, com trabalho), arqueiro, lanceiro-chacal, cavaleiro de camelo e aríete-sarcófago, além do guerreiro-múmia, todos com UMA paleta de 15 cores do inimigo (`tools/convert_units.py`, `tools/integrate_units.py`). As poses passaram a ter chave contígua (`pose_base`, 208 chaves; `key_slot` posiciona cada pose nos bancos de 32 e 48 px da VRAM, que foram reorganizados: 32 px 192..639, 48 px 640..1599, arte dos prédios 1600..) e unidades inimigas (a partir do slot 8) usam `skin_map` (tipo lógico → tipo de pose) sem mudar regras nem tamanhos. Dados novos nos bancos 16–20. Carregamento inicial: +10 s no openMSX (37,5 → 47,5 s); desempenho em jogo inalterado. Os testes agora esperam 55 s no início.
- **Facção inimiga: mortos (múmias do deserto).** O soldado inimigo (tipo 6) agora é o guerreiro-múmia, convertido de folha gerada por IA (`tools/convert_sheet.py` → 32×32, 15 cores; `tools/integrate_enemy.py` reempacota as 16 poses no fim dos bancos 9–10 e atualiza limites, células e a paleta própria do inimigo, grupo 1 dos sprites). Arte e conversões em `reference/mumia/`. Desempenho inalterado.
- **Paleta própria do inimigo (infraestrutura):** sprites de unidades inimigas usam o grupo de paleta 1 do V9990 (bits 6–7 do byte de informação do sprite), sem custo por quadro; `team_opt` (0–4, padrão 0 = visual original) troca as cores de pano 6–8 do grupo. Opções de teste em `reference/identidade_inimigo.png`. A identidade final depende da arte que o autor definir.
- **Recorte na entrada/saída da mina:** a pose do camponês é copiada inteira para o sprite e as linhas de cima (4 px × passo da mina) são apagadas por um preenchimento do blitter (`p1_fill0`); a troca de pose considera pose e recorte (`actor_crop`). Teste `mine_crop_p1.tcl` captura um quadro por passo (`reference/recorte_mina.png`). Custo medido: nenhum nos cenários de 4 e 8 unidades.
- **Validação em outras máquinas** (`VALIDACAO.md`, `tests/machines_smoke.sh`, `KAW_MACHINE=`): C-BIOS MSX2/JP/BR/MSX2+ e as duas PAL (EU) passam; a ROM agora avisa na tela quando não há V9990 em vez de ficar em branco.
- **Combate a 15 Hz:** `combat_tick` roda em ticks pares; os contadores de golpe, dano e recarga descem de 2 em 2 (mesma duração em tempo real). Equivalência medida em `tests/combat_time.tcl` (duelos de 4,0 s nas duas versões, 51 golpes, 3 mortes, resultados iguais; golpe até 0,05 s mais tarde) e em capturas (`reference/combate_15hz.png`, `tests/duel_seq.tcl`). Luta: 24,0 → 24,9 fps; ocupado 42,2 → 40,5 ms/quadro.
- **Simulação e combate (terceira rodada):** `navigation` sai logo quando não há ordem pendente (`req_any`); `ct_scan` pula unidades ociosas sem alvo fora dos ticks de varredura (a cada 8); a caixa do alvo é calculada uma vez por unidade e tick (`cp_core`); `sim_scan` usa ponteiro de unidade em IX. Luta: tempo ocupado 44,6 → 42,2 ms/quadro (22,9 → 24,0 fps); corpo a corpo parado: CPU 56% → 54%; misto 27,1 → 27,2 fps. Tentativa descartada: reescrever a leitura das teclas em Z80 (sem ganho; o custo de entrada está no protocolo do mouse e no C ao redor).
- **Golpes só redesenham nas transições:** o gesto de ataque e o clarão de dano só marcam a tela como suja quando o contador cruza 4 (muda a pose) ou chega a 0, em vez de a cada tick; a imagem é idêntica pixel a pixel (`tests/flashseq_p1.tcl`, `reference/atacantes_transicoes.png`). Corpo a corpo parado sintético (`tests/melee012.tcl`, `melee_report.py`): 12,2 → 6,6 quadros/s desenhados e CPU 67% → 55%.
- **Barras e unidades paradas:** a barra de vida de unidade só aparece para selecionada, alvo inimigo selecionado ou ferida (antes: todo inimigo e todo alvo); unidades paradas não são reavaliadas (pose, posição, chave) enquanto continuam paradas, sem Fog novo e sem atacar, com renovação a cada 16 quadros; largura da barra limitada a 8 passos. Cenário misto (4 andando, 4 parados): 26,4 → 27,1 fps; luta: 22,6 → 23,4 fps (`reference/barras_selecionado_ferido.png`).
- **Reduções de desenho avaliadas (`reference/reducoes_desenho.png`):** com `draw_opt` (padrão 0, só diagnóstico; `KAW_DRAW=n tests/fps_heavy.py`) desliga-se: 1 barras de vida das unidades (−3,3 ms/quadro), 2 anéis (−1,4), 4 barras/bandeira dos prédios (−4,9), 8 barras só de unidade ferida (−1,2); todas juntas: −9,4 ms (20,7 → 25,2 fps na luta). A aparência foi mantida: as barras dos prédios agora ficam em cache (refeitas só se câmera, Fog, vida ou obras mudam), o que cortou o custo delas de 4,9 para 2,0 ms. Luta: 22,6 fps; 8 unidades: 24,3; 4 unidades: 29,7–30.
- **Luta em grupo (segunda rodada):** varredura de unidades da simulação (`sim_scan`), do combate (`ct_scan`), preparo de todos os atores (`units_prep`), ordenação com verificação prévia e laço de emissão em Z80; sprites só nas células 16×16 que têm pixels (`pose_cells`, derivada de `pose_bounds`, sem perda: as imagens de teste são idênticas). Tempo ocupado por quadro na luta: 57,2 → 47,6 ms. 8 unidades: 24,6 fps; luta: 21,8 fps (antes 20,8 e 19,0); 4 unidades: 30 fps. `tests/busy_heavy.py` mede o tempo ocupado sem a quantização do vertical blank.
- **Fog em duas fases:** `fog_update` só recalcula e funde a visibilidade; `fog_apply`, no quadro seguinte, atualiza memória, nomes de tiles e época (varredura de bits em Z80). Pior quadro do cenário de 4 unidades: 74 → 59 ms. A média fica em ≈29 fps, no limite da simulação a 30 Hz.
- **Simplificação:** código bitmap/V9968 removido da árvore (congelado no commit `3b6414d`); `video_p1.h` virou `video.h`; ≈1 KB de RAM liberado (RAM_end EE67); testes B1/V9968 removidos; `verify_fog_p1.py` novo.
- Testes: `suite012.sh` roda `V9990P1`; novos `occl_p1.tcl` e `flash_p1.tcl`; `perf012.tcl` mede 1 e 4 unidades; `tests/prof13.py`, `incl13.py` e `lineprof.py` para perfil.

# v0.12 — Desempenho

Fog estático em cache, stencils completos em ROM, kernel Z80, faixas de dano, sistemas ociosos suspensos, poses nativas recortadas sem perda e transferências em bloco. Resultados e limitações em test_report.md.

# v0.11 — Defesa, reparação e Fog of War (02/11/2026)

- Torres com aquisição automática, linha de tiro, flechas e recarga.
- Pesquisa da ferraria aplicada aos ataques e à proteção dos militares; atributos efetivos no HUD.
- Reparação por camponeses, com custo em madeira, animação, navegação e cancelamento.
- Defensores reagem a construções adjacentes quando não há unidade adjacente para enfrentar.
- Fog of War com desconhecido, memória do terreno e visão atual; seleção, ataques e posicionamento respeitam a visibilidade.
- Composição do Fog junto à restauração regional, preservando os buffers e o HUD.
- Arte aprovada e escalas mantidas; ROMs V9968, V9990 e PREVIEW.

# v0.10 — Funções militares (02/11/2026)

- Ataques para piqueiro, arqueiro, cavaleiro e aríete, mantendo o espadachim.
- Alcances e intervalos por classe; bônus do piqueiro contra cavalaria.
- Flechas visíveis com impacto após o voo e teste de obstrução.
- Aproximações de ataque respeitam alcance, obstáculos e reservas.
- STOP/HOLD, HP e contexto por classe, incluindo seleção em grupo.
- Aríete ataca somente construções; trabalhadores preservam tarefas nas ordens militares.
- Assets aprovados preservados. Torre, pesquisa e IA ampliada permanecem pendentes.

# v0.9.5 — Simulação, colisões e poses

- Reúne a atualização visual da mina e o movimento em uma passagem por unidade viva, reutilizando tipo e ponteiro.
- Percorre colisões por ponteiro, preservando posições, reservas e critérios de unidade viva.
- Consome referências LZ em blocos, preservando sobreposições e estado entre chamadas.
- Compara 360 mil transições de simulação, 720 mil consultas de colisão e mais de 8 milhões de bytes decodificados.
- Mede a carga de poses ausentes no cache da PREVIEW e a cadência nos cenários de 1/4/8 unidades.
- Arte, renderizador, velocidade e regras preservados. Há resultados mistos e picos restantes; V9968 físico pendente.

# v0.9.4 — Preparação de caminhos e lógica

- Perfil estatístico de PC identifica os custos em cenas com 1, 4 e 8 unidades.
- Prepara as 1.024 células de navegação com núcleo Z80, mantendo consultas de entrada por linha.
- Evita cálculos de coleta para camponeses sem tarefa e metadados de produção sem trabalho ativo.
- Preserva renderizador, arte, simulação, acumulador e regras.
- Confere o mapa de busca em 16 execuções reais e compara funções C antigas/novas em 144 mil transições.
- Compara cadência e chegada à v0.9.3. Picos e custos do cache ainda existem; V9968 físico pendente.

# v0.9.3 — Regiões recompostas e cadência

- Separa os atores cujo fundo precisa ser recomposto daqueles que precisam ser redesenhados por sobreposição.
- Restringe a invalidação de terreno às células alteradas e aos atores afetados.
- Considera as bordas da seleção/prévia; deixa de apagar o interior da prévia e recompõe bordas ao mover/cancelar.
- Dispensa a limpeza anterior dos atores quando o V9990 vai substituir o campo inteiro por mudança de câmera.
- Mede intervalos entre quadros e chamadas de recomposição, atores e caracteres, comparando com a v0.9.2.
- Preserva arte e regras. Execução positiva em V9968 físico pendente.

# v0.9.2 — Desempenho

- Envio dos registradores de comando SCREEN5 por sequência indireta de 15 bytes.
- Consulta de entrada durante espera do VDP limitada à mudança do relógio, preservando a primeira leitura.
- Tabelas para máscaras de repintura, coordenadas de blocos dos sprites e fases da velocidade.
- Avanço em lote dentro da célula com verificação de colisão e transições nas bordas preservadas.
- Teste diferencial de 240 mil transições; benchmark comparável de 1/4/8 unidades e regressão nas ROMs finais.
- Escolha de poses no banco 27 no destino nativo para preservar o limite do código fixo.
- Arte, controles e escopo do combate preservados. Execução positiva em V9968 físico pendente.

# v0.9.1 — Desempenho e seleção por área

- Seleção por arrasto com destaque durante o gesto, confirmação ao soltar, substituição e adição com Shift.
- Ordens coletivas de madeira/ouro para camponeses e de ataque para espadachins.
- Quantidade e tipo do grupo no HUD; clique individual preservado.
- Busca de alvos ociosos espaçada, atualização integral apenas durante combate/efeitos ativos.
- Remoção de repinturas ociosas periódicas; atores distantes/slots vazios descartados cedo.
- V9990 com restauração de regiões danificadas e cópia do HUD apenas quando mudou.
- Barras de aliados saudáveis fora de combate ficam concentradas no HUD.
- Composição do mapa e câmera movidas ao banco 27 para preservar o limite do código fixo.

# v0.9 — Primeiro combate

- Arena ao sul com dois espadachins defensores e castelo com estandarte ocre.
- Ataque contextual por clique direito para espadachins, com aproximação cardinal alcançável e reservada.
- Vida, dano, intervalo entre golpes, retaliação dos defensores, parada e manutenção de posição.
- Indicadores de vida, contato e movimento breve de ataque usando as poses existentes.
- Morte libera colisão/seleção/população; recrutamento reutiliza vagas.
- Destruição do castelo inimigo libera sua área.
- Entrada dos atalhos S/H capturada também durante esperas do VDP.
- Oito aliados e dois defensores em slots separados; renderização e cache protegem todos os atores visíveis.
- Fontes e escala aprovadas preservadas. Ataques das outras classes e IA de expansão ficam para as próximas etapas.

# v0.8.1 — Escala das unidades

- Piqueiro/lanceiro: desenho a 75%, aproximando o corpo da escala do espadachim e preservando a lança longa.
- Cavaleiro: desenho a 5/6, mantendo a silhueta montada proporcional ao restante do exército.
- Mesma escala nos 16 quadros de cada classe, com paleta indexada e apoio inferior preservados.
- Metadados de seleção recalculados a partir dos pixels efetivamente compilados.
- Assets compartilhados pelas ROMs V9968, PREVIEW e V9990; navegação e mouse da v0.8 preservados.

# v0.8 — Circulação e mouse

- Detecção contínua de mouse enquanto ausente, nas duas portas; M refaz a procura sem reiniciar.
- Leituras iniciais descartadas para sincronizar o protocolo ao conectar; conexão não gera clique fantasma.
- Captura de cliques também entre blocos de upload das animações, evitando perda de comandos com várias unidades ativas.
- Busca de caminho com múltiplas entradas e depósitos: escolhe a borda alcançável pelo menor percurso e reserva o destino.
- Camponês preserva a ordem e a carga em congestionamentos, com novas tentativas espaçadas; retoma quando o acesso é liberado.
- Construtor não reinicia uma busca de caminho ainda em andamento, permitindo alcançar obras distantes.
- Alternância de entrada entre mineradores em espera, sem que os primeiros ocupem continuamente as duas portas.
- Entradas validadas novamente ao terminar a busca, respeitando unidades e reservas que mudaram durante o cálculo.
- Decodificador em banco fixo permite interrupções de raster durante leitura dos assets; borda oculta dos buffers recebe fundo do painel para esconder linhas fora da área útil.
- Cenários de bloqueio das duas portas da mina, ativação tardia do mouse, troca de porta, oito aliados e construções/coleta simultâneas.

# v0.7 — Arte aprovada integrada à jogabilidade

- Integração dos oito edifícios e seis classes de v0.6.3 no jogo completo.
- Unidades de 32/48 pixels, caminhada de quatro fases por direção e 104 poses; edifícios de 48/64 pixels.
- ROMs ASCII8 de 256 KiB, com chamadas de código em bancos e leitura comprimida de assets preservando o BIOS.
- V9990 em bitmap B1: duas áreas de apresentação, mapa residente e todas as poses em VRAM.
- V9968/PREVIEW: buffers circulares com scroll fino, atualização de faixas expostas, cache de poses e HUD separado por interrupção.
- Profundidade pelos pés, seleção pela silhueta e ocultação das unidades atrás dos edifícios.
- Construção, coleta, mineração e recrutamento conectados aos novos tamanhos; duas casas permitem oito aliados.
- Cliques e teclas são amostrados durante esperas do VDP; a prévia de construção só muda ao trocar de célula/validade.
- Rio sem ponte pronta automática. Sem combate nesta etapa.

# v0.6 — Reino humano

- Oito construções com arte nativa derivada da direção visual aprovada: castelo 48×48 e sete edifícios 32×32.
- Seis classes de unidade, 56 quadros, cavaleiro e aríete em versões compactas 16×16.
- Novos camponeses recrutáveis e capazes de coletar, minerar e construir.
- Casas ampliam capacidade de quatro para seis, teto atual do renderer.
- Até 12 edifícios, obras e produções independentes, requisitos tecnológicos e pesquisa militar preparada para o combate.
- Serrarias recebem madeira; trabalhadores escolhem depósito por distância de grade.
- Ponto de encontro por edifício, cancelamentos com devolução e espera por saída livre.
- Menu de construções e tropas no mouse, contexto com custos e barras de progresso.
- ROMs de 48 KiB: gráficos imutáveis na página 0 e BIOS restaurado antes das interrupções; nenhuma dependência de RAM Mapper.
- Padrões V9990 preparados e compactados no boot; nativo usa slots dinâmicos por unidade.
- Mina ampliada para 240 unidades; área inicial de construção ampliada.

Esta é a primeira implementação do reino, sem combate, reparação ou bônus militares ativos. População e dimensões dos sprites ainda usam os limites desta etapa do motor.

# v0.5 — construção, recrutamento e mouse

- Quartel 32×32 com posicionamento válido/inválido, custo, obra de seis segundos, pausa, retomada e cancelamento com devolução.
- Treinamento de quatro segundos, reserva de vaga, espera por saída livre, cancelamento e limite de seis aliados.
- Unidades recrutadas participam de seleção, rotas e comandos de grupo.
- Mouse MSX nas portas 1/2: seleção, ordens, ações do HUD, cancelamento e rolagem pela borda.
- Barras de progresso e ações no HUD; atualizações em painel oculto.
- Cursor do HUD nativo composto no painel oculto, sem troca de tabela de sprites no raster.
- Assets compactados com LZSS de janela 256 para manter ROMs lineares de 32 KiB.
- Novos testes de produção, saídas bloqueadas e ciclo completo com mouse.

# v0.4.5 — personagens e coleta (31/10/2026)

- Dois camponeses com roupas próprias, barba, aventais e ferramentas; soldados com elmo, penacho e viseira.
- Apenas os quatro aliados; os dois vermelhos foram retirados da PoC e das variantes de sprites.
- Retirados os trechos decorativos de ponte sobre terra e o tile isolado de caminho junto ao castelo.
- Mina: aproximação pela frente, entrada animada, permanência oculta, saída com a carga e retorno à base.
- Cancelamento/troca de tarefa dentro da mina aguarda a saída e conserva materiais.
- Mina vazia permanece como cenário, permitindo a saída dos trabalhadores.
- Madeira: poses de machado levantado e de golpe alternadas durante o trabalho.
- Cenário/fontes compactados na ROM e expandidos só na inicialização; as três ROMs continuam em 32 KiB.

# v0.4.4 — personagens direcionais (31/10/2026)

- Trabalhadores com chapéu, ferramenta baixa e ação de machado/picareta.
- Soldados com capacete, armadura, escudo e espada; azul/vermelho distingue os exércitos.
- Quatro direções e duas poses de caminhada, preservando a direção ao parar.
- Duas camadas disjuntas no renderer compatível, priorizando silhuetas e cursor e controlando oito sprites por linha.
- V9990 expande os mesmos masters em padrões coloridos na inicialização.
- Unit permanece com 16 bytes; lógica de coleta/movimento e HUD da v0.4.3 preservados.

# v0.4.3

- Copas vizinhas compostas por pixel, com fundo transparente e 30 combinações pré-calculadas.
- Árvores evitam locais onde a copa seria cortada por água, pontes, edifícios ou limites do mapa.
- HUD restrito a madeira, ouro, tempo decorrido e vagas livres/limite atual.
- Removidos textos de atividade/seleção, retratos e instruções do painel.
- Caracteres alterados são desenhados no painel oculto; troca de painel pronto, sem apagar a área visível.
- Trabalho de HUD solicitado somente por mudanças dos valores; seleção e atividade não provocam redesenho.
- Faixa raster e comandos VDP com seções críticas menores para estabilizar a moldura.
- Água e pontes preservadas, sem implementar construção/destruição nesta etapa.
- Novos testes de composição, VRAM, estabilidade de números e quadros consecutivos.

FREE mostra 0/4 porque os quatro lugares disponíveis no motor atual estão ocupados pelos quatro aliados. Recrutamento ainda não está implementado.

## v0.13 - correção do glitch no V9990 real (caixa de seleção)
- `v9_lmmm` e `p1_fill0` esperam o fim do comando dentro do `di`: a interrupção de VBlank (LMMV dos retângulos) podia iniciar um comando entre o `gpu_wait()` e a reprogramação dos registradores. No hardware real isso corrompia cópias de poses ao arrastar a seleção.

## v0.13 - limpeza dos retangulos por LMMM (V9990 real)
- No hardware real, a limpeza dos retangulos da camada A por LMMV de cor 0 deixava tracos pretos horizontais depois de arrastar a selecao. Agora `io_clr` copia de uma faixa zerada da VRAM (linhas 1744..1791) com LMMM, o mesmo comando das poses. Teste `box_clear.tcl`: camada A fica com 0 bytes apos soltar a caixa.

## v0.13 - retangulos da camada A pela CPU (V9990 real)
- Confirmado no hardware real (ROMs de diagnostico): comandos LMMV/LMMM sobre a area de padroes da camada A deixam tracos pretos; a escrita direta da CPU nao. `irq_p1` agora desenha e apaga os retangulos por escrita da CPU (granularidade de 2 px) e os lados verticais longos da caixa de selecao e do fantasma de construcao sao sprites de uma linha (`vline_spr`, celulas 191/175/159). Removidos `io_lmmv`/`io_clr` e as teclas de diagnostico (F1..F5).

## v0.13 - patterns da camada B abaixo de 2048 (V9990 real)
- Achado no hardware real: o numero de pattern da camada B tem 11 bits; os patterns >= 2048 (tiles inimigos tracejados e os 16 ultimos tiles inimigos) apareciam como tiles humanos errados ou pretos ao revelar a base inimiga. Novo mapa: `PB_DITH`=776, `ENEMY_PAT`=1544, 120 tiles inimigos (ate 2023), sem versao tracejada do Fog lembrado, canteiros 3x3 usam o canto dos 4x4; verificacao em tempo de compilacao (`pattern_limit_ok`) e teste `enemy_visual` (nenhum nome >= 2048).

## v0.13 - auto-reparo dos nomes da camada B (V9990 real)
- No V9990 real os nomes da camada B ficavam velhos depois de atualizacoes incrementais do fog (fundo preto, colunas soltas); um redesenho completo (diagnostico F2) curava. `video_stream` agora reescreve poucas celulas visiveis por quadro (1 em quadro ocupado, 6 ocioso, ciclo sobre as 17x11 da tela), reparando qualquer celula em ~1 a 6 s. Custo ~0,8 fps no cenario ativo (29,3).
- Teclas de diagnostico: F1 inspetor de celula (linha livre do HUD), F2 redesenha toda a camada B. Teste `stale_heal.tcl`.
- Causa raiz da perda das atualizacoes ainda desconhecida (a hipotese do limite de 2047 patterns tambem foi corrigida: tiles inimigos em 1544).

## v0.13 - versao final para o V9990 real
- Removidas as teclas de diagnostico F1 (inspetor de celula) e F2 (redesenho total). Mantido o auto-reparo da camada B (`video_stream`). Suite completa 43 `RESULT failures=0`; `stale_heal` passa; 28,8 fps no cenario ativo.

## v0.13 - rolagem na borda inferior
- O mouse no fim da tela (abaixo do HUD, y>=204) rola o mapa para baixo; sobre o HUD continua sem rolar. Teste `edge_bottom.tcl`.

## v0.14 (em desenvolvimento) - base do jogo: titulo e menu
- ROM de 512 KiB (ASCII8, segmentos 32..63 para telas, textos e musica).
- Tela de titulo desenhada na camada A durante a carga (4 blocos LZ de 40 linhas por tela; `tools/integrate_screens.py`, `src/art08.h`, bancos 32..49) e as outras 7 telas ja convertidas (`tools/convert_screens.py`); barra de carga na linha 24.
- Menu (banco 50, `menu_run`): titulo -> NOVO JOGO / IDIOMA (PT, EN, ES, JA em romaji provisorio) com teclado e mouse. O idioma fica em `lang`. Os testes pulam o menu com `menu_auto` (KAW_MENU=1 liga o menu); o reinicio apos o fim volta ao titulo.
- Textos ainda em ASCII maiusculo; acentos e kana dependem da decisao sobre a fonte.
- Armadilha: funcao `__banked` precisa ser declarada em `banked_calls.h` (a de `shared.h` nao vale em `main.c`), senao vira `call` direto e executa lixo.

## v0.14 - fonte 8x8 estendida e textos em 4 idiomas
- `tools/i18n.py`: tabela de textos (PT, EN, ES, JA) e fonte extra de ate 160 glifos (codigos 96..255, linhas 184..223 da VRAM): acentuados de 5 linhas desenhados a mao (Á À Â Ã É È Ê Í Ó Ô Õ Ú Ü Ñ Ç ¿ ¡), kana do IPAGothic em 9 px (sons vozeados = kana + marca ゛ ゜ em celula propria, como o kana de meia largura do MSX). Saidas: `src/text.h`, `src/text_asset.h`, bancos 51 (textos) e 52 (fonte LZ), `reference/fonte/`.
- `tr(id)`: copia o texto do idioma atual do banco de textos para um buffer (uma string por vez). O menu usa `tr()`.
- VRAM: bancos de poses e de oclusao deslocados 48 linhas (POSE32_Y 240, POSE48_Y 688, OV_Y 1648) para abrir espaco para a fonte; a faixa de zeros (1744..1791) deixou de existir.
- Pendente: revisar o kana com um falante nativo (ン/ソ/シ/ツ e algumas hiraganas), traduzir o HUD e as mensagens do jogo.

## v0.14 - HUD e mensagens traduzidos
- Todos os textos do jogo passam por `tr()` (tools/i18n.py): nomes de predios e unidades, grupos (plural), rotulos do HUD (madeira, ouro, tempo, vagas), linhas de botoes com colunas fixas (as colunas definem os cliques), custos, mensagens de vitoria/derrota/reinicio, reparo, PV. `bname()`/`rname()` substituem `build_names`/`recruit_names`.
- PT, EN, ES e JA (kana; marcas ゛ ゜ em celula propria). Teste `lang_hud.tcl` com `KAW_LANG=0..3` (capturas hud-<idioma>-*).
- Rotulos do HUD limitados a 6 letras (o valor comeca na coluna x=64): ES usa HORA/LIBRE, PT usa LENHA/TEMPO/VAGAS.

## v0.14 - telas de vitoria e derrota
- `end_screen` (banco 50): 1,5 s depois de `game_over`, a imagem do lado jogado (`side`: 0 humanos, 1 Insepultos) cobre a camada A, os sprites do mundo somem, e aparecem o titulo (VITORIA/DERROTA) e a dica de reinicio nos 4 idiomas; Enter reinicia (volta ao titulo). `end_show`/`end_hide` em video.h; `src/screens.h` (ids SCR_*) separado de `art08.h`.
- `asset_read` agora restaura a janela de banco que o chamador usava (antes forcava o segmento 3 e quebrava chamadas a partir de codigo em banco, como o menu e as telas de fim); `main()` inicia `g_Bank3Segment=3`.
- Correcao de bug latente: `emit_block` (blocos de pose dos sprites) com 0 colunas ou linhas repetia 256 vezes e escrevia fora do buffer de atributos (p1_shared), corrompendo RAM vizinha (`unit_hp`, `game_over`...). Agora retorna se o bloco e vazio ou se faltar espaco (limite 460 + 36 bytes).

## v0.14 - estrutura de campanha
- Missoes (`tools/campaign.py` -> `src/mission_table.h`, banco 53): recursos iniciais, primeira onda, intervalo, reforcos leves, IA, objetivo e limite de tempo; 5 missoes dos humanos com briefing e objetivo nos 4 idiomas (6 textos por missao).
- Objetivos (`end_check`): DESTROY (fortaleza inimiga), SURVIVE (segundos), KILLS (`enemy_kills`), GOLD, BUILD (tipo + quantidade); a queda da fortaleza humana e sempre derrota; limite de tempo opcional.
- Reinicio suave: `game_reset(m)` + `video_game_reset()` preparam a missao sem recarregar os assets (antes o reinicio era um reset de hardware de ~30 s). `briefing(m)`: pergaminho com titulo e 4 linhas no HUD. `end_screen` devolve proxima missao / tentar de novo / menu; apos a ultima missao vem a imagem de fim da campanha. `hud_context`/`hud_action_cache` sao zerados a cada missao.
- Em jogo o HUD mostra o objetivo da missao no lugar de "HUMAN KINGDOM". Testes: `campaign_flow.tcl` (KAW_MENU=1 KAW_OBJ=1), os antigos poem o objetivo DESTROY (KAW_OBJ) e pulam briefing/menu (menu_auto).
- Codigo fixo em 9F2E (margem de 210 bytes): `reset_caches()` compartilhado, `game_restart` removido.

## v0.15 - mapas grandes (64x64 e 128x128)
- **Mundo na VRAM** (`src/mapdef.h`, stride 128 B/linha): terreno 0x66000, arte 0x6A000, estoque das minas 0x6E000, fog explorado 0x72000, arte lembrada 0x76000. Acessores em `video.h` (`tile/tile_set`, `art_*`, `stock_*`, `fmem_*`, `fogx_*`). `terrain[1024]` na RAM virou espelho 32x32 da janela de navegacao.
- **Fog v2** (`art_s12_b3.c`): visivel = octogono ao redor de cada fonte de visao; lembrado = flag em FOGX; so o anel que mudou e redesenhado (2 fontes por chamada).
- **Janela de desenho**: a camada B (torus 32x32 celulas) so recebe a area da camera + margem; `video_scroll_update()` escreve linhas/colunas novas.
- **Navegacao**: BFS segue 32x32 em janela deslizante (origem multipla de 8); destinos fora da janela usam rotas parciais (`nav_partial`, `nav_arrive`).
- **Formato de mapa na ROM** (`tools/maps.py` -> `src/map_data.h`, bancos 56..59): 3 camadas em chunks LZ de 16 linhas + rota de waypoints da onda da IA. 4 mapas: 64x64 (missoes 2 e 3) e 128x128 (missoes 4 e 5); a missao 1 mantem o mapa embutido 32x32. Previas em `reference/mapas/`.
- **IA em mapa grande**: sitios relativos a fortaleza inimiga, onda segue a rota de waypoints (pula waypoint se travar 5 vezes).
- ROM de 1 MiB (`ROMSize=1024`). `video_init` e auxiliares de boot foram para o banco 54 (liberou ~2,9 KB de codigo fixo): codigo fixo 97E1, RAM ate E382.
- Testes novos: `bigmap` (64x64: camera, rolagem, caminho longo, fog, mina, arvore), `bigmap_ai` (onda 64x64 chega a base em 18 s), `bigmap128` (128x128: onda de 196 celulas chega em 54 s; 30 ticks/s). Tempo de carga de missao ~4,75 s com mensagem de carregamento.
- Nao testado em V9990 real: leituras de VRAM dos acessores, fog v2, janela de desenho.

## v0.15b - campanha de 8 missoes, todas em mapas grandes
- 8 missoes dos humanos (`tools/campaign.py`): 1 construir quartel (64x64), 2 sobreviver 6 min (64), 3 derrotar 12 (64), 4 juntar 500 de ouro (64), 5 destruir a fortaleza (128), 6 sobreviver 10 min (128), 7 derrotar 25 (128), 8 o Rei Insepulto (128). Titulo, briefing e meta nos 4 idiomas. O mapa embutido 32x32 so sobra como mundo de boot dos testes (`mis.map=0` no boot); a campanha sempre carrega mapa grande.
- `tools/maps.py`: 8 mapas (quatro 64x64 e quatro 128x128), bancos 56..62. A rota da onda inimiga agora desvia das areas onde a IA constroi (mesmos deslocamentos de `ord_dx/ord_dy`): antes, nos mapas em que a rota saia pela area de obras, a onda ficava presa diante da fortaleza (mapas 3 e 8).
- Teste `allmaps.tcl`: percorre as 8 missoes (tamanho, bases, IA, onda chegando a base humana); suite012 completa sem falhas (box011 repete ate 3 vezes: teste de corrida do arrasto rapido do mouse).

## v0.16 - audio FM (MSX-MUSIC / OPLL YM2413)
- Deteccao do chip em todos os slots (`music_detect`, banco 54): MSX-Music interno (`APRLOPLL` em 4018h) ou FM-PAC (`PAC2OPLL`, habilitado por 7FF6h). Sem FM o jogo segue mudo, sem custo.
- `tools/music.py`: escreve as musicas em MML + progressoes de acordes e compila para **fluxos de escritas nos registradores do OPLL** (bancos 63..69). Canais 0..4 = musica, 5 = efeitos, 6..8 = bateria (modo ritmico). 6 musicas: titulo/briefing (re menor, 78 bpm), campanha tranquila (la menor), batalha (re menor, 152 bpm), vitoria, derrota, fim da campanha. 12 efeitos: clique, confirmar, golpe, flecha, construir, obra pronta, unidade treinada, ouro, madeira, alarme de onda, morte, erro (com prioridades).
- Motor (`src/music.h`, ~950 B de codigo fixo): tocado pela interrupcao do V9990 (um quadro = um tick); mapeia o banco 3 para ler o fluxo e restaura o banco que o codigo interrompido usava. `set_bank` agora grava a variavel `g_Bank3Segment` **antes** da porta do mapper, para que uma interrupcao no meio da troca restaure o banco certo.
- Gatilhos: titulo no menu/briefing, tranquila na missao, batalha quando um inimigo esta a vista (e 12 s depois), fanfarras de vitoria/derrota/fim; efeitos em selecao, ordem, golpe, flecha, morte, deposito de ouro/madeira, obra pronta, treino, construcao, erro de recurso/posicao e lancamento de onda.
- Tempo: os fluxos assumem 60 quadros/s (tick = quadro da V9990, que o jogo fixa em NTSC).
- Teste `music.tcl` (usa `KAW_MACHINE=C-BIOS_MSX2+`, que traz o MSX-Music do C-BIOS): deteccao, nota inicial e andamento da musica do titulo, baixo e bateria, efeito no canal 5, calma -> batalha -> vitoria. `music_render.tcl` grava as trilhas em WAV (`../musica/`).

## v0.17 - polimento da interface
- **Minimapa** (`src/banks/art_s70_b3.c`, Tab liga/desliga): 48x48 px no canto inferior direito da vista, desenhado direto no bitmap da camada A. Base = terreno onde ja explorado (escuro onde nao), predios, unidades humanas e inimigos a vista, retangulo da camera. Clique esquerdo leva a camera ao ponto; clique direito envia a selecao (`order_at`, usa as rotas parciais dos mapas grandes). Custo: so refaz linhas cujo mapa mudou (`mm_dirty`, marcado por `tile_set` e `fogx_set`) e so reescreve no VRAM as linhas que mudaram; leitura de VRAM em Z80 (INIR). Medido no openMSX: -2% de quadros parado, -4% com um soldado explorando.
- **Grupos de controle** 1..5 (Ctrl+n guarda, n chama; chamar o grupo ja selecionado em ate 0,5 s centraliza a camera), **B** = camera no castelo, **P** = som liga/desliga (aviso na linha de contexto do HUD, 4 idiomas; "SEM MSX-MUSIC" se nao houver FM).
- Teclas lidas direto da matriz (`kbrow`), `input()` chama `ui_keys()`.
- Teste `ui_polish.tcl` (KAW_MACHINE=C-BIOS_MSX2+): desenho do minimapa, castelo no minimapa, clique move a camera, Tab, B, grupos, P. RAM +2,5 KB (buffers do minimapa), codigo fixo 9C32.

## v0.18 - HUD com icones de comandos
- A linha de comandos de texto (STOP/HOLD, CAS/QUA/..., ESPADA/LANCEIRO/...) virou uma faixa de **icones 16x16** (passo de 24 px, linhas 192..207 do HUD): parar e manter (soldados), as 7 construcoes (campones), campones/espadachim/lanceiro/arqueiro/cavaleiro/ariete/melhoria (castelo, quartel, estabulo, oficina, ferraria). Texto so para "construindo", "melhoria feita" e fim de jogo.
- **Dica ao passar o ponteiro**: a linha de contexto mostra nome e custo `[madeira]ouro` do icone sob o ponteiro (e "L" se a construcao ainda esta bloqueada).
- **Barra de progresso** de obra/treino: dez celulas na ultima linha (so os 4 pixels de cima aparecem); apagada quando nada esta em andamento.
- Icones: `tools/hud_icons.py` gera a faixa 256x16 (predios e unidades reduzidos da arte de referencia e quantizados para a paleta do HUD; parar/manter/melhorar desenhados no script), banco 71, VRAM linhas 224..239 (padroes 896..959 da camada A); previa em `reference/hud_icones.png`. `video_icon`/`video_cells` em `video.h` (`video_cells` nao conta como apagamento do HUD).
- Cliques: faixa y=192..207, slot = (x-8)/24; clique direito na faixa cancela obra/producao. Testes antigos atualizados para a nova geometria; `ui_hud.tcl` (capturas por contexto, dica, treino pelo icone).
- Limite conhecido: icones sem versao "apagada" para recurso insuficiente (o custo aparece na dica).

## v0.19 - menu de opcoes
- Menu principal: NOVO JOGO / OPCOES / IDIOMA. **Opcoes**: musica ON/OFF, efeitos ON/OFF, volume da musica 1..4 (setas ou Enter/clique; Esc ou VOLTAR retorna). Sem MSX-Music o menu mostra "SEM MSX-MUSIC".
- Motor (`music.h`): `opt_music`, `opt_sfx`, `opt_vol`. O volume soma atenuacao (0/2/4/6) nos registradores de volume dos canais melodicos e da bateria ao ler o fluxo da musica (os efeitos nao mudam); mudar o volume reinicia a musica atual para aplicar. A tecla P passou a ser o "mudo geral" (liga/desliga as duas opcoes); `fm_ok` agora so indica que ha chip.
- Textos novos nos 4 idiomas (OPTIONS, OPT_*). Teste `options_menu.tcl` (musica, efeitos, volume com leitura do atenuador do OPLL); `menu_flow.tcl` atualizado.

## v0.20 - campanha dos Insepultos
- **Escolha do lado**: NOVO JOGO abre HUMANOS / INSEPULTOS (`side`). Cada lado tem 8 missoes (tabela de 16 registros em `mission_table.h`: humanos, depois Insepultos; `mission_load` usa `side*MISSIONS+m`). As 8 missoes dos mortos (`tools/campaign.py`, `MISSIONS_U`) mantem os 8 mapas 64x64/128x128 e variam objetivos e textos nos 4 idiomas: despertar (construir cripta), colheita de almas (10 baixas), contra-marcha (sobreviver 6 min), tributo de ouro (500), marcha sobre o reino (destruir fortaleza), noite sem fim (10 min), cerco da capital (25 baixas), trono dos vivos (destruir fortaleza).
- **Facao por aparencia**: as regras sao as mesmas para os dois lados; o que muda e a arte. Atores: `UFAC(i)=(i>=N)^side`, `POSE_TYPE` escolhe `skin_h` (humanos; o soldado generico 6 da IA vira espadachim) ou `skin_map` (mortos); o grupo de paleta dos sprites (1 = mortos) segue a mesma regra no Z80 (`ae_emit`). Predios: `enemy_tile_of` usa `building_owner^side`; o castelo do jogador (codigo 5, predio 0) tambem passa pelo mapa de tiles dos mortos (`BIDX`); canteiros e oclusores seguem a facao. A IA joga com a arte dos humanos quando o jogador e Insepulto.
- **Nomes por facao**: `bname_f/rname_f` (NECROPOLE, TUMULO, CRIPTA, OBELISCO, SARCOFAGOS...; ESCRAVO, GUERREIRO, CHACAL, CAMELEIRO, SARCOFAGO...), 14 textos novos nos 4 idiomas.
- **Icones do HUD** dos mortos: `tools/hud_icons.py` gera a segunda faixa (banco 72) a partir de `predios_previa_v3.png` e dos indices realistas das unidades; `game_reset` carrega a faixa do lado escolhido.
- Textos das missoes (humanos e mortos) foram para um segundo banco (73): `tr()` le a tabela de ponteiros no banco 51 e a string no 51 ou 73 (`TXT_SPLIT`).
- Testes: `undead_campaign.tcl` (lado, parametros da missao 1, arte dos mortos, castelo e onda humanos), `allmaps.tcl` com `KAW_SIDE=1` (as 8 missoes dos mortos), testes antigos ajustados ao menu de escolha do lado.
- Limites: sem unidades/predios exclusivos nem regras assimetricas; musica igual para os dois lados; telas de briefing iguais; o rotulo "inimigo" do castelo continua generico.

## v0.21 - musica dos Insepultos
- 6 musicas novas em `tools/music.py` (ids 6..11, `SONG_SIDE_STEP`): titulo/briefing (la menor harmonica, 66 bpm, oboe, vibrafone e tons), calma (mi menor, 60 bpm, flauta e violao), batalha (144 bpm, tons e caixa pesados, trompete e oboe), vitoria, derrota e fim da campanha. `music_play(id)` soma `SONG_SIDE_STEP` quando `side==1`; `music_cur`/`music_side` evitam reiniciar a mesma faixa e trocam de faixa ao escolher o lado.
- Bancos das musicas movidos para 74..86 (70..73 sao codigo, icones e textos). `music.tcl`, `music_render.tcl` e `undead_campaign.tcl` leem os bancos de `music_data.h`; o ultimo confere calma e batalha dos mortos. Trilha de referencia: `entrega/trilha_FM_insepultos_v0.21.mp3`.

## v0.22 - regras dos Insepultos
- `src/factions.h`: regras que valem so para o jogador com `side==1` (a campanha humana nao muda): vida (`hp_u`: escravo 28, guerreiro/chacal 40, arqueiro 28, cameleiro 60, sarcofago 88), custos (`recruit_*_u`: escravo 6 de ouro, arqueiro 10, cameleiro 20, chacal 6 de madeira; tumulo 12 de madeira) e tumulos com 3 vagas.
- **Colheita de almas** (+3 de ouro por inimigo derrubado), **ressurgimento** unico de soldados com metade da vida (mascara `revived`, aviso "ELE RESSURGIU!"), **regeneracao** de 1 de vida a cada 3 s fora de combate (`end_check`). Barra de vida e HUD usam `HPK`.
- Teste `undead_rules.tcl`: vida inicial, regeneracao, custo do escravo, ressurgimento e colheita.
- Limite: nao ha unidade nova (sem arte); a IA nunca usa estas regras.

## v0.23 - briefing por faccao
- Tela de briefing dos Insepultos (`SCR_BRIEF_UNDEAD`): derivada do pergaminho dos humanos por `tools/integrate_screens.py` (espelhada, para o castelo dos mortos ficar do lado do jogador, e remapeada para papiro esverdeado). `briefing()` escolhe a tela por `side`. Nao ha arte nova do autor: se houver, basta trocar `BriefingInsepultos` por um `_idx.npy` proprio.
- Telas movidas para os bancos 87..107 (32..49 deixaram de caber ao lado do codigo do menu no 50).

## v0.24 - equilibrio dos Insepultos
- Calibragem por modelo (duelo 1x1 com as tabelas do motor: dano, recarga, bonus do lanceiro contra cavaleiro, ressurgimento): na v0.22 os mortos venciam todos os duelos do mesmo tipo ficando com ~30% da vida contra 0 do humano. Vida minima para vencer o espelho: ~0,69 (espada), 0,62 (lanceiro), 0,69 (arqueiro), 0,68 (cavaleiro) da vida humana.
- Novos valores (`hp_u`): guerreiro 31, chacal 30, arqueiro 21, cameleiro 47 (escravo 28 e sarcofago 88 iguais); custos iguais aos humanos exceto o escravo (6 de ouro); colheita de almas +2 (era +3). Mantidos: ressurgimento unico, regeneracao, tumulos com 3 vagas por 12 de madeira.
- Resultado esperado: duelos do mesmo tipo quase empatados; a vantagem dos mortos fica na economia (escravo e tumulo baratos, colheita) e na recuperacao entre combates. Continua sem partidas reais: ajustar depois de jogar.

## v0.25 - salvamento por senha
- Sem SRAM/flash garantida no cartucho, o progresso e as opcoes viajam numa **senha de 6 caracteres** (30 bits: lado, missao 0..7, musica, efeitos, volume 1..4 + 22 bits de verificacao, embaralhados por uma multiplicacao invertivel). Alfabeto de 32 caracteres sem I, O, 0, 1. Codigo em `art_s50_b3.c` (`pw_make`, `pw_parse`, `pw_enter`); `tools/password.py` e a mesma conta em Python.
- Menu principal: NOVO JOGO / **CONTINUAR** / OPCOES / IDIOMA. CONTINUAR abre a entrada da senha (letras pelo teclado, Backspace, Enter, Esc) e, se valida, aplica lado, missao e opcoes e inicia no briefing da missao. A senha da proxima missao aparece na tela de vitoria, a da atual na de derrota, e a do estado atual no topo do menu de opcoes.
- Teste `password_flow.tcl` (senha invalida recusada, senha valida aplicada e missao 4 carregada); `menu_flow` e `options_menu` ajustados aos 4 itens.
- Limite: o idioma nao entra na senha; a senha nao guarda recursos nem o estado dentro da missao.

## v0.26 - salvamento em SRAM do cartucho
- Se o cartucho tiver SRAM no mapper ASCII8 (tipo `ASCII8SRAM8` no openMSX; em hardware, cartuchos/flash que emulam ASCII8 com SRAM), o jogo grava **opcoes** (musica, efeitos, volume, idioma) e o **progresso de cada campanha** (proxima missao de Humanos e de Insepultos). Escrever 0x80 no registrador de banco 3 mapeia a SRAM de 8 KB em A000h; `sram_io` (codigo fixo, abaixo de A000h) troca a janela e restaura o banco com as interrupcoes desligadas. `sram_probe` testa gravacao/leitura no fim da SRAM e restaura o conteudo; sem SRAM tudo continua como na v0.25 (senha).
- Formato: 8 bytes em 0 e copia em 16: 'K','W', versao, opcoes, progresso humanos, progresso mortos, soma de verificacao. Carregado no boot (`save_boot`), gravado a cada mudanca de opcao/idioma e ao vencer uma missao (`save_progress`).
- Menu: com um save valido, CONTINUAR abre HUMANOS n/8 / INSEPULTOS n/8 / SENHA; sem save (ou sem SRAM) abre a entrada da senha.
- **Correcao importante:** o codigo da biblioteca `_HOME` (`__mullong`, 227 B) e os valores iniciais de globais (`_INITIALIZER`) ficam depois do codigo fixo e a checagem de memoria nao os contava; com a SRAM o limite A000h foi passado (o menu de opcoes e a senha travavam). A multiplicacao de 32 bits da senha virou uma rotina propria (`mul32`) e `tests/check_memory092.py` agora inclui `_HOME` e `_INITIALIZER`. Fim real do codigo fixo: 9F7F.
- Teste `sram_save.tcl` (duas fases em processos separados, a SRAM persiste entre elas): deteccao, opcoes, vitoria e progresso gravados; no segundo processo tudo volta e CONTINUAR carrega a campanha. `run_tests.py` aceita `KAW_ROMTYPE`.
- Limite: nao testado em hardware; depende de o cartucho emular ASCII8 com SRAM no valor de banco 0x80.

## v0.27 - musica por missao
- Cada missao de cada lado tem seu par calma/batalha (32 faixas novas, ids 12..43 = `SONG_MISSION0 + ((lado*8+missao)*2 + batalha)`), geradas por um compositor algoritmico com semente fixa (`tools/music_missions.py`): tonalidade, andamento (calma 52..88 bpm, batalha 138..170), progressao de acordes (6 opcoes), escala (humanos: menor natural/dorica; mortos: menor harmonica/frigia dominante), timbres, motivo ritmico e melodia (notas do acorde nos tempos fortes, graus conjuntos, cadencia na tonica) mudam de missao para missao; bateria com tons nos mortos. Titulo, briefing, vitoria, derrota e fim continuam por lado.
- `music_play` virou funcao em banco (`art_s118_b3.c`, com as tabelas `song_bank`/`song_ptr`): o codigo fixo nao comportava as tabelas maiores. A repeticao volta sempre ao inicio da musica (tabelas de loop removidas); varias musicas por banco (108..117) com continuacao `0xFD`. Tabelas de efeitos em `sfx_data.h`. Codigo fixo termina em 9F05.
- Trocar de missao troca a faixa (`music_real`). Teste `music_missions.tcl` (lado 0 e 1, 4 missoes cada) e `undead_campaign` ajustado. Amostra de 18 s de cada faixa: `entrega/trilha_missoes_v0.27.mp3` (humanos m1..m8 calma/batalha, depois insepultos).
- Limite: composicao automatica, nunca ouvida por uma pessoa; algumas faixas podem soar repetitivas ou dissonantes: o ajuste e por semente/parametros em `music_missions.py`.

## v0.28 - ajustes das musicas (medidos)
- Sem poder ouvir, os ajustes seguiram medidas objetivas nas 44 faixas (`tools/music.py`, `tools/music_missions.py`) e nas gravacoes do emulador:
  - **Registro:** a melodia das faixas por missao ficava aguda demais (media ~MIDI 80..100, ate G7); agora fica entre MIDI 62 e 84 (media 74). Uma passagem da batalha dos mortos estava uma oitava alta (ate B6) e foi corrigida.
  - **Repeticao e forma:** notas repetidas em sequencia caiam de 28..47% para no maximo 2 por faixa; a melodia passou a ser feita de quatro frases (A A' B A'') que reaproveitam o contorno, com tempos fortes em notas do acorde (diferentes da anterior), ao menos 7 notas distintas e cadencia na tonica.
  - **Volume:** nas gravacoes, o RMS das calmas por missao ficou em 510..620 e o das batalhas em 925..1090 (diferenca entre missoes pequena); as calmas "gerais" (calma, calma dos mortos) estavam abaixo (356..420) e subiram de baixo/arpejo/pad. Sem silencios longos e sem saturacao.
  - Dissonancia entre melodia e acompanhamento (intervalos de 2a menor, 7a maior e trítono simultaneos) ja era baixa (0..10%).
- Amostras: `entrega/trilha_FM_v0.28.mp3`, `trilha_FM_insepultos_v0.28.mp3`, `trilha_missoes_v0.28.mp3` (substituem as anteriores).
- Limite: continua sem avaliacao por ouvido; timbre e gosto so se ajustam com o seu retorno (qual faixa, o que incomoda).

## v0.29 - equilibrio dos mortos medido por partidas automaticas
- `tests/balance_run.tcl`: jogador automatico (exercito fixo de mesmo custo em defesa automatica contra as ondas da IA, 300 s) para comparar Humanos e Insepultos nas missoes 1, 3, 5 e 7 e em tres composicoes. Resultado e leitura em `RELATORIO_EQUILIBRIO_v0.29.md`: combates curtos empatados, combates longos favorecem os mortos pela sustentacao (ressurgimento e regeneracao), missao 1 favorece os humanos; **valores mantidos**, sem mudanca de ROM.
- Achado de metodo: unidades injetadas por memoria precisam receber tambem `goal_x/goal_y`, `nav_partial`, `requested`, estado ARRIVED e alvo vazio, senao andam para metas antigas.

## v0.29b - desempenho em mapas grandes medido
- `tests/perf_bigmap.tcl`: cadencia de quadros (parado, camera rolando, 4 unidades andando, combate) em qualquer missao/lado; `KAW_MM=0` esconde o minimapa, `KAW_MUTE=1` silencia, `KAW_PROF=1` conta chamadas e amostra o PC. Resultados em `RELATORIO_DESEMPENHO_v0.29.md`: 64x64 e 128x128 rodam igual (rolagem ~20 fps, andando ~22, combate ~23-24; p90 70-90 ms); musica custa 2-7%; sem mudanca de ROM (uma otimizacao em `p1_cell` foi testada e descartada: sem ganho).

## v0.30 - objetivos novos: segurar a bandeira e escolta
- `OBJ_CAPTURE` (segurar a bandeira N s: unidade propria a <=2 celulas, nenhum inimigo a <=4; sem ninguem o contador recua) e `OBJ_ESCORT` (a unidade 1 deve chegar a <=1 celula da bandeira viva; se morrer, derrota). `end_check` avalia uma vez por segundo; `obj_prog` (0..100) vira a barra fina do rodape quando nao ha obra/treino.
- Os pontos de interesse saem de `tools/maps.py` (`map_poi`: captura a 38% do caminho castelo->portao inimigo, escolta a 85%, em celulas de grama) e sao copiados por `map_load`. A bandeira e desenhada como a dos predios inimigos (retangulos da camada A, `video_sprites`) e aparece como ponto amarelo no minimapa.
- Missoes: Humanos 3 "Retomar o posto" (captura) e 7 "O mensageiro" (escolta); Insepultos 2 "O marco de almas" (captura) e 7 "O arauto" (escolta). Textos nos 4 idiomas.
- **Codigo fixo liberado:** o modulo `vdp` do MSXgl (~3,3 KB de funcoes nao usadas) saiu; `video_boot` escreve R#0/R#1/R#9 direto na porta 99h (modo, vblank, 60 Hz). Codigo fixo termina em 93D1 (antes 9F05).
- Testes: `objectives.tcl` (captura, escolta, escolta com mensageiro morto, lado dos mortos). `box011` (arrasto rapido) passou a espacar os eventos em 60 ms: com 40 ms o resultado dependia do tempo exato do codigo (condicao de corrida do proprio teste).

## v0.30b - objetivos novos ajustados pelo jogador automatico
- `tests/balance_obj.tcl`: jogador automatico para captura e escolta (exercitos A e C, os dois lados, escolta com mensageiro atrasado 40 s). Primeira matriz (ondas aos 90-100 s): 12 vitorias em 55-115 s sem combate; facil demais.
- Captura: segurar a bandeira **300 s** (era 50), primeira onda aos 60 s e a cada 25 s com reforcos leves. Resultado do bot (6 soldados, sem reforco): perde aos 250-270 s com 5-10 baixas inimigas, ou segura ate o fim no melhor caso; um jogador que construa e reforce deve vencer.
- Escolta: primeira onda aos 60 s, intervalo 30 s. O bot (que marcha sem lutar) perde o mensageiro aos 80-145 s, a 91% do trajeto; o jogador deve escoltar de perto.
- Textos de briefing/meta atualizados (300 segundos) nos 4 idiomas. Testes `objectives.tcl` passam.
- Os tempos do bot sao um piso: um jogador real leva mais (ver conversa sobre ritmo do Warcraft 2).

## v0.31 - missoes mais longas
- Motivo: a economia do jogo e rapida (30 passos/s; treino 3-6 s, construcao 6-8 s, coleta de 8 em ~3 s), entao varias metas fechavam em 2-5 min. Faixa-alvo: 5-10 min no minimo.
- **Ouro:** meta 500 -> 1200 (humanos e mortos). **Construir (missao 1):** 3 quarteis/criptas em vez de 1. **Destruir base:** ondas a cada 30 s (missao 5) e 25 s (missao 8), antes 50 s e 40 s.
- **Escolta:** destino a 90% do caminho (97% caia no ponto de nascimento inimigo e o mensageiro morria); o mensageiro (unidade 1) anda a taxa 3 contra 8 dos soldados; ao chegar precisa **segurar a bandeira 60 s** (contador recua se sair; `ESC_HOLD`). Ondas: primeira aos 60 s, depois a cada 30 s. Caminhada medida ~3 min com o bot, mais os 60 s.
- **Captura:** segurar 300 s; ondas aos 60 s e a cada 25 s.
- Banco 31: `ESC_RATE` virou funcao (a macro estourava o banco em 17 bytes).
- Testes: `objectives.tcl` escolta desliga a IA durante a espera e confere o progresso durante a posse.
- Aviso de metodo: o build leva mais de 10 min e o log de progresso fica em `build-V9990P1.log` (o `build.sh` so imprime no final). Tarefas em segundo plano morrem aos 30 min: usar `timeout` de 2 h.
- **Nao medido:** tempos reais das missoes de ouro, construir e destruir base (so estimativa; o jogador automatico nao joga a economia). Confirmar jogando.

## v0.32 - desempenho e ritmo das missoes
- **Desempenho (openMSX, mapa 64x64, quadros por segundo):** rolagem 19,9 -> ~24; andar com 4 unidades 22,1 -> ~24, e os quadros acima de 100 ms (que o relatorio v0.29 descartava) quase sumiram (85 -> 225 quadros validos em 12 s). Causas achadas com amostragem de PC (`tests/prof_play*.tcl`, `tools/pcprof.py`):
  - a varredura de "cura" da camada B redesenhava 6 celulas por quadro, o tempo todo, mesmo parado (~45% da CPU); agora 2 por quadro parado e 0 ocupado (`video_stream`);
  - `p1_cell` consultava a nevoa duas vezes; leituras/escritas de VRAM do mapa faziam conta de 32 bits (`vm_get16/vm_put16`, `MG/MP`);
  - `fog_apply` varria a caixa dos dois discos de visao (~130 celulas) chamando `in_disc` duas vezes por celula; agora so visita as celulas que mudam (intervalos por linha, `row_iv`). Codigo fixo termina em 927F (antes 93D1).
  - Limite: continua ~24 fps com picos de 70-80 ms; 30 fps firmes pedem mexer no desenho dos sprites e na busca de caminho. A "lentidao na reescrita de textos" nao foi medida a parte.
- **Ritmo:** construcao e treino x3 (`TSC`: casa/quartel 24 s, soldado 12 s). Tempo minimo por missao (`min`, byte 13 do registro; `MIN_WIN`): construir 6 min, captura 8, ouro 10, escolta 6; metas: 3 quarteis, ouro 1500, sobreviver 8 e 12 min, escolta com posse de 120 s, chave inimiga com 255 de vida. A barra do HUD mostra o avanco do tempo minimo. Textos de meta e briefing atualizados nos 4 idiomas.
- Testes: obra com tempo original no auxiliar `build`, chave 255, objetivos sem tempo minimo. Suite completa: codigo de saida 0, 88 blocos, nenhuma falha.
- **Nao medido:** a duracao real das missoes de ouro, construir e destruir base (so estimativa); depende de jogar.
