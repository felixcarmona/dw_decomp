#ifndef DW_TRAITS_H
#define DW_TRAITS_H

#include <dw/types.h>

/*
 * MOD (traits, docs/mods/traits.md): every Rookie has a raising trait and every Champion, Ultimate and Mega a battle
 * one (DigimonPara.trait, from the species files). The partner keeps the trait of every form of its line
 * (MOD_PARTNER_LINE): the raising one works while it is a Rookie or a Champion, the battle ones for life. Only the
 * partner has them; in VS each fighter has its own form's; an online battle has none (the referee does not know the
 * lines). Finishers and Counter are never changed by a trait.
 */
enum {
	TRAIT_NONE,
	/* raising */
	TRAIT_LIGHT_EATER,   /* a meal fills 30 % more */
	TRAIT_TIRELESS,      /* training tires an eighth less */
	TRAIT_HARDY,         /* cannot get sick or injured (the daily roll, spoiled food, a battle) */
	TRAIT_NIGHT_OWL,     /* gets sleepy two hours later */
	TRAIT_QUICK_LEARNER, /* 10 points more to learn a technique it can learn */
	TRAIT_TIDY,          /* the toilet timer is 30 % longer */
	TRAIT_CHEERFUL,      /* happiness losses are halved */
	/* battle */
	TRAIT_GUTS,          /* 30 % more damage under a quarter of its HP */
	TRAIT_FIRST_STRIKE,  /* the first technique of a battle that hits does 50 % more */
	TRAIT_SHARP_EYE,     /* critical hits at 25 %; in versus 5 % more damage */
	TRAIT_AFFLICTER,     /* +10 points on the stun, confusion and flatten chances, max 100 (not poison) */
	TRAIT_BRAWLER,       /* range 1 techniques 30 % more */
	TRAIT_MARKSMAN,      /* range 2 techniques 12 % more */
	TRAIT_SWEEPER,       /* range 3 techniques 12 % more */
	TRAIT_THICK_HIDE,    /* takes 10 % less, after the damage floor */
	TRAIT_STEADY,        /* stun and flatten last half as long */
	TRAIT_PURE,          /* cannot be poisoned or confused */
	TRAIT_FRUGAL,        /* techniques cost 30 % less MP, rounded */
	TRAIT_NIMBLE,        /* techniques aimed at it have 10 points less accuracy */
	TRAIT_COUNT
};
#define TRAIT_RAISING_MASK 0xFE /* bits TRAIT_LIGHT_EATER..TRAIT_CHEERFUL */

/* bit n: the partner has trait n now (not saved: modTraitsRefresh makes it from the line after a load, an evolution,
 * a rewind and a new egg) */
extern uint32_t MOD_TRAITS;
#define MOD_TRAIT(n) (MOD_TRAITS & (1 << (n)))
void modTraitsRefresh(void);

/*
 * The battle side, the same in the three engines (battle_main.c, std_main.c, vs_main.c). `atk` and `def` are the trait
 * masks of the two fighters: MOD_TRAITS for the partner and 0 for anybody else in a field or tournament battle, the
 * form's own trait for each VS fighter.
 */
#define TRAIT_BIT(n) (1u << (n))

/* the damage of a technique that is not a finisher nor Counter, before the floors and caps. range: Move.range;
 * lowHp: the attacker is under a quarter of its HP; first: no technique of the attacker has hit yet in this battle.
 * The rises add up (Guts + First Strike = +80 %) */
static inline int32_t modTraitDamage(uint32_t atk, int32_t dmg, int32_t range, int32_t lowHp, int32_t first)
{
	int32_t pct = 100;

	if (atk) {
		if (lowHp && (atk & TRAIT_BIT(TRAIT_GUTS))) pct += 30;
		if (first && (atk & TRAIT_BIT(TRAIT_FIRST_STRIKE))) pct += 50;
		if (range == 1 && (atk & TRAIT_BIT(TRAIT_BRAWLER))) pct += 30;
		if (range == 2 && (atk & TRAIT_BIT(TRAIT_MARKSMAN))) pct += 12;
		if (range == 3 && (atk & TRAIT_BIT(TRAIT_SWEEPER))) pct += 12;
	}
	return pct == 100 ? dmg : dmg * pct / 100;
}

/* Thick Hide: a tenth less damage taken; applied after the damage floor of the hard modes, which would undo it */
#define modTraitHide(def, dmg) (((def) & TRAIT_BIT(TRAIT_THICK_HIDE)) ? (dmg) - (dmg) / 10 : (dmg))
/* the versus mode has no critical hits: there a Sharp Eye is a twentieth more damage */
#define modTraitVsEye(atk, dmg) (((atk) & TRAIT_BIT(TRAIT_SHARP_EYE)) ? (dmg) + (dmg) / 20 : (dmg))

/* the chance (0..100) that a technique's status (Move.status: 1 poison, 2 confusion, 3 stun, 4 flatten) lands */
static inline int32_t modTraitStatusChance(uint32_t atk, uint32_t def, int32_t status, int32_t chance)
{
	if ((def & TRAIT_BIT(TRAIT_PURE)) && (status == 1 || status == 2)) return 0;
	if ((atk & TRAIT_BIT(TRAIT_AFFLICTER)) && status >= 2 && status <= 4 && chance > 0) chance = chance + 10 > 100 ? 100 : chance + 10;
	return chance;
}

/* how long a stun or a flatten lasts on a fighter with the mask `def` */
#define modTraitStatusTime(def, time) (((def) & TRAIT_BIT(TRAIT_STEADY)) ? (time) / 2 : (time))
/* the accuracy (0..100) of a technique aimed at a fighter with the mask `def` (not a finisher) */
#define modTraitAccuracy(def, acc) (((def) & TRAIT_BIT(TRAIT_NIMBLE)) ? ((acc) > 10 ? (acc) - 10 : 0) : (acc))
/* the critical hit percent of an attacker with the mask `atk` */
#define modTraitCritPercent(atk, percent) (((atk) & TRAIT_BIT(TRAIT_SHARP_EYE)) ? 25 : (percent))
/* the MP a technique costs a fighter with the mask `mask`; modBoost already takes it off for the partner */
#define modTraitCost(mask, cost) (((mask) & TRAIT_BIT(TRAIT_FRUGAL)) ? (cost) - ((cost) * 3 + 5) / 10 : (cost))

#endif
