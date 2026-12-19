/* Reference generation directly from authenticated R33 JS. No master modified. */
const path=require('path'),fs=require('fs'),assert=require('assert/strict');
const root=path.resolve(process.argv[2]),out=process.argv[3];fs.mkdirSync(out,{recursive:true});
const {profile}=require(path.join(root,'catalog.cjs')),old=require(path.join(root,'r30/r29/reference/pedals-v62.js'));
const p=profile('FM1'),types=['od','rat','fuzz','mojo','chorus','flanger','trem','pan','bbd','tempo','ping','plate','black','gate','shim','deci','crush','tape','retour','feed','matiere','multi','espace','pulse'];
let results=[];
for(const sr of process.env.WEST_RAW_DIR?[48000]:[44100,48000]) {
 let n=sr*2,l=new Float32Array(n),r=new Float32Array(n);let seed=0x9328765;
 for(let i=0;i<n;i++){let t=i/sr,q=t%.4,f=[220,277.18,329.63,440][Math.floor(t/.4)%4],env=t<1.6?Math.min(q/.008,1)*Math.min((.4-q)/.03,1):0;seed=(Math.imul(seed,1664525)+1013904223)>>>0;l[i]=env*(.23*Math.sin(2*Math.PI*f*q)+.07*(seed/2147483648-1))+(i===0?.37:0);r[i]=env*(.16*Math.sin(2*Math.PI*(f*.5)*q+.2)-.031*(seed/2147483648-1))+(i===0?-.21:0);}
 if(process.env.WEST_RAW_DIR){
  const dir=process.env.WEST_RAW_DIR,crypto=require('crypto'),measures=JSON.parse(fs.readFileSync(path.join(dir,'mesures.json'),'utf8'));
  const sections=[['gateFM','NotchGate-FM',4*192000],['gateFold','NotchGate-Fold',4*192000],['gateModal','NotchGate-Modal-EF',9*192000],['fmT','FM-Tenue',6*48000]];
  for(let k=0;k<sections.length;k++){
   let [raw,key,off]=sections[k],pcm=fs.readFileSync(path.join(dir,raw+'.raw'));
   assert.equal(crypto.createHash('sha256').update(pcm).digest('hex'),measures['WEST-R25-'+key+'.wav'].raw_sha256);
   for(let j=0;j<sr/2;j++)l[k*sr/2+j]=r[k*sr/2+j]=pcm.readInt16LE(2*(off+j))/32768;
  }
 }
 for(let t=0;t<types.length;t++) for(const variant of [0,1,2]) {
  const type=types[t];
  let values=variant===0?[60,60,60,60]:variant===1?[10,91,23,100]:[85,7,82,0];let mode=variant,bpm=variant===2?80:120;
  // Source constructor 3-control legacy paths; MOJO/BBD/reverb need 4 when present.
  if(variant===2&&[0,1,2,4,5,6,7,9,10,13,15,16,19,20,21].includes(t))values=values.slice(0,3);
  let flags={spring:t===11&&variant===1,long:t===8&&variant===1,mic:t===8&&variant===2,head:variant,fbHead:2-variant,drive:[35,80,0][variant],shape:[0,50,100][variant]};
  let q={type,values,mode,...flags},a=new Float32Array(n),b=new Float32Array(n),ratio=null,shimmer=0;
  if(type==='shim'){
    shimmer=variant===0?0:variant===1?1:2;
    if(shimmer===1)q.shimmerMode='resonances';
    if(shimmer===2)q.shimmerMode='harmonies';
    const opts={};if(shimmer===2){
      // Exact real offline estimator used by R33, supply only its ratio trajectory to C.
      const detector=p.shimmer.estimateNotes(l,r,sr),rootIndex=p.shimmer.rootIndex(values[3]);
      ratio=new Float64Array(n);for(let i=0;i<n;i++)ratio[i]=p.shimmer.ratio(detector.at(i),rootIndex);
      opts.noteAt=i=>detector.at(i);
    }
    [a,b]=p.shimmer.render(q,sr,[l,r],old,p.stereo,opts);
  } else if(p.stereo.has(type))p.stereo.create(q,sr,bpm).process(l,r,a,b);
  else {p.fallback(q,sr,a,l);p.fallback(q,sr,b,r);}
  let name=sr+'-'+type+'-'+variant,header=Uint32Array.from([t,sr,values.length,mode,shimmer,bpm,...[0,1,2,3].map(i=>values[i]??0),+flags.spring,+flags.long,+flags.mic,flags.head,flags.fbHead,flags.drive,flags.shape,n]);
  const buf=x=>Buffer.from(x.buffer,x.byteOffset,x.byteLength);fs.writeFileSync(path.join(out,name+'.bin'),Buffer.concat([buf(header),buf(l),buf(r),buf(a),buf(b),...(ratio?[buf(ratio)]:[])]));
  for(let i=0;i<n;i++)assert(Number.isFinite(a[i])&&Number.isFinite(b[i]));
  results.push(name);
 }
}
console.log('Reference cases',results.length);
