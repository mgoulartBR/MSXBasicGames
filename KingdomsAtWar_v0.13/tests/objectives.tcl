# Objetivos CAPTURAR (segurar a bandeira) e ESCOLTAR (o segundo camponês até a bandeira). A missao 1 e carregada e o objetivo e trocado por poke.
# Rodar com KAW_MENU=1 (e KAW_SIDE=1 para os mortos).
source helpers011.tcl
proc tapkey {row mask} {keymatrixdown $row $mask;delay 0.25;keymatrixup $row $mask;delay 0.4}
proc wait_game {} {delay 1;set t0 [machine_info time];while {[w game_seconds]<1 && [machine_info time]-$t0<40} {delay 0.25}}
proc place {id x y} {
 set u [expr {$::S(units)+16*$id}]
 foreach {o v} [list 4 $x 5 $y 6 $x 7 $y 8 $x 9 $y 10 [expr {$id>=8}] 11 0 12 0 13 0 14 0 15 3] {debug write memory [expr {$u+$o}] $v}
 debug write memory $u [expr {($x*16)&255}];debug write memory [expr {$u+1}] [expr {($x*16)>>8}]
 debug write memory [expr {$u+2}] [expr {($y*16)&255}];debug write memory [expr {$u+3}] [expr {($y*16)>>8}]
 foreach {arr v} [list goal_x $x goal_y $y nav_partial 0 requested 0 combat_target 255] {if {$id<8} {debug write memory [expr {$::S($arr)+$id}] $v}}
}
proc set_obj {obj param} {debug write memory [expr {$::S(mis)+7}] $obj;debug write memory [expr {$::S(mis)+8}] [expr {$param&255}];debug write memory [expr {$::S(mis)+9}] [expr {$param>>8}]}
proc ob_case {} {
 delay 38
 set side [expr {[info exists ::env(KAW_SIDE)]?$::env(KAW_SIDE):0}]
 tapkey 7 128;tapkey 7 128
 if {$side==1} {tapkey 8 64}
 tapkey 7 128;delay 6;tapkey 7 128;wait_game
 ck poi_loaded {[b poi_cx]>0 && [b poi_ex]>0 && abs([b poi_cx]-[b pb_x])+abs([b poi_cy]-[b pb_y])>8}
 debug write memory [expr {$::S(mis)+13}] 0   ;# sem tempo minimo: o teste mede o objetivo, nao o relogio
 puts stderr "INFO poi capture=[b poi_cx],[b poi_cy] escort=[b poi_ex],[b poi_ey] base=[b pb_x],[b pb_y]"
 debug write memory $::S(ai_launch) 250;debug write memory [expr {$::S(ai_launch)+1}] 250
 set mode [expr {[info exists ::env(KAW_OBJ_MODE)]?$::env(KAW_OBJ_MODE):"capture"}]
 if {$mode ne "capture"} {
  # --- ESCOLTAR: a bandeira no destino; o segundo campones (unidade 1) tem de chegar la vivo
  set_obj 6 0;debug write memory $::S(end_enabled) 1
  set cx [expr {[b poi_ex]*16-128}];set cy [expr {[b poi_ey]*16-80}]
  debug write memory $::S(cam_x) [expr {$cx&255}];debug write memory [expr {$::S(cam_x)+1}] [expr {$cx>>8}]
  debug write memory $::S(cam_y) [expr {$cy&255}];debug write memory [expr {$::S(cam_y)+1}] [expr {$cy>>8}]
  debug write memory $::S(sprites_dirty) 3;delay 2;shot obj-escort-flag
  delay 3;ck escort_started {[b game_over]==0 && [b obj_prog]==0}
  if {$mode eq "escortfail"} {
   debug write memory [expr {$::S(unit_hp)+1}] 0
   await {[b game_over]==2} 10
   ck escort_lost_when_messenger_dies {[b game_over]==2}
  } else {
   debug write memory $::S(ai_enabled) 0   ;# a IA nao interfere na espera
   place 1 [expr {[b poi_ex]-4}] [expr {[b poi_ey]+2}]
   delay 3;puts stderr "INFO escort prog=[b obj_prog]"
   ck escort_progress {[b obj_prog]>0 && [b game_over]==0}
   place 1 [expr {[b poi_ex]-1}] [b poi_ey]
   delay 20;puts stderr "INFO hold prog=[b obj_prog] hp=[b unit_hp 1] over=[b game_over] gs=[w game_seconds] pos=[unit 1 x],[unit 1 y] poi=[b poi_ex],[b poi_ey]";ck escort_holding {[b game_over]==0 && [b obj_prog]>0}
   await {[b game_over]==1} 160
   ck escort_won {[b game_over]==1}
  }
  puts stderr "RESULT failures=$::failures";exit
 }
 # --- CAPTURAR: 8 s de bandeira; nenhum inimigo por perto
 set_obj 5 8;debug write memory $::S(end_enabled) 1
 shot obj-capture-far
 delay 3;ck capture_idle {[w cap_t]==0 && [b game_over]==0}
 place 2 [b poi_cx] [b poi_cy]
 debug write memory $::S(sprites_dirty) 3
 delay 3;shot obj-capture-flag
 delay 4;puts stderr "INFO cap_t=[w cap_t] prog=[b obj_prog]"
 ck capture_progress {[w cap_t]>=2 || [b game_over]==1}
 await {[b game_over]==1} 20
 ck capture_won {[b game_over]==1}
 puts stderr "RESULT failures=$::failures";exit
}
coroutine ob_run guard ob_case
after realtime 400 {puts stderr "FAIL objectives watchdog";exit}
