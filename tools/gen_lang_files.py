#!/usr/bin/env python3
"""Generate active-language file routes for modLangFile, and the language file slot.

Each language has identical row layout: a 24-bit collision-checked FNV key in
a packed three-byte field, a u16 copy index and a u16 original-story index (0xFFFF when absent).
The indices are rows of the language file slot (file_table_us.c LANG_SLOT), the last rows of FILE_OFFSET_TABLE:
each language's copies (its group) are not resident in the table but written there with the rest of the
language when it is set (LANGxx.BIN; tools/langpatch.py writes the slot as one run, tools/isowriter.py
rewrite_lang_slot gives its rows their sectors when the disc is laid out). The slot is as long as the
largest group; a shorter group ends with empty rows. LANGxx.BIN patches just the active language's
seven-byte route rows and its slot rows. All filenames in the original table and NEW_FILES must have
distinct nonzero keys.

  gen_lang_files.py OUT.h --lang "NAME:ES:EN[:PT:FR:DE:IT:JA:CA:-:ID:-] ..."
                         --new "NAME ..." --table src/main/file_table_us.c [--slot SLOT.h]
"""
import argparse, os, re, sys

LANGS = 11  # en es pt-br fr de it ja ca zh-hans id zh-hant (MOD_LANG_*); the two Chinese read their copies from their
            # containers (LANGZH.BIN, LANGZT.BIN), so their columns (the ninth and the eleventh copy) are always '-'
CHINESE = {8: 'LANGZH.BIN', 10: 'LANGZT.BIN'}


def fnv1a(name):
    h = 0x811C9DC5
    for c in name.encode('ascii'):
        h = ((h ^ c) * 0x01000193) & 0xFFFFFFFF
    return h & 0xFFFFFF


def groups(lang, new):
    """-> (rows, slots): per language, [(key, copy, original)] (copy and original names or None) and the ordered
    names of its slot (its copies and their original-story copies, '_' for the first letter, when in NEW_FILES)"""
    new = set(new)
    rows = [[] for _ in range(LANGS)]
    slots = [[] for _ in range(LANGS)]
    for spec in lang.split():
        parts = spec.split(':')
        if not 3 <= len(parts) <= LANGS + 1:
            sys.exit(f'gen_lang_files: expected NAME:ES:EN[:PT:FR:DE:IT:JA:CA:-:ID:-], got {spec}')
        key = parts[0]
        copies = parts[1:] + ['-'] * (LANGS + 1 - len(parts))
        for lang_, container in CHINESE.items():
            if copies[lang_] != '-':
                sys.exit(f'gen_lang_files: {key} has a Chinese copy in LANG_FILES: its copies are in {container}')
        for c in copies:
            if c != '-' and c not in new:
                sys.exit(f'gen_lang_files: {c} (a copy of {key}) is not in NEW_FILES')
        for lang_ in range(LANGS):
            c = copies[1 if lang_ == 0 else 0 if lang_ == 1 else lang_]
            c = None if c == '-' else c
            o = '_' + c[1:] if c and '_' + c[1:] in new else None
            for n in (c, o):
                if n and n not in slots[lang_]:
                    slots[lang_].append(n)
            rows[lang_].append((key, c, o))
    return rows, slots


def copies(lang, new):
    """every name some language's slot holds: none of them is a resident row of FILE_OFFSET_TABLE"""
    return {n for s in groups(lang, new)[1] for n in s}


def write(path, text):
    if not os.path.exists(path) or open(path).read() != text:
        open(path, 'w').write(text)


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('out')
    ap.add_argument('--lang', default='')
    ap.add_argument('--new', default='')
    ap.add_argument('--table', required=True)
    ap.add_argument('--slot', help='the slot rows of each language build and LANG_SLOT_MAX (file_table_us.c)')
    a = ap.parse_args()
    new = a.new.split()
    names = set(re.findall(r'"([A-Z0-9_]+\.[A-Z0-9_]+)"', open(a.table).read())) | set(new)
    hashes = {}
    for n in names:
        hashes.setdefault(fnv1a(n), set()).add(n)
    for value, group in hashes.items():
        if value == 0 or len(group) > 1:
            sys.exit(f'gen_lang_files: ambiguous filename hash {value:08X}: {sorted(group)}')
    rows, slots = groups(a.lang, new)
    for row in rows[0]:
        if len(hashes.get(fnv1a(row[0]), ())) > 1:
            sys.exit(f'gen_lang_files: {row[0]} shares its hash with {sorted(hashes[fnv1a(row[0])] - {row[0]})}')
    for lang, container in CHINESE.items():
        if slots[lang]:
            sys.exit(f'gen_lang_files: language {lang} has slot rows: its {container} container cannot have them rewritten')
    out = []
    for lang, table in enumerate(rows):
        place = {n: i for i, n in enumerate(slots[lang])}
        out.append('#if MOD_LANG_BUILD == %d\n%s#endif\n' % (lang, ''.join(
            '{ 0x%08X, %d, %d }, /* %s */\n' % (fnv1a(key), place.get(c, 0xFFFF), place.get(o, 0xFFFF), key)
            for key, c, o in table)))
    write(a.out, ''.join(out))
    if a.slot:
        most = max(len(s) for s in slots)
        text = ('#define LANG_SLOT_MAX %d\n#ifdef LANG_SLOT_ROWS\n#ifndef MOD_LANG_BUILD\n'
                '#error "the slot rows need MOD_LANG_BUILD (dw/lang.h)"\n#endif\n' % most)
        for lang, slot in enumerate(slots):
            text += '#if MOD_LANG_BUILD == %d\n' % lang
            text += ''.join('\t{ 0, 0x800, 0x%06X }, /* %s */\n' % (fnv1a(n), n) for n in slot)
            text += '\t{ 0, 0, 0 },\n' * (most - len(slot))
            text += '#endif\n'
        write(a.slot, text + '#endif\n')


if __name__ == '__main__':
    main()
