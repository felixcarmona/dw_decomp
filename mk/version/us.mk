EXE_NAME := SLUS_010.32

PSYQ_INCLUDE := external/psyq_headers/mw_lib41/include

MAIN_BSS := \
	$(GEN_DIR)/libapi.bss.s \
	$(GEN_DIR)/libetc.bss.s \
	$(GEN_DIR)/libgpu.bss.s \
	$(GEN_DIR)/libgs.bss.s \
	$(GEN_DIR)/libgte.bss.s \
	$(GEN_DIR)/libcd.bss.s \
	$(GEN_DIR)/libspu.bss.s \
	$(GEN_DIR)/libsnd.bss.s \
	$(GEN_DIR)/libds.bss.s \
	$(GEN_DIR)/libmcrd.bss.s

MAIN_GEN_SRC := $(MAIN_BSS)

MAIN_C_SRC := \
	src/main/_psstart.c \
	src/main/aabb.c \
	src/main/anim.c \
	src/main/battle_tick.c \
	src/main/battle_ui.c \
	src/main/btl.c \
	src/main/bubble.c \
	src/main/buff_model.c \
	src/main/butterfly.c \
	src/main/clock.c \
	src/main/door_mapdata.c \
	src/main/drop_shadow.c \
	src/main/efe.c \
	src/main/efe_table.c \
	src/main/entity_text.c \
	src/main/evl.c \
	src/main/evolution.c \
	src/main/fade.c \
	src/main/file.c \
	src/main/file_queue.c \
	src/main/file_table_us.c \
	src/main/fish.c \
	src/main/font.c \
	src/main/game_menu.c \
	src/main/graphics.c \
	src/main/inventory.c \
	src/main/item.c \
	src/main/kar.c \
	src/main/line.c \
	src/main/main.c \
	src/main/main_menu.c \
	src/main/map.c \
	src/main/map_collision.c \
	src/main/map_object.c \
	src/main/math.c \
	src/main/model.c \
	src/main/new_game.c \
	src/main/overworld.c \
	src/main/particle.c \
	src/main/partner.c \
	src/main/partner_impl.c \
	src/main/rng.c \
	src/main/script_common.c \
	src/main/script_interp.c \
	src/main/script_textbox.c \
	src/main/script_value.c \
	src/main/sjis.c \
	src/main/sound.c \
	src/main/sound_async.c \
	src/main/tamer.c \
	src/main/toilet_data.c \
	src/main/tournament.c \
	src/main/ui.c \
	src/main/utils.c \
	src/main/utils2.c \
	src/main/mod_lab.c \
	src/main/mod_species.c \
	src/main/mod_screen.c \
	src/main/mod_options.c \
	src/main/chinese.c \
	src/main/mod_feed.c \
	src/main/mod_qol.c \
	src/main/tfs_stream.c \
	src/main/npc_anim_trim.c \
	src/main/npc_anim_keep.c \
	src/main/vecmath.c \
	src/main/world_object.c

# PsyQ library data is one section per file, so a data file is kept whenever
# anything in it is referenced.
# MOD (docs/mods/memory.md "Code out of the executable"): the library code is one
# section per function (glabel), so --gc-sections drops the functions nothing
# calls and a linker script can place a function by name (the MOV overlay takes
# the movie-only ones). libapi, libgte and libmcrd stay one section per file:
# they hold code that is copied by address range (_begin_getb_patch ..
# _end_getb_patch, _dsr_start, _clr_vector .. _c_vend) or falls through into the
# next function (oldbug, newnonbug), which must stay whole and in order.
PSYQ_PLAIN_CODE := libapi libgte libmcrd
$(BUILD_DIR)/asm/main/data/psyq/%.s.o $(PSYQ_PLAIN_CODE:%=$(BUILD_DIR)/asm/main/psyq/%.s.o): \
	ASFLAGS += -Wa,--defsym,PLAIN_SECTIONS=1

# MOD (VSync timeout): libetc's v_wait gives up waiting for the next vertical blank after
# (timeout << 15) turns of its loop. A console or emulator running the CPU faster than the
# original (an overclock) turns the loop faster and gives up before the blank comes, so every
# VSync(0) returns early and menu loops run about twice per frame. The library is assembled
# from a copy whose v_wait shifts by 18 (eight times as many turns); nothing else changes and
# the code keeps its size. The check fails the build if the line is not there exactly once.
$(BUILD_DIR)/asm/main/psyq/libetc.s.o: $(BUILD_DIR)/asm/main/psyq/libetc.vwait.s
	$(assemble)

$(BUILD_DIR)/asm/main/psyq/libetc.vwait.s: $(ASM_DIR)/main/psyq/libetc.s
	@mkdir -p $(dir $@)
	sed '/^glabel v_wait$$/,/^endlabel v_wait$$/s/C02B0500 \*\/  sll\( *\)\$$a1, \$$a1, 15$$/802C0500 *\/  sll\1$$a1, $$a1, 18/' $< > $@
	test "$$(diff $< $@ | grep -c '^>')" = 1

# MOD (heap): libgte without rcossin_tbl (16 KB). RotMatrix, RotMatrixYXZ and RotMatrixZYX read a
# packed sin/cos word from that 4096-entry table; tools/gte_quarter.py turns each of the 18 reads into
# a call to rcsQuarter, which builds the same word from rsin_tbl (the quarter wave rsin/rcos already
# use), and drops the table from the data. Bit-exact for every angle; the build fails unless exactly
# 18 reads and one table are replaced.
$(BUILD_DIR)/asm/main/psyq/libgte.s.o: $(BUILD_DIR)/asm/main/psyq/libgte.quarter.s
	$(assemble)

