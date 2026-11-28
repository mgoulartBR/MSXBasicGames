/* Rules of the Unburied ("the Curse"): they apply to the player's side only when `side==1`, so the human campaign keeps its balance.
 * Cheaper and frailer units, houses (tombs) hold 3, idle undead regenerate, every kill gives 3 gold (soul harvest) and each soldier
 * rises once at half health (revived mask). */
#ifndef KAW_FACTIONS_H
#define KAW_FACTIONS_H
#ifndef KAW_IN_MAIN /* main.c defines these itself */
extern u8 side,revived;
extern const u8 unit_max_hp[],recruit_wood[],recruit_gold[],build_wood[],build_gold[],hp_u[],recruit_wood_u[],recruit_gold_u[];
#endif
#define HPK(k) ((side?hp_u:unit_max_hp)[k])
#define RW(k) ((side?recruit_wood_u:recruit_wood)[k])
#define RG(k) ((side?recruit_gold_u:recruit_gold)[k])
#define BW(k) ((side && (k)==1)?12:build_wood[k])
#define BG(k) (build_gold[k])
#endif
