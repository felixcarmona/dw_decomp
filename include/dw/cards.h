#ifndef DW_CARDS_H
#define DW_CARDS_H
#include <stdint.h>
#include <dw/ids.h>
typedef struct {
	uint16_t digimonId;
	uint8_t spriteId;
	uint8_t meritValue;
} CardData;
typedef char CardTableSectorCheck[sizeof(CardData) * NUM_CARDS == 2048 ? 1 : -1];

/* One sector, owned by the album or card shop while no battle is active. */
#include <dw/memmap.h>
#define CARD_DATA ((CardData *)OVL_MENU_BASE)
/*
 * MOD (99 copies): a card's count is 0..CARD_COUNT_MAX. Originals 0..65 keep their four low bits in the v1
 * SCRIPT_STATE nibbles; MOD_CARD_EXTRA (saved whole as SAVE_TAG_CARD_COPIES) holds the rest:
 *   bytes 0..23: the three high bits of ids 1..64, id 1 at bit 0 (the album-only 0 and 65 stay at 15 at most)
 *   then 20 bits a group, low bit first: ids 66 + 3g .. 68 + 3g as c0 + 100 c1 + 10000 c2 (below 2^20)
 * Only ids below CARD_COUNTED_END hold a count: the inline save has no room for more (tools/cards.py refuses a
 * card number beyond; docs/reference/save-format.md). A later card range grows the record at its end.
 */
#define CARD_COUNT_MAX 99
#define CARD_COUNTED_END 306
#define CARD_HIGH_BYTES 24
#define CARD_EXTRA_BYTES (CARD_HIGH_BYTES + (CARD_COUNTED_END - 66) / 3 * 20 / 8)
typedef char CardCountGroupCheck[(CARD_COUNTED_END - 66) % 6 == 0 && CARD_COUNTED_END <= NUM_CARDS ? 1 : -1];
#define CARD_NONE 0xffff
extern uint8_t MOD_CARD_EXTRA[CARD_EXTRA_BYTES];
extern uint16_t MOD_CARD_STOCK[6];
extern uint8_t MOD_CARD_REAL[NUM_CARDS / 8];
void modLoadCardTable(void);
int32_t modCardIsReal(int32_t id);
int32_t modLoadCardImage(int32_t id, void *buffer);

uint8_t getCardAmount(int32_t id);
int32_t setCardAmount(int32_t id, int32_t amount);
int32_t modCardCount(int32_t id, int32_t value);
int32_t modCardMove(int32_t id, int32_t input);
int32_t modCardTop(int32_t id, int32_t top);
#endif
