"""Generate exact A/B audition playlists, metrics before gain and edit fades."""
import numpy as np, pathlib as P, hashlib, csv, json, wave, sys
work,out=map(P.Path,sys.argv[1:]); raw=work/'raw'; out.mkdir(parents=True,exist_ok=True)
sr=44100;n=sr*8;gap=sr
groups=[('01-Saturations',[('od','Overdrive'),('rat','RAT'),('fuzz','Fuzz'),('mojo','MOJO')]),
 ('02-Modulations',[('chorus','Chorus'),('flanger','Flanger'),('trem','Tremolo'),('pan','Auto-Pan')]),
 ('03-Delais',[('bbd','BBD'),('tempo','Tempo Delay'),('ping','Ping-Pong'),('echo','ECHO')]),
 ('04-Reverbes',[('freeverb','Freeverb'),('plate','Plate'),('black','Black'),('gate','Gate (réverbération)'),('espace','Espace')]),
 ('05-LoFi',[('crush','Bitcrusher'),('deci','Decimator')]),
 ('06-Textures',[('feed','Feed'),('matiere','Matière'),('multi','Multibande'),('pulse','Pulse')])]
prior={'rat','fuzz','tempo','plate','black','espace','pulse'};native={'echo','freeverb'}
ids=[x for _,g in groups for x,_ in g];assert len(ids)==len(set(ids))==23 and not {'shim','tape','retour'}&set(ids)
def read(name): 
 a=np.fromfile(raw/(name+'.f32'),dtype='<f4').reshape(2,n).T
 assert np.isfinite(a).all(); return a
def err(a,b):
 d=a.astype(np.float64)-b.astype(np.float64);return float(np.max(np.abs(d))),float(np.sqrt(np.mean(d*d))),int(np.count_nonzero(a.view('u4')!=b.view('u4')))
def passed(maxe,rmse):return maxe<=1/32768 and rmse<=.1/32768
def sha(f): return hashlib.sha256(f.read_bytes()).hexdigest()
peaks=[];rows=[]
dry=read('dry');peaks.append(float(np.max(abs(dry))))
for group,items in groups:
 for i,(typ,name) in enumerate(items):
  a,b,d,c=[read(typ+'-'+m) for m in ['NORMAL','FM1','double','float']]
  peaks.extend(float(abs(z).max()) for z in [a,b,c,d])
  ab=err(a,b);bd=err(b,d);bc=err(b,c);ac=err(a,c)
  assert passed(*bd[:2]),(typ,bd)
  if typ in native: assert np.array_equal(c,d)
  state='R33 C (isolé)' if typ in native else 'R34 candidat float' if typ in prior else 'R34 float non retenu (régression multi-cas)'
  rows.append(dict(group=group,key=typ,pedale=name,A_s=9+18*i,B_s=18+18*i,
   status=state,pass_phrase=passed(*bc[:2]),normal_fm1_max=ab[0],normal_fm1_rms=ab[1],normal_fm1_bit_diff=ab[2],
   fm1_double_max=bd[0],fm1_double_rms=bd[1],fm1_double_bit_diff=bd[2],
   fm1_candidate_max=bc[0],fm1_candidate_rms=bc[1],fm1_candidate_bit_diff=bc[2],
   normal_candidate_max=ac[0],normal_candidate_rms=ac[1],normal_candidate_bit_diff=ac[2],
   A_peak=float(abs(a).max()),B_peak=float(abs(c).max()),
   A_RMS=float(np.sqrt(np.mean(a.astype(float)**2))),B_RMS=float(np.sqrt(np.mean(c.astype(float)**2))),
   sha_A_raw=sha(raw/(typ+'-NORMAL.f32')),sha_FM1_ref_raw=sha(raw/(typ+'-FM1.f32')),sha_C_double_raw=sha(raw/(typ+'-double.f32')),sha_B_raw=sha(raw/(typ+'-float.f32'))))
gain=.891250938/max(peaks)
def segment(a):
 x=a.astype(np.float64)*gain
 # common 25 ms end edit fade, not part of test or algorithm
 fade=np.linspace(1.,0.,round(sr*.025));x[-len(fade):]*=fade[:,None]
 pcm=np.rint(x*32767)
 assert abs(pcm).max()<32767
 return np.concatenate([pcm.astype('<i2'),np.zeros((gap,2),dtype='<i2')])
