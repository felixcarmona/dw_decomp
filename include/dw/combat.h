#ifndef DW_COMBAT_H
#define DW_COMBAT_H

#include <libgte.h>

#include <dw/types.h>

#define FIGHTER_FLAG_POISONED		(1 << 0)
#define FIGHTER_FLAG_CONFUSED		(1 << 1)
#define FIGHTER_FLAG_STUNNED		(1 << 2)
#define FIGHTER_FLAG_FLATTENED		(1 << 3)
#define FIGHTER_FLAG_KNOCKED_BACK	(1 << 4)
#define FIGHTER_FLAG_ATTACKING		(1 << 5)
#define FIGHTER_FLAG_TRANSFORMING	(1 << 6)
#define FIGHTER_FLAG_BLOCKING		(1 << 7)
#define FIGHTER_FLAG_PROTECTED		(1 << 8)
#define FIGHTER_FLAG_9			(1 << 9)
#define FIGHTER_FLAG_10			(1 << 10)
#define FIGHTER_FLAG_ON_CHARGEUP	(1 << 11)
#define FIGHTER_FLAG_ON_COOLDOWN	(1 << 12)
#define FIGHTER_FLAG_SENILE		(1 << 13)
#define FIGHTER_FLAG_14			(1 << 14)
#define FIGHTER_FLAG_DEAD		(1 << 15)

typedef struct {
	int32_t statusFxId;
	int32_t effectSlot[4];
	int32_t activeEffectSlot;
	int16_t finisherGoal;
	int16_t finisherProgress;
	int16_t poisonTimer;
	int16_t confusionTimer;
	int16_t stunTimer;
	int16_t flatTimer;
	int16_t flatAttackTimer;
	int16_t invulnerableTimer;
	int16_t cooldown;
	int16_t senileTimer;
	int16_t unk15;
	int16_t hpDamageBuffer;
	int16_t mpDamageBuffer;
	int16_t speedBuffer;
	uint16_t flags;
	int8_t moveRange;
	uint8_t targetId;
	uint8_t queuedAnim;
	uint8_t buffsRemaining;
	uint8_t buffPrioTimer;
	uint8_t hasCollidedWhileDistanceCmd;
	int8_t table1[150];
	int8_t table2[150];
} FighterData;

typedef struct {
	int32_t unk1;
	DVECTOR pos;
	uint16_t unk2;
	int16_t unk3;
	int16_t unk4;
	uint8_t unk5;
	uint8_t unk6;
	int16_t unk7;
	int16_t unk8;
	uint8_t unk9;
	uint8_t unk10;
	uint8_t unk11;
	uint8_t unk12;
	uint8_t unk13;
	uint8_t unk14;
	uint8_t unk15;
	uint8_t unk16;
	uint8_t unk17;
	uint8_t unk18;
	uint8_t unk19;
	uint8_t unk20;
	uint8_t unk21;
	uint8_t unk22;
	uint8_t unk23;
	uint8_t unk24;
	uint8_t unk25;
	uint8_t unk26;
	uint8_t unk27;
	uint8_t unk28;
} PlayerDataSub;

typedef struct {
	PlayerDataSub unk1[4];
	uint16_t hitCount;
	uint16_t blockedCount;
	uint16_t statusedCount;
	uint16_t unk2;
	int16_t startingHP;
	int16_t commandDelay[2];
	uint8_t currentCommand[2];
	uint8_t bufferedCommand[2];
	int8_t hoveredCommand[2];
	uint8_t availableCommands[2][9];
	uint8_t numCommands[2];
	uint8_t finisherChargeup[2];
	int8_t remainingChargeupTime[2];
	uint8_t entityIds[4];
	uint8_t unk4;
	uint8_t unk5[2];
	uint8_t unk7;
	uint8_t changeTarget;
	uint8_t usedMoves[12];
	uint8_t unk8;
	uint8_t unk9;
	uint8_t unk10;
} PlayerData;

typedef struct {
	FighterData fighter[4];
	PlayerData player;
} CombatData;

/* MOD (healing techniques): with this bit in the icon of addEntityText the number rises instead of bouncing */
#define ENTITY_TEXT_RISE 0x80

/* MOD (critical hits): with this bit in the icon of addEntityText the number is drawn on a red and yellow burst. A
 * technique hit (not a finisher, not a block's chip) is critical one time in MOD_CRIT_PERCENT and deals 1.5 times as
 * much, for the partner and the enemies alike. Called after the damage is known; returns the icon bit to show. */
#define ENTITY_TEXT_CRIT 0x40
#define MOD_CRIT_PERCENT 10

/* MOD (type advantage): with one of these bits in the icon of addEntityText a technique's damage number has an arrow
 * beside it, green and up for a hit the type advantage favours, red and down for one it resists, two arrows with
 * ENTITY_TEXT_BIG too (dw/type_advantage.h, entity_text.c). The icon's own index keeps the low three bits. */
#define ENTITY_TEXT_ADV 0x20
#define ENTITY_TEXT_DIS 0x10
#define ENTITY_TEXT_BIG 0x08
#define ENTITY_TEXT_ICON(icon) ((icon) & 0x07)
extern int32_t randomLimit(int32_t limit);
/* percent: MOD_CRIT_PERCENT, or what the attacker's traits make of it (modTraitCritPercent) */
static inline uint8_t modRollCrit(int32_t move, int32_t *dmg, int32_t percent)
{
	if (move >= 0x3a && move < 0x71) {
		return 0;
	}
	if (randomLimit(100) >= percent) {
		return 0;
	}
	*dmg = *dmg * 3 / 2;
	if (*dmg > 30000) { /* DAMAGE_CAP (dw/caps.h) */
		*dmg = 30000;
	}
	return ENTITY_TEXT_CRIT;
}

extern CombatData COMBAT_DATA;
extern CombatData *COMBAT_DATA_PTR;

#endif
