# Salvamento em SRAM do cartucho (ROM ASCII8SRAM8). Fase A (KAW_PHASE=A): detecta a SRAM, muda opcoes e vence a missao 1.
# Fase B (KAW_PHASE=B, novo processo com a mesma SRAM): opcoes e progresso voltam e CONTINUAR abre o jogo na missao 2.
source helpers011.tcl
proc tapkey {row mask} {keymatrixdown $row $mask;delay 0.25;keymatrixup $row $mask;delay 0.4}
proc down {} {keymatrixdown 8 64;delay 0.12;keymatrixup 8 64;delay 0.5}
proc wait_game {} {delay 1;set t0 [machine_info time];while {[w game_seconds]<1 && [machine_info time]-$t0<40} {delay 0.25}}
proc sv_case {} {
 delay 36
 ck sram_detected {[b sram_ok]==1}
 if {$::env(KAW_PHASE) eq "A"} {
  ck no_save_yet {[b sv_have]==0}
  tapkey 7 128;down;down;tapkey 7 128      ;# Opcoes
  tapkey 7 128                              ;# musica OFF
  down;down;tapkey 8 16                     ;# volume 3
  puts stderr "INFO opts music=[b opt_music] vol=[b opt_vol] sfx=[b opt_sfx]"
  shot sram-options
  ck opts_changed {[b opt_music]==0 && [b opt_vol]==3}
  keymatrixdown 7 4;delay 0.12;keymatrixup 7 4;delay 0.5   ;# Esc: volta ao menu (sel = Opcoes)
  ck saved_flag {[b sv_have]==1}
  # NOVO JOGO (HUMANOS) e vitoria rapida da missao 1: o progresso passa a 1 e e gravado
  keymatrixdown 8 32;delay 0.12;keymatrixup 8 32;delay 0.4;keymatrixdown 8 32;delay 0.12;keymatrixup 8 32;delay 0.4
  tapkey 7 128;tapkey 7 128;delay 6;tapkey 7 128;wait_game
  debug write memory [expr {$::S(mis)+7}] 1;debug write memory [expr {$::S(mis)+8}] 3;debug write memory [expr {$::S(mis)+9}] 0
  await {[b game_over]==1} 15
  delay 4;tapkey 7 128;delay 6
  puts stderr "INFO progress sv=[b sv_prog 0] mission_n=[b mission_n] over=[b game_over] have=[b sv_have]"
  ck progress_saved {[b sv_prog 0]==1 && [b mission_n]==1}
 } else {
  ck options_restored {[b opt_music]==0 && [b opt_vol]==3 && [b sv_have]==1}
  ck progress_restored {[b sv_prog 0]==1 && [b sv_prog 1]==0}
  # CONTINUAR -> abre a lista de campanhas salvas; HUMANOS: missao salva
  tapkey 7 128;down;tapkey 7 128
  shot sram-continue
  tapkey 7 128
  ck continue_applies {[b side]==0}
  delay 6;tapkey 7 128;wait_game
  ck game_started {[b mission_n]==[b sv_prog 0]}
 }
 puts stderr "RESULT failures=$::failures";exit
}
coroutine sv_run guard sv_case
after realtime 300 {puts stderr "FAIL sram watchdog";exit}
