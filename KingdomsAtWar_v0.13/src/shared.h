#pragma once

#include "msxgl.h"
#include "mouse.h"
#include "keyboard.h"
#include "bios_hook.h"
#include "v9990.h"
#define N 8
#define RN 12 /* render/combat actors: 8 human (0..7), 4 enemy (8..11); 10 and 11 are light 32 px soldiers with a single pose block */
#define PS 16
extern u8 unit_count;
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
extern u8 unit_kind[RN],unit_build[N],deposit_id[N];
#define WORKER(i) ((i)<unit_count && unit_hp[i] && unit_kind[i]==0)
extern u8 worker_task[N],node_x[N],node_y[N],worker_kind[N];
extern u8 cargo[N],cargo_kind[N],work_timer[N],work_tries[N];
extern u8 mine_phase[N],mine_step[N];
extern i16 unit_draw_x,unit_draw_y;
extern u16 wood,gold,pickups,deposits;
extern u16 game_seconds;
extern u8 second_phase;
extern volatile u8 hud_live,hud_ready,hud_pending;
extern u8 hud_draw,hud_dirty;
extern u8 hud_cache[2][4][8];
extern u16 hud_values[2][4];
extern u16 hud_char_writes,hud_erase_count;
extern volatile u16 hud_swaps;
extern u8 video_enabled;

typedef struct {
    u16 px,py;
    u8 x,y,tx,ty,nx,ny,owner,len,pos,progress,phase,state;
} Unit;
extern Unit units[RN];
extern u8 terrain[1024];
void tile_set(u8 x,u8 y,u8 t);void art_set(u8 x,u8 y,u8 a);u8 stock_get(u8 x,u8 y);void stock_set(u8 x,u8 y,u8 n);u8 fmem_get(u8 x,u8 y);void fmem_set(u8 x,u8 y,u8 a);void fmem_clear(void);void map_row_put(u32 base_sel,u8 y,const u8* src);

extern u8 routes[N][ROUTE_MAX];
extern u8 requested[N], retry_wait[N], retry_left[N];
extern u8 selection_mask, selection_count, nav_cursor;
extern u16 group_orders, replans;
extern u8 nav_targets[128],nav_work_mode,mine_turn;
extern u16 economy_retries,alternate_approaches;

extern u8 parent[1024];extern u8 kbrow[9];
extern u8 nav_base_dirty;
#define KP(k) ((kbrow[KEY_ROW(k)]&(u8)(1<<KEY_IDX(k)))==0)
extern u16 queue[1024],qhead,qtail,job_goal;
extern u8 job_unit;
extern u16 cam_x,cam_y;
extern u8 mouse_x,mouse_y,mode,selected,last_keys,cam_keys;
extern u8 hud_mode,hud_selection,hud_state,sprites_dirty;
extern u16 sim_ticks,loops,last_time,accumulator;
extern u16 terrain_copies,scroll_copies,full_redraws,nav_expansions;
extern u16 camera_pixels,camera_phase;
extern u16 blit_ticks,edge_ticks;

extern u8 max_camera_step;
extern Mouse_State mouse;
extern u8 mouse_present,mouse_port,mouse_active,edge_keys,edge_hold;
extern u16 mouse_probe_tick,mouse_connections;extern u8 mouse_probe_port,mouse_warmup,mouse_rescan_down;
#define BMAX 12

typedef struct {u8 type,state,x,y,worker;u16 remaining;u8 training;u16 time;u8 rallyx,rallyy;} Building;
extern Building buildings[BMAX];
extern u8 building_count,building_selected,build_kind,placement_mode,place_worker,place_x,place_y,place_valid;
extern u8 builder_working,research_level,hud_context[2][30],hud_action_cache[2][30];
extern u8 hud_markers[2][2],hud_progress[2][2],hud_act_mode[2],hud_icon_cache[2][9],hover_slot;void video_icon(u8 x,u8 y,u8 k);void video_cells(u16 x,u16 y,u16 w,u16 h,u8 c);
extern const u8 site_tiles[];
extern const u8 build_wood[];
extern const u8 build_gold[];
extern const u8 recruit_wood[];
extern const u8 recruit_gold[];
const c8* bname(u8 i);const c8* rname(u8 i);const c8* bname_f(u8 i,u8 f);const c8* rname_f(u8 i,u8 f); /* tr() of the building / unit name */
extern u8 sprite_colors[16];

extern const u8 cursor[];


extern u8 unit_hp[RN],combat_target[RN],attack_cooldown[RN],attack_flash[RN],hurt_flash[RN],stance[N];
extern u8 building_hp[BMAX],building_owner[BMAX],enemy_selected,command_last,combat_active;
extern u16 combat_hits,combat_kills,combat_buildings;
extern u8 auto_hx[N],auto_hy[N],auto_try[N],game_over,end_enabled; /* 0 playing, 1 victory, 2 defeat */
void end_check(void) __banked;
extern u16 ai_wood,ai_gold,ai_launch;extern u8 auto_defend,ai_enabled,ai_step,ai_wave,ai_site,ai_left,ai_state[4],ai_timer[4],ai_stuck[4],ai_dir[4],ai_kind[4];
void ai_init(void) __banked;void ai_second(void) __banked;void ai_move(void) __banked;

