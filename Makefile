-include local.mk

VERSION ?= us
TOOLCHAIN ?= mwcc
PLATFORM ?= psx

VERSIONS := jp jp_trial jp_bombom us jp_rev1 eu
CONFIG := $(PLATFORM)/$(TOOLCHAIN)
CONFIGS := psx/mwcc psx/gcc
MATCHING_CONFIG := psx/mwcc

ifeq ($(filter $(VERSION),$(VERSIONS)),)
$(error unsupported VERSION $(VERSION); supported: $(VERSIONS))
endif

ifeq ($(filter $(CONFIG),$(CONFIGS)),)
$(error unsupported PLATFORM/TOOLCHAIN $(CONFIG); supported: $(CONFIGS))
endif

BUILD_DIR := build/$(VERSION)/$(CONFIG)
DISK_DIR := disks/$(VERSION)
CONFIG_DIR := config/$(VERSION)
ASM_DIR := asm/$(VERSION)
GEN_DIR := build/$(VERSION)/$(PLATFORM)/generated

VERSION_MACRO := VERSION_$(shell echo $(VERSION) | tr 'a-z-' 'A-Z_')

# MOD (scale): bytes of the partner model buffer (include/dw/memmap.h, docs/mods/memory.md
# "Partner model buffer"). The original's is 0x18800, the default: tools/build-full.sh passes the
# disc's largest model (0x18800 for every disc since the imports were fitted), and since the
# chart's criteria card (patch 0176) 0x20000 leaves less than MIN_HEAP. The value goes through
# a generated header so a change rebuilds what depends on it.
PARTNER_MMD_MAX ?= 0x18800
$(shell mkdir -p $(GEN_DIR); printf '#define PARTNER_MMD_MAX %s\n' '$(PARTNER_MMD_MAX)' > $(GEN_DIR)/partner_mmd_max.h.tmp; \
	cmp -s $(GEN_DIR)/partner_mmd_max.h.tmp $(GEN_DIR)/partner_mmd_max.h && rm $(GEN_DIR)/partner_mmd_max.h.tmp \
	|| mv $(GEN_DIR)/partner_mmd_max.h.tmp $(GEN_DIR)/partner_mmd_max.h)

# MOD (fps): the frame rate the build presents, 20, 30 or 60 fps (docs/mods/60fps.md); the
# game logic runs at 20 Hz in all three. Chosen here, at build time only (no menu option).
# The default below is the one line to change (docs/open-items.md: 60 or 30, pending).
FPS ?= 60
ifeq ($(filter $(FPS),20 30 60),)
$(error FPS=$(FPS): the frame rate must be 20, 30 or 60)
endif
$(shell mkdir -p $(GEN_DIR); printf '#define FPS %s\n' '$(FPS)' > $(GEN_DIR)/fps.h.tmp; \
	cmp -s $(GEN_DIR)/fps.h.tmp $(GEN_DIR)/fps.h && rm $(GEN_DIR)/fps.h.tmp \
	|| mv $(GEN_DIR)/fps.h.tmp $(GEN_DIR)/fps.h)

# MOD (font): the fonts the US executable draws its text with (docs/mods/font.md "Fonts"):
#   original  the US font on its 4-pixel grid: the original code and glyphs, byte for byte;
#   b         our font redrawn in the game's style, placed to the pixel (src/main/font_b.h, tools/font/b.txt), and the
#             original one too: the title menu's OPTIONS (NEW FONT) chooses between them at run time (patch 0173).
# (FONT=a, the US letters placed to the pixel, was a test font: left out by patch 0173.)
FONT ?= b
ifeq ($(filter $(FONT),original b),)
$(error FONT=$(FONT): the font must be original or b)
endif
$(shell mkdir -p $(GEN_DIR); printf '#define FONT_%s 1\n' '$(shell echo $(FONT) | tr 'a-z-' 'A-Z_')' > $(GEN_DIR)/font_sel.h.tmp; \
	cmp -s $(GEN_DIR)/font_sel.h.tmp $(GEN_DIR)/font_sel.h && rm $(GEN_DIR)/font_sel.h.tmp \
	|| mv $(GEN_DIR)/font_sel.h.tmp $(GEN_DIR)/font_sel.h)

# MOD (language): the language the executable's own strings are in at boot (docs/mods/language.md): en or es. A
# two-language disc carries the other one as a patch (LANGEN.BIN / LANGES.BIN) and OPTIONS (LANGUAGE) switches.
LANG_BASE ?= en
ifeq ($(filter $(LANG_BASE),en es pt-br fr de it ja ca id),)
$(error LANG_BASE=$(LANG_BASE): en, es, pt-br, fr, de, it, ja, ca or id)
endif
# LANG_BUILD: the language of this build's strings and language tables (tools/build-full.sh builds the tree twice, once
# per language; the two builds differ only in data, tools/langpatch.py checks it). Default: LANG_BASE.
LANG_BUILD ?= $(LANG_BASE)
$(shell mkdir -p $(GEN_DIR); printf '#define MOD_LANG_BUILD MOD_LANG_%s\n' '$(shell echo $(LANG_BUILD) | tr 'a-z-' 'A-Z_')' > $(GEN_DIR)/lang_build.h.tmp; \
	cmp -s $(GEN_DIR)/lang_build.h.tmp $(GEN_DIR)/lang_build.h && rm $(GEN_DIR)/lang_build.h.tmp \
	|| mv $(GEN_DIR)/lang_build.h.tmp $(GEN_DIR)/lang_build.h)
