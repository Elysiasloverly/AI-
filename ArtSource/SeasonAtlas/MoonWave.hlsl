// The flight plane is 2.24 half-widths tall, centred .448 half-widths aft.
// The white water line meets the geometry from tide_geometry.py at its leading edge.
float age=max(0.,t+EffectState.x);
float x=.9856*p.x-.448, y=p.y*1.12, v=abs(y);
float front=.112-.54*v*v-.38*v*v*v*v*v*v;
float back=front-x;
float open=smoothstep(.0,.085,age);
float w=saturate(1.-v*v);
float window=K.gate(y,-1.051,1.051,.102)*K.gate(x,-1.402,.51,.09);
float flow=age*clamp(EffectState.z/270.,2.,7.);
// Keep a clear arc for every outer projectile without stacking solid crests and seals.
if (EffectState.w>1.5)
{
    float wing=smoothstep(.018,.25,w);
    float edge=K.band(back,.012*w,px);
    float wave=K.band(back-.06*w,.065*w,px)*wing;
    float refraction=K.band(back-.132*w-.038*sin(y*12.-flow*1.7),.005*w,px)*K.gate(v,.15,.96,.19);
    float glint=pow(saturate(.5+.5*cos(9.*v-5.*flow)),5.);
    float pins=K.band(back-.216*w,.016,px)*K.gate(v,.28,.88,.14)*glint;
    float3 tone=lerp(float3(.069,.34,1.1),float3(.55,.46,1.91),v);
    OutColor=tone*(.4+.32*glint)+edge*float3(.42,2.2,3.44)+refraction*frost*.53+pins*gilt*.68;
    return saturate(edge*.82+wave*.43+refraction*.62+pins)*wing*window*(1.-person*.94);
}
float twin=step(.5,EffectState.w);
float shimmer=sin(17.*y+2.8*back-3.4*flow)*.052+sin(36.*y-4.7*back+2.*flow)*.022;
float trail=(.25+.74*w+shimmer)*(.32+.68*open);
float f=saturate(back/max(.04,trail));
float body=K.gate(back,-.042,trail,.091);
float gate=body*(1.-smoothstep(.24,1.,f));
float ridge=K.band(back,.022,px)*smoothstep(0.,.07,w);
float halo=K.band(back,.017,.118)*smoothstep(0.,.18,w);
float3 haze=lerp(float3(.055,.15,.78),float3(.025,1.18,2.1),saturate(.8-f));
float scallop=abs(frac(y*5.+shimmer+.25+.033*sin(y*25.-flow*2.))-.5);
float reef=(.32+scallop*.72+shimmer)*(.62+.38*w);
float foam=(1.-smoothstep(reef-.125,reef+.091,back))*gate;
float caustic=K.band(back-reef,.004,px)*gate;
float hazeFlow=.56+.44*sin(23.*y+7.*back+3.*flow);
C=lerp(ink,haze,.23+.25*foam+.26*halo)+halo*float3(.025,.51,1.3)+.4*snow*ridge;
C+=violet*(.18*foam+.24*gate*hazeFlow)+frost*.66*caustic;
A=saturate(halo*.77+ridge+.33*gate+.31*foam+.63*caustic);

// Broken filaments on the receding side, with a narrow gold reflection at each wingtip.
float curl=.36+.105*cos(v*6.+.53*sin(flow*2.))+.19*w;
float slip=K.band(back-curl,.002+.006*w,px)*K.gate(v,.15,.94,.22);
float hair=K.band(back-curl-.097-shimmer*.6,.004,px)*K.gate(v,.21,.92,.2);
float lip=K.band(back+.105*w-.031*sin(v*12.-2.*flow),.006,px)*K.gate(v,.31,.996,.15);
float spark=B.star(B.turn(float2(back+.078,v-.42-.23*frac(flow*.53)),.37),.074,px)*sin(3.14159*frac(flow*.53));
// Moving fragments disintegrate behind the crest. Curve the streaks away from the seal.
float yd=y-.135*y*back-.022*sin(13.*y-5.*back+flow*1.2);
float cell=floor((yd+1.)*10.);
float hash=K.rand(cell+28.);
float life=frac(age*(2.8+hash*3.)+K.rand(cell));
float pulse=sin(3.14159*life);
float2 local=float2(back-(.22+.76*life)*(.6+.38*w),frac((yd+1.)*10.)*.1-.05);
float thread=K.band(local.y+.12*(hash-.51)*local.x,.0007+.004*hash,px*.61)*K.band(local.x,.026*hash,.075)*pulse*open;
thread*=K.gate(v,.14,1.,.21);
float star=B.star(B.turn(local,.72+life*.43),.048*hash*pulse,px)*open*pulse*step(.31,v);
float air=smoothstep(.04,.36,w)*K.band(back-.16,.02,.37)*(.32+.53*hazeFlow);
C+=frost*(.58*slip+.55*thread)+gilt*(.76*hair+.85*lip)+snow*(spark+star)+.36*air*azure;
A=saturate(A+(slip+hair+thread)*open+lip+spark+star+.21*air);

// A sixfold snow seal is revealed in the hollow of the wake, well behind the hit front.
float2 center=float2(x+.438+.064*open,y)*1.14;
float rr=length(center);
float turn=atan2(center.y,center.x+.00001)+.28*sin(age*4.)-.18;
float2 b=B.sector(rr,turn,6.);
float stem=K.band(b.y,.006,px)*K.gate(b.x,.021,.227,.029);
float branch=K.band(abs(b.y)-.76*(b.x-.114),.006,px)*K.gate(b.x,.106,.189,.021);
float flake=K.band(b.x-.08,.006,px)+stem+branch;
float centerGlow=K.band(rr,.021,px);
float petal=K.band(abs(b.y)-.38*(.155-b.x),.003,px)*K.gate(b.x,.067,.158,.022);
float frostSeal=saturate(flake+petal+centerGlow)*smoothstep(.026,.104,age)*(1.-twin);
float gem=B.star(B.turn(b-float2(.255,0.),.74),.022,px)*open*(1.-twin);
C+=frostSeal*lerp(float3(.38,1.29,2.95),float3(1.33,3.02,3.61),smoothstep(.05,.22,rr));
C+=gilt*(centerGlow*.89*(1.-twin)+gem);
A=saturate(A*(1.-.35*twin)+frostSeal+gem);
OutColor=C;
return A*window*(1.-person*.94);
