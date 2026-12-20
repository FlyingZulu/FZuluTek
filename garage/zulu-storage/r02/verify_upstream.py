"""Verify every pinned Git blob, without relying on filename or line endings."""
import hashlib,json
from pathlib import Path
for item in json.loads(Path('UPSTREAM.json').read_text())['files']:
    p=Path('upstream')/item['path']
    b=p.read_bytes()
    actual=hashlib.sha1(b'blob '+str(len(b)).encode()+b'\0'+b).hexdigest()
    if actual!=item['sha']: raise SystemExit(f'Wrong Git blob: {p}: {actual}')
    print(f'{actual} {p}')