u8 building_size(u8 type);
u8 art_index(u8 x,u8 y) __banked;
u8 art_tile(u8 x,u8 y);
u8 unit_art_frame(u8 i) __banked;
u8 unit_position(u8 i) __banked;
u8 unit_prep(u8 i) __banked;extern u8 unit_prep_f;
void units_prep(void) __banked;void units_prep_reset(void) __banked;extern u16 sc_cull;extern i16 actor_x[RN],actor_y[RN];extern u8 actor_visible[RN],actor_key[RN],actor_crop[RN];
u8 tile(u8 x,u8 y);
u8 passable(u8 x,u8 y);
u8 free_at(u8 x,u8 y,u8 who);
void init_world(void) __banked;
void selection_update(void) __banked;
void select_at(u16 wx,u16 wy,u8 additive) __banked;
void order_one(u8 id,u8 x,u8 y);
u8 goal_free(u8 x,u8 y,u8 id,u8 assigned) __banked;
void order_at(u8 x,u8 y) __banked;
void work_stop(u8 id) __banked;
u8 economy_order(u8 x,u8 y) __banked;
u8 object_size(u8 x,u8 y) __banked;
void deposit_choose(u8 id) __banked;
u8 work_route(u8 id,u8 x,u8 y) __banked;
u8 work_adjacent(u8 id,u8 x,u8 y) __banked;
void resource_empty(u8 x,u8 y) __banked;
void economy(void) __banked;
void nav_retry(u8 id) __banked;
void nav_begin(u8 id) __banked;
void nav_finish(u16 cell) __banked;
void navigation(void) __banked;
void simulate(void) __banked;
void input(void) __banked;
void camera_update(u16 dt) __banked;
u8 hud_field(u8 field,u8 x,u16 y,const c8* value) __banked;
void format_amount(c8* out,u16 value) __banked;
u8 hud_render(void) __banked;
void hud_init(void) __banked;
void hud(void) __banked;
u8 has_building(u8 type) __banked;
u8 population_limit(void) __banked;
u8 population_free(void) __banked;
u8 build_unlocked(u8 kind) __banked;
void building_refresh(u8 id) __banked;
u8 placement_valid(u8 x,u8 y) __banked;
void build_assign(u8 id,u8 who) __banked;
u8 building_order(u8 x,u8 y) __banked;
void placement_choose(u8 kind) __banked;
void placement_toggle(void) __banked;
void placement_confirm(void) __banked;
u8 recruit_allowed(u8 id,u8 kind) __banked;
void train_kind(u8 kind) __banked;
void train_start(void) __banked;
void production_cancel(void) __banked;
void production(void) __banked;
void hud_context_text(const c8* text) __banked;
void hud_actions(void) __banked;
void video_sprites(void);
u8 video_camera_ready(u16 y);
void video_camera(void);
void video_stream(void);
void video_tile(u8 x,u8 y);
void video_init(void) __banked;
void video_enable(void);void video_menu_enable(void);void screen_show(u8 id);void screen_clear(void);void video_hud_band(void);
#include "mission.h"
#include "mapdef.h"
#include "asset_t.h"
extern Mission mis;extern u16 enemy_kills;extern u8 mission_n,mission_total;
void mission_load(u8 m) __banked;void game_reset(u8 m) __banked;void briefing(u8 m) __banked;void video_game_reset(void);
extern u8 lang,menu_auto,side;extern u16 end_t0;void end_show(u8 id);void end_hide(void);void video_hud_band(void);u8 end_screen(void) __banked;const c8* tr(u8 id);void menu_run(void) __banked;
u16 video_clock(void);
void video_wait(void);
void video_char(u8 x,u16 y,u8 c);
void video_text(u8 x,u16 y,const c8* s);
void video_fill(u16 x,u16 y,u16 w,u16 h,u8 c);
void video_hud_begin(void);
void video_hud_end(void);
void video_hud_flush(void);
void video_cursor(void);

extern u8 unit_facing[RN],unit_frame[RN],unit_walk_dist[RN],unit_walk_phase[RN];

/* faction of an actor: 1 = Unburied (art, palette group 1). The player's units are slots < N and follow `side`; the AI's units the other kingdom. */
#define UFAC(i) ((u8)(((i)>=N)^side))
#define POSE_TYPE(i) ((UFAC(i)?skin_map:skin_h)[unit_kind[i]])
#define POSE_KEY(i) ((u8)(pose_base[POSE_TYPE(i)]+unit_frame[i]))
extern const u8 kind_sizes[],pose_bounds[],pose_cells[],build_base[],key_slot[],pose_base[],pose_count[],skin_map[],skin_h[];

extern u8 raw_down,raw_latched;extern i16 raw_dx,raw_dy;
void poll_input(void);

