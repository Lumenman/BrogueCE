"""List C string literals that still look English: python -I -X utf8 tools/ru/english.py [--mixed]

Prints file:line: "literal" for every literal with a Latin word of 3+ letters and no Russian letters
(--mixed: also Russian ones that contain Latin words). Comments, printf/fprintf, asserts and
strcmp lines are skipped. Expected leftovers (see PROGRESS.md): debug displays, blueprintCatalog,
recording parsing, file names, config/JSON keys, key names, technical stderr messages.
"""
import re, sys, glob

MIXED = '--mixed' in sys.argv
lit = re.compile(r'"((?:[^"\\\n]|\\.)*)"')
word = re.compile(r'[A-Za-z]{3,}')
skip_line = re.compile(r'(?<![sn])printf\s*\(|brogueAssert|#include|DEBUG|fopen|strcmp|Wizard|WIZARD')
for path in sorted(glob.glob('src/brogue/*.[ch]') + glob.glob('src/variants/*.c') + glob.glob('src/platform/*.c')):
    text = open(path, encoding='utf-8').read()
    text = re.sub(r'/\*.*?\*/', lambda m: re.sub(r'[^\n]', ' ', m.group()), text, flags=re.S)  # keep line numbers
    text = re.sub(r'//[^\n]*', '', text)
    for n, line in enumerate(text.split('\n'), 1):
        if skip_line.search(line):
            continue
        for m in lit.finditer(line):
            s = m.group(1)
            core = re.sub(r'%[-+0-9.]*[a-z]+|\\[nt]|\$[A-Z]+[a-z]*', ' ', s)  # formats, escapes, $HESHE
            if word.search(core) and (MIXED or not re.search('[А-яЁё]', s)):
                print(f'{path}:{n}: "{s}"')
