# Check that every monster name in the catalog has a full declension in Russian.c.
# Usage: python -I tools/ru/checknames.py
import re, sys

glob = open('src/brogue/Globals.c', encoding='utf-8').read()
ru = open('src/brogue/Russian.c', encoding='utf-8').read()

names = re.findall(r'^    \{0, "([^"]*)"', glob, re.M)[1:]  # skip the player ("you")
rows = re.findall(r'^\s*\{RU_\w+,\s*\{(.*)\}\},', ru, re.M)
forms = [re.findall(r'"([^"]*)"', r) for r in rows]
bad = [f for f in forms if len(f) != 6]
known = {f[0] for f in forms}
missing = [n for n in names if n not in known]
dupes = {n for n in known if [f[0] for f in forms].count(n) > 1}

for f in bad:
    print('not 6 forms:', f)
for n in missing:
    print('no declension:', n)
for n in dupes:
    print('duplicate:', n)
print(f'{len(names)} monsters, {len(forms)} nouns')
sys.exit(1 if bad or missing or dupes else 0)
