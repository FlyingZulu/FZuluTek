from pathlib import Path
import sys
p=Path(sys.argv[1])/'app.c';s=p.read_text()
a='''    for(i=0;i<n;i++){
        int32_t s=0;'''
b='''    /* Exact callback oracle only: period 35072=137*256, block starts aligned.
       Maintain each per-reader expected phase; no change to stored samples. */
    unsigned phase[4],f=(b*APP_BLOCK)%35072u;
    for(t=0;t<tracks;t++)phase[t]=(f*17u+(f>>8)*29u+t*73u)%511u;
    for(i=0;i<n;i++){
        int32_t s=0;'''
assert s.count(a)==1;s=s.replace(a,b)
a='''if(!empty&&x!=fixture_word(t,b*APP_BLOCK+i))bad++;'''
b='''if(!empty&&x!=(int32_t)((t+1)*1000u)+(int32_t)phase[t]-255)bad++;
            phase[t]+=17u;if(phase[t]>=511u)phase[t]-=511u;'''
assert s.count(a)==1;s=s.replace(a,b)
p.write_text(s)
