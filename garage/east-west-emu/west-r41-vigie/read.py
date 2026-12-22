"""Read counters from ELF/RAM. All timings ticks24, emulator only."""
import pathlib,struct,subprocess,sys,json,re,hashlib
p=pathlib.Path(sys.argv[1]);raw=(p/'ram.bin').read_bytes();assert len(raw)==1048576
e=next((p/'witness/build').glob('*.elf'));d=json.loads((p/'bench.json').read_text())
names='r08_count r09_whole_peak r09_whole_over r08_badowner r08_badfx r09_drained r09_hash r13_audiohash r13_dryhash r13_poshash r14_made r14_used r14_src_in r14_src_hash r32_jobs r32_ok r32_hash r32_finished r12_minframes r12_invalid r12_warn r12_critical empty_blocks wrong push_fail r32_guard r14_under'.split()
names += 'r34_late r34_refused r34_quarantine r32_job_peak r32_wait_peak r32_join_peak r32_stack r13_errors r14_bad r14_sticky r14_src_clips r31_ctrl_fail r31_ctrl_accepted r31_ctrl_rejected r31_ctrl_calls r31_ctrl_peak r08_over r09_gap r09_feed_peak r14_min r14_max r14_peak r14_worker_calls r11_stall_hits r11_lcd_calls r09_draws r32_end_draws r09_worker_calls r10_water r10_readmin r10_cap r09_watermark r14_consume_peak lock_max lock_from'.split()
for l in subprocess.check_output(['readelf','-sW',str(e)],text=True).splitlines():
 t=l.split()
 if len(t)==8 and t[3]=='OBJECT' and (t[-1].startswith(('r37_','r38_','r39_','r40_','r41_')) or t[-1] in names):
  o=int(t[1],16)-0x1c00000;n=int(t[2]); 
  if n==4 and 0<=o<=len(raw)-n:d[t[-1]]=struct.unpack_from('<I',raw,o)[0]
m=re.search(r'RAM code .ram_text (\d+) B of \d+; RAM .data\+\.bss (\d+) B of \d+; pool (\d+) B of',(p/'build.log').read_text());assert m
d['ram_sections']=list(map(int,m.groups()));d['ram_total']=sum(d['ram_sections']);d['elf_sha256']=hashlib.sha256(e.read_bytes()).hexdigest()
print(json.dumps(d,indent=2,sort_keys=True))
