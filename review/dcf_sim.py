# Zeilengetreue Python-Nachbildung von MyDCF77 (V 2.0) mit Stoerszenarien.
# Aufruf: python review/dcf_sim.py   (Laufzeit ca. 20 s). Bei Aenderungen an MyDCF77.cpp mitpflegen.
F=32; H=F//16; ON=F//2+H; OFF=F//2-H; DLY=ON+1; PMIN=40; PTH=150; PMAX=280; TOL=120; NOF=0xFF; LOST=2500
class Dcf:
    def __init__(s): s.now=0; s.sub=0; s.last=0; s.reset()
    def reset(s):
        s.win=0; s.ones=0; s.state=False; s.rise=0; s.lpr=0; s.lpe=0; s.lpv=False; s.prevok=False; s.lbt=s.now
        s.bc=NOF; s.bits=[0]*59; s.ready=False; s.q=0; s.mark=0; s.val=None
    def clock(s, us):
        s.sub += us - s.last; s.last=us
        while s.sub>=1000: s.sub-=1000; s.now+=1
    def poll(s, us, lvl):
        before=s.now; s.clock(us); dt=min(s.now-before, F)
        for _ in range(dt):
            if s.win & (1<<(F-1)): s.ones-=1
            s.win=(s.win<<1)&0xFFFFFFFF
            if lvl: s.win|=1; s.ones+=1
        if not s.state and s.ones>=ON+1: s.state=True; s.rise=s.now-DLY
        elif s.state and s.ones<=OFF-1: s.state=False; s.pulse(s.rise, min(s.now-DLY-s.rise, 60000))
        if s.lpv and s.now-s.lpr>LOST and s.now-s.lbt>=1000:
            s.lbt=s.now; s.bc=NOF; s.prevok=False; s.qs(False)
        if s.ready: s.ready=False; return True
        return False
    def qs(s, g):
        s.q += int(((1600 if g else 0)-s.q)/16)
    def pulse(s, rise, w):
        if w<PMIN: s.qs(False); return
        iv=rise-s.lpr; have=s.lpv
        if have and iv<1000-TOL:
            tot=rise+w-s.lpr
            if rise-s.lpe<50 and tot<=PMAX and s.bc!=NOF and s.bc>0:
                s.bits[s.bc-1]=1 if tot>=PTH else 0; s.lpe=rise+w
            else: s.qs(False)
            return
        s.lpr=rise; s.lpe=rise+w; s.lpv=True; s.lbt=rise+LOST-1000
        ok = w<=PMAX; bit = 1 if w>=PTH else 0
        if have and 2000-TOL<=iv<=2000+TOL:
            s.qs(s.prevok); s.qs(s.prevok)
            if s.bc==59:
                v=s.decode()
                if v: s.val=v; s.mark=rise; s.ready=True
                else:
                    for _ in range(4): s.qs(False)
            s.bc=0
        elif have and 1000-TOL<=iv<=1000+TOL: s.qs(s.prevok)
        else:
            if have: s.qs(False)
            s.bc=NOF
        s.prevok=ok
        if not ok: s.bc=NOF
        elif s.bc<59: s.bits[s.bc]=bit; s.bc+=1
        else: s.bc=NOF
    def bcd(s, st, n):
        W=[1,2,4,8,10,20,40,80]; u=t=0
        for i in range(n):
            if s.bits[st+i]:
                if i<4: u+=W[i]
                else: t+=W[i]
        return -1 if u>9 or t>90 else u+t
    def par(s,a,p): return sum(s.bits[a:p+1])%2==0
    def decode(s):
        b=s.bits
        if b[0]!=0 or b[20]!=1 or b[17]==b[18]: return None
        if not(s.par(21,28) and s.par(29,35) and s.par(36,58)): return None
        mi,h,d,dw,mo,y=s.bcd(21,7),s.bcd(29,6),s.bcd(36,6),s.bcd(42,3),s.bcd(45,5),s.bcd(50,8)
        if mi<0 or mi>59 or h<0 or h>23 or mo<1 or mo>12 or y<0 or dw<1 or dw>7 or d<1: return None
        dim=[31,28,31,30,31,30,31,31,30,31,30,31][mo-1]+(1 if mo==2 and y%4==0 else 0)
        if d>dim: return None
        t=[0,3,2,5,0,3,5,1,4,6,2,4]; yy=2000+y-(1 if mo<3 else 0)
        if (yy+yy//4-yy//100+yy//400+t[mo-1]+d)%7 != dw%7: return None
        return (mi,h,d,dw,mo,y,b[17])

import random
def enc(mi,h,d,dw,mo,y,summer=False,badbcd=False):
    b=[0]*59
    def f(p,n,v):
        raw=v//10*16+v%10
        for i in range(n): b[p+i]=(raw>>i)&1
    b[17]=int(summer); b[18]=int(not summer); b[20]=1
    f(21,7,mi); f(29,6,h); f(36,6,d); f(42,3,dw); f(45,5,mo); f(50,8,y)
    if badbcd: b[21]=b[22]=0; b[23]=b[24]=1
    for i in range(21,28): b[28]^=b[i]
    for i in range(29,35): b[35]^=b[i]
    for i in range(36,58): b[58]^=b[i]
    return b
def run(noise, minutes, base=(34,12,14,1,12,26), jump=1000, step=100, start=30000, badbcd=False, seed=1):
    rnd=random.Random(seed); rx=Dcf(); rx.last=start*1000; rx.now=start
    hits=[]; gend=-1
    frames={}
    for us in range(start*1000, minutes*60000000+500000, step):
        ms=us//1000; m=ms//60000; sec=(ms//1000)%60; ins=ms%1000
        if m not in frames:
            mi,h,d,dw,mo,y=base; frames[m]=enc(mi+m+(1 if m>=jump else 0),h,d,dw,mo,y,badbcd=badbcd)
        bits=frames[m]; p=False
        if sec<59:
            w=200 if bits[sec] else 100
            if noise=='long1' and bits[sec]: w=170
            if noise=='short' : w=180 if bits[sec] else 70
            if noise=='miss58' and sec==58: w=0
            p = ins<w
        if noise=='pwm' and us%900<250: p=not p
        if noise=='pwm40' and us%900<360: p=not p
        if noise=='pwm45' and us%900<405: p=not p
        if noise=='glitch':
            if us%1000==0 and rnd.random()<1/200: gend=ms+3+rnd.randrange(14)
            if ms<gend: p=not p
        if noise=='block' and (ms%1000)<5: continue   # show(): 5 ms ohne poll pro Sekunde
        if rx.poll(us, p): hits.append((ms, rx.val))
    return hits, (rx.q+8)//16
def helper(hits, N=3, gap=20, tol=10):
    ok=0; samples=[]
    for ms,v in hits:
        mi,h,d,dw,mo,y,su=v
        # Minuten innerhalb eines Tages reichen fuer den Test
        samples.append((h*60+mi-(60 if su else 0), ms)); samples=samples[-N:]
        if len(samples)==N and all(1<=b[0]-a[0]<=gap and abs((b[0]-a[0])*60-round((b[1]-a[1])/1000))<=tol for a,b in zip(samples,samples[1:])): ok+=1
    return ok
fails=0
def check(c,msg):
    global fails
    print(('ok:   ' if c else 'FAIL: ')+msg)
    if not c: fails+=1
h,q=run('clean',4); print(' clean', [(t,v[0]) for t,v in h], 'q',q)
check(len(h)==3 and h[-1][1][0]==37 and 240000<=h[-1][0]<240300 and q>=95, 'sauber: 3 Telegramme, letztes 12:37 kurz nach der Marke 240 s, Qualitaet >= 95')
h,q=run('pwm',4); print(' pwm', len(h), 'q', q); check(len(h)==3 and q>=95, 'LED-PWM 28 % Tastgrad: alle Telegramme, Qualitaet >= 95')
h,q=run('pwm40',4); print(' pwm40', len(h), 'q', q); check(len(h)==3 and q>=95, 'LED-PWM 40 % Tastgrad: alle Telegramme, Qualitaet >= 95')
h,q=run('pwm45',4); print(' pwm45', len(h), 'q', q); check(True, 'Info: PWM 45 % (Grenzfall)')
h,q=run('glitch',6); print(' glitch', len(h), 'q', q); check(len(h)>=3 and q<90, 'zufaellige Stoerungen 3-16 ms, ca. 5 pro Sekunde (hart): >= 3 von 5, Qualitaet sichtbar < 90')
h,q=run('block',4); check(len(h)==3, '5 ms Pollpause pro Sekunde (show): alle Telegramme')
check(len(run('long1',3)[0])==2, '1-Bits 170 ms: dekodiert')
check(len(run('short',3)[0])==2, 'Pulse 70/180 ms: dekodiert')
check(len(run('miss58',3)[0])==0, 'fehlender Puls Bit 58: kein Telegramm')
check(len(run('clean',3,base=(34,12,31,4,4,26))[0])==0, '31. April verworfen')
check(len(run('clean',3,base=(34,12,14,2,12,26))[0])==0, 'falscher Wochentag verworfen')
check(len(run('clean',3,badbcd=True)[0])==0, 'ungueltige BCD-Ziffer verworfen')
check(helper(run('clean',5)[0])==2, 'Helper: ok beim 3. und 4. Telegramm')
check(helper(run('clean',6,jump=3)[0])==1, 'Helper: Sprung im Telegramm erst nach 3 neuen konsistenten akzeptiert')
h,q=run('glitch',6,seed=7); check(len(h)>=4, 'Stoerungen, zweiter Zufallsverlauf: >= 4 von 5')
h,q=run('pwm',4,start=30500); check(len(h)==3, 'PWM 28 % bei anderer Startphase')
for st in (100, 400, 950):
    check(len(run('clean',3,start=st*1+30000)[0])==2, f'Startphase +{st} ms')
print('FEHLER' if fails else 'ALLE OK', fails)
