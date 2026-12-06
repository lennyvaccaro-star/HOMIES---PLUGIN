import numpy as np, scipy.io.wavfile as wf, scipy.signal as sg, sys
SR=44100
rng=np.random.default_rng(11)
def load(f):
    sr,x=wf.read(f); x=x.astype(float)
    if x.ndim>1: x=x.mean(1)
    if x.dtype!=float or abs(x).max()>2: x/=32768.
    if sr!=SR: x=sg.resample_poly(x,SR,sr)
    return x
L=int(19.5*SR)
def fit(x): return np.pad(x,(0,max(0,L-len(x))))[:L]
def humanize(x,cents=14,delay_ms=(5,35)):
    n=len(x); t=np.arange(n)
    # dérive de justesse lente et aléatoire (points tous les ~0.4-1.2 s, lissés)
    k=int(n/SR/0.7)+3; pts=rng.uniform(-1,1,k)*cents
    c=np.interp(t,np.linspace(0,n,k),pts); c=sg.filtfilt(*sg.butter(1,1.5/(SR/2)),c)
    rate=2**(c/1200); pos=np.cumsum(rate)-rate[0]
    d=rng.uniform(*delay_ms)/1000*SR
    pos=pos-d
    y=np.interp(pos,t,x,left=0,right=0)
    return y
def pan(x,p):
    a=(p+1)*np.pi/4; return np.stack([x*np.cos(a),x*np.sin(a)],1)
ir_sr,ir=wf.read('impulse.wav'); ir=ir.astype(float); ir/=abs(ir).max()
if ir.ndim==1: ir=np.stack([ir,ir],1)
if ir_sr!=SR: ir=np.stack([sg.resample_poly(ir[:,c],SR,ir_sr) for c in range(2)],1)
def mix(stems, lead_gain, wet=0.3, copies=2, name='out'):
    acc=np.zeros((L,2)); i=0
    for f,g in stems:
        x=fit(load('stems/'+f)); x/=np.sqrt((x**2).mean())+1e-9
        for c in range(copies):
            p=((i%2)*2-1)*rng.uniform(0.25,0.95); i+=1
            acc+=pan(humanize(x),p)*g*0.05
    rev=np.stack([sg.fftconvolve(acc[:,c],ir[:,c])[:L] for c in range(2)],1)
    rev*=np.sqrt((acc**2).mean()/((rev**2).mean()+1e-12))
    choir=(1-wet)*acc+wet*rev
    lead=fit(load('../real/voice.wav')); lead=lead/ (np.sqrt((lead**2).mean())+1e-9)*0.05
    out=choir+np.stack([lead,lead],1)*lead_gain*1.6
    out/=abs(out).max()/0.89
    wf.write(name+'.wav',SR,(out*32767).astype(np.int16)); print(name)
G=[('men_lead_1.wav',1.0),('men_lead_2.wav',1.0),('men_fifth.wav',0.8),('women_lead.wav',0.9),('women_third_1.wav',0.9),('women_third_2.wav',0.9),('women_fifth.wav',0.75)]
U=[('men_lead_1.wav',1),('men_lead_2.wav',1),('gang_men_3.wav',1),('women_lead.wav',0.9),('gang_women_1.wav',0.9),('gang_women_3.wav',0.9),('gang_women_4.wav',0.9)]
mix(G,0.8,0.35,2,'ai_gospel')
mix(G,0.0,0.35,2,'ai_gospel_choir')
mix(U,0.8,0.25,2,'ai_gang')
