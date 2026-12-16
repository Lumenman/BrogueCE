"""Replace C string literals by exact text: python -I -X utf8 tools/ru/lit.py table.py

table.py defines E = [(path, old, new)] or (path, old, new, line).
old/new are the literal contents as written in the source (escapes included),
without the quotes. Every "old" in the file is replaced (only on `line` if given);
an entry that matches nothing is an error. CRLF line endings are preserved.
"""
import sys

ns = {}
exec(open(sys.argv[1], encoding='utf-8').read(), ns)
files, errors, total = {}, [], 0
for e in ns['E']:
    path, old, new = e[:3]
    line = e[3] if len(e) > 3 else None
    if path not in files:
        files[path] = open(path, 'rb').read().decode('utf-8')
    text = files[path]
    q_old, q_new = '"' + old + '"', '"' + new + '"'
    if line is None:
        n = text.count(q_old)
        text = text.replace(q_old, q_new)
    else:
        lines = text.split('\n')
        n = lines[line - 1].count(q_old)
        lines[line - 1] = lines[line - 1].replace(q_old, q_new)
        text = '\n'.join(lines)
    if n == 0:
        errors.append(f'{path}: not found: {old!r}')
    total += n
    files[path] = text
if errors:
    print('\n'.join(errors))
    sys.exit(1)
for path, text in files.items():
    open(path, 'wb').write(text.encode('utf-8'))
print(f'replaced {total} literals in {len(files)} files')
