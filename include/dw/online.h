#ifndef DW_ONLINE_H
#define DW_ONLINE_H
/*
 * MOD (online battles): the mailbox between the game and Horizon Play (the same layout as the player's
 * tools/player/online_queue.h, where the rings are described). It lives in the extra RAM of an 8 MB machine, at a fixed
 * address the player reads directly, so it costs no heap: nothing writes it unless the RAM probe found 8 MB
 * (MOD_COLD_CACHE_TYPE >= 0; with 2 MB the address mirrors low RAM). The host writes the header (magic, version, zero
 * heads and tails), since only it knows the machine has 8 MB; the game writes nothing outside a fight and checks the
 * magic first. The battle overlay (battle_main.c) reads and writes the rings. Frames are the server's
 * (server/online/proto).
 */
#include <dw/types.h>

#define ONLINE_MAILBOX_ADDR 0x80700000
#define OQ_MAGIC 0x4E4F5A48u /* "HZON" */
#define OQ_VERSION 1u
#define OQ_RING 1024u
#define OQ_MAX_FRAME 255u
#define OQ_GAME_ONLINE 1u /* the game: an online fight is running */
#define OQ_HOST_LINK 2u	  /* the host: the server connection is up */

typedef struct {
	uint32_t magic, version, flags;
	uint32_t out_head, out_tail; /* game -> host */
	uint32_t in_head, in_tail;   /* host -> game */
	uint8_t out[OQ_RING];
	uint8_t in[OQ_RING];
} OnlineMailbox;

#define ONLINE_MAILBOX ((volatile OnlineMailbox *)ONLINE_MAILBOX_ADDR)

/* the server protocol's frame types the game uses */
#define OL_ORDER 6
#define OL_HASH 7
#define OL_MATCH_START 70
#define OL_TICK 71
#define OL_RESULT 73
#endif
