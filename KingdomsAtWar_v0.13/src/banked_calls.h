u8 building_size(u8 type);
u8 art_index(u8 x,u8 y) __banked;
u8 art_tile(u8 x,u8 y);
u8 unit_art_frame(u8 i) __banked;
u8 unit_position(u8 i) __banked;
u8 unit_prep(u8 i) __banked;extern u8 unit_prep_f;
void units_prep(void) __banked;void units_prep_reset(void) __banked;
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

void video_enable(void);
u16 video_clock(void);
void video_wait(void);
void video_char(u8 x,u16 y,u8 c);
void video_text(u8 x,u16 y,const c8* s);
void video_fill(u16 x,u16 y,u16 w,u16 h,u8 c);
void video_hud_begin(void);
void video_hud_end(void);
void video_hud_flush(void);
void video_cursor(void);

void combat_init(void) __banked;
void combat_tick(void) __banked;
u8 combat_click(u16 wx,u16 wy) __banked;
u8 combat_hit_test(u16 wx,u16 wy) __banked;
void combat_stop(u8 hold) __banked;
u8 combat_context(void) __banked;
u8 combat_alive(u8 i);

void drag_begin(void) __banked;
void drag_tick(void) __banked;
void group_context(void) __banked;

void left_prepare(void) __banked;


u8 military_selected(void) __banked;
u8 combat_position(u8 i,u8 x,u8 y,u8 t) __banked;
void combat_impact(u8 t,u8 damage,u8 owner) __banked;
void projectile_tick(void) __banked;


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


void fog_traverse(u8 i) __banked;
void video_known_tile(u8 x,u8 y);

void menu_run(void) __banked;
u8 end_screen(void) __banked;
void mission_load(u8 m) __banked;void game_reset(u8 m) __banked;void briefing(u8 m) __banked;
void tile_set(u8 x,u8 y,u8 t);void art_set(u8 x,u8 y,u8 a);u8 stock_get(u8 x,u8 y);void stock_set(u8 x,u8 y,u8 n);u8 fmem_get(u8 x,u8 y);void fmem_set(u8 x,u8 y,u8 a);void fmem_clear(void);void map_row_put(u32 base_sel,u8 y,const u8* src);
void video_init(void) __banked;
void video_boot(void) __banked;u8 music_detect(void) __banked;u8 sram_probe(void) __banked;void music_play(u8 id) __banked;void save_boot(void) __banked;void save_progress(void) __banked;void minimap_init(void) __banked;void minimap_tick(void) __banked;
void map_window_load(void);void map_load(u8 m) __banked;u8 fogx_get(u8 x,u8 y);void fogx_set(u8 x,u8 y,u8 v);void map_clear_fog(void);void video_scroll_update(void);