$(BUILD_DIR)/asm/main/psyq/libgte.quarter.s: $(ASM_DIR)/main/psyq/libgte.s tools/gte_quarter.py
	@mkdir -p $(dir $@)
	$(PYTHON) tools/gte_quarter.py text $< $@

$(BUILD_DIR)/asm/main/data/psyq/libgte.data.s.o: $(BUILD_DIR)/asm/main/data/psyq/libgte.quarter.data.s
	$(assemble)

$(BUILD_DIR)/asm/main/data/psyq/libgte.quarter.data.s: $(ASM_DIR)/main/data/psyq/libgte.data.s tools/gte_quarter.py
	@mkdir -p $(dir $@)
	$(PYTHON) tools/gte_quarter.py data $< $@

MAIN_ASM_EXCLUDE := shop vs

$(eval $(call unit,MAIN,main))

# MOD (menu overlay, docs/mods/memory.md "The menu overlay"): most of main_menu.c's code is linked into .MENU
# (config/us/overlay.ld), read where a card menu opens; the file stays a MAIN source
OVERLAY += MENU ZH

# MOD (card duels, docs/mods/card-duels.md): the duel's rules and screen, an overlay read by script routine 20.
# No small data: an overlay's is out of the executable's GP window
DUEL_C_SRC := \
	src/duel/duel.c \
	src/duel/duel_rules.c
$(eval $(call unit,DUEL,duel))
OVERLAY += DUEL
$(BUILD_DIR)/src/duel/duel.c.o $(BUILD_DIR)/src/duel/duel_rules.c.o: GCC_FLAGS += -G0

SHOP_C_SRC := \
	src/shop/script_menu.c

$(eval $(call unit,SHOP,shop))
# MOD (shop overlay): its code is linked into .SHOP (config/us/overlay.ld), read where the original read SHOP_REL.BIN
OVERLAY += SHOP

BTL_C_SRC := \
	src/btl/battle_effect.c \
	src/btl/battle_hud.c \
	src/btl/battle_main.c \
	src/btl/battle_setup.c \
	src/btl/btl_bss_us.c \
	src/btl/command_menu.c \
	src/btl/command_shout.c

$(eval $(call overlay,BTL,btl))

DGET_C_SRC := \
	src/dget/dget.c \
	src/dget/online_dress.c

$(eval $(call overlay,DGET,dget))

DOO2_C_SRC := \
	src/doo2/doo2.c \
	src/doo2/doo2_bss_us.c

$(eval $(call overlay,DOO2,doo2))

DOOA_C_SRC := \
	src/dooa/dooa.c \
	src/dooa/dooa_bss_us.c

$(eval $(call overlay,DOOA,dooa))

EAB_C_SRC := \
	src/eab/eab.c \
	src/eab/eab_bss_us.c

$(eval $(call overlay,EAB,eab))

ENDI_C_SRC := \
	src/endi/endi.c \
	src/endi/endi_bss_us.c

$(eval $(call overlay,ENDI,endi))

EVL_C_SRC := \
	src/evl/evl.c \
	src/evl/evl_bss_us.c

$(eval $(call overlay,EVL,evl))

FISH_C_SRC := \
	src/fish/fish.c \
	src/fish/fish_model.c \
	src/fish/fish_bss_us.c

$(eval $(call overlay,FISH,fish))

KAR_C_SRC := \
	src/kar/kar.c \
	src/kar/kar_bss_us.c

$(eval $(call overlay,KAR,kar))

MOV_C_SRC := \
	src/mov/mov.c \
	src/mov/mov_bss_us.c

$(eval $(call overlay,MOV,mov))

MURD_C_SRC := \
	src/murd/murd.c \
	src/murd/murd_bss_us.c

$(eval $(call overlay,MURD,murd))

STD_C_SRC := \
	src/std/std_setup.c \
	src/std/std_main.c \
	src/std/std_hud.c \
	src/std/std_bss_us.c \
	src/std/std_effect.c

$(eval $(call overlay,STD,std))

TRN2_C_SRC := \
	src/trn2/trn2_hp_map99.c \
	src/trn2/trn2_def_map99.c \
	src/trn2/trn2_hp_map107.c \
	src/trn2/trn2_mp.c \
	src/trn2/trn2_off.c \
	src/trn2/trn2_def_map108.c \
	src/trn2/trn2_reward.c \
	src/trn2/trn2_hud.c \
	src/trn2/trn2_slots.c \
	src/trn2/trn2_bss_us.c

$(eval $(call overlay,TRN2,trn2))

TRN_C_SRC := \
	src/trn/trn_reward.c \
	src/trn/trn_hp.c \
	src/trn/trn_mp.c \
	src/trn/trn_off.c \
	src/trn/trn_def.c \
	src/trn/trn_speed.c \
	src/trn/trn_brain.c \
	src/trn/trn_hud.c \
	src/trn/trn_slots.c \
	src/trn/trn_bss_us.c

$(eval $(call overlay,TRN,trn))

VS_C_SRC := \
	src/vs/vs_bss_us.c \
	src/vs/vs_camera.c \
	src/vs/vs_combat.c \
	src/vs/vs_effect.c \
	src/vs/vs_hud.c \
	src/vs/vs_intro.c \
	src/vs/vs_main.c \
	src/vs/vs_scene.c \
	src/vs/vs_select.c

$(eval $(call overlay,VS,vs))

# Extra-RAM globals are outside the resident GP window.
$(BUILD_DIR)/src/main/chinese.c.o: GCC_FLAGS += -G0
# MOD (online battles): run from a copy above 2 MB, so no data of its own (no jump tables)
$(BUILD_DIR)/src/dget/online_dress.c.o: GCC_FLAGS += -fno-jump-tables
