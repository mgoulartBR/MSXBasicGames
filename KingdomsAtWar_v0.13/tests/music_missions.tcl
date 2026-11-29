# Musica por missao: em cada missao a faixa calma tem o banco/ponteiro da tabela (12 + (lado*8+missao)*2); a mesma missao em outro lado toca outra faixa.
# Rodar com KAW_MENU=1 KAW_OBJ=1 KAW_MACHINE=C-BIOS_MSX2+ (e KAW_SIDE=1 para os mortos).
source helpers011.tcl
proc tapkey {row mask} {keymatrixdown $row $mask;delay 0.25;keymatrixup $row $mask;delay 0.4}
proc wait_game {} {delay 1;set t0 [machine_info time];while {[w game_seconds]<1 && [machine_info time]-$t0<40} {delay 0.25}}
proc quick_win {} {debug write memory [expr {$::S(mis)+7}] 1;debug write memory [expr {$::S(mis)+8}] 3;debug write memory [expr {$::S(mis)+9}] 0}
proc tbl {name} {
 set t [exec cat ../src/music_data.h];set i [string first "$name\[\]=\{" $t];set j [string first "\}" $t $i]
 set k [expr {$i+[string length $name]+4}]
 return [split [string range $t $k [expr {$j-1}]] ,]
}
proc mm_case {} {
 delay 38
 set side [expr {[info exists ::env(KAW_SIDE)]?$::env(KAW_SIDE):0}]
 set banks [tbl song_bank];set ptrs [tbl song_ptr]
 tapkey 7 128;tapkey 7 128
 if {$side==1} {tapkey 8 64}
 tapkey 7 128;delay 6;tapkey 7 128;wait_game
 for {set m 0} {$m<4} {incr m} {
  set id [expr {12+(8*$side+$m)*2}]
  delay 2
  puts stderr "INFO m$m expect song $id bank [lindex $banks $id] ptr0 [lindex $ptrs $id] got bank [b ms 2]"
  ck mission_playing_$m {[b ms 0]==1}
  ck mission_calm_bank_$m {[b ms 2]==[lindex $banks $id] || [b ms 2]==[lindex $banks $id]+1}
  if {$m<3} {quick_win;await {[b game_over]==1} 15;delay 4;tapkey 7 128;delay 6;tapkey 7 128;wait_game}
 }
 puts stderr "RESULT failures=$::failures";exit
}
coroutine mm_run guard mm_case
after realtime 600 {puts stderr "FAIL mission music watchdog";exit}
