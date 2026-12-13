// NS_BossAstral* passes a layer selector, time and per-strike progress.
float2 p=UV*2.-1.;
float a=atan2(p.y,p.x+.00001),r=length(p),t=T;
float aa=clamp(fwidth(r)*.84,.002,.052);
float3 ice=float3(.22,2.15,3.9),gold=float3(4.,1.82,.35),violet=float3(.62,.12,2.54),snow=float3(8.,6.9,4.3);
float A=0.;
if(Layer<.5){
 float2 q=abs(p);
 float flare=B.star(q,.899,aa)+.56*B.star(B.turn(p,.7854),.59,aa);
 float planet=1.-smoothstep(.37,.47,r);
 float glint=exp(-abs(r-.387)*18.);
 float belt=B.pen(length(B.turn(p,.39)*float2(.87,2.3))-.64,.022,aa);
 OutColor=violet*.6+ice*(glint*.51+.08*planet)+gold*belt+snow*(flare*.68+planet*.08);
 A=planet+glint+belt+flare;
}else if(Layer<1.5){
 float2 q=B.sector(r,a,12.);
 float galaxy=exp(-abs(r-.58)*6.)*(.38+.25*sin(4.*a+13.*r-2.*t));
 float planet=B.glyph(q-float2(.716,0),.082,aa);
 float orbit=B.pen(r-.703,.008,aa)+B.pen(r-.759,.004,aa);
 float rail=B.pen(length(B.turn(p,t*.33)*float2(1.,2.1))-.887,.011,aa);
 float dial=B.pen(r-.564,.016,aa)*step(.56,frac(a*15.28));
 float knots=B.pen(q.x-.395,.006,aa);
 OutColor=violet*(.23+galaxy)+ice*(dial+orbit)+gold*(planet+rail+knots)+snow*(.38*planet);
 A=(orbit+planet+rail+dial+knots+galaxy*.53)*smoothstep(0.,.009,Age);
}else if(Layer<2.5){
 float y=p.y+.065*sin(28.*UV.x-13.*t);
 float stream=exp(-abs(y)*6.);
 float wake=B.pen(abs(y)-.42-.105*sin(18.*UV.x-7.*t),.033,aa);
 OutColor=violet+ice*stream+gold*wake+snow*stream*stream;
 return saturate(stream+wake)*pow(1.-saturate(Age),.68);
}else{
 float progress=saturate(State.x);
 float2 q=B.sector(r,a,4.);
 float star=B.pen(abs(q.y)+.37*q.x-.30,.015,aa);
 float dial=B.pen(r-.912,.022,aa)+B.pen(r-.805,.009,aa);
 float tick=B.pen(r-.80+progress*.68,.025,aa);
 float needle=B.glyph(q-float2(.71,0),.14,aa);
 OutColor=lerp(violet,gold,State.z)+gold*(needle+dial)+snow*(.35*star+tick*.7);
 A=saturate(needle+tick+dial+star+.24*progress)*State.y;
}
return saturate(A)*(1.-smoothstep(.94,1.,r));