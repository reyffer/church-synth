import numpy as np, soundfile as sf, struct
SR = 48000
def load(p):
    x, sr = sf.read(p, dtype='float64', always_2d=True); assert sr == SR
    return x
def db(v): return 20*np.log10(np.maximum(v, 1e-12))
def rms_env(m, win=0.005, hop=0.001):
    w = int(win*SR); h = int(hop*SR)
    n = (len(m)-w)//h
    idx = np.arange(n)[:,None]*h + np.arange(w)[None,:]
    return np.sqrt(np.mean(m[idx]**2, axis=1)), np.arange(n)*hop + win/2
def read_midi(p):
    d = open(p,'rb').read(); fmt,ntr,tpb = struct.unpack('>HHH', d[8:14]); pos=14; tempo=500000
    notes=[]; ccs=[]; on={}
    def vlq(p):
        n=0
        while True:
            b=d[p]; p+=1; n=(n<<7)|(b&0x7f)
            if b<0x80: return n,p
    for _ in range(ntr):
        L=struct.unpack('>I',d[pos+4:pos+8])[0]; p=pos+8; end=p+L; tick=0; rs=None
        while p<end:
            dt,p=vlq(p); tick+=dt; b=d[p]
            if b==0xFF:
                ty=d[p+1]; l,q=vlq(p+2)
                if ty==0x51: tempo=int.from_bytes(d[q:q+l],'big')
                p=q+l; continue
            if b>=0x80: rs=b; p+=1
            st=rs&0xF0
            if st in (0xC0,0xD0): p+=1; continue
            a,c=d[p],d[p+1]; p+=2; t=tick/tpb*tempo/1e6
            if st==0x90 and c>0: on.setdefault(a,[]).append((t,c))
            elif st==0x80 or (st==0x90 and c==0):
                if on.get(a): t0,v=on[a].pop(0); notes.append((t0,t,a,v))
            elif st==0xB0: ccs.append((t,a,c))
        pos=end
    notes.sort(); return notes, ccs
