# Jogador automatico nos objetivos novos: CAPTURAR (exercito vai a bandeira e segura) e ESCOLTA (exercito e mensageiro vao juntos, ou o mensageiro segue depois).
# KAW_SIDE, KAW_JUMP (missao 1..8), KAW_ARMY (A/B/C), KAW_ESC_DELAY (segundos de atraso do mensageiro). Rodar com KAW_MENU=1 KAW_MACHINE=C-BIOS_MSX2+.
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
proc order_far {id x y} {
 set a [expr {$::S(units)+16*$id}]
 debug write memory [expr {$a+6}] $x;debug write memory [expr {$a+7}] $y
 debug write memory [expr {$::S(goal_x)+$id}] $x;debug write memory [expr {$::S(goal_y)+$id}] $y
 debug write memory [expr {$::S(nav_partial)+$id}] 0;debug write memory [expr {$::S(retry_left)+$id}] 8
 debug write memory [expr {$a+15}] 1;debug write memory [expr {$::S(requested)+$id}] 1
}
proc alive {} {set n 0;set hp 0;for {set i 2} {$i<8} {incr i} {set h [b unit_hp $i];if {$h>0 && [b unit_kind $i]>=1} {incr n;incr hp $h}};return [list $n $hp]}
proc bo_case {} {
 delay 38
 set side [expr {[info exists ::env(KAW_SIDE)]?$::env(KAW_SIDE):0}]
 set jump [expr {[info exists ::env(KAW_JUMP)]?$::env(KAW_JUMP):3}]
 set army [expr {[info exists ::env(KAW_ARMY)]?$::env(KAW_ARMY):"A"}]
 set edel [expr {[info exists ::env(KAW_ESC_DELAY)]?$::env(KAW_ESC_DELAY):0}]
 tapkey 7 128;tapkey 7 128
 if {$side==1} {tapkey 8 64}
 tapkey 7 128;delay 6;tapkey 7 128;wait_game
 for {set m 1} {$m<$jump} {incr m} {debug write memory $::S(mission_n) [expr {$m-1}];quick_win;await {[b game_over]==1} 15;delay 4;tapkey 7 128;delay 6;tapkey 7 128;wait_game}
 set obj [b mis 7];set param [expr {[b mis 8]+256*[b mis 9]}]
 set hp [expr {$side?[list 0 31 30 21 47]:[list 0 48 48 32 72]}]
 set kinds [dict get {A {1 2 3 2} B {1 1 1 1} C {2 3 3 2}} $army]
 set bx [expr {[b pb_x]+1}];set by [expr {[b pb_y]+5}]
 for {set i 0} {$i<4} {incr i} {set k [lindex $kinds $i];spawn [expr {4+$i}] $k [lindex $hp $k] [expr {$bx+$i%2}] [expr {$by+$i/2}]}
 debug write memory $::S(unit_count) 8
 if {$obj==5} {set tx [b poi_cx];set ty [b poi_cy]} else {set tx [b poi_ex];set ty [b poi_ey]}
 puts stderr "INFO setup side=$side mission=$jump obj=$obj param=$param base=[b pb_x],[b pb_y] target=$tx,$ty first_wave=[b ai_launch]"
 set t0 [machine_info time];set sent 0;set vip 0;set over_at -1;set log {}
 # exercito (unidades 2..7) em marcha; o mensageiro (1) vai junto ou depois
 for {set i 2} {$i<8} {incr i} {order_far $i [expr {$tx+$i%3-1}] [expr {$ty+($i/3)%2}]}
 if {$obj==6 && $edel==0} {order_far 1 $tx $ty;set vip 1}
 while {[machine_info time]-$t0<300 && [b game_over]==0} {
  delay 5
  set t [expr {int([machine_info time]-$t0)}]
  if {$obj==6 && !$vip && $t>=$edel} {order_far 1 $tx $ty;set vip 1}
  lassign [alive] n h
  if {$t%25==0} {lappend log "t$t:army=$n/$h prog=[b obj_prog] vip=[b unit_hp 1]@[unit 1 x],[unit 1 y]"}
 }
 lassign [alive] n h
 puts stderr "BALOBJ side=$side mission=$jump obj=$obj army=$army esc_delay=$edel result=[lindex {running won lost} [b game_over]] at=[expr {int([machine_info time]-$t0)}]s army_left=$n hp=$h kills=[w enemy_kills] vip_hp=[b unit_hp 1] progress=[b obj_prog]"
 puts stderr "BALLOG [join $log { | }]"
 puts stderr "RESULT failures=0";exit
}
coroutine bo_run guard bo_case
after realtime 900 {puts stderr "FAIL balance obj watchdog";exit}
