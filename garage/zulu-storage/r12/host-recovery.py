from pathlib import Path
import sys
p=Path(sys.argv[1]);s=(p/'run-profile.sh').read_text()
s=s.replace('expect r10_readmin >-1','expect r10_readmin >-1\nexpect r12_warn >-1\nexpect r12_critical >-1\nexpect r12_minframes >-1\nexpect r12_invalid 0')
old='expect w_published 1\nexpect w_push_fail 0\nSC'
new='''expect w_published 1
expect w_push_fail 0
tap SEL
wait 300
expect w_stage 2
tap PLAY
wait 3000
expect w_stage 3
expect w_empty 0
expect w_wrong 0
expect w_push_fail 0
tap REC
wait 250
expect w_stage 0
expect w_published 2
SC'''
assert old in s;s=s.replace(old,new)
(p/'run-profile.sh').write_text(s)
f=p/'fixture.c';s=f.read_text()
a=s.index('        CHECK(f_open(&f,"CAP0.WAV",FA_READ)==FR_OK);');b=s.index('        CHECK(f_stat("CAP0.PART"',a)
block=s[a:b].replace('CAP0.WAV','CAP2.WAV').replace('unsigned frames=', 'frames=').replace('unsigned bytes=', 'bytes=').replace('uint32_t declared=', 'declared=')
# print first capture before overwriting variables.
s=s[:b]+'        printf("capture first exact frames=%u master bytes=%u\\n",frames,bytes);\n'+block+'        CHECK(f_stat("CAP2.PART",&st)==FR_NO_FILE);\n'+s[b:]
f.write_text(s)
