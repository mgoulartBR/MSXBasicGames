# (perfil) de quadros em mapas grandes (missao KAW_JUMP, lado KAW_SIDE): parado, 4 unidades andando longe, rolando a camera e em combate.
# Imprime PERF <fase> frames=N fps=.. mediana_ms=.. p90_ms=.. max_ms=.. (so intervalos <=100 ms; os ociosos nao entram). KAW_MM=0 esconde o minimapa.
source helpers011.tcl
proc tapkey {row mask} {keymatrixdown $row $mask;delay 0.25;keymatrixup $row $mask;delay 0.4}
proc wait_game {} {delay 1;set t0 [machine_info time];while {[w game_seconds]<1 && [machine_info time]-$t0<40} {delay 0.25}}
proc quick_win {} {debug write memory [expr {$::S(mis)+7}] 1;debug write memory [expr {$::S(mis)+8}] 3;debug write memory [expr {$::S(mis)+9}] 0}
set ::pf_run 0;set ::pf_times {}
proc pf_start {} {set ::pf_times {};set ::pf_run 1}
proc pf_end {name} {
 set ::pf_run 0;set d {}
 foreach a [lrange $::pf_times 0 end-1] b [lrange $::pf_times 1 end] {set x [expr {($b-$a)*1000.0}];if {$x<=100} {lappend d $x}}
 if {[llength $d]<3} {puts stderr "PERF $name frames=[llength $::pf_times] (poucos quadros ativos)";return}
 set s [lsort -real $d];set n [llength $s];set sum 0.0;foreach x $d {set sum [expr {$sum+$x}]}
 puts stderr [format "PERF %s frames=%d fps=%.1f mediana_ms=%.0f p90_ms=%.0f max_ms=%.0f" $name $n [expr {1000.0*$n/$sum}] [lindex $s [expr {$n/2}]] [lindex $s [expr {int($n*0.9)}]] [lindex $s end]]
}
proc sampler {} {if {$::pf_run} {lappend ::pcsamp "[reg PC] [debug read memory 0xC006]";after time 0.003 sampler}}
proc order_far {id x y} {
 set a [expr {$::S(units)+16*$id}]
 debug write memory [expr {$a+6}] $x;debug write memory [expr {$a+7}] $y
 debug write memory [expr {$::S(goal_x)+$id}] $x;debug write memory [expr {$::S(goal_y)+$id}] $y
 debug write memory [expr {$::S(nav_partial)+$id}] 0;debug write memory [expr {$::S(retry_left)+$id}] 8
 debug write memory [expr {$a+15}] 1;debug write memory [expr {$::S(requested)+$id}] 1
}
proc pb_case {} {
 delay 38
 set side [expr {[info exists ::env(KAW_SIDE)]?$::env(KAW_SIDE):0}]
 set jump [expr {[info exists ::env(KAW_JUMP)]?$::env(KAW_JUMP):5}]
 tapkey 7 128;tapkey 7 128
 if {$side==1} {tapkey 8 64}
 tapkey 7 128;delay 6;tapkey 7 128;wait_game
 for {set m 1} {$m<$jump} {incr m} {debug write memory $::S(mission_n) [expr {$m-1}];quick_win;await {[b game_over]==1} 15;delay 4;tapkey 7 128;delay 6;tapkey 7 128;wait_game}
 debug write memory [expr {$::S(mis)+8}] 104;debug write memory [expr {$::S(mis)+9}] 1;debug write memory [expr {$::S(mis)+7}] 1
 debug write memory $::S(ai_launch) 250;debug write memory [expr {$::S(ai_launch)+1}] 250   ;# sem onda por enquanto
 if {[info exists ::env(KAW_MM)] && $::env(KAW_MM)==0} {tapkey 7 8}
 if {[info exists ::env(KAW_MUTE)]} {tapkey 4 32}
 puts stderr "INFO music: fm=[b fm_ok] cur=[b music_cur] on=[b ms 0] opt=[b opt_music]"
 debug set_watchpoint write_mem $::S(rendered_frames) {$::pf_run} {lappend ::pf_times [machine_info time]}
 puts stderr "INFO map=[b map_w]x[b map_h] side=$side mission=[b mission_n] pb=[b pb_x],[b pb_y]"
 delay 6
 set px [b pb_x];set py [b pb_y]
 set px [b pb_x];set py [b pb_y]
 proc sampler {} {if {$::pf_run} {set sp [reg SP];lappend ::pcsamp "[reg PC] [debug read memory 0xC006] [expr {[debug read memory $sp]+256*[debug read memory [expr {$sp+1}]]}] [expr {[debug read memory [expr {$sp+2}]]+256*[debug read memory [expr {$sp+3}]]}]";after time 0.002 sampler}}
 proc mouse_to {x y} {debug write memory $::S(mouse_x) $x;debug write memory $::S(mouse_y) $y}
 proc phase {name secs script} {
  set ::pcsamp {};set ::counts [dict create]
  set f [open ../build/V9990P1/KAW9990P1.map];set text [read $f];close $f
  set ::bps {}
  foreach fn {p1_cell video_scroll_update video_stream fog_apply fog_update map_window_load minimap_compose video_sprites hud_render video_hud_flush fog_at video_wait simulate input end_check ai_second music_isr} {
   if {[regexp "(\[0-9A-F\]{8})\\s+_$fn\\s" $text whole address]} {scan $address %x address;set bank [expr {$address>>16}];set pc [expr {$address&65535}]
    set cond [expr {$bank?"\$::pf_run && \[debug read memory 0xC006\]==$bank":"\$::pf_run"}];lappend ::bps [debug set_bp $pc $cond "dict incr ::counts $fn"]}
  }
  pf_start
  uplevel #0 $script;delay $secs
  pf_end $name
  puts stderr "CALLS $name $::counts"
  foreach b $::bps {debug remove_bp $b}
 }
 phase idle 5 {}
 # numeros do HUD mudando (coleta): ouro e madeira variam a cada 0,25 s
 phase hud_numbers 6 {for {set i 0} {$i<20} {incr i} {debug write memory $::S(gold) [expr {40+$i}];debug write memory $::S(wood) [expr {60+$i*3}];delay 0.25}}
 # selecionar castelo e passear o ponteiro pelos icones (dicas)
 debug write memory $::S(selection_mask) 0;debug write memory $::S(selection_count) 0;debug write memory $::S(selected) 255;debug write memory $::S(building_selected) 1;debug write memory $::S(hud_dirty) 3
 phase hud_tooltips 6 {foreach x {16 40 64 88 112 136 16 40} {mouse_to $x 199;delay 0.7}}
  puts stderr "RESULT failures=0";exit
}
coroutine pb_run guard pb_case
after realtime 900 {puts stderr "FAIL watchdog";exit}
