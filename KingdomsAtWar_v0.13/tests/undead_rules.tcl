# Regras dos Insepultos (side==1): vida menor, custo menor, regeneracao, ressurreicao unica e colheita de almas. KAW_MENU=1.
source helpers011.tcl
proc tapkey {row mask} {keymatrixdown $row $mask;delay 0.25;keymatrixup $row $mask;delay 0.4}
proc wait_game {} {delay 1;set t0 [machine_info time];while {[w game_seconds]<1 && [machine_info time]-$t0<40} {delay 0.25}}
proc place {id x y} {
 set u [expr {$::S(units)+16*$id}]
 debug write memory [expr {$u+4}] $x;debug write memory [expr {$u+5}] $y;debug write memory [expr {$u+6}] $x;debug write memory [expr {$u+7}] $y;debug write memory [expr {$u+8}] $x;debug write memory [expr {$u+9}] $y
 debug write memory $u [expr {($x*16)&255}];debug write memory [expr {$u+1}] [expr {($x*16)>>8}]
 debug write memory [expr {$u+2}] [expr {($y*16)&255}];debug write memory [expr {$u+3}] [expr {($y*16)>>8}]
}
proc ur_case {} {
 delay 38
 tapkey 7 128;tapkey 7 128;tapkey 8 64;tapkey 7 128;delay 6;tapkey 7 128;wait_game
 ck undead {[b side]==1}
 ck hp_light_units {[b unit_hp 0]==28 && [b unit_hp 2]==40}
 # regeneracao: soldado ferido cura sozinho
 debug write memory [expr {$::S(unit_hp)+2}] 10
 delay 9
 ck regeneration {[b unit_hp 2]>=13}
 # custo do escravo: 6 de ouro (um soldado a menos para haver vaga)
 debug write memory [expr {$::S(unit_hp)+3}] 0
 debug write memory $::S(building_selected) 1;debug write memory $::S(selection_mask) 0;debug write memory $::S(selected) 255
 set g0 [w gold]
 for {set try 0} {$try<4 && [w gold]>=$g0} {incr try} {
  debug write memory $::S(mouse_x) 16;debug write memory $::S(mouse_y) 199;delay 0.3
  keymatrixdown 5 128;delay 0.3;keymatrixup 5 128;delay 0.8
 }
 ck slave_costs_6 {[w gold]==$g0-6}
 # colheita de almas: um inimigo com 1 de vida ao lado do soldado 2 cai e rende 3 de ouro
 debug write memory $::S(building_selected) 0
 # ressurreicao: soldado 3 (1 de vida) ao lado de um inimigo ressurge uma vez com metade da vida
 debug write memory [expr {$::S(unit_hp)+3}] 1
 debug write memory [expr {$::S(unit_kind)+3}] 1
 place 3 [expr {[b eb_x]+30>63?[b pb_x]+10:[b pb_x]+10}] [expr {[b pb_y]-4}]
 place 8 [expr {[b pb_x]+11}] [expr {[b pb_y]-4}]
 set t0 [machine_info time];while {[machine_info time]-$t0<25 && ![expr {[b revived]&8}]} {delay 0.5}
 puts stderr "INFO revived mask=[b revived] hp3=[b unit_hp 3] hp8=[b unit_hp 8]"
 ck revived_once {[b revived]&8 && [b unit_hp 3]>=1}
 # colheita de almas: o soldado 2 derruba um inimigo com 1 de vida ao lado e ganha 3 de ouro
 debug write memory [expr {$::S(unit_hp)+8}] 1
 place 2 [expr {[b pb_x]+10}] [expr {[b pb_y]-6}]
 place 8 [expr {[b pb_x]+11}] [expr {[b pb_y]-6}]
 set g1 [w gold]
 set t0 [machine_info time];while {[machine_info time]-$t0<25 && [b unit_hp 8]>0} {delay 0.5}
 puts stderr "INFO harvest gold $g1 -> [w gold] hp8=[b unit_hp 8]"
 ck soul_harvest {[b unit_hp 8]==0 && [w gold]>=$g1+3}
 puts stderr "RESULT failures=$::failures";exit
}
coroutine ur_run guard ur_case
after realtime 300 {puts stderr "FAIL rules watchdog";exit}
