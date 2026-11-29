#!/usr/bin/env python3
"""Measure transients around the soundtrack's132 BPM pulse; quantize cuts to30 fps."""
import json,wave
from pathlib import Path
import numpy as np
from scipy.signal import stft,correlate
ROOT=Path(__file__).resolve().parents[2];HERE=Path(__file__).resolve().parent
music=ROOT/'trailer/southern-grit_short-03.wav'
with wave.open(str(music)) as f:
 rate=f.getframerate();audio=np.frombuffer(f.readframes(f.getnframes()),'<i2').reshape(-1,f.getnchannels()).mean(axis=1)/32768
freq,times,spectrum=stft(audio[:rate*36],fs=rate,nperseg=1024,noverlap=804)
mag=np.abs(spectrum[(freq>70)&(freq<6000)])
flux=np.maximum(0,np.diff(np.log1p(mag*150),axis=1)).sum(axis=0);times=times[1:];flux/=flux.max()
dt=float(np.median(np.diff(times)));corr=correlate(flux,flux,mode='full')[len(flux)-1:];low,high=round(.42/dt),round(.53/dt);raw_period=(np.argmax(corr[low:high])+low)*dt
# Autocorrelation resolves132.17 BPM at this hop size. The repeated grid fits132 BPM.
bpm=round(60/raw_period);period=60/bpm;music_in=3.65;fps=30
counts=[0,4,8,12,16,18,20,24,28,32,36,40,44,48,50,54,58]
beats=[]
for beat in counts:
 target=music_in+beat*period;mask=np.flatnonzero(np.abs(times-target)<=.035)
 index=mask[np.argmax(flux[mask])];detected=float(times[index]);strong=flux[index]>.18
 source=detected if strong else target
 relative=0 if beat==0 else source-music_in;frame=round(relative*fps)
 beats.append({'beat':beat,'source_seconds':source,'timeline_seconds':relative,'frame':frame,'confidence':'measured transient' if strong else 'tempo grid in quieter passage','quantization_ms':(frame/fps-relative)*1000})
result={'music':str(music.relative_to(ROOT)),'music_in_seconds':music_in,'tempo_bpm':bpm,'autocorrelation_bpm':60/raw_period,'fps':fps,'duration_seconds':30,'cuts':beats}
(HERE/'beats.json').write_text(json.dumps(result,indent=2)+'\n')
import matplotlib;matplotlib.use('Agg')
import matplotlib.pyplot as plt
fig,ax=plt.subplots(figsize=(15,3.4));ax.plot(times-music_in,flux,color='#c48236',linewidth=.9)
for b in beats:
 ax.axvline(b['frame']/fps,color='#346b77',alpha=.8,linewidth=.8)
ax.set(xlim=(0,30),ylim=(0,1.05),xlabel='Trailer time (seconds)',ylabel='Musical onset strength',title=f'Roughshod dynamic cut — measured {bpm} BPM pulse and picture cuts');ax.grid(alpha=.15)
fig.tight_layout();fig.savefig(ROOT/'docs/reports/trailer-dynamic-cut/beat-cuts.png',dpi=130)
print(json.dumps({'tempo_bpm':bpm,'cuts':len(beats),'frames':[b['frame'] for b in beats],'maximum_frame_quantization_ms':max(abs(b['quantization_ms']) for b in beats)},indent=2))
