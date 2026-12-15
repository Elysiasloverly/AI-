"""Original Baka one-shots. Deterministic offline synthesis with NumPy; no sample packs."""
import sys,math,wave,json,csv,hashlib
import numpy as np
from pathlib import Path
R=48000
root=Path(sys.argv[1])
bank=root/'WAV'
tau=math.tau
def db(x):return round(20*np.log10(max(1e-12,x)),2)
def rms(x):return float(np.sqrt(np.mean(x*x)))
def filt(x,lo=38,hi=11500,q=3):
    n=len(x)
    f=np.maximum(1.,np.fft.rfftfreq(n,1./R))
    return np.fft.irfft(np.fft.rfft(x)*((1+(lo/f)**(2*q))*(1+(f/hi)**(2*q)))**(-.5),n=n)
def put(path,x):
    path.parent.mkdir(exist_ok=True,parents=True)
    assert np.isfinite(x).all() and abs(x).max()<.98
    with wave.open(str(path),'wb') as w:
        w.setparams((1,2,R,0,'NONE','NONE'))
        w.writeframes(np.rint(x*32767).astype('<i2').tobytes())
class Voice:
    def __init__(s,seconds,seed,variant):
        s.g=np.random.default_rng(seed+variant*7771)
        s.u=s.g.uniform
        s.x=np.zeros(round(seconds*R))
        s.k=[1,.957,1.042][variant]
        s.r=[1,1.079,.93][variant]
    def add(s,at,x):
        i=int(R*at); a=min(len(s.x)-i,len(x))
        if a>0:s.x[i:i+a]+=x[:a]
    def env(s,d,a):
        t=np.arange(round(R*(d*6.6+a*3.)))/R
        return t,(-np.expm1(-t/max(.0004,a)))*np.exp(-t/d)
    def gl(s,at,f,b,d,v,a=.001,bend=.38,fm=0,grain=0):
        t,e=s.env(d*s.r,a)
        hz=s.k*(b+(f-b)*np.exp(-t/(d*bend)))
        if grain:hz*=1+grain*np.sin(t*81+s.u(0,6))+.4*grain*np.cos(122*t)
        p=tau/R*np.cumsum(hz)
        s.add(at,v*e*np.sin(p+fm*np.sin(p*2.012)*np.exp(-t/(d*.55))))
    def air(s,at,lo,hi,d,v,a=.002,f=0,b=0,flutter=0):
        t,e=s.env(d*s.r,a)
        y=filt(s.g.normal(size=len(t)),lo*s.k,hi*s.k)
        y=y/(rms(y)+1e-8)
        if f:y*=np.cos(tau/R*np.cumsum(s.k*(b+(f-b)*np.exp(-t/d))))*1.35
        if flutter:y*=.67+.33*np.cos(tau*flutter*t+.42*np.sin(t*32))
        s.add(at,v*e*y)
    def ring(s,at,f,d,v,mode='glass',a=.0017):
        partials={'glass':[(1,1),(2.009,.3),(2.746,.38),(4.16,.17),(5.34,.06)],
            'bell':[(.5,.13),(1,1),(1.006,.38),(1.505,.3),(2.398,.3),(3.06,.18),(4.94,.12)],
            'wood':[(1,1),(1.55,.4),(2.38,.4),(2.81,.19),(4.32,.09)],
            'silk':[(1,1),(2.004,.31),(2.996,.2),(4.025,.13),(5.012,.05)],
            'bronze':[(.5,.34),(1,1),(1.009,.67),(1.45,.48),(1.992,.49),(2.92,.3),(3.79,.28),(5.8,.17),(7.1,.075)]}
        for ratio,gain in partials[mode]:
            if f*ratio>10600:continue
            s.gl(at,f*ratio*1.022,f*ratio,d/(.91+.24*ratio),v*gain,a,bend=.09)
    def drum(s,at,f,v,d=.084):
        s.gl(at,2.25*f,f,d,v,.001,.126,.38)
        s.gl(at+.002,f*2.6,f*1.48,d*.54,v*.44,.001,.26)
        s.air(at,94,620,d*.69,v*.3)
        s.air(at,780,3550,.012,v*.13)
    def rush(s,at,f,b,d,v):
        s.air(at,75,430,d*.84,v,.22*d,f,b,9)
        s.air(at,450,5500,d*.6,v*.25,.08*d,flutter=17)
        s.gl(at,f*.71,b*.67,d*.71,v*.085,.08*d,.87,.1,.08)
    def fleck(s,at,span,n,f,v,kind='glass'):
        for i in range(n):
            k=(i+s.u(.06,.92))/n
            pos=at+span*k
            h=f*s.u(.71,1.58)
            amp=s.u(.47,1.)*(1-.56*k)*v
            s.ring(pos,h,s.u(.012,.059),amp,kind)
            s.air(pos,1300,6200,.006,amp*.32)
    def crack(s,at,lo,hi,v):
        for j in range(4):
            s.air(at+.004*j**1.5,lo*s.u(.65,1.03),hi,s.u(.003,.012),v/(j+1)**.65,.00045)
    def phrase(s,notes,d,v,mode):
        for at,f,g in notes:s.ring(at,f,d,g*v,mode)
    def gust(s,at,length,center,band,peak,gain,shimmer=0):
        # Noise through several overlapping resonators. Wind crests travel through the bands.
        t=np.arange(int(length*R))/R
        k=t/length; end=np.minimum(k/peak,(1-k)/(1-peak))
        for j in range(6):
            tilt=j/5
            h=center*(band/center)**tilt*s.k
            y=filt(s.g.normal(size=len(t)),.64*h,h*1.52)
            u=.07+tilt*.18
            bump=np.exp(-((k-peak-(tilt-.5)*.38)/(u+.06))**2)
            buf=y/rms(y)*bump
            if shimmer:buf*=.58+.42*np.cos(tau*(shimmer+j*1.92)*t+s.u(0,6))
            s.add(at,buf*gain*end**.74*(1-.36*tilt))
    def sheen(s,at,d,f,v,n=14):
        # Small beating modes drift apart as the resonance releases.
        for j in range(n):
            h=f*s.u(.86,1.36)*s.k
            t,e=s.env(d*s.u(.62,1.35),.005+s.u(0,.025))
            s.add(at+s.u(0,.024),e*v*np.sin(tau*h*t+s.u(0,6))*(.58+.42*np.sin(36*t+s.u(0,6)))/np.sqrt(n))
    def finish(s,loud,space):
        # A mono set of sparse early reflections, tailored to each voice.
        y=s.x.copy()
        for i in range(17):
            delay=.014+.009*i+s.u(-.004,.004)
            a=int(delay*R)
            if a<len(y):y[a:]+=s.x[:-a]*(space*s.u(-1,1)*np.exp(-delay/.093))
        y=filt(y,37,10000)
        y-=np.mean(y)
        for n,end in [(43,0),(min(int(len(y)/4),1450),1)]:
            window=np.sin(np.linspace(0,np.pi*.5,n))**2
            if end:y[-n:]*=window[::-1]
            else:y[:n]*=window
        def power(x):
            q=np.pad(x*x,(0,2400-len(x)%2400)).reshape(-1,2400).mean(1)
            return np.sqrt(max(q))
        target=10**(loud/20)
        y*=target/max(1e-8,power(y))
        y=.71*np.tanh(y/.71)
        y*=min(target/power(y),.69/max(abs(y)))
        return y

