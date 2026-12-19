/* R33 exact profile routing, fixed test settings; no product modifications. */
const fs=require('fs'),path=require('path'),assert=require('assert/strict');
const root=path.resolve(process.argv[2]),out=path.resolve(process.argv[3]);
const {profile}=require(path.join(root,'catalog.cjs'));
const types=['od','rat','fuzz','mojo','chorus','flanger','trem','pan','bbd','tempo','ping','plate','black','gate','deci','crush','feed','matiere','multi','espace','pulse','freeverb','echo'];
const dry=fs.readFileSync(path.join(out,'dry.f32')),f=new Float32Array(dry.buffer,dry.byteOffset,dry.length/4),sr=44100,n=f.length/2,l=f.slice(0,n),r=f.slice(n);
const qbase={values:[60,60,60,60],mode:0,head:0,fbHead:2,drive:35,shape:50};
for(const name of ['NORMAL','FM1']){const p=profile(name);for(const type of types){
 const q={type,...qbase},a=new Float32Array(n),b=new Float32Array(n);
 if(p.stereo.has(type))p.stereo.create(q,sr,120).process(l,r,a,b);
 else{p.fallback(q,sr,a,l);p.fallback(q,sr,b,r);}
 for(const a0 of [a,b])for(const v of a0)assert(Number.isFinite(v));
 fs.writeFileSync(path.join(out,type+'-'+name+'.f32'),Buffer.concat([Buffer.from(a.buffer),Buffer.from(b.buffer)]));
}}
console.log('PASS 46 donor renders, NORMAL and FM1')
