#ifndef DW_TECH_ROW_ICONS_H
#define DW_TECH_ROW_ICONS_H

#include <dw/ids.h>

/* MOD (new technique rows): the battle command icons of Darkness, Light, Water, Weapon and Earth (elements 7..11),
 * the same in the field fight, the tournament and the versus fight. Their tiles are in BTLCOMND cells nothing used
 * (tools/battle_icon_art.py holds the same numbers) and they draw with the Techset's palettes in SYSTEM_W
 * (tools/localize/tech_rows_art.py), so both screens show the same icon. Darkness, Light and Water blink to their
 * small tile 16 texels right, as the original icons do; Weapon and Earth have one tile and blink with their second
 * palette, as on the Techset. */
#define TECH_ROW_BATTLE_ICON_UVS	{ 223, 0xdb }, { 200, 0xee }, { 83, 0xf0 }, { 115, 0xf0 }, { 232, 0xee }
#define TECH_ROW_BATTLE_CLUT		0x3f56
#define TECH_ROW_BATTLE_CLUT_ONE	0x3f96	/* Weapon and Earth */
#define TECH_ROW_BATTLE_CLUT_BLINK	0x3fd6	/* their other frame */

/* the window and palette of the icon of element `eff` (the original table has 0..6; anything else draws Fire's) */
#define TECH_ROW_SET_ICON(prim, table, eff)                                                                          \
	do {                                                                                                         \
		int32_t e_ = (uint32_t)(eff) < NUM_ELEMENTS ? (eff) : 0;                                             \
		setUVWH(prim, table[e_][0], table[e_][1], 0x10, 0xf);                                                \
		if (e_ >= NEW_ELEMENT_FIRST) {                                                                       \
			(prim)->clut = e_ >= NEW_ELEMENT_FIRST + 3 ? TECH_ROW_BATTLE_CLUT_ONE : TECH_ROW_BATTLE_CLUT; \
		}                                                                                                    \
	} while (0)

/* the chosen command's blink: one window right, or Weapon's and Earth's other palette */
#define TECH_ROW_BLINK_ICON(prim)                                       \
	do {                                                            \
		if ((prim)->clut == TECH_ROW_BATTLE_CLUT_ONE) {         \
			(prim)->clut = TECH_ROW_BATTLE_CLUT_BLINK;      \
		} else {                                                \
			(prim)->u0 += 0x10;                             \
			(prim)->u1 += 0x10;                             \
			(prim)->u2 += 0x10;                             \
			(prim)->u3 += 0x10;                             \
		}                                                       \
	} while (0)

#endif