# Keys also serve as stable, language-independent Unreal lookup names.
clips=[]; samples={}
def save(s,key,label,variant,stem,group,level,space=.12):
    y=s.finish(level,space)
    name=stem+('_%02d'%(variant+1) if variant>=0 else '')
    path=bank/group/(name+'.wav')
    put(path,y)
    samples[key,max(variant,0)]=y
    clips.append(dict(key=key,label=label,name=name,group=group,take=variant+1 if variant>=0 else 1,
        duration=round(len(y)/R,4),peak=db(max(abs(y))),rms=db(rms(y)),sha256=hashlib.sha256(path.read_bytes()).hexdigest()))
players=[
('Projectile','冰符 · 寒弹','SFX_Ofuda_IceSpike',.31,-19.4),
None,  # Preserve seed positions. The orbiting Silver Blade has no sound.
('Talisman','灵符 · 归心','SFX_OfudaReturn',.49,-21.2),
('FrostBlade','冰刀 · 霜月','S_FrostMoonSlash',.68,-16.5),
('Rocket','冰焰 · 陨星','SFX_Hakkero_Fireball',.55,-18.2),
('Mortar','冰符 · 霜玉','SFX_YinYang_IceMortar',.45,-18.5),
('Laser','星符 · 流光','SFX_MasterSpark_Laser',.46,-19.6),
('HellTower','月符 · 凝辉','SFX_Onbashira_FlameBeam',.39,-21.2)]
for i,entry in enumerate(players):
    if not entry:continue
    key,label,stem,dur,lv=entry
    for v in range(3):
        s=Voice(dur,350+i*69,v)
        if i==0:
            s.crack(0,1400,6300,.28);s.gl(.002,2120,1530,.025,.12,.001,.65,.46)
            s.ring(.008,1396,.039,.24);s.rush(0,1900,480,.06,.29)
            s.drum(0,182,.29,.031);s.fleck(.026,.081,6,2650,.18)
            s.gust(.007,.141,5600,1350,.32,.307);s.sheen(.03,.046,2770,.21)
        if i==2:
            for j in range(4):
                z=.012*j**1.28;s.crack(z,670,4400,.32-.035*j)
            s.gust(.003,.183,550,5200,.28,.32,21);s.ring(.016,587.33,.067,.42,'silk')
            s.ring(.053,880,.066,.26,'wood');s.air(.096,200,1600,.076,.24,.032,flutter=32)
            s.gust(.119,.255,2350,443,.35,.122,13);s.sheen(.105,.084,1030,.096)
        if i==3:
            s.rush(0,680,3600,.073,.67);s.crack(.028,1300,7200,.49);s.drum(.036,114,.9,.084)
            s.gust(0,.319,2250,354,.22,.39);s.sheen(.053,.135,2610,.26)
            s.ring(.034,1046.5,.115,.31,'glass');s.ring(.055,1568,.108,.2)
            s.gust(.063,.447,3940,160,.21,.31);s.fleck(.072,.285,21,2210,.294)
            s.air(.125,250,3300,.129,.18,.043,flutter=14)
        if i==4:
            s.drum(.004,86,1.1,.125);s.rush(0,970,295,.153,.77)
            s.gust(.002,.372,170,1620,.25,.53,17);s.gl(.007,195,82,.099,.54,.003,.53,1.06,.067)
            s.air(.016,600,4400,.094,.33,.011,flutter=28);s.fleck(.049,.124,7,1700,.16)
        if i==5:
            s.drum(0,88,1.32,.094);s.ring(.002,282,.042,.42,'wood')
            s.rush(.016,395,1730,.098,.56);s.gl(.009,404,636,.078,.086,.005,1.58);s.sheen(.041,.101,1340,.3)
            s.ring(.06,1318,.081,.165);s.fleck(.056,.128,5,1640,.108)
        if i==6:
            s.gust(0,.293,2200,269,.15,.342,37);s.air(0,1250,5750,.034,.21)
            s.gl(0,232,163,.118,.46,.004,.65,1.38,.022)
            for j,f in enumerate([1046.5,1058,1568,2093,3140]):
                s.gl(.005+j*.002,1.183*f,.985*f,.098,.176/(1.+j*.23),.004,.22,.35,.004)
            s.sheen(.023,.076,3150,.123)
        if i==7:
            # A soft rising fifth and an answering overtone for the repeating lunar lock.
            s.gl(0,196,330,.084,.35,.006,.41,.27)
            s.gl(.004,878,660,.080,.16,.006,.36,.18)
            s.gl(.008,443,661.8,.075,.17,.004,.46)
            s.ring(.012,988,.055,.066,'silk',.004)
            s.air(.002,480,2100,.046,.066,.005)
            s.sheen(.026,.061,2110,.048)
        save(s,key,label,v,stem,'Player',lv)
