/* R06 hypothetical event model, not SDK/FM-1 timing. All times us.
 * Simulate R04 ring/worker/callback discipline; no real PCM or filesystem.
 * Each I/O service publishes only after completion. Metadata allowance is
 * an arbitrary per-job stress parameter, not inferred from R04 failures. */
const PAGE=4096,RING=16384,LOOP=70144,HEADER=512,FRAMES=256,RATE=44100;
function quantum(offset,remaining,cluster,frame){
 if(!Number.isSafeInteger(offset)||offset<0||!Number.isSafeInteger(remaining)||remaining<=0||
 !Number.isInteger(cluster)||cluster<512||cluster>32768||(cluster&(cluster-1))||
 ![2,4].includes(frame)||offset%512||remaining%frame)return 0;
 const n=Math.min(PAGE,remaining,cluster-offset%cluster);
 return n%frame===0?n:0;
}
function job(f,policy){
 if(policy==="boundary")return quantum(HEADER+f.pos,f.record?0xffffffff-3-HEADER:LOOP-f.pos,4096,f.record?4:2);
 return PAGE;
}
function dataCommands(f,n){
 let p=f.pos,left=n,c=0;
 while(left){
   const chunk=Math.min(left,f.record?left:LOOP-p,4096-(HEADER+p)%4096);
   if(chunk<=0)throw Error("zero segment");
   c++;left-=chunk;p+=chunk;
   if(!f.record&&p===LOOP)p=0;
 }
 return {c,p};
}
function model({tracks,policy,extraUs,duration=60,burstUs=0,burstEvery=0}){
 let fs=Array.from({length:tracks+1},(_,i)=>({record:i===tracks,level:i===tracks?0:RING,pos:i===tracks?0:RING%LOOP,rate:i===tracks?RATE*4:RATE*2,min:RING,max:0}));
 let now=0,block=0,nextCb=FRAMES/RATE*1e6,next=0,inflight=null,cmds=0,sectors=0,jobs=0,maxService=0,empty=0,overflow=0,firstFault=null,done=0;
 const target=Math.floor(duration*RATE/FRAMES), period=FRAMES/RATE*1e6;
 while(block<target){
   if(inflight&&inflight.end<=nextCb){
     now=inflight.end;let f=fs[inflight.i];f.level+=(f.record?-1:1)*inflight.n;f.pos=inflight.p;
     if(f.level<0||f.level>RING)throw Error("completion bounds");
     done++;inflight=null;continue;
   }else if(!inflight){
     let best=-1,bestHead=0,bestRate=1;
     for(let j=0;j<fs.length;j++){
       const i=(next+j)%fs.length,f=fs[i],n=job(f,policy);
       if(!n|| (f.record?f.level<n:RING-f.level<n))continue;
       const head=f.record?RING-f.level:f.level;
       if(best<0||head*bestRate<bestHead*f.rate){best=i;bestHead=head;bestRate=f.rate;}
     }
     if(best>=0){
       let f=fs[best],n=job(f,policy),{c,p}=dataCommands(f,n);
       let service=c*600+Math.ceil(n/512)*500+extraUs;
       if(burstEvery&&(jobs+1)%burstEvery===0)service+=burstUs;
       inflight={i:best,n,p,end:now+service};jobs++;cmds+=c;sectors+=Math.ceil(n/512);
       maxService=Math.max(maxService,service);next=(best+1)%fs.length;continue;
     }
   }
   if(inflight&&inflight.end<=nextCb)continue;
   /* Audio callback consumes/produces while I/O is still active; no
      early consumption of capture or early publication of a read. */
   now=nextCb;block++;nextCb=(block+1)*period;
   for(const f of fs){
     const n=FRAMES*(f.record?4:2);
     if(f.record){if(RING-f.level<n){overflow++;firstFault??={kind:"overflow",block,ms:now/1000};}else f.level+=n;}
     else {if(f.level<n){empty++;firstFault??={kind:"empty",block,ms:now/1000};}else f.level-=n;}
     f.min=Math.min(f.min,f.level);f.max=Math.max(f.max,f.level);
   }
   if(firstFault)break; // sticky fault: no resuming or publishing a take
 }
 return {tracks,policy,extraUs,duration,burstUs,burstEvery,blocks:block,target,jobs,done,commands:cmds,sectors,maxServiceUs:maxService,empty,overflow,firstFault,readerMin:Math.min(...fs.slice(0,-1).map(f=>f.min)),recordMax:fs.at(-1).max,pass:!firstFault&&block===target};
}
let checks=0;
function check(v,msg){if(!v)throw Error(msg);checks++;}
for(const cluster of [512,1024,2048,4096,8192,16384,32768]){
 for(let off=0;off<cluster;off+=512){
  for(const frame of [2,4])for(const rem of [frame,512,1024,3584,4096,8192]){
   let n=quantum(off,rem,cluster,frame);
   check(n>0&&n<=PAGE&&n<=rem&&n%frame===0&&n<=cluster-off,"quantum bounds");
  }
 }
}
check(quantum(512,70144,4096,2)===3584,"first segment");
check(quantum(4096,512,4096,2)===512,"loop tail");
check(!quantum(44,1000,4096,2),"legacy fallback required");
check(!quantum(512,1024,3000,2),"invalid geometry");
const results=[];
for(const tracks of [1,2,4])for(const policy of ["fixed","boundary"])for(const extraUs of [0,500,1000,2000,3000,4000])
 results.push(model({tracks,policy,extraUs}));
for(const tracks of [2,4])for(const policy of ["fixed","boundary"])
 results.push(model({tracks,policy,extraUs:500,burstUs:30000,burstEvery:100}));
for(const tracks of [2,4])for(const policy of ["fixed","boundary"]){
 results.push(model({tracks,policy,extraUs:500,burstUs:90000,burstEvery:100}));
 results.push(model({tracks,policy,extraUs:500,duration:600}));
}
for(const r of results)check(r.pass===!r.firstFault&&r.readerMin>=0&&r.recordMax<=RING,"model invariant");
console.log(JSON.stringify({checks,results},null,2));
