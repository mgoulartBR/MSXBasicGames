# Grava os primeiros 18 s de cada musica por missao (32 faixas) em ../musica/missoes/*.wav
source helpers011.tcl
proc tbl {name} {
 set t [exec cat ../src/music_data.h];set i [string first "$name\[\]=\{" $t];set j [string first "\}" $t $i]
 return [split [string range $t [expr {$i+[string length $name]+4}] [expr {$j-1}]] ,]
}
proc play_at {bank ptr} {
 set a $::S(ms)
 debug write memory $a 0;debug write memory [expr {$a+1}] 0;debug write memory [expr {$a+2}] $bank;debug write memory [expr {$a+3}] $bank
 debug write memory [expr {$a+4}] [expr {$ptr&255}];debug write memory [expr {$a+5}] [expr {$ptr>>8}]
 debug write memory [expr {$a+6}] [expr {$ptr&255}];debug write memory [expr {$a+7}] [expr {$ptr>>8}];debug write memory $a 1
}
proc rm_case {} {
 delay 36
 set banks [tbl song_bank];set ptrs [tbl song_ptr]
 for {set k 12} {$k<44} {incr k} {
  set rel [expr {$k-12}];set battle [expr {$rel&1}];set m [expr {($rel>>1)&7}];set side [expr {$rel>>4}]
  set name [format "%s_m%d_%s" [lindex {humanos insepultos} $side] [expr {$m+1}] [lindex {calma batalha} $battle]]
  debug write memory $::S(ms) 0;delay 0.4
  play_at [lindex $banks $k] [lindex $ptrs $k]
  record start -audioonly ../../musica/missoes/$name.wav
  delay 18
  record stop
 }
 puts stderr "RESULT failures=0";exit
}
coroutine rm_run guard rm_case
after realtime 1500 {puts stderr "FAIL render watchdog";exit}
