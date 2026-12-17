#ifndef DW_SAVE_TAGS_H
#define DW_SAVE_TAGS_H

/*
 * MOD (save v4, docs/mods/save-format.md): the extension of a save file is a list of records
 *
 *     u16 tag, u16 length, length bytes        (little endian, no padding)
 *
 * ended by a record of tag 0 and length 0. A build reads the records it knows and skips the others, so new data never
 * breaks an old reader and a changed size (more species, more flags) never breaks a new one: a known record is copied
 * as far as both sides have room, and whatever it does not cover keeps the value the v1 part of the file or the
 * defaults gave it.
 *
 * The rules that keep every save readable by every later build:
 *  - A tag number is never reused or given another meaning; a record whose elements change gets a new tag.
 *  - A record may only grow at its end.
 *  - Bit 15 of the tag marks a record the file cannot be read without (the story state of the engine tier 2): a build
 *    that does not know it refuses the file ("Data Error") instead of dropping what it holds.
 *
 * tools/mcd.py mirrors this table to print a save as JSON.
 */
#define SAVE_TAG_END			0x0000
#define SAVE_TAG_SCREENS		0x0001 /* i16 current screen, i16 previous screen (authoritative; the v1 bytes are the low byte) */
#define SAVE_TAG_INVENTORY		0x0002 /* i16[n] item ids of the inventory slots, -1 = empty */
#define SAVE_TAG_PARTNER_TYPE		0x0003 /* i32 species of the partner */
#define SAVE_TAG_WREGS			0x0004 /* u16[n] the script registers w0.. */
#define SAVE_TAG_REGISTERED		0x0005 /* i16[n] species of the registered Digimon of the VS mode (no longer written: each registration holds its wide species) */
#define SAVE_TAG_POOP_MAPS		0x0006 /* i16[n] screens of the poop in the world, -1 = none (authoritative since screens beyond 255; the v1 byte is 0xFF for a screen >= 255) */
#define SAVE_TAG_SPECIES_RAISED		0x0007 /* bit array: species the tamer has raised */
#define SAVE_TAG_SPECIES_RECRUITED	0x0008 /* bit array: species the tamer has recruited */
/* OPTIONS byte 13: bit 0 original enemy bars, bit 1 brief-after-hit; missing = 0. */
#define SAVE_TAG_OPTIONS		0x0009 /* u8[n] the title menu's OPTIONS: [0] button layout (0 US, 1 Japanese) */
#define SAVE_TAG_VANILLA_SWAP		0x000A /* i16 species, i16 vanilla species: NEW DIGIMON off turned the partner from the first into the second (main_menu.c modVanillaSwap) */
#define SAVE_TAG_GROUND_PICKED		0x000B /* {i16 screen, u8 tileX, u8 tileY}[64]: the ground spots picked up today (retired; a zero-length record writes an empty legacy history) */
#define SAVE_TAG_GROUND_PICKUP_BITS	0x000C /* bit array: stable ground pickup IDs collected today; registry content/ground-items.json */
#define SAVE_TAG_CARD_COUNTS		0x000D /* nibbles for card ids 66..511, low nibble first (no longer written: SAVE_TAG_CARD_COPIES; read from older saves) */
#define SAVE_TAG_CARD_STOCK		0x000E /* u16[6] daily shop cards, 0xffff sold */
#define SAVE_TAG_TAMER_LOOK		0x000F /* MOD_TAMER_STATE: u8 look (0 = the original tamer), hair colour, face, shirt (0 = the original), shirt colour, trousers, their colour, shoes, their colour, backpack (0 = the original, 1 = none), its colour, hands (1 = small); older saves end earlier */
#define SAVE_TAG_PARTNER_LINE		0x0010 /* MOD_LINE_RECORD (83) bytes: u8 forms in use (0..5), u8 rewinds this egg used, u8 levels rewound out of (bit n; bit 7: this egg had its remodel), then 5 x 16 bytes, each the fields {species, hp, mp, off, def, speed, brain, lifetime, age, weight} packed low bit first in 10, 15, 15, 14, 14, 14, 14, 15, 8, 8 bits: the state each form of the line arrived with, newest (the current form) first (mod_qol.h, modPartnerLineRecord) */
#define SAVE_TAG_CARD_COPIES		0x0011 /* u8[CARD_EXTRA_BYTES] MOD_CARD_EXTRA (cards.h): the high three bits of the counts of cards 1..64, then cards 66.. three to 20 bits (c0 + 100 c1 + 10000 c2); supersedes SAVE_TAG_CARD_COUNTS, which is still read */
#define SAVE_TAG_REQUIRED		0x8000
#define SAVE_TAG_TECHNIQUE_LAYOUT	0x8003 /* u8: 1 = option A animation slots, 2 = and the learned bits 64..87 are the new rows' techniques, 3 = and 88..103; required to prevent silent downgrade substitution */
/* engine tier 2 */
#define SAVE_TAG_STORY_FLAGS		0x8001 /* bit array: story flag n = trigger 800 + n */
#define SAVE_TAG_STORY_VARS		0x8002 /* i32[n] story variables */

#endif
