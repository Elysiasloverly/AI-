// M_SkyfireRite, used only by SkyfirePillar on NS_BossMonument.
// EffectState = age fraction, alpha, ERogueMonumentShape, impact.
// Sprite X is the beam axis on the vertical layers.
struct FireBrush
{
    float lineInk(float distanceToLine, float width, float aa) {
        return 1.-smoothstep(width,width+aa,abs(distanceToLine));
    }
    float h(float value) {return frac(sin(value*42.7241)*4317.793);}
};
FireBrush B;
float2 p=UV*2.-1.;
float r=length(p), a=atan2(p.y,p.x+.00001);
float time=EffectTime, stage=saturate(EffectState.x), impact=saturate(EffectState.w);
float mode=EffectState.z;
float aa=clamp(fwidth(r),.0014,.014);
float3 ash=float3(.108,.008,.04);
float3 vermilion=float3(1.56,.044,.008);
float3 amber=float3(4.21,.84,.025);
float3 gold=float3(12.6,8.72,2.54);
float3 white=float3(45.,36.,26.);
float alpha=0.;
float3 col=0.;
[branch] if(mode<7.5) {
    // Ground mandala. Rim at .97 of sprite radius, red in both phases.
    float wheel=a+time*.21;
    float fold=abs(frac(wheel*1.909859+.5)-.5)*2.;
    float petals=.72-.29*pow(fold,.67);
    float pen=B.lineInk(r-petals,.005,aa)+B.lineInk(r-petals*.887,.002,aa);
    float scallop=.814+.026*cos(wheel*24.);
    float rails=B.lineInk(r-.963,.009,aa)+.76*B.lineInk(r-.90,.003,aa)+B.lineInk(r-scallop,.003,aa);
    float dashes=B.lineInk(r-.933,.013,aa)*smoothstep(.42,.51,cos(a*96.-time*2.));
    float marks=B.lineInk(abs(r-.85)+fold*.1-.047,.005,aa);
    float cut=.94-stage*.77;
    float charge=B.lineInk(r-cut,.007,aa);
    float glyph=pen*.51+rails+dashes+marks+charge;
    float pulse=exp(-abs(r-.948)*31.);
    float heat=1.-smoothstep(.16,.97,r);
    float crack=B.lineInk(sin(a*12.+sin(r*39.+a*6.)*.28+sin(r*123.+a*5.)*.15),.028,.076)*smoothstep(.18,.32,r)*(1.-smoothstep(.37,.78,r));
    col=lerp(ash,vermilion,saturate(.28+.36*heat+.57*pulse));
    col=lerp(col,amber,saturate(glyph+.36*heat));
    float sunburst=exp(-r*6.)*(.58+.42*cos(a*21.+r*9.));
    col+=gold*(dashes+charge+crack+marks)*(.59+.27*stage)+impact*heat*gold;
    col+=white*(sunburst*(.48+impact)+.35*charge);
    alpha=saturate(.186+.49*pulse+glyph*.83+crack*.86+.29*heat)* (1.-smoothstep(.975,.991,r));
} else if(mode<8.5) {
    // Ascending vermilion and gold solar wheels. The negative space in the
    // filigree keeps the target visible from elevated play cameras.
    float turn=a+time*Tint.g;
    float sector=abs(frac(turn*1.909859+.5)-.5)*2.;
    float cut=abs(frac((a-time*.47)*3.819719+.5)-.5)*2.;
    float kite=abs(r-.753)+sector*.201;
    float tooth=B.lineInk(kite-.145,.009,aa);
    float feather=B.lineInk(r-.581+.168*sector,.012,aa)+B.lineInk(r-.526+.167*sector,.004,aa);
    float rim=B.lineInk(r-.662,.013,aa)+B.lineInk(r-.695,.004,aa)+B.lineInk(r-.884,.007,aa);
    float seal=B.lineInk(r-.34,.006,aa)+B.lineInk(r-.361,.009,aa);
    float dash=B.lineInk(r-.918,.027,aa)*smoothstep(.36,.53,cos(a*96.+time*4.));
    float barb=1.-smoothstep(.051,.065,abs(r-.808)+cut*.083);
    float fill=smoothstep(.694,.699,r)*(1.-smoothstep(.849,.854,r));
    float caustic=exp(-abs(r-.655)*27.);
    float linework=rim+tooth+feather+seal+dash+barb;
    col=lerp(ash,vermilion,.3+.69*caustic)+Tint.r*vermilion*saturate(linework*.86)+gold*(dash+barb+tooth*.66+seal)+white*rim*.42;
    alpha=saturate(.52*fill+.41*caustic+.93*linework);
} else if(mode<9.5) {
    // Staggered droplet heads, offset hairline tails and a second layer of embers.
    float y=1.-UV.x;
    float warp=sin(y*5.+time*.92)*.034;
    float glint=0.,streak=0.;
    [unroll] for(int j=0;j<2;j++) {
        float lane=(p.y+warp*(j+1.))*(j==0?23.:39.)+31.21*j;
        float id=floor(lane);
        float seed=B.h(id+14.);
        float x=frac(lane)-.12-.76*seed;
        float v=frac(time*(.38+seed*.58)+B.h(id+9.));
        float d=y-v*1.28+.14;
        float tail=exp(-abs(x)*18.)*smoothstep(-.018,.002,d)*exp(-max(0.,d)*(6.+seed*14.));
        glint+=B.lineInk(abs(x)*.072+abs(d),.007,.008);
        streak+=tail;
    }
    col=gold*.69+gold*streak+white*glint;
    alpha=saturate(glint+streak)*smoothstep(0.,.055,y)*(1.-smoothstep(.87,1.,abs(p.y)))*(1.-smoothstep(.84,1.,y));
} else if(mode<10.5) {
    // Tapered falling stream, with intertwined white core and torn side ribbons.
    float y=1.-UV.x,x=p.y;
    float phase=y*11.+time*6.4+Tint.b;
    float noise=sin(phase*1.62+sin(phase*3.6))*.34+.28*sin(phase*3.27+sin(phase*2.9))+.25*sin(phase*8.);
    float width=.077+.28*pow(1.-y,5.)+.026*y;
    float warp=.013*sin(phase*.78)+.019*noise;
    float core=abs(x-warp)/width;
    float glow=exp(-core*.82);
    float heart=1.-smoothstep(.16,.49,core+.26*noise);
    float lip=1.-smoothstep(.83,1.22,core+.41*noise);
    float flare=0.,sparks=0.;
    [unroll] for(int i=0;i<4;i++) {
        float q=phase*.59+1.571*i;
        float amp=.21+.15*sin(phase*.58+i*5.)+.042*noise+.37*pow(1.-y,4.);
        float dist=x-amp*sin(q);
        float twist=.023+.018*cos(q)+.006*noise;
        float brush=smoothstep(-.67,.40,cos(q*.81));
        flare+=brush*B.lineInk(dist,twist,.012);
        sparks+=brush*B.lineInk(dist*.87-.056,.003,.006);
    }
    float rupture=exp(-abs(x)*5.-y*19.);
    float filament=B.lineInk(x-.11*sin(phase*.53)-.052*noise,.008,.009);
    col=vermilion*.77+amber*(lip+.53*flare)+gold*(.44*lip+.9*sparks)+white*(heart+.35*impact*glow+rupture+.4*filament);
    alpha=saturate(.59*glow+.58*lip+.84*flare+.87*sparks+heart+.54*filament+rupture)*(1.-smoothstep(.89,1.,y));
    // Backlit tongues at contact and a fan of fragments following ballistic arcs.
    float v=abs(x);
    float foot=exp(-3.8*v-10.*y);
    float curl=sin(x*19.+sin(x*42.-time*4.)*1.1-time*5.);
    float flameHeight=(.11+.041*curl+.048*sin(33.*x+time*7.))*exp(-2.6*v)+.03;
    float fire=(1.-smoothstep(flameHeight*.38,flameHeight+.031,y))*(1.-smoothstep(.28,.90,v));
    float arc=atan2(y*1.31,x+.00001);
    float offset=sin(time*2.5)*.037;
    float rays=(arc+offset)*15.;
    float id=floor(rays);
    float seed=B.h(id+42.);
    float d=length(float2(x,y*1.31));
    float flight=frac(time*(.90+seed*.69)+B.h(id+22.));
    float reach=flight*(.38+.59*seed);
    float ember=B.lineInk(frac(rays)-.5,.061,.072)*B.lineInk(d-reach,.013,.021)*smoothstep(.03,.19,d);
    float tail=B.lineInk(frac(rays)-.5,.011,.04)*B.lineInk(d-reach+.092,.073,.032);
    float sparksA=(ember+tail*.74)*(1.-smoothstep(.63,.97,flight))*smoothstep(.01,.11,y);
    float flareA=B.lineInk(y-.031,.002,.012)*exp(-4.57*v);
    float focus=saturate(foot*1.43+flareA);
    col+=amber*fire+gold*(.73*focus+sparksA)+white*(sparksA+flareA+impact*foot);
    alpha=saturate(alpha+fire*.64+sparksA+.71*focus);
} else if(mode>11.5) {
    float wave=.19+.761*stage;
    float crest=wave+.034*sin(13.*a+13.*r)+.024*sin(31.*a-time*7.);
    float shock=B.lineInk(r-crest,.015,aa)+B.lineInk(r-wave+.056,.004,aa);
    float fan=exp(-abs(r-crest)*23.);
    float angular=pow(saturate(.5+.5*sin(41.*a+1.1*sin(a*22.))),6.);
    float splinter=angular*B.lineInk(r-crest*.79,.12,aa);
    shock+=splinter;
    col=gold+white*shock;
    alpha=saturate(shock+.68*fan);
}
// Only the local opacity of the particles changes over player/enemy silhouettes.
float actor=step(100.5,Mask.r)*step(Mask.r,102.5);
// Roll off overdraw in close play views, keeping the ground boundary intact.
float nearFade=mode<7.5 ? 1. : .23+.77*smoothstep(440.,1690.,Parameters.ScreenPosition.w);
alpha*=nearFade;
OutColor=col;
return saturate(alpha)*saturate(EffectState.y)*(1.-actor*.87);