$(shell mkdir -p $(GEN_DIR); printf '#define MOD_LANG_BASE MOD_LANG_%s\n' '$(shell echo $(LANG_BASE) | tr 'a-z-' 'A-Z_')' > $(GEN_DIR)/lang_base.h.tmp; \
	cmp -s $(GEN_DIR)/lang_base.h.tmp $(GEN_DIR)/lang_base.h && rm $(GEN_DIR)/lang_base.h.tmp \
	|| mv $(GEN_DIR)/lang_base.h.tmp $(GEN_DIR)/lang_base.h)

# MOD (language): the disc files that have a copy per language (docs/mods/language.md), given by tools/build-full.sh:
# LANG_FILES="NAME.EXT:ES.EXT:EN.EXT ..." (the Spanish copy, the copy with the map signs in English; - for none). Each
# copy is also a NEW_FILES name. Empty by default: no copies, the files as before. A row is the name's hash and the
# copies' places in the language file slot (tools/gen_lang_files.py: 7 bytes, not three names). The copies are not
# resident rows of FILE_OFFSET_TABLE: each language's are the slot's rows (lang_slot.h, src/main/file_table_us.c
# LANG_SLOT), written with the rest of the language by its LANGxx.BIN.
LANG_FILES ?=

# MOD (new files): the disc files with names the original never had (a new screen's .MAP/.TFS, models, textures), one
# FILE_OFFSET_TABLE entry each after the mod entries (src/main/file_table_us.c), sector and size written by the project's
# tools/build-disc.py --relayout. NEW_FILES="RIFT01.MAP RIFT01.TFS ..." (8.3 upper-case names, given by tools/build-full.sh
# from the content); empty by default: the table and the executable as before. About 24 bytes of .data per name.
NEW_FILES ?=
$(shell mkdir -p $(GEN_DIR); python3 tools/gen_file_table.py $(GEN_DIR)/file_table_new.h --new '$(NEW_FILES)' --lang '$(LANG_FILES)')
$(shell python3 tools/gen_lang_files.py $(GEN_DIR)/lang_files.h --lang '$(LANG_FILES)' --new '$(NEW_FILES)' --table src/main/file_table_us.c --slot $(GEN_DIR)/lang_slot.h >&2)

# MOD (version): the release's version the title screen and the title menu show in a corner ("v0.1.0"; the project's
# tools/version.py, given by its tools/build-full.sh). Digits, letters and . + - only, at most 31 characters; empty by
# default: nothing is drawn. The text fills a fixed 32-byte array (main.c MOD_VERSION_TEXT): another version changes
# those bytes only.
MOD_VERSION ?=
ifneq ($(shell printf '%s' '$(MOD_VERSION)' | grep -Ecv '^[0-9A-Za-z.+-]{0,31}$$'),0)
$(error MOD_VERSION=$(MOD_VERSION): digits, letters and . + - only, at most 31 characters)
endif
$(shell mkdir -p $(GEN_DIR); printf '#define MOD_VERSION_STRING "%s"\n' '$(MOD_VERSION)' > $(GEN_DIR)/version_text.h.tmp; \
	cmp -s $(GEN_DIR)/version_text.h.tmp $(GEN_DIR)/version_text.h && rm $(GEN_DIR)/version_text.h.tmp \
	|| mv $(GEN_DIR)/version_text.h.tmp $(GEN_DIR)/version_text.h)

# MOD (online battles): the battle stamp, a CRC of every C source and header of the tree (generated ones apart; the
# same in every language's tree). The games send it in TReady; the server's combat module, built from the same tree,
# has the same one and refuses a game with another (docs/handoff/online-battles-plan.md, "Version gate").
$(shell mkdir -p $(GEN_DIR); printf '#define OL_STAMP %su\n' "$$(find src include -name '*.[ch]' | LC_ALL=C sort | xargs cat | cksum | cut -d' ' -f1)" \
	> $(GEN_DIR)/online_stamp.h.tmp; cmp -s $(GEN_DIR)/online_stamp.h.tmp $(GEN_DIR)/online_stamp.h && rm $(GEN_DIR)/online_stamp.h.tmp \
	|| mv $(GEN_DIR)/online_stamp.h.tmp $(GEN_DIR)/online_stamp.h)

PYTHON := python3

.DEFAULT_GOAL := all

include mk/sources.mk
include mk/version/$(VERSION).mk
include mk/toolchain/$(TOOLCHAIN).mk
include mk/platform/$(PLATFORM).mk
include mk/text.mk

ifeq ($(CONFIG),$(MATCHING_CONFIG))
include mk/matching.mk
else
compare expected objdiff report:
	$(error $@ needs PLATFORM/TOOLCHAIN $(MATCHING_CONFIG))
endif

.EXTRA_PREREQS := $(abspath $(MAKEFILE_LIST))

regenerate: reset
	$(MAKE) generate

clean:
	rm -rf $(BUILD_DIR)

reset: clean
	rm -rf $(ASM_DIR) $(GEN_DIR)

-include $(DEP)

.PHONY: all generate regenerate clean reset compare expected objdiff report
