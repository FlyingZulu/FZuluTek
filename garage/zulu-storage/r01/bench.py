#!/usr/bin/env python3
"""Zulu Storage R01: deterministic shared-bus capacity model + local PCM proof.
No FM-1 driver, firmware, audio callback or engine code. Standard Python only.
"""
import csv, hashlib, json, math, os, struct, tempfile, wave
from pathlib import Path
PAGE=4096
BLOCK=256
PROFILES = {
    # rates measured in Flutter on ONE stick, not our hardware; stall injected by bench
    "slow_stage1": (440*1024,437*1024),
    "irq_stage2": (686*1024,717*1024),
    "hypothetical_slow": (200*1024,180*1024),
}
def model(rate, channels, readers, rec_channels, cache, profile, stall_ms, seconds=10):
    """Single serialized 4KiB transactions, earliest starvation/overflow first.
    Ideal prefill, no FS overhead besides effective throughput, fixed speed 1.
    Time is virtual, consumption occurs in blocks, arrivals at command completion.
    Periodic full-bus stalls are injected at each second, not hardware observations.
    A failure is counted; no audio reconfiguration or quality fallback.
    """
    rd,wr=PROFILES[profile]
    per_read=BLOCK*channels*2; per_write=BLOCK*rec_channels*2
    tick=BLOCK/rate
    count=math.ceil(seconds/tick)
    fill=[cache]*readers
    backlog=0
    busy=None
    t=0.; next_stall=1.; pause_until=0.
    misses=lost=0; min_fill=cache if readers else 0; max_backlog=0
    commands=0
    for i in range(count):
        deadline=(i+1)*tick
        while t < deadline-1e-12:
            if busy is None:
                if t>=next_stall-1e-12:
                    pause_until=max(pause_until,next_stall+stall_ms/1000)
                    next_stall+=1
                if t<pause_until:
                    t=min(deadline,pause_until); continue
                choices=[(x/(rate*channels*2),0,j) for j,x in enumerate(fill) if cache-x>=PAGE]
                if rec_channels and backlog>=PAGE:
                    choices.append(((cache-backlog)/(rate*rec_channels*2),1,-1))
                if not choices:
                    t=deadline; continue
                _,kind,j=min(choices)
                finish=t+PAGE/(wr if kind else rd)
                # Stall beginning during a command extends that command.
                while next_stall < finish:
                    finish+=stall_ms/1000; next_stall+=1
                busy=(finish,kind,j)
            finish,kind,j=busy
            if finish>deadline:
                t=deadline; continue
            t=finish; busy=None; commands+=1
            if kind: backlog=max(0,backlog-PAGE)
            else: fill[j]=min(cache,fill[j]+PAGE)
        for j in range(readers):
            if fill[j]<per_read: misses+=1
            fill[j]=max(0,fill[j]-per_read)
        if rec_channels:
            backlog+=per_write
            if backlog>cache:
                lost+=backlog-cache; backlog=cache
        if readers: min_fill=min(min_fill,*fill)
        max_backlog=max(max_backlog,backlog)
    demand=rate*2*(channels*readers+rec_channels)
    util=rate*2*(channels*readers/rd+rec_channels/wr)
    return dict(rate=rate,channels=channels,readers=readers,rec_channels=rec_channels,
                cache_per_stream_B=cache,cache_total_B=cache*(readers+bool(rec_channels)),
                profile=profile,stall_ms=stall_ms,demand_Bps=demand,
                ideal_bus_util_pct=round(100*util,2),read_underrun_blocks=misses,
                write_lost_bytes=lost,min_read_buffer_B=min_fill,max_write_buffer_B=max_backlog,
                commands=commands,result="PASS_MODEL" if not misses and not lost else "FAIL_MODEL")

def sha(path): return hashlib.sha256(path.read_bytes()).hexdigest()
def pcm_test():
    """Actual local WAV I/O; no audio device. Source generated for this test only.
    Chunked copy, exact raw bytes, explicit refusal of master overwrite,
    partial recording not published after simulated medium loss."""
    with tempfile.TemporaryDirectory() as td:
        root=Path(td); master=root/"master.wav"; dest=root/"take.wav"
        n=48000*6+137
        payload=b"".join(struct.pack("<h", (i*7919)%65536-32768) for i in range(n))
        with wave.open(str(master),"wb") as w:
            w.setparams((1,2,48000,0,"NONE","not compressed")); w.writeframes(payload)
        before=sha(master)
        def record(src,dst,fail_after=None):
            if dst.exists() or src.resolve()==dst.resolve(): raise FileExistsError(dst)
            partial=dst.with_suffix(".partial")
            # exclusive create, commit with hardlink exclusive on local POSIX filesystem
            with partial.open("xb") as o, wave.open(str(src),"rb") as r, wave.open(o,"wb") as w:
                w.setparams(r.getparams())
                blocks=0
                while data:=r.readframes(2048):
                    if fail_after is not None and blocks==fail_after: raise OSError("simulated removal")
                    w.writeframesraw(data); blocks+=1
                w.close(); o.flush(); os.fsync(o.fileno())
            os.link(partial,dst); partial.unlink()
        record(master,dest)
        with wave.open(str(dest),"rb") as r:
            assert r.getparams()[:4]==(1,2,48000,n) and r.readframes(n)==payload
        for src,dst in [(master,master),(master,dest)]:
            try: record(src,dst)
            except FileExistsError: pass
            else: raise AssertionError("overwrite accepted")
        abort=root/"interrupted.wav"
        try: record(master,abort,3)
        except OSError: pass
        else: raise AssertionError("fault missing")
        assert not abort.exists() and abort.with_suffix(".partial").exists()
        assert sha(master)==before
        return {"source_frames":n,"pcm_bytes":len(payload),"source_sha256":before,
                "copy_sha256":sha(dest),"pcm_exact":True,"overwrites_rejected":2,
                "interrupted_final_absent":True,"master_unchanged":True,
                "scope":"local POSIX file semantics; not FAT/USB power-loss atomicity"}

def main():
    rows=[]
    for rate in (44100,48000):
        for ch in (1,2):
            for readers in (1,2,4):
                for rec in (0,1,2):
                    for cache in (8192,16384,32768):
                        for profile in PROFILES:
                            for stall in (0,40,100):
                                rows.append(model(rate,ch,readers,rec,cache,profile,stall))
    assert len(rows)==972
    assert model(44100,1,1,0,8192,"irq_stage2",0)["result"]=="PASS_MODEL"
    assert model(48000,2,4,2,32768,"hypothetical_slow",0)["result"]=="FAIL_MODEL"
    with open("measurements.csv","w",newline="") as f:
        w=csv.DictWriter(f,fieldnames=rows[0]); w.writeheader(); w.writerows(rows)
    summary={"cases":len(rows),"pass_model":sum(r["result"]=="PASS_MODEL" for r in rows),
             "fail_model":sum(r["result"]=="FAIL_MODEL" for r in rows),
             "pcm_local":pcm_test(),
             "selected":[r for r in rows if r["rate"]==48000 and r["cache_per_stream_B"]==16384
                         and r["profile"]=="irq_stage2" and r["stall_ms"] in (0,40)
                         and r["readers"]==4 and r["rec_channels"] in (0,2)]}
    Path("summary.json").write_text(json.dumps(summary,indent=2)+"\n")
    print(json.dumps(summary,indent=2))

if __name__=="__main__": main()