enemies=[
('Danmaku','通用弹幕',.225,498,1270,330),
('Assault','突进',.225,145,522,123),
('Cannoneer','重炮',.35,73,740,180),
('Juggernaut','重装',.338,90,277,466),
('Marksman','精准射击',.273,376,2240,684),
('Orbiter','环绕',.315,361,612,1217),
('Repeater','连射',.153,278,1370,355),
('Rifleman','直射',.21,190,820,250),
('Ringcaster','环形弹幕',.405,329,1440,395),
('Scatterer','散射',.26,261,1950,640),
('ShockPillar','震荡柱',.385,96,213,1590),
('Shotgunner','近距散射',.267,111,840,164),
('Skirmisher','游击',.21,349,1320,433),
('Sniper','狙击',.31,220,2620,286)]
for i,(key,label,dur,f,h,b) in enumerate(enemies):
    for v in range(2 if i else 1):
        s=Voice(dur,8130+33*i,v)
        s.drum(.001,f,.61 if f>282 else 1.02,dur*.19)
        s.rush(0,h,b,dur*.22,.49)
        if i in (1,3,11):
            s.crack(.002,340,2400,.56)
            s.ring(.009,f*1.7,dur*.15,.48,'wood')
            s.air(.02,87,971,dur*.16,.46,.003,flutter=22)
        elif i in (0,5,8):
            s.ring(0,f*1.23,dur*.23,.45,'silk')
            s.gl(.008,h,b,dur*.234,.52,.006,.78,.5)
            if i==8:s.ring(.044,987,.062,.225,'bell')
        elif i in (2,10):
            s.air(0,60,880,.066,.48)
            s.gl(.01,h,b,.073,.6,.003,.98,1.1)
            s.ring(.017,f*2.01,.094,.42,'bronze')
        else:
            s.crack(0,817,3850,.37);s.gl(.001,h,b,dur*.141,.16,.001,.61,.56);s.gust(0,dur*.71,2350,335,.21,.23)
            if i in (4,13):s.ring(.011,1046 if i==4 else 1175,.065,.21,'glass')
            if i==9:s.fleck(.01,.07,6,1200,.21,'wood')
            if i==6:s.air(.022,760,2240,.013,.34,.001)
        save(s,'Enemy_'+key,'敌方 · '+label,v if i else -1,'SFX_Enemy_'+key,'Enemies',-21.1 if i in (2,3,8,10,13) else -22.6,.075)

