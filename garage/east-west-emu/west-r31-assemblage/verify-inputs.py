import csv,hashlib,pathlib,subprocess,sys
d=pathlib.Path(__file__).parent;i=pathlib.Path(sys.argv[1])
for a in csv.DictReader(open(d/'R15-PINS.tsv'),delimiter='\t'):
 p=i/'west'/a['folder']/a['filename']
 assert hashlib.sha256(p.read_bytes()).hexdigest()==a['sha256']
 assert subprocess.check_output(['git','hash-object',str(p)],text=True).strip()==a['blob_sha']
for a in csv.DictReader(open(d/'EXTRA-PINS.tsv'),delimiter='\t'):
 assert subprocess.check_output(['git','hash-object',str(i/a['local'])],text=True).strip()==a['blob']
for l in (d/'FX-PINS.sha256').read_text().splitlines():
 sha,name=l.split();assert hashlib.sha256((i/'fx'/name).read_bytes()).hexdigest()==sha
print('34 WEST + 14 FLY/GLO blobs + 4 regenerated R03 FX sources exact')
