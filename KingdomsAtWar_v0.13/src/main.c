/* Kingdoms at War v0.8 -- BigFive Studios, 2026.
 * 256 KiB ASCII8. V9990 bitmap / V9968 circular field renderer.
 * Approved 32/48-pixel units and 48/64-pixel buildings, eight allies.
 */
#include "msxgl.h"
#include "mouse.h"
#include "keyboard.h"
#include "bios_hook.h"
#include "v9990.h"
#define N 8
#define RN 12 /* keep equal to shared.h */
#define PS 16
u8 unit_count;
#define NONE 255
#define IDLE 0
#define PLANNING 1
#define MOVING 2
#define ARRIVED 3
#define BLOCKED 4
#define ROUTE_MAX 128
#define BASE_X 2
#define BASE_Y 6
#define TO_NODE 1
#define HARVEST 2
#define TO_BASE 3
#define WAIT_NODE 4
#define WAIT_BASE 5
u8 unit_kind[RN],unit_build[N],deposit_id[N];
#define WORKER(i) ((i)<unit_count && unit_hp[i] && unit_kind[i]==0)
u8 worker_task[N],node_x[N],node_y[N],worker_kind[N];
u8 cargo[N],cargo_kind[N],work_timer[N],work_tries[N];
u8 mine_phase[N],mine_step[N];
i16 unit_draw_x,unit_draw_y;
u16 wood,gold,pickups,deposits;
u16 game_seconds;
u8 second_phase;
volatile u8 hud_live,hud_ready,hud_pending;
u8 hud_draw,hud_dirty;
u8 hud_cache[2][4][8];
u16 hud_values[2][4];
u16 hud_char_writes,hud_erase_count;
volatile u16 hud_swaps;
u8 video_enabled;
typedef struct {u8 x,y,add;i16 dx,dy;u16 cx,cy;} DragEdge;
DragEdge left_edges[2];u8 left_seen,left_x,left_y;u16 left_wx,left_wy;

u8 raw_command_down,raw_command_latched;
u8 raw_down,raw_latched;u16 raw_tick; i16 raw_dx,raw_dy;
void poll_input(void);
/* Exactly 16 bytes. px/py are world pixel coordinates, x/y last reached cell.
 * nx/ny reserve the next cell while the current segment is in progress.
 */
typedef struct {
    u16 px,py;
    u8 x,y,tx,ty,nx,ny,owner,len,pos,progress,phase,state;
} Unit;
Unit units[RN];
u8 terrain[1024]; /* RAM copy of the 32x32 navigation window of the map; the map itself (terrain, art, stock, fog memory) is in VRAM */

u8 routes[N][ROUTE_MAX];
u8 requested[N], retry_wait[N], retry_left[N];
u8 selection_mask, selection_count, nav_cursor;
u16 group_orders, replans;
u8 nav_targets[128],nav_work_mode,mine_turn;
u16 economy_retries,alternate_approaches;
/* parent: 255 unseen, 254 root, 253 blocked, 0..3 incoming direction. */
u8 parent[1024];u8 nav_base_dirty;
u16 queue[1024],qhead,qtail,job_goal;
u8 job_unit;
u16 cam_x,cam_y;
u8 mouse_x,mouse_y,mode,selected,last_keys,cam_keys;
u8 hud_mode,hud_selection,hud_state,sprites_dirty;
u16 sim_ticks,loops,last_time,accumulator,fog_last;
#define FOG_GAP 20
u8 fog_pending;
u16 terrain_copies,scroll_copies,full_redraws,nav_expansions;
u16 camera_pixels,camera_phase;
u16 blit_ticks,edge_ticks;

