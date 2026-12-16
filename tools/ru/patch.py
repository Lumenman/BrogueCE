# Apply text replacements to source files.
# Usage: python -I tools/ru/patch.py <patch.py>
# The patch file defines E = [(path, old, new), ...]; each old must occur exactly once
# in the file at the time it is applied. Files keep their line endings (CRLF or LF).
import sys

ns = {}
exec(open(sys.argv[1], encoding='utf-8').read(), ns)
files = {}
for path, old, new in ns['E']:
    if path not in files:
        raw = open(path, 'rb').read().decode('utf-8')
        files[path] = [raw.replace('\r\n', '\n'), '\r\n' in raw]
    text = files[path][0]
    n = text.count(old)
    if n != 1:
        sys.exit(f'{path}: found {n} times:\n{old}')
    files[path][0] = text.replace(old, new)
for path, (text, crlf) in files.items():
    open(path, 'wb').write((text.replace('\n', '\r\n') if crlf else text).encode('utf-8'))
print('patched', len(ns['E']), 'edits in', len(files), 'files')
