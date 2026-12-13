// 33. Fixed threat circle. Only the gold timer and inward wedges move.
// The sprite radius is 1.5 times the hit radius. White rim is exactly 2/3.
float3 deep=float3(.008,.026,.137), lapis=float3(.049,.19,1.28);
float3 aqua=float3(.088,2.51,3.96),pearl=float3(5.6,8.9,10.8);
float3 amethyst=float3(.68,.12,2.31);
float3 amber=float3(6.7,2.05,.26);
if(mode<33.5){
    float d=r*1.5;
    float2 h=B.sector(d,a,6.);
    float dn=.9-.56*P;
    float solid=1.-smoothstep(.96,1.02,d);
    float ring=B.pen(d-1.,.028,aa*1.6);
    float band=B.pen(d-.94,.133,aa);
    float key=B.pen(d-.828,.009,aa);
    float pulse=B.pen(d-dn,.023,aa);
    float notch=B.pen(d-.91,.031,aa)*step(.47,frac(a*7.63944+.5));
    float rune=B.glyph((h-float2(1.066,0))*float2(.65,1.),.135,aa);
    float sweep=B.pen(h.x-1.08-.45*abs(h.y)-.145*(1.-P),.016,aa)*step(abs(h.y),.187);
    float stem=B.pen(h.y,.012,aa)*smoothstep(.21,.48,d);
    float barb=B.pen(abs(h.y)-.77*(h.x-.53),.018,aa)*step(h.x,.76);
    float flakes=(stem+barb)*solid;
    float finish=smoothstep(.59,1.,P);
    float dial=step(frac(.5-a*.159155),P)*ring;
    C=deep+lapis*(.21*solid+.31*key)+aqua*(.42*ring+key+.5*flakes+notch)+pearl*(ring*.3+rune*.54+.18*sweep);
    C+=amber*(pulse+1.25*dial+(.27+.73*finish)*(rune+sweep))+.22*amethyst*solid;
    A=fade*(.51*solid+ring+band*.86+notch+rune+sweep+key+pulse+flakes);
}else if(mode<34.5){
    // 34. Cracks fork in six directions and freeze in place as the wave passes.
    float life=Tint.r;
    float2 q=B.sector(r,a+.09,6.);
    float seed=floor((a+.09)*.95493+.5);
    float j=q.y+.026*sin(34.*r+seed)+.013*sin(r*71.+2.*seed);
    float root=B.pen(j,.004+.013*(1.-r),aa);
    float barb=B.pen(abs(j)-.94*(q.x-.279),.006,aa)*step(q.x,.506);
    float fern=B.pen(abs(j)-.68*(q.x-.47),.004,aa)*step(q.x,.638);
    float contact=exp(-r*5.2);
    float bias=.076*sin(6.*a+.68*sin(12.*a))+.014*sin(29.*a);
    float reach=.18+.618*(1.-pow(1.-P,3.));
    float arc=B.pen(r-reach-bias,.016,aa);
    float tr=B.pen(r-reach*.81+.048*sin(6.*a),.007,aa);
    float burst=(root+barb+fern)*(1.-smoothstep(reach-.10,reach+.014,r));
    float foam=exp(-abs(r-reach-bias)*21.)*(.55+.45*cos(24.*a+sin(36.*a)));
    float vanish=1.-smoothstep(.10,.32,life);
    float spark=B.sparks(p,life*3.,12.,aa)*smoothstep(.25,.52,r);
    float puddle=1.-smoothstep(.11,.65,r);
    C=deep+lapis*puddle+.43*amethyst*contact+pearl*(burst*.57+spark+.36*arc*vanish);
    C+=aqua*(burst+tr*vanish+foam*vanish+.32*contact)+snow*(.62*flash*contact);
    A=fade*(.55*puddle+.92*burst+spark+(arc+tr+foam)*vanish);
}else{
    // 35. The caster carries a six-fold snow crest with crystal inlays.
    float2 q=B.sector(r,a+.105*sin(t*1.34),6.);
    float l=abs(q.y),x=q.x;
    float leaf=abs(x-.57)*.58+l;
    float outline=B.pen(leaf-.142,.008,aa);
    float rib=B.pen(l,.007,aa)*step(.35,x)*step(x,.829);
    float vein=B.pen(l-.68*(x-.51),.007,aa)*step(x,.641);
    float fork=B.pen(l-.81*(x-.338),.009,aa)*step(x,.582);
    float relief=B.pen(l-.47*(x-.263),.008,aa)*step(x,.49);
    float crystalTip=B.star((q-float2(.73,0.))*float2(.32,1.),.054,aa);
    float hex=B.pen(x-.395,.008,aa);
    float gem=B.glyph((q-float2(.828,0))*float2(.56,1.),.069,aa);
    float glint=B.star((q-float2(.813,0))*float2(.48,1.),.088,aa)*(.5+.5*sin(t*5.+a*2.));
    float crystal=1.-smoothstep(.10,.145,leaf);
    float light=lerp(.16,.71,step(q.y,0.))*(.63+.34*sin(t*3.+r*11.));
    float sparks=B.sparks(p,t,11.,aa);
    float fog=exp(-abs(r-.51)*8.);
    C=deep+lapis*(.42*fog+crystal)+aqua*(outline*.63+fork+crystal*light+rib+hex*.54);
    C+=pearl*(.32*(outline+vein)+glint+sparks+.08*flash*crystal)+gold*(gem+.42*hex)+pearl*(crystalTip+relief*.31);
    A=fade*smoothstep(.22,.34,r)*(.30*fog+outline+fork+relief+crystalTip+crystal*.72+rib+vein+hex+glint+gem+sparks);
}