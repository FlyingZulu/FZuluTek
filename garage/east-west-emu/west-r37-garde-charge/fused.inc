/* One actual CPU2 dispatch: R35 guarded FX plus the independent Modal right lanes.
 * CPU0 computes left lanes concurrently. Whole-lot guards checked before accept.
 * Garage diagnostic ONLY: no wet mix, no sample delivery, no product routing. */
static r37_meta fused_expected;
static unsigned fused_ready;
int r37_fused_prepare(unsigned b){
 if(quarantine||plat_cpu2_busy()||b>=UINT32_MAX-1u)return 0;
 unsigned note=r37_note(b);if(b%4==0)r37_strike(note);
 r37_controls(b,R37_BLOCK,(b/12)%2);memcpy(working,committed,sizeof working);
 fused_expected=(r37_meta){b+1u,R37_BLOCK,note,0,r37_sum(controls,sizeof controls),r37_sum(working+3,3*sizeof(lane))};
 r37_slot.m=fused_expected;memcpy(r37_slot.c,controls,sizeof controls);memcpy(r37_slot.l,working+3,3*sizeof(lane));
 r37_slot.complete=r37_slot.core=r37_slot.seal=0;fused_ready=1;plat_cpu2_sync();return 1;
}
void r37_fused_work(uint32_t token){r37_worker(token);}
void r37_fused_left(void){
 unsigned note=fused_expected.note;
 for(unsigned i=0;i<R37_BLOCK;i++)subtotal[i]=scalar(0.f);
 for(unsigned mode=0;mode<3;mode++){lane v=working[mode];for(unsigned i=0;i<R37_BLOCK;i++)subtotal[i]=plus(subtotal[i],r37_step(&v,note,mode,controls[i]));working[mode]=v;}
}
int r37_fused_check(void){
 if(!fused_ready||!r37_check(fused_expected)){r37_error++;return 0;}
 r37_jobs++;memcpy(working+3,r37_slot.l,3*sizeof(lane));
 for(unsigned i=0;i<R37_BLOCK;i++){pair a=subtotal[i];for(unsigned mode=3;mode<6;mode++)a=plus(a,r37_slot.term[i][mode-3]);pending[i]=times(a,(pair){1.04f,0x1.47ae148p-25f}).hi;}
 return 1;
}
void r37_fused_commit(void){
 memcpy(committed,working,sizeof committed);memcpy(published,pending,sizeof pending);
 r37_hash_block(R37_BLOCK);r37_blocks++;r37_samples+=R37_BLOCK;fused_ready=0;
}
