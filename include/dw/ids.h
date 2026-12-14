#ifndef DW_IDS_H
#define DW_IDS_H

/*
 * Id types and counts of the game content (docs/mods/ids.md, § 8.1).
 *
 * The counts are those of the original disc. Every table and loop that
 * means "one per Digimon / screen / item / ..." uses these names, so new
 * content changes one number here (and the tables) instead of literals
 * spread over the code. The typedefs are the widths of the carriers in RAM;
 * the save keeps the v1 u8 layout until step 4 of the plan (ids.md § 10).
 */

#include <dw/types.h>

typedef int16_t DigimonId; /* -1 = none; 0 = the player (HIRO) */
typedef int16_t ScreenId;  /* -1 = none */
typedef int16_t ItemId;    /* -1 = none (0xFF in the old u8 layouts) */
typedef uint16_t MoveId;
typedef uint16_t CardId;

/* id meaning "none" in the u8 layouts (inventory slots, item ids, ...) */
#define LEGACY_ID_NONE 0xFF

/* no item in an ItemId carrier (inventory slot, chest, item on the ground) */
#define ITEM_NONE (-1)

/* Digimon types */
#define NUM_ORIGINAL_DIGIMON	180	/* the disc's species: DIGIMON_DATA, models, skeletons, voices, ALLTIM */
#define NUM_DIGIMON		1024	/* MOD (scale): id capacity; DIGI.DAT ids < this (was 256, with the per-partner tables sized for it) */
#define NUM_PARTNER_DIGIMON	66	/* RAISE_DATA, cards; partners are 1..65 */
#define NUM_EVOLVING_DIGIMON	63	/* EVOLUTION_REQS (by type), raised flags; EVOLUTION_PATHS is by type - 1 */
#define NUM_EVO_CHART_DIGIMON	61	/* EVO_CHART_BOXES, by type - 1 */
#define NUM_RECRUITABLE_DIGIMON	0x70	/* recruited flags = trigger 200 + type, types 0..111 */

/*
 * MOD (master-tyrannomon): MasterTyrannomon is a partner too. Its per-partner
 * data lives at index 124 of tables sized NUM_DIGIMON (RAISE_DATA,
 * EVOLUTION_REQS, EVOLUTION_STATS_GAINS, ITEM_TAKE_DISTANCE, the VLALL voice
 * ids, the training animation ids); it reuses Tyrannomon's animations,
 * techniques and partner voice. Its "raised" flag is trigger 0x200 + 124 = 636,
 * a free trigger (scripts.md, "Free triggers"); the flags of the types between
 * NUM_EVOLVING_DIGIMON and 124 are used by scripts and stay out of range.
 */
#define DIGIMON_TYRANNOMON		8
#define DIGIMON_MASTER_TYRANNOMON	124
/*
 * MOD (cherrymon): Cherrymon is a partner too, reached from Vegiemon, with
 * its own model, animations and techniques (the Earth ones and Bit Bomb).
 * Its per-partner rows are at index 121 of the same tables; its "raised"
 * flag is trigger 0x200 + 121 = 633, also free (627-639).
 */
#define DIGIMON_VEGIEMON		25
#define DIGIMON_PIXIMON			55
#define DIGIMON_CHERRYMON		121
/*
 * MOD (partners-npc-a): King of Sukamon is a partner too, reached from
 * Sukamon, with Sukamon's animations and techniques on its own (scaled)
 * model. Its rows are at index 120 of the same tables; its raised flag is
 * trigger 0x200 + 120 = 632 (free).
 */
#define DIGIMON_SUKAMON			39
#define DIGIMON_KING_SUKAMON		120
/*
 * MOD (partners-npc-a): Icemon is a partner too, reached from Frigimon, on
 * its own model with a full animation set. Its raised flag would be
 * trigger 0x200 + 94 = 606, which script 221 uses ("X came to the city"),
 * so it has none (hasDigimonRaised returns 0 for it).
 */
#define DIGIMON_FRIGIMON		23
#define DIGIMON_GOTSUMON		68
#define DIGIMON_ICEMON			94
/*
 * MOD (partners-npc-a): Meteormon is a partner too, reached from
 * Monochromon, on its own model (the engine draws type 113 1.5 times
 * larger). No raised flag either: 0x200 + 113 = 625 is script 221's.
 */
