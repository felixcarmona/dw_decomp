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

/*
 * The lobby block (tools/player/online_queue.h, the same layout): the in-game room menu of the Arena lobby's online NPC
 * (dget.c, routine 0x12 with pstat 240 >= 0x80) asks the host for a room through it and reads the room's state from it,
 * so nothing but a fight ever passes through the rings. The host writes its part (magic first) every frame; the game
 * writes a command (create, join with a code, start, leave) with a new cmd_seq, the host carries it out once and sets
 * cmd_done to it. The g_ fields are the game's own scratch while the menu is open (the overlay keeps no variables).
 */
#define OQ_LOBBY_ADDR (ONLINE_MAILBOX_ADDR + 0xC00)
#define OQ_LOBBY_MAGIC 0x424C5A48u /* "HZLB" */
enum { OQ_CMD_NONE, OQ_CMD_CREATE, OQ_CMD_JOIN, OQ_CMD_START, OQ_CMD_LEAVE };
enum { OQ_PH_NONE, OQ_PH_ROOM, OQ_PH_STARTING, OQ_PH_MATCH, OQ_PH_ENDED };
typedef struct {
	uint32_t magic;
	uint8_t linked, phase, members, owner; /* phase OQ_PH_*, owner: this player made the room */
	uint8_t me, winner, reason, results;   /* me: this player's fighter; winner 0/1 (255 a draw); results: TResults */
	uint8_t error, errors, cmd_done, map;  /* the last TError's code, TErrors so far; the last command carried out;
						  map: the room's map, its screen + 1 (0 none) */
	char code[8];			       /* the room's code ("" none) */
	uint8_t cmd_seq, cmd;		       /* the game's */
	uint16_t partner;		       /* the game's: its partner's species, with each command */
	char cmd_code[8];		       /* JOIN: the code; CREATE: 'M' and the map's screen (u16) */
	uint8_t g_cursor, g_errors, pad2[2];
	uint16_t g_timer, g_from;
	uint8_t g_code[8];
	uint16_t view; /* the game's: the map menu's cursor, its screen + 1 (0: the menu is shut); the host shows its preview */
	uint8_t fighter_set, pad3[3]; /* the game's: 1 when fighter holds its partner */
	uint8_t fighter[40];	      /* the game's, with each command: its partner as a fight's fighter record (TFighter) */
} OnlineLobby;
#define ONLINE_LOBBY ((volatile OnlineLobby *)OQ_LOBBY_ADDR)

/*
 * Each player's own partner in an online fight (online_dress.c): the code that dresses the loaded fight in the match's
 * fighters is linked in DGET (the lobby), which copies it here, above 2 MB, on every lobby call with a host: word 0
 * OL_DRESS_MAGIC (written last), word 1 its entry, the code from word 4. The battle overlay calls it through OL_DRESS
 * (the referee's module links it directly). What it dressed, for the undo after the fight: the partner's and the wild
 * Digimon's own species and the wild one's entity slot.
 */
#define OL_DRESS_ADDR 0x80760000
#define OL_DRESS_MAGIC 0x52445A48u /* "HZDR" */
#define OL_DRESS_HOME (*(volatile int32_t *)0x80708110)
#define OL_DRESS_WILD (*(volatile int32_t *)0x80708114)
#define OL_DRESS_SLOT (*(volatile int32_t *)0x80708118)
int32_t olDress(const uint8_t *f, int32_t op);
#ifdef __wasm__
#define OL_DRESS(f, op) olDress((f), (op))
#else
#define OL_DRESS(f, op)                                                                                                \
	(((volatile uint32_t *)OL_DRESS_ADDR)[0] == OL_DRESS_MAGIC                                                     \
		 ? ((int32_t(*)(const uint8_t *, int32_t))((volatile uint32_t *)OL_DRESS_ADDR)[1])((f), (op))          \
		 : 0)
#endif

/* the server protocol's frame types the game uses */
#define OL_ORDER 6
#define OL_HASH 7
#define OL_MATCH_START 70
#define OL_TICK 71
#define OL_RESULT 73
#endif