u8 max_camera_step;
Mouse_State mouse;
u8 mouse_present,mouse_port,mouse_active,edge_keys,edge_hold;
u16 mouse_probe_tick,mouse_connections;u8 mouse_probe_port,mouse_warmup,mouse_rescan_down;
#define BMAX 12
/* type,state,x,y,worker,remaining[2],training,time[2],rallyx,rallyy. */
typedef struct {u8 type,state,x,y,worker;u16 remaining;u8 training;u16 time;u8 rallyx,rallyy;} Building;
Building buildings[BMAX];
u8 building_count,building_selected,build_kind,placement_mode,place_worker,place_x,place_y,place_valid;
u8 builder_working,research_level,hud_context[2][30],hud_action_cache[2][30];
u8 hud_markers[2][2],hud_progress[2][2],hud_act_mode[2],hud_icon_cache[2][9],hover_slot;
const u8 site_tiles[]={1,4,5,8};
const u8 hp_u[]={28,31,30,21,47,88,31}; /* the Unburied: frailer light units, heavier ram (src/factions.h) */
const u8 recruit_wood_u[]={0,8,8,8,16,24},recruit_gold_u[]={6,8,8,12,24,16};
u8 sv_prog[2],sv_have; /* saved progress per side (next mission), a valid save exists */
u8 revived; /* bit i: the player's unit i already rose once */
const u8 build_wood[]={0,16,24,24,24,32,24,40};
const u8 build_gold[]={0,0,16,8,16,24,8,24};
const u8 recruit_wood[]={0,8,8,8,16,24};
const u8 recruit_gold[]={8,8,8,12,24,16};
u8 sprite_colors[16];
/* MSX 16x16: left 8 columns top->bottom, then right 8 columns. */
const u8 cursor[] = {128,192,224,240,248,252,254,248,216,140,12,6,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0};

