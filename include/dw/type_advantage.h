#ifndef DW_TYPE_ADVANTAGE_H
#define DW_TYPE_ADVANTAGE_H

/* for the three fights' overlays (btl, std, vs), after their TYPE_FACTORS declaration */

/* MOD (type advantage): the icon bit of a technique's damage number, by the sum of TYPE_FACTORS of the technique's
 * element against the defender's three specialties, as the damage itself takes it (an empty specialty counts
 * NEUTRAL_MULT; neutral is 30): ENTITY_TEXT_ADV at 40 or more, ENTITY_TEXT_DIS at 24 or less, else 0; ENTITY_TEXT_BIG
 * too at 50 or more and under 15. Only reads; no
 * roll, so a fight's random sequence stays the same. */
static __attribute__((noinline)) int32_t modTypeIcon(int32_t attackerType, int32_t defenderType, int32_t tech)
{
	int32_t element;
	int32_t sum;
	int32_t k;
	int32_t with;

	element = modSpeciesMove(attackerType, tech)->special;
	sum = 0;
	for (k = 0; k < 3; k++) {
		with = DIGI_PARA(defenderType).special[k];
		sum += with != 0xff ? TYPE_FACTORS[element][with] : BM(NEUTRAL_MULT);
	}
	if (sum >= 40) {
		return sum >= 50 ? ENTITY_TEXT_ADV | ENTITY_TEXT_BIG : ENTITY_TEXT_ADV;
	}
	if (sum <= 24) {
		return sum < 15 ? ENTITY_TEXT_DIS | ENTITY_TEXT_BIG : ENTITY_TEXT_DIS;
	}
	return 0;
}

#endif
