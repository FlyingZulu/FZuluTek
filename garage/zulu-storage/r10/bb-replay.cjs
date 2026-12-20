'use strict';
// Authentic R06b harness, R03 code loaded and SHA checked by donor.
const fs=require('node:fs'),{ModernDeck,loadModern}=require('../donors/bb/modern-witness.cjs');
const {performance}=require('node:perf_hooks'),assert=require('node:assert/strict');
const zip=process.argv[2], rate=Number(process.argv[3]), out=process.argv[4], frames=Math.floor(rate*12/256)*256;
const compiled=loadModern(zip); const deck=new ModernDeck(compiled,rate,frames);
let max=0,over=0;
for(let f=0;f<frames;f+=256){
 const t=performance.now();deck.tick(f,256);const ms=performance.now()-t;max=Math.max(max,ms);if(ms>256000/rate)over++;
}
const proof=deck.finish();assert(proof.recExact);
fs.writeFileSync(out,Buffer.from(deck.full.buffer));
console.log(JSON.stringify({rate,frames,proof,maxMs:max,over,deadlineMs:256000/rate}));
