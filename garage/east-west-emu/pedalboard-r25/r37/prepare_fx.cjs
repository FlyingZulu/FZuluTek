/* Reference R33 NORMAL, fixed R35 controls at 48 kHz, stereo planar float. */
const fs=require('fs'), path=require('path'), assert=require('assert/strict');
const [root,work]=process.argv.slice(2).map(p=>path.resolve(p));
const {profile}=require(path.join(root,'catalog.cjs')), p=profile('NORMAL');
const onlyFv=process.argv[4]==='freeverb', rate=onlyFv?44100:48000;
const ids=onlyFv?['freeverb']:['multi','od','rat','fuzz','mojo','chorus','flanger','trem','bbd','tempo','ping','plate','black','gate','deci','crush','feed','matiere','espace','pulse','echo'];
for(const source of ['carrier','mod']){
 const buf=fs.readFileSync(path.join(work,source+'.f32'));
 const f=new Float32Array(buf.buffer,buf.byteOffset,buf.byteLength/4),n=f.length/2,l=f.slice(0,n),r=f.slice(n);
 for(const type of ids){
  const q={type,values:[60,60,60,60],mode:0,head:0,fbHead:2,drive:35,shape:50},a=new Float32Array(n),b=new Float32Array(n);
  if(p.stereo.has(type))p.stereo.create(q,rate,120).process(l,r,a,b);
  else {p.fallback(q,rate,a,l);p.fallback(q,rate,b,r)}
  for(const x of [a,b])for(const v of x)assert(Number.isFinite(v));
  fs.writeFileSync(path.join(work,source+'-'+type+'.f32'),Buffer.concat([Buffer.from(a.buffer),Buffer.from(b.buffer)]));
 }
}
console.log('PASS '+2*ids.length+' reference renders at '+rate);
