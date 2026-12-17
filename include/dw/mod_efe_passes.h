#ifndef DW_MOD_EFE_PASSES_H
#define DW_MOD_EFE_PASSES_H

/* MOD (fps): every render pass of a tick runs an effect's render scripts from the same state.
 *
 * Render scripts write their effect's script/data area. Most only set what they draw, but some add to it: Charm
 * Perfume's fan adds the target's screen position to its twelve corners, which its sub-effects' ticks set again
 * once a tick. The extra passes used to start from what the first pass left, so they added it a second time and
 * the fan was drawn off its target on every extra frame (a flicker at 30 and 60 fps). The first pass now keeps a
 * copy of the area as the tick left it; an extra pass starts from that copy, and the first pass's result is put
 * back after it as before.
 *
 * The copies go downwards from `top` (the place the extra passes' own copy used to start from), above the 0x5000
 * bytes over the heap pointer that an effect file being loaded uses; the extra passes' copy goes below them. A
 * slot whose copy does not fit draws its extra passes as before. Included by the BTL, STD and VS effect engines
 * (overlay code, one copy each). */

/* one struct, so that it stays in the overlay's .bss (a lone small variable goes to the main executable's .sbss) */
static struct {
	uint32_t *buf[16];
	int32_t size[16];
	uint32_t low;
} modEfePre;

/* the start of a render: on the first pass, forget the previous tick's copies */
static void modEfePreBegin(uint32_t top)
{
	int32_t i;

	if (MOD_RENDER_PASS == 0) {
		modEfePre.low = top;
		for (i = 0; i < 16; i++) {
			modEfePre.size[i] = 0;
		}
	}
}

/* first pass: copy slot i's area before its scripts run */
static void modEfePreSave(int32_t i, int32_t data, uint32_t heap)
{
	int32_t size = ((EfeFileHeader *)(data - 0x34))->tmdStart & ~3;
	uint32_t *b = (uint32_t *)((modEfePre.low - (uint32_t)size) & ~3u);
	uint32_t *s = (uint32_t *)data;
	int32_t k;

	if (MOD_FPS_MODE == 0 || (MOD_RENDER_CADENCE & 16)) {
		return; /* one pass a tick (a 20 fps build, or the ladder's 20 fps level) */
	}
	if (size <= 0 || size > 0x10000 || (uint32_t)b < heap + 0x5000) {
		return;
	}
	modEfePre.buf[i] = b;
	modEfePre.size[i] = size;
	modEfePre.low = (uint32_t)b;
	for (k = size >> 2; k > 0; k--) {
		*b++ = *s++;
	}
}

/* extra pass, after the first pass's result was copied aside: start slot i from the tick's state */
static void modEfePreLoad(int32_t i, int32_t data)
{
	uint32_t *d = (uint32_t *)data;
	uint32_t *s = modEfePre.buf[i];
	int32_t k;

	if (modEfePre.size[i] == (((EfeFileHeader *)(data - 0x34))->tmdStart & ~3)) {
		for (k = modEfePre.size[i] >> 2; k > 0; k--) {
			*d++ = *s++;
		}
	}
}

#endif
