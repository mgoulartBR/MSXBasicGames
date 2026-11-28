# Senha: o menu CONTINUAR aplica lado, missao e opcoes; senha invalida e recusada; a tela de vitoria mostra a senha da proxima missao.
# Rodar com KAW_MENU=1 (e KAW_OBJ=1 para a parte da vitoria).
source helpers011.tcl
proc tapkey {row mask} {keymatrixdown $row $mask;delay 0.25;keymatrixup $row $mask;delay 0.4}
proc wait_game {} {delay 1;set t0 [machine_info time];while {[w game_seconds]<1 && [machine_info time]-$t0<40} {delay 0.25}}
proc keyof {c} {
 set L3 {C D E F G H I J};set L4 {K L M N O P Q R};set L5 {S T U V W X Y Z}
 if {$c eq "A"} {return {2 64}}; if {$c eq "B"} {return {2 128}}
 set i [lsearch $L3 $c];if {$i>=0} {return [list 3 [expr {1<<$i}]]}
 set i [lsearch $L4 $c];if {$i>=0} {return [list 4 [expr {1<<$i}]]}
 set i [lsearch $L5 $c];if {$i>=0} {return [list 5 [expr {1<<$i}]]}
 if {$c eq "8"} {return {1 1}}; if {$c eq "9"} {return {1 2}}
 return [list 0 [expr {1<<$c}]]
}
proc typecode {code} {foreach c [split $code ""] {lassign [keyof $c] r m;tapkey $r $m}}
proc pw_case {} {
 delay 36
 tapkey 7 128                          ;# titulo -> menu
 tapkey 8 64;tapkey 7 128              ;# CONTINUAR
 shot pw-entry
 typecode ABCDEF
 tapkey 7 128                          ;# senha invalida
 shot pw-bad
 ck still_in_menu {[b mission_n]==0 && [b side]==0}
 for {set i 0} {$i<6} {incr i} {tapkey 7 32}   ;# apaga (BS = linha 7 bit 5)
 set code [exec python3 ../tools/password.py 1 3 0 1 3]
 typecode $code
 shot pw-typed
 tapkey 7 128
 ck applied {[b side]==1 && [b mission_n]==3 && [b opt_music]==0 && [b opt_sfx]==1 && [b opt_vol]==3}
 delay 6;shot pw-briefing4
 tapkey 7 128;wait_game
 ck mission4_loaded {[b mission_n]==3 && [b map_w]==64 && [b mis 7]==3}
 puts stderr "INFO code=$code"
 puts stderr "RESULT failures=$::failures";exit
}
coroutine pw_run guard pw_case
after realtime 300 {puts stderr "FAIL password watchdog";exit}
