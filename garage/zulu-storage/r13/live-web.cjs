'use strict';
// Host-only, paced producer of authentic Web R03; stdout is test PCM, not a product port.
const fs=require('node:fs'),{performance}=require('node:perf_hooks'),assert=require('node:assert/strict');
const {ModernDeck,loadModern}=require('../../r10/donors/bb/modern-witness.cjs');
const rate=Number(process.argv[3]),frames=Math.floor(rate*12/256)*256;
const deck=new ModernDeck(loadModern(process.argv[2]),rate,frames);
const signal=new Int32Array(new SharedArrayBuffer(4));let peak=0,over=0,sum=0;
const start=performance.now()+20,period=256000/rate;
for(let f=0;f<frames;f+=256){
 const target=start+f*1000/rate;
 let rest;while((rest=target-performance.now())>0)Atomics.wait(signal,0,0,rest);
 const t=performance.now();deck.tick(f,256);const elapsed=performance.now()-t;peak=Math.max(peak,elapsed);sum+=elapsed;if(elapsed>period)over++;
 // Pipe submission excluded from compute; separate OS relay process.
 const pcm=Buffer.from(deck.full.buffer,f*8,256*8);let sent=0;while(sent<pcm.length)sent+=fs.writeSync(1,pcm,sent,pcm.length-sent);
}
const proof=deck.finish();assert(proof.recExact);
console.error(JSON.stringify({rate,frames,periodMs:period,peakMs:peak,meanMs:sum/(frames/256),over,rssBytes:process.memoryUsage().rss,maxRssKiB:process.resourceUsage().maxRSS,proof}));