#define DIGIMON_MERAMON			9
#define DIGIMON_MONOCHROMON		47
#define DIGIMON_METEORMON		113
/* MOD (partners-npc-a): natural evolutions for the item-only partners */
#define DIGIMON_PANJYAMON		63
#define DIGIMON_GIGADRAMON		64
#define DIGIMON_METALETEMON		65
/*
 * MOD (partners-npc-b): WaruMonzaemon (70) is a partner too, reached from
 * Numemon. Its rows are at index 70 of the same tables; its "raised" flag is
 * trigger 0x200 + 70 = 582, free (scripts.md, "Free triggers").
 */
#define DIGIMON_NUMEMON			11
#define DIGIMON_MONZAEMON		14
#define DIGIMON_WARUMONZAEMON		70
/*
 * MOD (partners-npc-b): Myotismon (66), reached from Devimon. Its trigger
 * 0x200 + 66 = 578 is used by script 221 ("X came to the city", 575-626),
 * so its raised flag is trigger 649 instead (641-649 are free).
 */
#define DIGIMON_DEVIMON			6
#define DIGIMON_MYOTISMON		66
#define TRIGGER_RAISED_MYOTISMON	649
/*
 * MOD (partners-npc-b): ShogunGekomon (119), reached from Whamon; raised
 * flag trigger 0x200 + 119 = 631, free.
 */
#define DIGIMON_WHAMON			24
#define DIGIMON_SHOGUNGEKOMON		119
/*
 * MOD (machinedramon): Machinedramon (the final boss) is a partner too,
 * reached from Megadramon or Gigadramon (an Ultimate that evolves again,
 * evolution.c) or the lab menu. Its partner model is a separate file
 * (MUGP.MMD, model.c), so the boss keeps MUGE.MMD. Its per-partner rows are
 * at index 115; its "raised" flag is trigger 0x200 + 115 = 627, free.
 */
#define DIGIMON_METALGREYMON		12
#define DIGIMON_MEGADRAMON		54
/* DIGIMON_GIGADRAMON (64): above */
#define DIGIMON_MACHINEDRAMON		115
/*
 * MOD (jijimon): Jijimon, the File City elder, is a partner too (lab menu
 * only), with a partner-only model (JIJP.MMD: Ogremon's motion set) and
 * Ogremon's technique effect origins (efe.c). Rows at index 117; "raised"
 * flag trigger 0x200 + 117 = 629, free.
 */
#define DIGIMON_OGREMON			34
#define DIGIMON_JIJIMON			117
/*
 * MOD (analogman): Analogman, the human villain, is a partner too (lab menu
 * only), with a partner-only model (ANLP.MMD: Andromon's motion set) and
 * Andromon's technique effect origins (efe.c). Rows at index 116; "raised"
 * flag trigger 0x200 + 116 = 628, free.
 */
#define DIGIMON_ANDROMON		40
#define DIGIMON_ANALOGMAN		116
#define HAS_RAISED_FLAG(type)                                                 \
	((uint32_t)(type) < NUM_EVOLVING_DIGIMON || (type) == DIGIMON_CHERRYMON || \
	 (type) == DIGIMON_MASTER_TYRANNOMON || (type) == DIGIMON_KING_SUKAMON ||  \
	 (type) == DIGIMON_WARUMONZAEMON || (type) == DIGIMON_MYOTISMON ||         \
	 (type) == DIGIMON_SHOGUNGEKOMON || (type) == DIGIMON_MACHINEDRAMON ||     \
	 (type) == DIGIMON_JIJIMON || (type) == DIGIMON_ANALOGMAN)
/* the trigger of a type's raised flag (only for HAS_RAISED_FLAG types) */
#define RAISED_TRIGGER(type) \
	((type) == DIGIMON_MYOTISMON ? TRIGGER_RAISED_MYOTISMON : (type) + TRIGGER_RAISED_BASE)

/* Screens (maps) */
/*
 * MOD (screens beyond 255): screen ids are 0..NUM_SCREENS-1, a build constant. The original 255 (0..254,
 * NUM_ORIGINAL_SCREENS: what the original executable and the v1 save's u8 bytes can name) have their resident
 * MAP_ENTRIES row and MAPHEAD section; the others are records of SCRN.DAT read from the disc (screen.h).
 */
#define NUM_ORIGINAL_SCREENS	255
#ifndef NUM_SCREENS
#define NUM_SCREENS		1024
#endif
/*
 * Value of CURRENT_SCREEN/PREVIOUS_SCREEN before the first map is loaded
 * (initializeMap) and the start section of a new game (initializeDefaultSavegame). It is
 * a real screen (TWNA01, File City) and not compared anywhere: renderMap
 * reads MAP_ENTRIES[CURRENT_SCREEN] before the first loadMap, so it must
 * stay a valid row and is not changed to -1 (ids.md, step 3).
 */
#define SCREEN_LEGACY_NONE	0xCC