void combat_init(void) __banked;
void combat_tick(void) __banked;
u8 combat_click(u16 wx,u16 wy) __banked;
u8 combat_hit_test(u16 wx,u16 wy) __banked;
void combat_stop(u8 hold) __banked;
u8 combat_context(void) __banked;
u8 combat_alive(u8 i);

extern const u8 unit_max_hp[];

extern u8 raw_command_down,raw_command_latched;

void drag_begin(void) __banked;
void drag_tick(void) __banked;
void group_context(void) __banked;

extern u8 drag_down,drag_moved,drag_add,drag_prior;
extern u16 drag_anchor_x,drag_anchor_y,drag_l,drag_t,drag_r,drag_b;

void left_prepare(void) __banked;

typedef struct {u8 x,y,add;i16 dx,dy;u16 cx,cy;} DragEdge;
extern DragEdge left_edges[2];
extern u8 left_seen,left_x,left_y;extern u16 left_wx,left_wy;

extern const u16 render_bit[RN];

u8 military_selected(void) __banked;
u8 combat_position(u8 i,u8 x,u8 y,u8 t) __banked;
void combat_impact(u8 t,u8 damage,u8 owner) __banked;
void projectile_tick(void) __banked;

extern u16 shot_x[PS],shot_y[PS],shot_active,combat_shots;
extern i8 shot_dx[PS],shot_dy[PS];
extern u8 shot_time[PS],shot_target[PS],shot_damage[PS],shot_owner[PS];
extern const u8 unit_range[],unit_damage[],unit_cooldown[];


u8 fog_at(u8 x,u8 y);
u8 fog_art(u8 x,u8 y);
u8 fog_target(u8 t) __banked;
void fog_init(void) __banked;
u8 fog_update(void) __banked;
u8 fog_apply(void) __banked;
u8 line_clear(u8 x,u8 y,u8 tx,u8 ty,u8 water,u8 ignore) __banked;
u8 military_damage(u8 kind,u8 owner) __banked;
u8 structure_max_hp(u8 id) __banked;
void structure_dirty(u8 id) __banked;
u8 structure_context(void) __banked;
void tower_tick(void) __banked;
u8 repair_order(u8 id) __banked;
void repair_tick(void) __banked;
u8 repair_context(void) __banked;

#define AI_ROUTE_MAX 128
extern u8 poi_cx,poi_cy,poi_ex,poi_ey,obj_prog,esc_d0;extern u16 cap_t;extern u8 pb_x,pb_y,eb_x,eb_y,ai_route_n,ai_rx[AI_ROUTE_MAX],ai_ry[AI_ROUTE_MAX],ai_wpi[4],map_custom;void map_load(u8 m) __banked;
extern u8 goal_x[N],goal_y[N],nav_partial[N];void map_window_load(void);extern u8 fog_refresh,vs_n,vs_x[20],vs_y[20],vs_r[20],map_w,map_h,nav_x0,nav_y0;u8 fogx_get(u8 x,u8 y);void fogx_set(u8 x,u8 y,u8 v);void map_clear_fog(void);void video_scroll_update(void);u8 fog_at(u8 x,u8 y);
extern u8 repair_target[N],repair_timer[N],repair_active,tower_cooldown[BMAX];
extern u16 tower_shots,repair_spent,repair_healed,fog_updates;


void fog_traverse(u8 i) __banked;
void video_known_tile(u8 x,u8 y);
void video_world_tile(u8 x,u8 y);
extern const u8 fog_bit_table[8];extern u16 fog_epoch;

extern u8 fog_build_dirty,repair_pending;



void asset_begin(const Asset* a);void asset_read(u8* dst,u8 count);
extern u8 tile_buffer[128],boot_poses,cache_tick,p1_ready,ord_n,sused,rc_n,rw_n,rw_lock,rw_dirty,rf_cx,rf_cy;extern u16 frame_uploads,rendered_frames;
extern u8 wv_x0,wv_y0,wv_x1,wv_y1;void hud_name(u8 col,u8 row,u16 n);void p1_cell(u8 x,u8 y);void pose_pos(u8 key,u8 sz,u16* x,u16* y);void reset_caches(void);

#include "music_ids.h"
extern u8 sram_ok;void sram_io(u8 wr,u16 off,u8* buf,u8 n);u8 sram_probe(void) __banked;extern u8 sv_prog[2],sv_have;void save_boot(void) __banked;void save_write(void) __banked;void save_progress(void) __banked;extern u8 opt_music,opt_sfx,opt_vol,mm_dirty[16],battle_t,fm_ok,fm_found,ui_note_id,ui_note_t,kbrow[9];void minimap_init(void) __banked;void minimap_tick(void) __banked;u8 mm_hit(u8 x,u8 y) __banked;void mm_click(u8 x,u8 y,u8 right) __banked;void ui_keys(void) __banked;void music_play(u8 id) __banked;void music_stop(void);void sfx_play(u8 id);
#include "factions.h"
