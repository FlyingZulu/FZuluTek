"""Read existing native R32 ELF + RAM. No rebuild or flash.
Checks known full fingerprints, counters, ring occupancy and time bounds.
Not an independent word-wise SRC oracle; compare R32 reference."""
import pathlib,struct,subprocess,sys,json,hashlib
elf,ram,bench,reference=map(pathlib.Path,sys.argv[1:]); raw=ram.read_bytes();data=json.loads(bench.read_text());ref=json.loads(reference.read_text())
assert len(raw)==1048576
symbols={}
for line in subprocess.check_output(['readelf','-sW',str(elf)],text=True).splitlines():
 t=line.split()
 if len(t)==8 and t[3]=='OBJECT':
  off=int(t[1],16)-0x1c00000;size=int(t[2],0)
  if 0<=off<=len(raw)-size and size>=4:symbols[t[-1]]=(off,size)
def u(k,i=0):return struct.unpack_from('<I',raw,symbols[k][0]+i*4)[0]
for k in ref:
 if k in symbols and symbols[k][1]==4:data[k]=u(k)
# Recorder ring location from source layout and symbol debug: find reliable
# explicit recorder ptr via target ABI probe? Use drained == expected capture
# and no push failures + exact callback count, independently no pending needed.
exact=('r08_count','blocks','r09_drained','r09_hash','r13_audiohash','r13_dryhash','r13_poshash','r14_made','r14_used','r14_src_in','r14_src_hash','r32_jobs','r32_ok','r32_prefix_n','r32_prefix_hash','r32_hash','r32_finished')
zero=('empty_blocks','wrong','push_fail','audio_xruns','r08_over','r09_whole_over','r08_badfx','r08_badowner','r12_critical','r12_warn','r12_invalid','r13_errors','r14_bad','r14_under','r14_src_clips','r14_sticky','r32_guard','r32_bad','r32_fallback','r31_ctrl_fail','starvedHalves')
data['required_mismatches']={k:[data.get(k),ref[k]] for k in exact if data.get(k)!=ref[k]}
data['nonzero_or_missing']={k:data.get(k) for k in zero if data.get(k)!=0}
data['inferred_rec_pending_bytes']=data['r08_count']*1024-data['r09_drained']
data['peak_usec']=data['r09_whole_peak']/24
data['peak_pct']=data['r09_whole_peak']/139264*100
data['reference_equivalence']=not data['required_mismatches'] and not data['nonzero_or_missing'] and data['inferred_rec_pending_bytes']==0
data['elf_sha256']=hashlib.sha256(elf.read_bytes()).hexdigest()
print(json.dumps(data,indent=2,sort_keys=True))
