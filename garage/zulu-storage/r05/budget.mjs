/* Analytical I/O accounting only, not FatFs or FM-1 simulation.
 * 60s PCM demand rounded up to 512-byte sectors; source loops as R04.
 * Count direct data runs split at filesystem cluster boundaries; excludes
 * FAT/directory, cache, seek latency, IRQ, scheduling and media stalls.
 * node budget.mjs */
function count({bytes,header,loop=Infinity,cluster,page,policy}){
 let left=Math.ceil(bytes/512)*512,pos=0,calls=0,commands=0,sectors=0,remaining=0;
 while(left){
   if(!remaining){remaining=Math.min(left,page);calls++;}
   const offset=header+pos;
   const n=Math.min(left,remaining,loop-pos,policy==="boundary"?cluster-offset%cluster:Infinity);
   if(n<=0||n%512)throw Error("non-sector-aligned input");
   const c=1+Math.floor((offset%cluster+n-1)/cluster);
   commands+=c;sectors+=n/512;left-=n;pos+=n;
   remaining=policy==="boundary"?0:remaining-n;
   if(pos===loop)pos=0;
 }
 return {calls,commands,sectors};
}
function run(tracks,header,cluster,page,policy){
 const read=count({bytes:44100*2*60,header,loop:35072*2,cluster,page,policy});
 const write=count({bytes:44100*4*60,header,cluster,page,policy});
 const commands=read.commands*tracks+write.commands;
 const sectors=read.sectors*tracks+write.sectors;
 const cost=commands*.0006+sectors*.0005;
 return {tracks,header,cluster,page,policy,commands,sectors,modelDataSeconds:+cost.toFixed(3),
 occupancyPct:+(100*cost/60).toFixed(2),read,write};
}
const results=[];
for(const tracks of [2,4])for(const [header,cluster,page,policy] of [
 [512,4096,4096,"fixed"],[512,4096,4096,"boundary"],
 [4096,4096,4096,"fixed"],[512,8192,4096,"boundary"],
 [512,8192,8192,"boundary"],[512,16384,16384,"boundary"]])
 results.push(run(tracks,header,cluster,page,policy));
for(const r of results) {
 if(r.sectors!==results.find(x=>x.tracks===r.tracks).sectors)throw Error("sector count changed");
 if(r.commands<r.sectors/(r.cluster/512))throw Error("incorrect lower bound");
}
if(count({bytes:4096,header:512,cluster:4096,page:4096,policy:"fixed"}).commands!==2)throw Error("crossing");
if(count({bytes:4096,header:0,cluster:4096,page:4096,policy:"fixed"}).commands!==1)throw Error("aligned");
console.log(JSON.stringify(results,null,2));
