// The four layers share a midnight enamel, opal and gilt palette.
// Each falling star keeps its replicated time and impact location.
float2 p=UV*2.-1.;
float a=atan2(p.y,p.x+.00001),r=length(p),t=T;
float aa=clamp(max(fwidth(p.x),fwidth(p.y))*.74,.0015,.058);
float3 ink=float3(.014,.007,.088),blue=float3(.025,.58,2.8),ice=float3(.13,2.68,4.35);
float3 gold=float3(4.05,1.68,.29),plum=float3(.57,.112,2.18),snow=float3(7.,6.67,4.92);
float A=0.;
if(Layer<.5){
    // Luminous pearl with a faceted iris. The back half of the brass orbit disappears behind it.
    float2 axis=B.turn(p,.37+.22*sin(t*1.7));
    float tilt=length(axis*float2(1.,2.55));
    float planet=1.-smoothstep(.485,.51+aa,r);
    float rim=B.pen(r-.47,.032,aa);
    float halo=exp2(-abs(r-.41)*8.);
    float belt=B.pen(tilt-.73,.026,aa)*saturate(1.-planet*step(axis.y,.0));
    float cut=sin(a*6.+t*3.+r*7.);
    float2 q=B.turn(p,t*.55);
    float gleam=B.star(q*.97,.92,aa)+.62*B.star(B.turn(q,.7854),.62,aa);
    float centre=exp2(-r*r*20.);
    float3 crystal=lerp(blue,plum,step(.16,cut));
    OutColor=ink+crystal*(.73*planet+.23*halo)+ice*(.89*rim+.13*halo)+snow*(gleam*.63+centre*.38)+belt*gold*.97;
    A=saturate(.7*halo+planet+rim+belt+gleam);
}else if(Layer<1.5){
    // Lacquer dial under the 3D armillary. Broken arcs leave sight lines through the centre.
    float theta=a+t*.25;
    float2 q=B.sector(r,theta,12.);
    float2 z=B.sector(r,a-t*.19,8.);
    float ring=B.pen(r-.678,.005,aa)+B.pen(r-.641,.012,aa)+B.pen(r-.84,.0036,aa)*step(.38,cos(a*6.+t));
    float facets=abs(q.y)+.59*abs(q.x-.64);
    float vane=B.pen(facets-.071,.006,aa);
    float pupil=B.star(q-float2(.722,0.),.064,aa);
    float teeth=B.pen(r-.614,.013,aa)*step(.53,frac(theta*15.2789));
    float radial=B.pen(abs(z.y)-.156*(.898-z.x),.0046,aa)*smoothstep(.29,.6,z.x);
    float nova=B.star(z-float2(.864,0.),.085,aa);
    float silk=r-.724-.044*sin(3.*a+1.23*t)-.022*cos(7.*a-t*.71);
    float cloud=exp2(-abs(silk)*21.)*(.67+.32*sin(a*15.+r*22.+t*.81));
    float flecks=B.sparks(B.turn(p,t*.15),t,33.,aa)*smoothstep(.25,.53,r)*.84;
    float centre=B.pen(r-.274,.008,aa)+B.pen(length(z-float2(.39,0.))-.15,.0055,aa);
    float3 dye=lerp(plum,blue,sin(theta*4.)*.5+.5);
    OutColor=ink+dye*cloud*.79+ice*(.73*ring+centre*.59+flecks)+gold*(.51*teeth+vane+radial*.77)+snow*(pupil+nova);
    A=saturate(cloud*.64+ring+teeth*.71+vane+pupil+radial+nova+centre*.59+flecks)*smoothstep(.0,.009,Age);
}else if(Layer<2.5){
    float life=saturate(Age);
    float y=p.y+.056*sin(UV.x*18.-t*7.);
    float core=B.pen(y,.072,aa);
    float ribbon=B.pen(y,.36-.155*life,aa);
    float split=abs(y)-.38-.18*sin(13.*UV.x-t*5.);
    float seams=B.pen(split,.023,aa)+.73*B.pen(y+.54-.17*sin(UV.x*19.+t*3.),.018,aa);
    float2 dust=float2(frac(UV.x*11.+t)-.5,abs(y)-.58);
    float grain=B.star(dust,.123,aa);
    float gleam=exp2(-abs(y)*5.3);
    OutColor=ink+plum*ribbon+ice*gleam+gold*seams+snow*(core+grain*.67);
    return saturate(ribbon*.8+seams+gleam+grain)*pow(1.-life,.86)*(1.-smoothstep(.76,1.,abs(y)));
}else{
    if(State.w>.0){
        // At impact the danger line vanishes. Opal facets split and turn to gold on the last strike.
        float k=saturate(State.w),open=1.-(1.-k)*(1.-k);
        float2 g=B.sector(r,a-.22*open,8.);
        float burst=B.star(p,.91*(1.-k),aa)+B.star(B.turn(p,.785),.71*(1.-k),aa)*.63;
        float petal=B.pen(abs(g.y)+.29*abs(g.x-.28-open*.41)-.087*(1.-k),.019,aa);
        float shock=B.pen(r-.29-.63*open,.018,aa)*smoothstep(-.2,.39,cos(a*8.+.53));
        OutColor=lerp(ice,gold,State.z)*(petal+shock)+snow*burst*.82;
        return saturate(petal+shock+burst)*(1.-k)*(1.-smoothstep(.92,1.,r));
    }
    // Outer edge stays locked to the damage radius. Only the inner clock moves.
    float progress=saturate(State.x);
    float2 arrow=B.sector(r,a,4.);
    float2 facet=B.sector(r,a+1.12*progress,8.);
    float edge=B.pen(r-.958,.021,aa);
    float rail=B.pen(r-.884,.008,aa)+B.pen(r-.802,.023,aa)*step(.43,frac(a*7.63944));
    float cursor=B.pen(r-.805*(1.-progress),.022,aa);
    float marker=B.pen(abs(arrow.y)+.385*abs(arrow.x-.709)-.093,.016,aa);
    float rose=B.pen(abs(facet.y)-.285*(.67-facet.x),.009,aa)*smoothstep(.19,.32,facet.x);
    float rush=smoothstep(.57,.96,progress);
    float blaze=B.star(p,.25+.28*rush,aa);
    float3 molten=lerp(float3(2.47,.115,.042),gold,State.z);
    OutColor=ink+molten*(edge+rail+marker+.17+.38*rush)+gold*(rose+edge*.36)+snow*(cursor*.68+blaze*.59);
    A=saturate(edge+rail+cursor+marker+rose+blaze+.14+.22*rush)*State.y;
    return A*(1.-smoothstep(.978,1.,r));
}
return saturate(A)*(1.-smoothstep(.94,1.,r));
