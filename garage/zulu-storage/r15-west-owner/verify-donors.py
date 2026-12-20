import csv,hashlib,pathlib,subprocess
root=pathlib.Path(__file__).resolve().parent
rows=list(csv.DictReader((root/'PINS.tsv').open(),delimiter='\t'));assert len(rows)==34
for r in rows:
 p=root.parent/'boost-r15-input/donors'/r['folder']/r['filename']
 assert subprocess.check_output(['git','hash-object',str(p)],text=True).strip()==r['blob_sha'],p
 assert hashlib.sha256(p.read_bytes()).hexdigest()==r['sha256'],p
print('34 exact donor Git blobs and SHA256 verified')
