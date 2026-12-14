#ifndef DW_PARAMS_H
#define DW_PARAMS_H

#include <dw/ids.h>
#include <dw/types.h>
#include <dw/version.h>

#define CONDITION_SLEEPY	(1 << 0)
#define CONDITION_TIRED		(1 << 1)
#define CONDITION_HUNGRY	(1 << 2)
#define CONDITION_POOPY		(1 << 3)
#define CONDITION_UNHAPPY	(1 << 4)
#define CONDITION_INJURED	(1 << 5)
#define CONDITION_SICK		(1 << 6)

/* MOD (care-free partner): a partner of this species needs no care: it is never sleepy, tired, hungry, poopy, injured
 * or sick, eats no food and cannot be praised or scolded (its discipline is fixed by its species' care rules) */
#define MOD_CARE_FREE_SPECIES	289
#define MOD_CARE_FREE_NEEDS	(CONDITION_SLEEPY | CONDITION_TIRED | CONDITION_HUNGRY | CONDITION_POOPY | CONDITION_INJURED | CONDITION_SICK)

typedef struct {
#if !VERSION_IS(EU)
	char name[20];
#endif
	int16_t boneCount; /* MOD (traits): the original's int32_t, never above 255 */
	uint8_t trait; /* MOD (traits, traits.h): the species' trait, 0 none */
	uint8_t unusedPara;
	int16_t radius;
	int16_t height;
	uint8_t type;
	uint8_t level;
	uint8_t special[3];
	uint8_t dropItem;
	uint8_t dropChance;
	uint8_t moves[16];
	uint8_t boostedTech; /* MOD (boosted techniques): the species' boosted technique + 1, 0 none; padding in the original */
} DigimonPara;

typedef struct {
	uint32_t condition;
	int16_t sleepyHour;
	int16_t sleepyMinute;
	int16_t wakeupHour;
	int16_t wakeupMinute;
	int16_t hoursAwakeDefault;
	int16_t hoursAsleepDefault;
	int16_t timeAwakeToday;
	int16_t sicknessCounter;
	int16_t missedSleepHours;
	int16_t tirednessSleepTimer;
	int16_t poopLevel;
	int16_t unused1;
	int16_t unused2;
	int16_t virusBar;
	int16_t poopingTimer;
	int16_t tiredness;
	int16_t subTiredness;
	int16_t tirednessHungerTimer;
	int16_t discipline;
	int16_t happiness;
	int16_t unused3;
	int16_t unused4;
	int16_t timesBeingSick;
	int16_t sicknessTries;
	int16_t areaEffectTimer;
	int16_t sicknessTimer;
	int16_t injuryTimer;
	int16_t nextHungerHour;
	int16_t energyLevel;
	int16_t foodLevel;
	int16_t starvationTimer;
	int16_t weight;
	int16_t refusedFavFood;
	int16_t emptyStomachTimer;
	int16_t remainingLifetime;
	int16_t age;
	int16_t trainBoostFlag;
	int16_t trainBoostValue;
	int16_t trainBoostTimer;
	int16_t careMistakes;
	int16_t battles;
	int16_t evoTimer;
	int16_t unused5;
	int16_t unused6;
	int16_t unused7;
	int16_t fishCaught;
	int16_t unused8;
	int16_t unused9;
	int16_t unused10;
	int16_t upgradeHPcounter;
	int16_t upgradeMPcounter;
	int16_t upgradeOffCounter;
	int16_t buggedUpgradeBrainsCounter;
	int16_t upgradeDefenseCounter;
	int16_t upgradeSpeedCounter;
	int16_t upgradeBrainCounter;
	int16_t unused11;
	int16_t sukaBackupHP;
	int16_t sukaBackupMP;
	int16_t sukaBackupOff;
	int16_t sukaBackupDef;
	int16_t sukaBackupSpeed;
	int16_t sukaBackupBrain;
	int16_t unused12;
} PartnerPara;

extern DigimonPara DIGIMON_DATA[NUM_ORIGINAL_DIGIMON];

/*
 * MOD (species): a Digimon's parameters by type. The 180 original species
 * are the resident DIGIMON_DATA; new species (ids NUM_ORIGINAL_DIGIMON and up)
 * come from DIGI.DAT through a small cache (mod_species.c, species.h). digimonPara is a function, not inline:
 * inlined at every call site it cost 2,000 bytes of the main executable's heap.
 */
DigimonPara *getSpeciesPara(int32_t type);
DigimonPara *digimonPara(int32_t type);
#define DIGI_PARA(type) (*digimonPara(type))

#if VERSION_IS(EU)
extern char *DIGIMON_NAMES[NUM_ORIGINAL_DIGIMON];
#define DIGIMON_NAME(type) DIGIMON_NAMES[type]
#else
#define DIGIMON_NAME(type) DIGI_PARA(type).name
#endif
extern PartnerPara PARTNER_PARA;

#endif