metadata=[]
for group,items in groups:
 path=out/('Zulu-R35-'+group+'-AB.wav')
 with wave.open(str(path),'wb') as w:
  w.setnchannels(2);w.setsampwidth(2);w.setframerate(sr)
  w.writeframes(segment(dry).tobytes())
  for typ,_ in items:
   w.writeframes(segment(read(typ+'-NORMAL')).tobytes())
   w.writeframes(segment(read(typ+'-float')).tobytes())
 with wave.open(str(path),'rb') as w:
  assert (w.getframerate(),w.getnchannels(),w.getsampwidth(),w.getnframes())==(sr,2,2,sr*9*(1+2*len(items)))
  data=np.frombuffer(w.readframes(w.getnframes()),dtype='<i2')
  peak=int(abs(data.astype('i4')).max());assert peak<32767
 metadata.append(dict(file=path.name,seconds=9*(1+2*len(items)),peak_pcm16=peak,sha256=sha(path)))
with (work/'mesures.csv').open('w',newline='') as f:
 cw=csv.DictWriter(f,fieldnames=rows[0].keys());cw.writeheader();cw.writerows(rows)
m=dict(gain_common=gain,peak_raw_max=max(peaks),rate=sr,pcm="PCM16 stéréo",slot_s=9,silence_s=1,fade_end_ms=25,files=metadata)
(work/'wav-manifest.json').write_text(json.dumps(m,indent=2,ensure_ascii=False)+'\n')
def fmt(s):return f'{s//60}:{s%60:02}'
lines=["# Zulu R35 — grille d'écoute A/B des 23 pédales FM-1",
 "Les trois exclusivités Bruit!Bruit! (Shimmer, Tape Delay et Retour) ne font pas partie de cette sélection.",
 "Chaque fichier commence par 8 s de WEST sans pédale + 1 s de silence. **A = R33 NORMAL (référence historique)** ; **B = R34 C simple précision expérimental (profil FM1)**, ou vrai noyau C R33 FM1 pour Freeverb/ECHO. Tous les réglages de banc sont 60/60/60/60, mode 0, BPM 120. Aucun changement de preset produit.",
 "Les mêmes quatre extraits R25 authentifiés (FM corrigée, Fold N2, Modal F N2, FM profonde sans correction) sont montés et dupliqués en stéréo, résamplés 44,1 kHz. Tous les extraits ont le même gain de lecture. Pas de compression, limiteur, égalisation ni normalisation par pédale; fondu de montage final 25 ms et 1 s de silence. Les mesures sont faites avant ce montage. Réverbérations longues : audition de 8 s, pas test des queues jusqu'à extinction.",
 "Les références NORMAL et FM1 sont bit-identiques pour 22 pédales sur ce seul réglage/phrase; Freeverb diffère par son historique en int16 (FM1). Le C double R34 est fidèle à FM1 sur ce corpus, mais non admissible temps réel dans le SDK. Les variantes B rejetées antérieurement ne doivent pas être activées même si elles paraissent agradables. L'écoute sera le premier tri, pas une validation physique.",
 "## Choix",
 "Pour chaque pédale : garder le caractère A ? B aussi bon ? préférence A/B, ou réserver à Bruit!Bruit! ? Si A est bon mais B non, optimiser plutôt que supprimer automatiquement.",
 "S = variante simple précision candidate R34 sur tous les essais antérieurs et sur cette phrase; R = C R33 testé isolément; X = variante float précédemment refusée, malgré éventuel passage sur cette phrase. ☑ sur cette phrase = écart B vs profil FM1 sous seuil R34 (max 1 unité PCM16, RMS 0,1 unité), pas d'acceptation subjective.",
 ""]
for group,items in groups:
 lines.append(f'### {group}')
 lines.append('| Pédale | A référence | B FM1 | Statut | Seuil phrase | Votre choix |')
 lines.append('|---|---:|---:|:---:|:---:|---|')
 for rr in [v for v in rows if v['group']==group]:
  typ=rr['key']; st='R' if typ in native else 'S' if typ in prior else 'X'
  lines.append(f"| {rr['pedale']} | {fmt(rr['A_s'])} | {fmt(rr['B_s'])} | {st} | {'oui' if rr['pass_phrase'] else 'non'} | |")
 lines.append('')
lines.extend(["## Limites","Mesures et rendus hôte, pas audio issu du silicium FM-1. Ni automation, ni rappel, STOP, bypass, rack complet, protections ou Redmi exécutés. R34 comporte sept demi-tampons non servis sur le banc global précédent. Les 23 restent candidates. Aucun master ou moteur n'a été changé."])
(out/'Zulu-R35-Grille-ecoute.md').write_text('\n'.join(lines)+'\n',encoding="utf-8")
print("23 comparisons; 46 snippets; 6 groups")
print("normal vs FM1 exact",sum(r['normal_fm1_bit_diff']==0 for r in rows),"; C double vs FM1 exact",sum(r['fm1_double_bit_diff']==0 for r in rows))
print("phrase pass:",sum(r['pass_phrase'] for r in rows),"fail:",[r['key'] for r in rows if not r['pass_phrase']])
print("gain:",gain,"max raw peak:",max(peaks))
print(json.dumps(metadata,ensure_ascii=False))