feedback=[
('UIHover','界面 · 悬停',.089,-24.3),('UIConfirm','界面 · 确认',.193,-20.7),
('Dash','冲刺',.37,-17.8),('Experience','经验结晶',.157,-22),('Coin','金币',.202,-20.8),
('ShieldBreak','护甲破裂',.509,-16.4),('LevelUp','升级',.988,-17.3),
('Revive','复活',1.32,-17.5),('Hurt','生命受损',.262,-17.8),
('SpiritDefeat','退治 · 普通',.222,-20.6),('BossSealResolve','退治 · 首领',1.84,-15.8)]
for i,(key,label,dur,lv) in enumerate(feedback):
    s=Voice(dur,4678+i*103,0)
    if i==0:
        s.air(0,370,4650,.009,.19);s.ring(0,1174.66,.014,.43,'wood');s.ring(.006,880,.015,.21,'silk')
    if i==1:
        s.crack(0,410,4210,.16);s.ring(0,587.33,.025,.47,'wood')
        s.ring(.021,1174.66,.034,.31,'silk');s.ring(.035,1760,.021,.14,'glass')
    if i==2:
        s.air(0,76,630,.074,.75,.009);s.gust(0,.251,1840,146,.24,.615);s.drum(0,98,.82,.071)
        s.air(.034,1300,7600,.043,.24,.007);s.rush(.042,976,183,.076,.34)
    if i==3:
        s.gl(0,730,1318.5,.032,.49,.001,.57)
        s.ring(.012,1568,.024,.15,'silk');s.air(0,1350,3500,.007,.1)
    if i==4:
        s.ring(0,988,.026,.44,'bell')
        s.ring(.031,1480,.044,.34,'glass');s.air(.031,1300,4900,.013,.17)
    if i==5:
        s.crack(0,1240,6500,.56);s.drum(0,116,1.2,.087)
        s.sheen(.039,.087,2680,.42);s.gust(.001,.154,1850,410,.19,.44)
        s.fleck(.012,.26,21,1960,.44);s.air(0,250,2970,.054,.5)
    if i==6:
        s.phrase([(0,587.33,1),(.076,739.99,.89),(.142,880,1.),(.211,1318.51,.84),(.227,293.66,.59)],.165,.5,'silk')
        s.ring(.209,1174.66,.19,.186,'bell');s.rush(.0,430,2590,.15,.192)
        s.fleck(.237,.32,10,2620,.071)
    if i==7:
        s.gust(0,.915,210,3010,.41,.212);s.gl(0,158,587,.314,.206,.07,1.27)
        s.phrase([(.017,293.66,.75),(.14,440,.91),(.24,587.33,.9),(.36,880,.58),(.47,1174.66,.34)],.284,.48,'bell')
        s.fleck(.41,.425,16,2080,.069)
    if i==8:
        s.drum(0,81,1.1,.051);s.gl(0,392,89,.073,.7,.001,.35,1.37)
        s.crack(0,360,2260,.63);s.air(.006,160,1030,.04,.33)
    if i==9:
        s.ring(0,493.88,.028,.38,'wood');s.rush(0,878,190,.053,.19)
        s.ring(.014,987.77,.049,.2,'silk');s.air(.009,970,4230,.011,.18)
    if i==10:
        s.drum(.002,61,1.3,.196);s.gust(0,.778,185,1622,.16,.364);s.ring(0,146.83,.48,.49,'bronze')
        s.rush(.007,2190,154,.203,.58)
        s.phrase([(.086,293.66,.92),(.199,440,.86),(.275,587.33,.88),(.466,880,.55),(.481,1174.66,.28)],.353,.42,'bell')
        s.fleck(.13,.63,24,1890,.17)
    save(s,key,label,-1,'SFX_'+key,'Feedback',lv,.195 if dur>.8 else .086)

