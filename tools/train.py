"""Fit three cascaded nonlinear FIR stages to a 44.1 kHz DI and on-axis SM57."""
import numpy as np, pathlib, sys, wave, time
from numpy.fft import rfft as fft, irfft as ifft
def read(n):
    with wave.open(str(root/(n+'.wav'))) as w:
        assert (w.getframerate(), w.getsampwidth(), w.getnchannels())==(44100,2,1)
        return np.frombuffer(w.readframes(w.getnframes()),dtype='<i2').astype('f')/32768
def hp(freq,L):
    x=np.arange(L)
    p=np.exp(-freq*2*np.pi/44100)
    y=p**x*(p-1)
    y[0]+=1
    return y
def lp(freq,L):
    x=np.arange(L)
    p=np.exp(-freq*2*np.pi/44100)
    return p**x*(1-p)
def conv(x,y,n):
    return np.convolve(x,y)[:n]
def forwards(X, w, bias, nz):
    u=ifft(X*fft(w,n=n))
    v=np.tanh(u+bias)
    return fft(v-np.tanh(bias)+nz*u),v,u
def back(X,dZ,v,u,bias,nz,w):
    dz=ifft(dZ)
    dv=dz*(1-v*v)
    du=fft(dv+nz*dz)
    bgrad=np.sum(dv-(1-np.tanh(bias)**2)*dz)
    ngrad=np.sum(dz*u)
    wgrad=ifft((du*X.conj()).sum(axis=0))[:len(w)]
    return du*fft(w,n=n).conj(),wgrad,bgrad,ngrad
def smooth(P,r):
    return np.convolve(np.pad(P,r,'reflect'),np.hanning(2*r+1)/r,'valid')
def model(X, p):
    w1,w2,w3=p[:L],p[L:2*L],p[2*L:3*L]
    b1,b2,b3,n1,n2,n3=p[-6:]
    V,v,u=forwards(X,w1,b1,n1)
    Z,z,w=forwards(V,w2,b2,n2)
    Q,q,k=forwards(Z,w3,b3,n3)
    return Q,V,(v,u,z,w,Z,q,k)
def initial(i):
    w1=conv(hp([228,230,200][i],L),lp(5000,L),L)*[3.3,5,4][i]
    w2=conv(hp(90,L),lp(2800,L),L)*3.2
    w3=conv(hp(66,L),lp(3400,L),L)*3.2
    return np.r_[w1*.55,w2*.68,w3,0.0,0.0,0.0,0.08,0.10,0.04].astype('f')
def sample(starts):
    index=np.asarray(starts)[:,None]+np.arange(n)
    return fft(x[index]),fft(y[index]*window)
def train(seed,steps):
    rng=np.random.default_rng(seed)
    P=initial(idx)
    m=r=0.
    # Decaying tap prior and a common step scale for all three clipping stages
    lr=.017/(1+(np.arange(L)/9)**1.19)
    lr=np.r_[lr,lr,lr,.014,.014,.014,.005,.005,.005].astype('f')
    # Monitor a separate validation excerpt. Gradients only use audio before 56 s.
    xv,yv=sample(np.arange(59*fs,67*fs-n+1,n))
    hwin=np.zeros(n,'f');hwin[:1850]=1;hwin[1100:1850]=np.hanning(1500)[750:]
    hwin[:6]=np.linspace(0,1,6)
    t=time.time()
    for iteration in range(steps+1):
        sel=rng.integers(start,56*fs-n,7)
        X,Y=sample(sel)
        Z,V,(v,u,z,w,T,q,k)=model(X,P)
        W=fft(ifft(Z)*window)
        # Least-squares projection onto a causal common loudspeaker and microphone path
        C=(Y*W.conj()).mean(axis=0)
        A=(abs(W)**2).mean(axis=0)
        smoothing=min(.975,iteration/(iteration+3.0))
        if iteration==0: c,a=C,A
        else: c,a=c*smoothing+C*(1-smoothing),a*smoothing+A*(1-smoothing)
        H=fft(ifft(c/(a+2e-2))*hwin)
        err=W*H-Y
        dZ=fft(ifft(err*weights*H.conj())*window)
        b1,b2,b3,n1,n2,n3=P[-6:]
        dT,dw3,db3,dn3=back(T,dZ,q,k,b3,n3,P[L*2:3*L])
        dV,dw2,db2,dn2=back(V,dT,z,w,b2,n2,P[L:2*L])
        _,dw1,db1,dn1=back(X,dV,v,u,b1,n1,P[:L])
        g=np.r_[dw1,dw2,dw3,db1,db2,db3,dn1,dn2,dn3].astype('f')/n
        m=.90*m+.10*g
        r=.98*r+.02*g*g
        if iteration%100==0 or iteration==steps:
            vv,_,_=model(xv,P)
            pred=fft(ifft(vv)*window)*H
            e=abs(pred-yv)**2
            esr=(e.sum()/(abs(yv)**2).sum())
            werr=(e*weights).sum()/((abs(yv)**2)*weights).sum()
            print(idx,iteration,round(time.time()-t,1),'ESR %.4f  spec %.4f'%(esr,werr),P[-6:].round(4),np.std(u).round(2),np.std(w).round(2),flush=True)
            np.savez(out/('triple%d.npz'%idx),p=P,h=ifft(H)[:1850],esr=esr)
        P-=lr*m/(np.sqrt(r)+1e-8)*(.08+.92*np.cos(np.pi*.5*iteration/steps)**1.4)
        P[-3:]=np.clip(P[-3:],0,.25)
fs=44100
n=16384
L=512
window=np.hanning(n).astype('f')
names=[['5150 GTR 2 DI','5150 GTR 2 ON','5150 GTR 2 OFF'],['Blackstar GTR 2 DI','Blackstar GTR 2 ON','Blackstar GTR 2 Off'],['Bass Di-01','Bass Amp']]
if __name__=="__main__":
    root=pathlib.Path(sys.argv[1])
    out=pathlib.Path(sys.argv[2])
    out.mkdir(parents=True,exist_ok=True)
    idx=int(sys.argv[3])
    start=fs*[8,14,9][idx]
    x=read(names[idx][0])*10
    y=read(names[idx][1])*20
    assert len(x)==len(y)
    Y=fft(y[start:56*fs][:((56*fs-start)//n)*n].reshape(-1,n)*window)
    A=smooth((abs(Y)**2).mean(axis=0),32)
    weights=(np.max(A)/(A+.001*np.max(A)))**.55
    weights=(weights/np.mean(weights)*20).astype('f')
    train(728,int(sys.argv[4]))