#include "banked_calls.h"
#include "art07.h"
#include "screens.h"
#include "mission.h"
#include "mapdef.h"
#include "art08.h"
#include "text.h"
#include "text_asset.h"
#include "icons_asset.h"
#include "rom_mapper.h"
u8 graphics_slot,bios_slot,asset_bank;
#include "asset_codec.h"
#include "music.h"
#define KAW_IN_MAIN
#include "factions.h"
/* Sample edges while the VDP is busy so short clicks survive a slow frame. */
/* One matrix scan per video frame; every key test below is a constant-mask lookup. */
u8 ui_note_id,ui_note_t;
u8 kbrow[9]={255,255,255,255,255,255,255,255,255};
extern u8 game_over;
#define KP(k) ((kbrow[KEY_ROW(k)]&(u8)(1<<KEY_IDX(k)))==0)
void poll_input(void) {
 u8 keys=0,commands=0;u16 tick;
 if(!video_enabled)return;
 tick=video_clock();if(tick==raw_tick)return;raw_tick=tick;
 {u8 r;for(r=0;r<9;++r)kbrow[r]=Keyboard_Read(r);}
 {
  u8 rescan=KP(KEY_M);
  if(rescan && !mouse_rescan_down) {
   mouse_present=mouse_active=0;mouse_probe_tick=tick-30;mouse_probe_port=0;
   raw_dx=raw_dy=0;raw_latched&=~6;last_keys&=~6;
  }
  mouse_rescan_down=rescan;
 }
 /* Web emulators can enable the peripheral only after the ROM has booted. */
 if(!mouse_present && (u16)(tick-mouse_probe_tick)>=30) {
  u8 port=mouse_probe_port?MOUSE_PORT_2:MOUSE_PORT_1;
  mouse_probe_tick=tick;mouse_probe_port^=1;
  if(Input_Detect(port)==INPUT_TYPE_MOUSE) {
   mouse_port=port;mouse_present=1;mouse_warmup=2;++mouse_connections;
   mouse.Buttons=mouse.PrevButtons=255;raw_dx=raw_dy=0;
   raw_down&=~6;raw_latched&=~6;last_keys&=~6;
  }
 }
 if(mouse_present) {
  Mouse_Read(mouse_port,&mouse);
  if(mouse_warmup) --mouse_warmup;
  else {
   raw_dx+=Mouse_GetOffsetX(&mouse);raw_dy+=Mouse_GetOffsetY(&mouse);
   if(Mouse_IsButtonPress(&mouse,MOUSE_BOUTON_LEFT))keys|=2;
   if(Mouse_IsButtonPress(&mouse,MOUSE_BOUTON_RIGHT))keys|=4;
   if(raw_dx||raw_dy||(keys&6))mouse_active=1;
  }
 }
 if(KP(KEY_SPACE))keys|=1;
 if(KP(KEY_Z))keys|=2;
 if(KP(KEY_X))keys|=4;
 if(KP(KEY_A))keys|=8;
 if(KP(KEY_ESC))keys|=16;
 if(KP(KEY_Q))keys|=32;
 if(KP(KEY_R))keys|=64;
 if(KP(KEY_C))keys|=128;
 if(KP(KEY_S))commands|=1;if(KP(KEY_H))commands|=2;
 raw_command_latched|=commands&~raw_command_down;raw_command_down=commands;
 if((keys^raw_down)&2) {
  u8 edge=(keys&2)?0:1;
  if(edge || !(raw_latched&2)) {
   DragEdge* e=left_edges+edge;
   e->x=mouse_x;e->y=mouse_y;e->dx=raw_dx;e->dy=raw_dy;e->cx=cam_x;e->cy=cam_y;e->add=KP(KEY_SHIFT);
   if(edge)left_seen|=2;else left_seen=1;
  }
 }
 raw_latched|=keys&~raw_down;raw_down=keys;
}
void bank_support(void) __naked {
 __asm
 .globl set_bank
 .globl get_bank
 .globl _g_Bank3Segment
set_bank::
 ld (_g_Bank3Segment),a /* variable first: the music ISR re-maps bank 3 from it, so an interrupt in between still restores the new bank */
 ld (#0x7800),a
 ret
get_bank::
 ld a,(_g_Bank3Segment)
 ret
 __endasm;
}


u8 drag_down,drag_moved,drag_add,drag_prior;
const u8 skin_h[]={0,1,2,3,4,5,1}; /* logical kind -> pose type for the human kingdom (the AI's generic soldier 6 is a swordsman) */
u8 lang,menu_auto,side,mission_n,mission_total;u16 end_t0;Mission mis;u16 enemy_kills; /* current language (0 PT, 1 EN, 2 ES, 3 JA); tests set menu_auto to skip the title and the menu */
u16 drag_anchor_x,drag_anchor_y,drag_l,drag_t,drag_r,drag_b;

u8 unit_hp[RN],combat_target[RN],attack_cooldown[RN],attack_flash[RN],hurt_flash[RN],stance[N];
u8 building_hp[BMAX],building_owner[BMAX],enemy_selected,command_last,combat_active;
u16 combat_hits,combat_kills,combat_buildings;
u8 auto_hx[N],auto_hy[N],auto_try[N],game_over,end_enabled;
u16 ai_wood,ai_gold,ai_launch;u8 auto_defend,ai_enabled,ai_step,ai_wave,ai_site,ai_left,ai_state[4],ai_timer[4],ai_stuck[4],ai_dir[4],ai_kind[4];

const u8 unit_max_hp[]={32,48,48,32,72,96,48};
u8 unit_facing[RN],unit_frame[RN],unit_walk_dist[RN],unit_walk_phase[RN];
u8 tile(u8 x,u8 y);
u8 building_size(u8 type) {return build_sizes[type];}

/* Visual composition is cached once per cell; camera work remains a lookup. */

/* S,E,N,W. Kept outside Unit so route/debug ABI stays 16 bytes. */

u8 poi_cx,poi_cy,poi_ex,poi_ey,obj_prog,esc_d0;u16 cap_t; /* mission points of interest (capture flag, escort goal) and objective progress */
u8 goal_x[N],goal_y[N],nav_partial[N];u8 pb_x,pb_y,eb_x,eb_y,ai_route_n,ai_rx[128],ai_ry[128],ai_wpi[4],map_custom;u8 fog_refresh,fog_build_dirty;u16 fog_epoch;u8 map_w,map_h,nav_x0,nav_y0;

u8 repair_target[N],repair_timer[N],repair_active,repair_pending,tower_cooldown[BMAX];
u16 tower_shots,repair_spent,repair_healed,fog_updates;

u16 shot_x[PS],shot_y[PS],shot_active,combat_shots;
i8 shot_dx[PS],shot_dy[PS];
u8 shot_time[PS],shot_target[PS],shot_damage[PS],shot_owner[PS];
const u8 unit_range[]={0,1,2,4,1,1,1},unit_damage[]={0,8,7,5,12,36,4},unit_cooldown[]={0,24,30,36,24,60,30};


/* 0 unknown, 1 remembered, 2 visible: visible = inside the disc of one of the sight sources (vs_*), remembered = explored. */
const u8 fog_bit_table[8]={1,2,4,8,16,32,64,128}; /* also used by the navigation asm */
u8 vs_n,vs_x[20],vs_y[20],vs_r[20];
u8 fog_at(u8 x,u8 y) {
 u8 i,dx,dy,r;
 if(x>=map_w || y>=map_h)return 0;
 for(i=0;i<vs_n;++i) {
  dx=x>vs_x[i]?x-vs_x[i]:vs_x[i]-x;r=vs_r[i];if(dx>r)continue;
  dy=y>vs_y[i]?y-vs_y[i]:vs_y[i]-y;if(dy>r)continue;
  if(dx+dy<=r+(r>>1))return 2;
 }
 return fogx_get(x,y)?1:0;
}
#include "video.h"
/* Art of a cell: live while visible, otherwise the player's memory. */
u8 fog_art(u8 x,u8 y) {return fog_at(x,y)==2?art_tile(x,y):fmem_get(x,y);}
u8 passable(u8 x,u8 y)
{
 u8 t;
 if(x>=map_w || y>=map_h) return 0;
 t=tile(x,y); return t==0 || t==3;
}
u8 combat_alive(u8 i) {return i<RN && unit_hp[i] && (i<unit_count || i>=N);}
/* Z80 scan of the unit table: is a living unit standing on, or about to step onto, (fa_x,fa_y)? */
u8 fa_x,fa_y,fa_who;
static u8 occ_scan(void) __naked {
 __asm
 push ix
 ld ix,#_units
 ld b,#0
 ld c,#0
 ld a,(_unit_count)
 ld d,a
oc_loop:
 ld a,(_fa_who)
 cp a,c
 jr z,oc_next
 ld hl,#_unit_hp
 add hl,bc
 ld a,(hl)
 or a,a
 jr z,oc_next
 ld a,c
 cp a,d
 jr c,oc_alive
 cp a,#8
 jr c,oc_next
oc_alive:
 ld a,(_fa_x)
 cp a,4(ix)
 jr nz,oc_prog
 ld a,(_fa_y)
 cp a,5(ix)
 jr z,oc_hit
oc_prog:
 ld a,13(ix)
 or a,a
 jr z,oc_next
 ld a,(_fa_x)
 cp a,8(ix)
 jr nz,oc_next
 ld a,(_fa_y)
 cp a,9(ix)
 jr z,oc_hit
oc_next:
 push bc
 ld bc,#16
 add ix,bc
 pop bc
 inc c
 ld a,c
 cp a,#12
 jr nz,oc_loop
 xor a,a
 pop ix
 ret
oc_hit:
 ld a,#1
 pop ix
 ret
 __endasm;
}
u8 free_at(u8 x,u8 y,u8 who)
{
 if(!passable(x,y)) return 0;
 fa_x=x;fa_y=y;fa_who=who;
 return !occ_scan();
}



void order_one(u8 id,u8 x,u8 y)
{
 Unit* u=&units[id];sprites_dirty=3;
 if(WORKER(id) && mine_phase[id]) {mine_phase[id]=3;fog_refresh=1;sprites_dirty=3;}
 if(job_unit==id)job_unit=NONE;
 u->tx=x;u->ty=y;goal_x[id]=x;goal_y[id]=y;nav_partial[id]=0;u->len=u->pos=0;u->state=PLANNING;
 requested[id]=1;retry_wait[id]=0;retry_left[id]=8;
}
/* Distinct nearby goals, bounded to a four-cell radius. A tile occupied by
 * another unit or reserved as a destination is never assigned twice.
 */

u8 economy_order(u8 x,u8 y) __banked;
u8 building_order(u8 x,u8 y) __banked;

/* Cancel the old plan, but finish any occupied segment before choosing
 * a new approach cell. Carried material is never destroyed by cancellation.
 */


/* Four cardinal approach cells; all moving destinations are reserved,
 * including workers already assigned by an earlier economy tick.
 */










/* Bounded FIFO breadth-first search: uniform grid, shortest cardinal route.
 * A single job is processed incrementally; four units can retain their routes.
 */




/* Numeric glyphs go to the inactive panel. No visible clear/draw cycle. */





/* No V9990 on the bus (status port reads 0xFF; a real V9990 never does): say so on the MSX2 text screen and stop. */
static void v9990_check(void) __naked {
 __asm
 in a,(#0x65)
 cp a,#0xFF
 ret nz
 call #0x006C
 ld hl,#vm_text
vm_lp:
 ld a,(hl)
 or a,a
 jp z,vm_end
 push hl
 call #0x00A2
 pop hl
 inc hl
 jp vm_lp
vm_end:
 di
vm_halt:
 jp vm_halt
vm_text:
 .ascii "KINGDOMS AT WAR"
 .db 13,10,13,10
 .ascii "NEEDS A V9990 (GFX9000)."
 .db 13,10
 .ascii "NONE FOUND ON THIS MSX."
 .db 13,10,0
 __endasm;
}
void main(void) {
 __asm
  ld a,#0
  ld (0xF3DB),a
 __endasm;
 g_Bank3Segment=3; /* crt0 leaves the variable at 0 while segment 3 is mapped; asset_read restores it */
 v9990_check();
 ms.on=sx.on=0;music_cur=255;opt_music=opt_sfx=1;opt_vol=4;fm_found=fm_ok=music_detect();sram_ok=sram_probe();sv_prog[0]=sv_prog[1]=sv_have=0;save_boot();ui_note_t=0;hover_slot=255;
 map_w=map_h=32;nav_x0=nav_y0=0;lang=0;menu_auto=0;side=0;end_t0=0;mission_n=0;enemy_kills=0;left_seen=0;drag_down=drag_moved=0;
 raw_command_down=raw_command_latched=0;
 raw_down=raw_latched=0;raw_tick=65535;raw_dx=raw_dy=0;
 mouse_probe_tick=mouse_connections=mouse_rescan_down=mouse_probe_port=0;mouse_warmup=2;
 cam_x=cam_y=sim_ticks=loops=accumulator=terrain_copies=scroll_copies=full_redraws=nav_expansions=camera_pixels=camera_phase=0;
 mine_turn=0;economy_retries=alternate_approaches=0;
 blit_ticks=edge_ticks=0;mode=last_keys=cam_keys=max_camera_step=0;
 job_unit=selected=hud_mode=hud_state=NONE;hud_selection=254;
 mouse_x=mouse_y=56;mouse.Buttons=mouse.PrevButtons=255;
 selection_mask=selection_count=nav_cursor=0;group_orders=replans=0;
 for(mode=0;mode<N;++mode)retry_wait[mode]=retry_left[mode]=0;mode=0;
 game_seconds=second_phase=hud_dirty=0;hud_live=hud_ready=hud_pending=hud_draw=video_enabled=0;hud_char_writes=hud_swaps=hud_erase_count=0;
 graphics_slot=Sys_GetPageSlot(1);bios_slot=Sys_GetPageSlot(0);
 video_boot();mission_load(0);mis.map=0;init_world();fog_init(); /* boot world = built-in 32x32 (kept only for the tests; the campaign always loads big maps) */ /* the world lives in VRAM: the V9990 is reset first */
 video_init(); ++full_redraws;
 mouse_port=MOUSE_PORT_1;mouse_present=(Input_Detect(INPUT_PORT1)==INPUT_TYPE_MOUSE);
 if(!mouse_present && Input_Detect(INPUT_PORT2)==INPUT_TYPE_MOUSE) {mouse_port=MOUSE_PORT_2;mouse_present=1;}
 video_menu_enable();music_play(SONG_TITLE);menu_run();
 {u8 first=1,res;
 for(;;) {
  music_play(SONG_TITLE);briefing(mission_n);
  if(!first || !menu_auto){game_reset(mission_n);video_game_reset();} /* tests (menu_auto) keep the boot state */
  first=0;
  screen_clear();video_hud_band();hud_erase_count=0;mouse_x=mouse_y=56;
  video_sprites();hud_init();video_enable();last_time=video_clock();fog_last=last_time-FOG_GAP;battle_t=0;minimap_init();music_play(SONG_CALM);
  res=0;
  while(!res) {
   u16 now,dt;
   /* With the retrace interrupt doing the page flip, only idle (nothing to draw or flip) waits. */
   video_hud_swap();
   if(!sprites_dirty)video_wait();
   ++loops;input();now=video_clock();dt=now-last_time;last_time=now;
   if(dt>60)dt=60;
   accumulator+=dt;
   while(accumulator>=2) {simulate();accumulator-=2;}
   /* After a victory or defeat: a short pause on the final scene, then the end screen. */
   if(game_over){if(!end_t0){end_t0=now|1;music_play(game_over==1?(mission_n+1==mission_total?SONG_ENDING:SONG_VICTORY):SONG_DEFEAT);}else if((u16)(now-end_t0)>=90){res=end_screen();end_t0=0;}} else end_t0=0;
   /* Sight is recomputed at most every FOG_GAP video ticks; the reveal lags by a fraction of a second. */
   if(fog_pending){fog_pending=fog_apply();}
   else if(fog_refresh && (u16)(now-fog_last)>=FOG_GAP){fog_last=now;fog_pending=fog_update();}
   video_stream();camera_update(dt);video_scroll_update();
   if(sprites_dirty) {video_sprites();sprites_dirty=0;}
   hud();minimap_tick();
  }
  if(res==1){++mission_n;save_progress();}
  else if(res==3){mission_n=0;end_show(SCR_TITLE);menu_run();}
 }}
}