boss=[
('BossWarning','术式预警',.694,294),('RollingBall','滚动冰球',.783,77),
('Beam','追踪光束',.88,196),('Meteor','陨星落地',.94,62),
('FlameWave','烈焰波',.761,98),('IceSpike','追足冰棘',.606,164),
('HealAura','治愈光环',1.15,392),('GoldenWard','金色结界',1.238,220),
('SkyfirePillar','天火降柱',1.053,73),('CrossfireOrb','交叉光球',.584,247),
('FrozenRevival','冰封复苏',1.347,330),('AstralCrown','十六星坠 · 星仪蓄力',1.582,294),
('AstralFall','十六星坠 · 单星坠落',.437,113),('VoidPrison','虚空牢笼',1.103,82)]
for i,(key,label,dur,f) in enumerate(boss):
    s=Voice(dur,2389+22*i,0)
    if i==0:
        s.ring(.002,440,.122,.63,'bronze')
        s.ring(.115,660,.161,.41,'bell');s.gust(.008,.483,178,1594,.39,.255);s.sheen(.087,.128,1350,.129)
    elif i in (1,3,4,8,13):
        s.drum(.001,f,1.22,.17);s.air(.004,56,786,.19,.64,.008,flutter=9+i)
        s.ring(.008,f*1.53,.27,.33,'bronze',.006)
        if i==1:
            for j in range(5):s.drum(.084+j*.132,85+j*4,.6-.08*j,.043)
            s.fleck(.018,.56,17,985,.23,'wood')
        if i==3:
            s.crack(.001,450,4600,.88);s.rush(.031,1560,110,.165,.77);s.fleck(.064,.42,24,1560,.25)
        if i==4:
            s.rush(0,430,2310,.17,.64);s.rush(.078,1340,139,.17,.62)
            for j in range(27):s.crack(s.u(.025,.412),1400,5410,.099)
        if i==8:
            s.gust(.021,.69,2530,109,.17,.71);s.gl(0,302,92,.21,.74,.002,.17,.92);s.rush(.01,2240,267,.27,.72)
            s.drum(.076,55,1.4,.19);s.ring(.089,196,.19,.33,'bronze')
        if i==13:
            s.gl(.007,487,53,.234,.67,.01,.85,1.49,.032)
            for j in range(4):s.ring(.033*j,247+3*j,.23,.244,'bronze')
            s.air(.042,90,1110,.245,.31,.018,flutter=12)
    elif i in (2,9):
        s.gust(0,.304,2590,210,.19,.46);s.gl(0,580,253,.17,.43,.003,.45,1.6,.033)
        s.drum(.024,f*.57,.88,.097);s.rush(.018,2810,379,.135,.73)
        if i==2:
            s.air(.051,170,2040,.239,.61,.025,flutter=27)
            for j in (1,1.017,1.51):s.gl(.008,j*702,j*274,.202,.25,.013,1.18,1.23,.033)
        else:s.ring(.024,784,.092,.34,'glass');s.fleck(.011,.24,11,1140,.162)
    elif i in (5,12):
        s.drum(0,f*.75,.96,.086);s.crack(.002,990,5210,.56)
        s.fleck(.023,dur*.58,14 if i==5 else 7,1870,.295)
        if i==5:
            s.rush(.011,517,1975,.105,.54)
            s.ring(.032,1320,.105,.37,'glass')
            s.sheen(.024,.105,2180,.44);s.gust(0,.24,278,3260,.27,.53)
        else:
            s.drum(.005,66,1.15,.128);s.gust(.006,.289,340,1760,.16,.41)
            s.ring(.031,1480,.072,.197,'bell');s.sheen(.028,.084,2310,.216)
    elif i in (6,7,10,11):
        s.gust(0,.615,287,2010,.34,.178)
        if i==6:s.phrase([(0,392,1),(.071,587,.8),(.164,880,.54),(.3,1175,.39)],.249,.4,'silk')
        if i==7:
            s.ring(0,220,.28,.56,'bronze');s.ring(.037,659.25,.257,.26,'bell')
            s.gl(.015,143,442,.146,.27,.003,.66);s.crack(0,620,3831,.2)
        if i==10:
            s.phrase([(0,329.63,1),(.093,493.88,.85),(.25,740,.64),(.44,988,.5)],.27,.35,'glass')
            s.fleck(.03,.655,27,2331,.144);s.ring(.08,165,.359,.395,'bronze')
        if i==11:
            s.ring(.01,147,.52,.29,'bronze')
            for j,h in enumerate([294,440,587.33,660,880,1174.66,1320,1760]):
                s.ring(.131*j-.004*j*j,h,.214,.33-.021*j,'bell')
            s.fleck(.05,1.14,26,2100,.095);s.gl(.057,160,666,.441,.13,.095,1.3)
    save(s,key,label,-1,'SFX_Boss_'+key,'Boss',-19.2 if i in (0,5,9,12) else -16.3,.184)