/* Items */
#define NUM_ORIGINAL_ITEMS	128	/* the disc's items: the icon sheet (16x8 grid), shop stock flags 0x180 + id, Item Keeper counts */
#define NUM_ITEMS		132	/* MOD: ITEM_PARA, ITEM_FUNCTIONS, ITEM_CLUT_DATA rows (ids.md "Items") */
#define ITEM_ID_LIMIT		255	/* MOD: ids 0..254 fit the u8 carriers (menus, scripts, pstats, the v1 save), 0xFF = none */

/* Techniques */
#define NUM_MOVES		162	/* MOVE_DATA rows; row 121 is the flattened Digimon's projectile, 122.. the new rows */
#define NUM_MOVE_NAMES		162	/* MOVE_NAMES; drawMoveName checks this bound */
#define NUM_LEARNABLE_MOVES	98	/* MOVE_LEARN_CHANCES, the technique grid: 58 originals and the 40 new ones */
/* MOD (new technique rows): techniques 122..161 are the rows of Darkness, Light, Water, Weapon and Earth (elements 7..11), eight
 * each. In the grid tables they follow the 58 originals; in the learned bits they take 64..103; their effects are
 * the chunks from 330 of EFEDAT.EFE (122..149 hold effects of their own) */
#define NUM_ELEMENTS		12
#define NEW_MOVE_FIRST		122
#define NUM_NEW_MOVES		40
#define IS_NEW_MOVE(m)		((uint32_t)((m) - NEW_MOVE_FIRST) < NUM_NEW_MOVES)
#define IS_GRID_MOVE(m)		((uint32_t)(m) < 0x3a || IS_NEW_MOVE(m))
#define MOVE_GRID(m)		(IS_NEW_MOVE(m) ? (m) - NEW_MOVE_FIRST + 58 : (m))
#define MOVE_BIT(m)		(IS_NEW_MOVE(m) ? (m) - NEW_MOVE_FIRST + 64 : (m))
#define GRID_MOVE(g)		((g) < 58 ? (g) : (g) - 58 + NEW_MOVE_FIRST)
#define NEW_MOVE_EFFECT_CHUNK	330
#define modNewMoveChunk(m)	((m) - NEW_MOVE_FIRST + NEW_MOVE_EFFECT_CHUNK)
/* the first technique of an element's row (what evolving teaches is looked for from it) */
#define NEW_ELEMENT_FIRST	7

/* Cards */
#define NUM_CARDS		512	/* CARD_DATA, CARD_SPRITE_CLUT, CARD.ALL */

/* Cups (tournaments): the registered one is pstat 3 (PSTAT_TOURNAMENT_ID), 255 = none */
#define NUM_ORIGINAL_CUPS	23	/* 0..22, 22 the Beetle cup; each has its won trigger, 15 + id */
#define NUM_CUPS		43	/* MOD (cup rules): TOURNAMENT_NAMES; the cups 23..42 are the new ones */

/* Trigger ranges used as per-id bitsets (scripts.md, "Free triggers") */
/* SET/UNSET_TRIGGER and IF operands for species 112..1023; saved recruit bits. */
#define TRIGGER_SPECIES_RECRUITED_BASE 0x8000
/* MOD (card duels): trigger 0x9000 + n is bit n of the saved wide registers 0-1, the card rivals beaten (docs/mods/card-duels.md);
 * New Game Plus keeps them */
#define TRIGGER_CARD_RIVAL_BASE	0x9000
#define CARD_RIVAL_WREGS	2
#define TRIGGER_RECRUITED_BASE	200	/* + Digimon type */
#define TRIGGER_SHOP_STOCK_BASE	0x180	/* + item id */
#define TRIGGER_RAISED_BASE	0x200	/* + Digimon type */
/* MOD (technique medals): medal m is trigger 0x16C + m up to medal 19 (0x180 is the shop stock); medal 20 is trigger 641;
 * medals 21..26 are 643..648 (642 is New Game Plus, 649 Myotismon raised); medal 27 is 637 (0x200 + 125, a type with no
 * raised flag), medal 28 is 638 and medal 29 is 639: a medal past 29 needs another free block */
#define MEDAL_TRIGGER(m)	((m) < 20 ? (m) + 0x16c : (m) == 20 ? 641 : (m) < 27 ? (m) - 21 + 643 : (m) - 27 + 637)

/*
 * The current and previous screen, 16-bit since step 3 of ids.md § 10.
 * The v1 save keeps them as u8 (exact while screen ids are < 255).
 */
extern ScreenId CURRENT_SCREEN;
extern ScreenId PREVIOUS_SCREEN;

#endif
