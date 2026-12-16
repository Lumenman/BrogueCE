# Check that Russian strings fit the fixed-width fields they are printed in.
# Usage: python -I -X utf8 tools/ru/checkwidth.py [base-ref]   (default: merge-base with origin/master)
# Array sizes (char name[16] and the like) are not checked here: the compiler warns about those.
import difflib, re, subprocess, sys

LIT = re.compile(r'"((?:[^"\\]|\\.)*)"')
SPEC = re.compile(r'%[-+ 0-9.*#]*(?:ll|l|h)?[a-zA-Z%]')  # %s here are mostly color escapes: no width
SIDEBAR = 20
problems = []


def width(s):
    return len(SPEC.sub('', s))


def git(*args):
    return subprocess.run(['git', *args], capture_output=True, encoding='utf-8', check=True).stdout


def sidebar_line(s):  # a whole sidebar line, padded to 20 so it also erases what was there
    return width(s) == SIDEBAR and s.startswith(' ') and s.endswith(' ')


# 1. Sidebar lines padded to 20 must stay 20 wide. Menus, buttons and messages size themselves to the text.
base = sys.argv[1] if len(sys.argv) > 1 else git('merge-base', 'HEAD', 'origin/master').strip()
files = git('diff', '--name-only', '--diff-filter=M', base, 'HEAD', '--', 'src/*.c').split()
for path in files:
    old = git('show', f'{base}:{path}').splitlines()
    new = open(path, encoding='utf-8').read().splitlines()
    for op, i1, i2, j1, j2 in difflib.SequenceMatcher(None, old, new, autojunk=False).get_opcodes():
        if op != 'replace':
            continue
        en = [s for l in old[i1:i2] for s in LIT.findall(l)]
        ru = [(j, s) for j in range(j1, j2) for s in LIT.findall(new[j])]
        if len(en) != len(ru):
            continue
        for e, (j, r) in zip(en, ru):
            if sidebar_line(e) and width(r) != SIDEBAR and '.text' not in new[j]:  # menu buttons resize
                problems.append(f'{path}:{j + 1}: width {width(r)}, English {width(e)}: "{r}" (was "{e}")')

# 2. Sidebar tables.
glob = open('src/brogue/Globals.c', encoding='utf-8').read()


def table(name):
    return glob[glob.index(name):glob.index('\n};', glob.index(name))]


checked = {}


def check(what, text, limit):
    checked[what] = checked.get(what, 0) + 1
    if len(text) > limit:
        problems.append(f'Globals.c: {what} "{text}" is {len(text)} wide, the sidebar has {limit}')


for line in table('statusEffectCatalog[').splitlines():
    m = re.match(r'\s*\{"([^"]*)"', line)
    if m:  # weakness gets the amount appended: up to two digits
        check('status', m.group(1), SIDEBAR - (2 if 'WEAKENED' in line else 0))
for m in re.finditer(r'^    \{"(?:[^"\\]|\\.)*",\s*"[^"]*",\s*"([^"]*)",', table('monsterText['), re.M):
    check('corpse-absorbing status', m.group(1), SIDEBAR)
for name in re.findall(r'^    \{0, "([^"]*)"', glob, re.M)[1:]:  # after the glyph and ": "/":"
    check('monster name', name, SIDEBAR - 2)
for m in re.finditer(r'^\s*\{"([^"]*)",\s*&', table('mutationCatalog['), re.M):
    check('mutation', m.group(1), SIDEBAR - 2)  # printed as "(title)"

for p in problems:
    print(p)
print(f'{len(files)} files compared with {base[:7]};', ', '.join(f'{n} {w}' for w, n in checked.items()) + f'; {len(problems)} problems')
sys.exit(1 if problems else 0)