# Two short audition mixes. Original one-shots stay at their authored levels.
def reel(name,seq):
    times=[];z=np.zeros(round((max(q[0]+len(samples[q[1],q[2]])/R for q in seq)+.12)*R))
    for off,key,take,gain in seq:
        i=round(off*R); y=samples[key,take]; z[i:i+len(y)]+=gain*y
        times.append([off,key,take+1])
    z=.84*np.tanh(z*1.04)
    put(root/(name+'.wav'),z)
    return times
solo=[(.10,'FrostBlade',0,1.0),(.96,'FrostBlade',1,.83),(1.65,'Talisman',0,1.),(2.33,'Projectile',0,.9),
      (2.57,'Projectile',1,.9),(2.81,'Projectile',2,.88),(3.37,'Laser',0,1.),(4.,'HellTower',1,1.),
      (4.57,'Rocket',0,1.),(5.29,'Mortar',0,.92),(6.06,'Dash',0,.9),(6.60,'Enemy_Assault',0,.8),
      (7.,'Enemy_Ringcaster',1,.88),(7.56,'ShieldBreak',0,.94),(8.29,'BossWarning',0,.89),
      (9.11,'IceSpike',0,.95),(10.,'AstralCrown',0,.98),(11.46,'AstralFall',0,.84),
      (11.76,'AstralFall',0,.77),(12.06,'AstralFall',0,.74),(12.49,'SkyfirePillar',0,.95),
      (13.87,'BossSealResolve',0,1.),(15.81,'UIHover',0,1.),(16.01,'UIConfirm',0,.9),
      (16.45,'Experience',0,.9),(16.72,'Coin',0,.91),(17.05,'LevelUp',0,.9),(18.12,'Revive',0,.96)]
