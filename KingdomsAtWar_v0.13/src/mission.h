/* Mission parameters in RAM (a copy of one 16 byte record of tools/campaign.py's table). */
#ifndef KAW_MISSION_H
#define KAW_MISSION_H
typedef struct {u8 wood,gold;u16 first_wave;u8 wave_gap,extras,ai_on,obj;u16 obj_param;u8 limit,text,map,min_min,pad[2];} Mission;
#define TSC 3 /* building and training times are TSC x the original ones (v0.32: the economy was too fast) */
#define OBJ_DESTROY 0
#define OBJ_SURVIVE 1
#define OBJ_KILLS 2
#define OBJ_GOLD 3
#define OBJ_BUILD 4
#define OBJ_CAPTURE 5  /* hold the flag cell (poi_cx,poi_cy) for obj_param seconds without enemies around */
#define OBJ_ESCORT 6   /* unit 1 (the messenger) must reach the flag cell (poi_ex,poi_ey) alive */
#endif
