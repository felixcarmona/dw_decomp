"""Compact FileEntry rows; actual sectors and sizes are filled by the disc writer.

The languages' copies (--lang, LANG_FILES) are left out: each language's are rows of its language file slot
(gen_lang_files.py --slot, file_table_us.c LANG_SLOT), written in when the language is set."""
import argparse,pathlib
from gen_lang_files import fnv1a, copies
parser=argparse.ArgumentParser();parser.add_argument('output');parser.add_argument('--new',default='');parser.add_argument('--lang',default='');args=parser.parse_args()
new=args.new.split();slot=copies(args.lang,new)
text=''.join('{ 0, 0x800, 0x%08X }, /* %s */\n'%(fnv1a(name),name) for name in new if name not in slot)
p=pathlib.Path(args.output)
if not p.exists() or p.read_text()!=text:p.write_text(text)