layers=[(.01,'UIConfirm',0,.62),(.18,'Dash',0,.68),(.38,'Enemy_Cannoneer',0,.4),
(.51,'Talisman',2,.7),(.57,'Projectile',0,.64),(.72,'Projectile',1,.65),(.87,'Projectile',2,.62),
(1.04,'Enemy_Ringcaster',1,.48),(1.09,'FrostBlade',0,.73),(1.27,'SpiritDefeat',0,.44),
(1.52,'Coin',0,.41),(1.59,'Experience',0,.46),(1.84,'Laser',1,.65),(2.05,'Enemy_Orbiter',0,.47),
(2.24,'Rocket',0,.72),(2.42,'BossWarning',0,.74),(2.47,'Enemy_Scatterer',1,.41),(2.59,'Dash',0,.58),
(2.81,'Mortar',2,.71),(3.04,'IceSpike',0,.93),(3.29,'FrostBlade',2,.74),(3.43,'SpiritDefeat',0,.42),
(3.7,'AstralCrown',0,.96),(4.3,'HellTower',0,.43),(4.6,'Talisman',0,.69),
(4.75,'AstralFall',0,.58),(4.99,'AstralFall',0,.56),(5.15,'Dash',0,.53),(5.23,'AstralFall',0,.51),
(5.54,'FrostBlade',1,.81),(5.77,'BossSealResolve',0,.95)]
sets={'Showcase':reel('Showcase',solo),'Battle':reel('Battle',layers)}
assert len(clips)==len(set(a['sha256'] for a in clips))==73,len(clips)
(root/'manifest.json').write_text(json.dumps(dict(rate=R,clips=clips,mixes=sets),ensure_ascii=False,indent=1),encoding='utf8')
with (root/'清单.csv').open('w',encoding='utf-8-sig',newline='') as stream:
    writer=csv.writer(stream);writer.writerow(['分类','音效','事件','变体','文件','时长（秒）','峰值 dBFS','均方根 dBFS'])
    for c in clips:writer.writerow([c[k] for k in ('group','label','key','take')]+[f"WAV/{c['group']}/{c['name']}.wav",c['duration'],c['peak'],c['rms']])
print(len(clips),'unique 48k mono files. Peak range:',min(x['peak'] for x in clips),max(x['peak'] for x in clips))
