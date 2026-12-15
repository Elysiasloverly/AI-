// 月符·凝辉. Keep the phase continuous across short-lived pooled beam segments.
float clockT=Tint.w+t;
float L=max(.1,EffectState.x),W=EffectState.z;
float2 v=p*float2(L+W,W)*.5;
float h=clamp(max(fwidth(v.x),fwidth(v.y))*.68,.55,4.);
float x=v.x+.5*L,y=v.y,s=saturate(x/L);
float gate=1.-smoothstep(0.,3.,abs(v.x)-.5*L);
float arc=sin(3.141593*s)*saturate(L/390.);
float phase=x*.016-clockT*5.6;
float pulse=sin(phase);
float3 iris=float3(.82,.082,2.95), cobalt=float3(.038,.227,2.94);
float3 ice=float3(.27,1.49,3.88), lilac=float3(1.8,.86,3.95);
float3 pearl=float3(2.8,3.97,5.94);

// A steady, narrow optical core. The two outer fringes carry the moving light.
float width=5.4+1.55*(1.-s)+.57*pulse;
float core=B.pen(y,width*.49,h);
float body=B.pen(y,width+2.3,h);
float skirt=B.pen(y,width+9.2,h);
float sheath=B.pen(abs(y)-width-6.,1.16,h);
float halo=exp2(-.063*abs(y));
float3 edge=lerp(cobalt,iris,smoothstep(-12.,12.,y));
C=ink+edge*(.24*skirt+.47*halo+.76*sheath)+ice*.53*body+pearl*.87*core;
A=saturate(halo*.77+.35*skirt+body+sheath)*gate;

// Two fine, counter-wound strands. A cut crystal travels down each towards the lock.
[unroll] for(int j=0;j<2;++j){
    float side=j==0?1.:-1.;
    float wave=sin(phase+.46*j);
    float rail=side*arc*(23.+21.*wave);
    float dist=y-rail;
    float weight=.62+.38*cos(phase+.46*j);
    float thread=B.pen(dist,1.13+weight*.92,h);
    float outer=B.pen(dist-side*arc*8.,.88,h)*weight;
    float3 beamTint=j==0?iris:ice;
    float2 bead=float2((frac((x-482.*clockT)/322.+.5*j)-.5)*322.,dist);
    float rhombus=abs(bead.x)*.41+abs(bead.y);
    float gem=1.-smoothstep(6.,6.+h,rhombus);
    float shine=B.pen(rhombus-10.,1.,h);
    float fade=gate*arc;
    C+=fade*(beamTint*(thread*.94+outer*.63+shine)+lilac*gem+pearl*B.star(bead,6.,h));
    A=max(A,saturate(thread+outer+gem+shine)*fade);
}
float cell=(x-298.*clockT)/111.;
float seed=K.rand(floor(cell));
float2 motePos=float2((frac(cell)-.5)*111.,y-(seed-.5)*arc*166.);
float glint=B.star(B.turn(motePos,.23),4.+8.*seed,h)*arc*gate;
C+=lerp(ice,lilac,seed)*glint;
A=max(A,glint);

// Two staggered crescents embrace the hit. Their orientation follows the beam.
float scale=lerp(.58,1.,smoothstep(65.,455.,L));
float2 q=B.turn(float2(x-L,y)/scale,.42+.29*sin(clockT*2.1));
float R=length(q),angle=atan2(q.y,q.x+.001);
float aa=h/scale;
float cut=length(q-float2(16.,-6.));
float moon=(1.-smoothstep(61.-aa,61.+aa,R))*smoothstep(53.-aa,53.+aa,cut);
float silver=B.pen(cut-55.,1.6,aa)*moon;
float orbit=B.pen(R-74.,1.76,aa)*smoothstep(-.53,-.27,cos(angle*3.+clockT*1.94));
float2 axes=B.sector(R,angle-clockT*.51,4.)-float2(75.,0.);
float jewels=B.pen(abs(axes.x)*.56+abs(axes.y)-7.,1.8,aa);
float focus=B.star(B.turn(q,.41),44.,aa);
float spill=exp2(-.061*R);
float corona=B.pen(R-48.,1.1,aa)*smoothstep(.05,.7,cos(angle-.6));
C=lerp(C,lerp(cobalt,lilac,saturate(.52-q.y*.009))+ice*silver,moon);
C+=iris*(orbit+spill)+ice*(jewels+corona)+pearl*focus;
float2 base=float2(x,y);
float originArc=B.pen(length(base)-34.,2.6,h)*smoothstep(-.25,.12,cos(atan2(y,x+.001)*3.-clockT*2.6));
OutColor=C+iris*originArc;
return saturate(A+moon+orbit+jewels+focus+spill+corona+originArc)*(1.-person*.88);
