#ifndef DW_LANG_H
#define DW_LANG_H

/*
 * MOD (language): the game's languages (docs/mods/language.md) and MOD_LANG_BUILD, the language of this build's strings
 * and language tables (the Makefile's LANG_BUILD; a two-language disc is built twice and differs only in that data)
 */
#define MOD_LANG_EN	0
#define MOD_LANG_ES	1
#define MOD_LANG_PT_BR	2
#define MOD_LANG_FR	3
#define MOD_LANG_DE	4
#define MOD_LANG_IT	5
#define MOD_LANG_JA	6
#define MOD_LANG_CA	7
#define MOD_LANG_ZH	8
#define MOD_LANG_ZH_HANS	8
#define MOD_LANG_ID	9
#define MOD_LANG_ZH_HANT	10
#define MOD_LANGS	11
/* Chinese in either script: 8 (Simplified) and 10 (Traditional, Hong Kong) are the only values that give 8 with bit 1
 * cleared. Both share the Chinese runtime (LANGZH.BIN / LANGZT.BIN on an 8 MB console) and its screen layouts. */
#define MOD_LANG_IS_ZH(lang)	(((lang) & ~2) == MOD_LANG_ZH)

#include <lang_build.h>

#define MOD_LANG_BUILD_ZH	(MOD_LANG_BUILD == MOD_LANG_ZH_HANS || MOD_LANG_BUILD == MOD_LANG_ZH_HANT)

#endif
