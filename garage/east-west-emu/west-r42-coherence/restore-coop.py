"""Private cache reconstruction, not original tar guard bypass.
Verify cache extracted tree and exact final coop content; no production SDK."""
from pathlib import Path
import hashlib,shutil,sys,subprocess
HERE=Path(__file__).resolve().parent
cache,probe,out=map(Path,sys.argv[1:4])
if out.exists():raise ValueError('destination already exists')
def sha(p):return hashlib.sha256(p.read_bytes()).hexdigest()
pins={
 'tree-base.json':'7ec65330a8045ceccf5f850dc37352c31ceea359a0aaba53716e15bade69c4e8',
 'tree-bsp.json':'4c9ed8a36c9d9d03eb3a8770a23bcfbd4b703eb640cb3f11efa65c4e7480f40d',
 'verify-sdk-content.py':'7b27d288d68930c8d0106183ce7a66be88139d31d2afa0399e10cbfedbe20e87',
}
for p,h in pins.items():
 if sha(cache/p)!=h:raise ValueError(f'cache pin {p}')
if sha(probe)!='6a5b9cbf50e422b4ad6bb383148505397a1beac255b7e5b1f0207553c3726194':
 raise ValueError('R15 historical script pin')
subprocess.run([sys.executable,str(cache/'verify-sdk-content.py'),str(cache)],check=True)
# This is the cache-source route documented in EAST Audio Clean R04, not a
# success of the original archive-specific R12 verify-sdk-trees.py.
shutil.copytree(cache/'fm1-base-exact',out)
p=out/'tools/build.py';s=p.read_text()
a='*b_libs, "-o", elf)'
b='*b_libs, "--start-group", str(toolchain() / "pi32v2/lib/r3/libm.a"), str(toolchain() / "pi32v2/lib/r3/libc.a"), str(toolchain() / "pi32v2/lib/r3/libcompiler-rt.a"), "--end-group", "-o", elf)'
if s.count(a)!=1:raise ValueError('R12 link-only anchor')
p.write_text(s.replace(a,b))
subprocess.run([sys.executable,str(probe),str(out),'1'],check=True)
expected={name.removeprefix('./'):h for h,name in (l.split() for l in (HERE/'SDK-COOP-CONTENT.sha256').read_text().splitlines())}
actual={str(p.relative_to(out)):sha(p) for p in out.rglob('*') if p.is_file()}
if actual!=expected:raise ValueError(f'coop mismatch {[p for p in set(expected)|set(actual) if expected.get(p)!=actual.get(p)]}')
print(f'PASS {len(actual)} exact coop files; original BSP codeload archive not restored')
