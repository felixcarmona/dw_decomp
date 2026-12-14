#ifndef DW_DUEL_GAME_H
#define DW_DUEL_GAME_H

/*
 * MOD (card duels, docs/mods/card-duels.md): the duel's screen (src/duel/duel.c, the DUEL overlay), started by
 * callDigimonRoutine's routine 21. The script sets DUEL_RIVAL_PSTAT (a deck of CARD/DUELTAB.BIN, 0 for any) before
 * and reads DUEL_RESULT_PSTAT after: 0 not played, 1 won, 2 lost, 3 a draw.
 */
#define DUEL_RIVAL_PSTAT 0x8a
#define DUEL_RESULT_PSTAT 0x8b
#define DUEL_PRIZE_DECK 16     /* the first deck whose wins pay a card: 1-15 are the dispenser's own practice games */
#define DUEL_RIVAL_EDITOR 0xff /* instead of a deck: the editor of the player's own deck (the result stays 0) */

/* A deck of CARD/DUELTAB.BIN: the computer's skill, its habits (DUEL_Q_* in dw/duel.h) and the 30 cards. */
#define DUEL_DECK_BYTES 62

void DUEL_start(void);

#endif
