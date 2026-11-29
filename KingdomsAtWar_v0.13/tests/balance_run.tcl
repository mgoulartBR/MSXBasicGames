# Partida automatica de equilibrio: um exercito fixo (mesmo orcamento nos dois lados) defende a base contra as ondas da IA por 300 s.
# Variaveis: KAW_SIDE (0 humanos, 1 mortos), KAW_JUMP (missao 1..8; as anteriores sao puladas por vitoria rapida). Rodar com KAW_MENU=1 KAW_MACHINE=C-BIOS_MSX2+.
source helpers011.tcl
proc tapkey {row mask} {keymatrixdown $row $mask;delay 0.25;keymatrixup $row $mask;delay 0.4}
proc wait_game {} {delay 1;set t0 [machine_info time];while {[w game_seconds]<1 && [machine_info time]-$t0<40} {delay 0.25}}
proc quick_win {} {debug write memory [expr {$::S(mis)+7}] 1;debug write memory [expr {$::S(mis)+8}] 3;debug write memory [expr {$::S(mis)+9}] 0}
proc spawn {id kind hp x y} {
 set u [expr {$::S(units)+16*$id}]
 debug write memory [expr {$::S(unit_kind)+$id}] $kind;debug write memory [expr {$::S(unit_hp)+$id}] $hp
 foreach {o v} [list 4 $x 5 $y 6 $x 7 $y 8 $x 9 $y 10 0 11 0 12 0 13 0 14 0 15 3] {debug write memory [expr {$u+$o}] $v}
 debug write memory $u [expr {($x*16)&255}];debug write memory [expr {$u+1}] [expr {($x*16)>>8}]
 debug write memory [expr {$u+2}] [expr {($y*16)&255}];debug write memory [expr {$u+3}] [expr {($y*16)>>8}]
 debug write memory [expr {$::S(auto_hx)+$id}] 255
 foreach {arr v} [list goal_x $x goal_y $y nav_partial 0 requested 0 retry_wait 0 retry_left 0 stance 0 combat_target 255 worker_task 0] {debug write memory [expr {$::S($arr)+$id}] $v}
}
proc alive {} {set n 0;set hp 0;for {set i 0} {$i<8} {incr i} {set h [b unit_hp $i];if {$h>0 && [b unit_kind $i]>=1} {incr n;incr hp $h}};return [list $n $hp]}
proc br_case {} {
 delay 38
 set side [expr {[info exists ::env(KAW_SIDE)]?$::env(KAW_SIDE):0}]
 set jump [expr {[info exists ::env(KAW_JUMP)]?$::env(KAW_JUMP):1}]
 tapkey 7 128;tapkey 7 128
 if {$side==1} {tapkey 8 64}
 tapkey 7 128;delay 6;tapkey 7 128;wait_game
 for {set m 1} {$m<$jump} {incr m} {
  debug write memory $::S(mission_n) [expr {$m-1}];quick_win;await {[b game_over]==1} 15
  delay 4;tapkey 7 128;delay 6;tapkey 7 128;wait_game
 }
 # missao real: objetivo longo para nao terminar, IA ligada
 debug write memory [expr {$::S(mis)+8}] 104;debug write memory [expr {$::S(mis)+9}] 1;debug write memory [expr {$::S(mis)+7}] 1
 set hp [expr {$side?[list 0 31 30 21 47]:[list 0 48 48 32 72]}]
 set bx [expr {[b pb_x]+1}];set by [expr {[b pb_y]+5}]
 # exercito: espada(1) x3, lanceiro(2) x2, arqueiro(3) x1 em volta do ponto de encontro (slots 4..7 novos; 2 e 3 ja sao espadachins)
 set kinds [expr {[info exists ::env(KAW_ARMY)]?[dict get {A {1 2 3 2} B {1 1 1 1} C {2 3 3 2}} $::env(KAW_ARMY)]:{1 2 3 2}}]
 for {set i 0} {$i<4} {incr i} {set k [lindex $kinds $i];spawn [expr {4+$i}] $k [lindex $hp $k] [expr {$bx+$i%2}] [expr {$by+$i/2}]}
 debug write memory $::S(unit_count) 8
 debug write memory $::S(ai_launch) 0;debug write memory [expr {$::S(ai_launch)+1}] 0
 set k0 [w enemy_kills];set t0 [machine_info time];set lost_at -1;set over_at -1;set n0 [lindex [alive] 0]
 while {[machine_info time]-$t0<300 && [b game_over]==0} {
  delay 5
  if {[info exists ::env(KAW_TRACE)]} {puts stderr "TRACE t=[expr {int([machine_info time]-$t0)}] castle=[b building_hp 0] mine=[alive] enemy=[list [b unit_hp 8] [unit 8 x] [unit 8 y] [b unit_hp 9] [b unit_hp 10] [b unit_hp 11]] gameover=[b game_over] autodef=[b auto_defend] pos4=[unit 4 x],[unit 4 y] st4=[unit 4 state] pb=[b pb_x],[b pb_y] stance4=[b stance 4]"}
  if {[b game_over]!=0 && $over_at<0} {set over_at [expr {int([machine_info time]-$t0)}]}
  lassign [alive] n h
  if {$n==0 && $lost_at<0} {set lost_at [expr {[machine_info time]-$t0}]}
 }
 lassign [alive] n h
 puts stderr "BALANCE army=[expr {[info exists ::env(KAW_ARMY)]?$::env(KAW_ARMY):"A"}] side=$side mission=$jump start_units=$n0 end_units=$n hp=$h kills=[expr {[w enemy_kills]-$k0}] gold=[w gold] castle_hp=[b building_hp 0] game_over=[b game_over] army_wiped_at=$lost_at over_at=$over_at secs=[expr {int([machine_info time]-$t0)}]"
 puts stderr "RESULT failures=0";exit
}
coroutine br_run guard br_case
after realtime 900 {puts stderr "FAIL balance watchdog";exit}
