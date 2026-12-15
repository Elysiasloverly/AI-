// Mooncrest, UV pigment bands on real facets. The blue shadow and white edge
// stay readable against both dusk and snow. Coordinates are in model space.
float band=floor((UV.x+.25)*.5);
float u=saturate(UV.x-2.*band),v=UV.y;
float x=XY.x*100.,y=XY.y*100.;
float side=sign(ZInfo.x+.00001);
float q=y*side;
float3 ink=float3(.008,.012,.047);
float3 enamel=float3(.024,.086,.19);
float3 steel=float3(.125,.23,.37);
float3 silver=float3(.54,.72,.94);
float3 frost=float3(.62,1.66,2.36);
float3 white=float3(1.84,2.39,2.93);
float3 aqua=float3(.016,.81,1.6);
float3 opal=float3(.11,2.36,4.1);
float light=saturate(.22+.74*abs(dot(N,float3(.69,-.43,.58))));
float facet=smoothstep(.55,.59,light);
float cut=smoothstep(.84,.88,light);
float sheen=sin(.218*x+.32*q+.17*ZInfo.x+1.68*ClockT);
float flash=smoothstep(.89,1.,sheen);
float sharp=saturate(.07+facet*.55+cut*.26+.14*u+.14*flash);
float3 metal=lerp(.68*steel,silver*1.53,sharp)+white*.50*cut;
float pulse=.5+.5*cos(2.7*ClockT);
float3 c=ink;
if(band==1.)c=lerp(ink,enamel,.39+.37*sharp+.13*u);
if(band==2.)c=lerp(.35*steel,steel*1.85,sharp);
if(band==3.)c=metal;
if(band==4.)c=lerp(.95*silver,white,.42*sharp+.28*flash+.07);
if(band==5.)c=lerp(.38*ink,float3(.042,.029,.069),light);
if(band==6.)c=lerp(float3(.062,.054,.098),float3(.21,.23,.295),sharp)*(.55+.5*u);
if(band==7.){
    float type=saturate(.61*sharp+.28*u+.23*v);
    c=lerp(float3(.016,.20,.52),aqua,type);
    c+=opal*(.67*cut+.25*flash+.14*pulse+.42*v);
    c+=white*smoothstep(.88,.98,type)*.44;
    float2 facetUV=float2((x-(x<0.?-6.9:49.7))*.34,(q+1.75)*.58);
    float2 spark=abs(facetUV);
    float sparkle=1.-smoothstep(.82,1.15,max(spark.x,spark.y)+min(spark.x,spark.y)*3.73);
    c+=float3(2.38,3.8,4.52)*sparkle*(.55+.45*pulse);
    if(x<1.) c=lerp(c,white,.19+.55*saturate(-x*.08));
}
if(band==8.)c=lerp(aqua,opal,.25+.5*pulse+.25*u);
if(band==9.){
    // Two prismatic planes, with a cool reflection near the shoulder
    // and a sliver of the sky reflected at the point.
    float along=saturate((x-58.)/132.);
    float edge=abs(q)*.136;
    float sky=saturate(.50+.43*sin(.051*x+.17*q)+.09*sin(.22*x));
    float plane=smoothstep(-.47,.47,q);
    float3 shadow=lerp(float3(.04,.207,.44),float3(.19,.62,.99),sky);
    float3 reflection=lerp(float3(.14,.51,.93),float3(.72,1.47,1.86),sky);
    c=lerp(shadow,reflection,plane)*(.97+.1*edge);
    float seam=frac(.0082*(x+q*.78)-.27*ClockT);
    float caustic=smoothstep(.78,.81,seam)*(1.-smoothstep(.81,.99,seam));
    c+=float3(.32,.59,.74)*(.15*caustic+smoothstep(.69,.98,along)*.69);
    c=lerp(c,float3(.025,1.64,2.47),.68*smoothstep(.70,1.,along));
    // Paired diamond scrolls turn into a fine hairline; no repeated stamps.
    float dx=abs((x-100.)*.16)+abs(q);
    float dl=abs((x-150.)*.235)+abs(q);
    float etched=1.-smoothstep(.13,.35,min(abs(dx-2.43),abs(dl-1.97)));
    float taper=1.-smoothstep(85.,127.,x);
    c=lerp(c,enamel,.74*etched);
    c+=frost*(.25*etched+taper*.22);
}
if(band==10.)c=lerp(silver,white,.21+.39*sharp+.29*flash)+float3(0.,.16,.26);
if(band==11.)c=lerp(enamel,opal,.1+.2*facet+.38*cut+.17*v);
float lightRun=abs(frac(.0046*x-.295*ClockT)-.5);
float streak=1.-smoothstep(.001,.028,lightRun);
float sheenMask=(band>=7.||band==4.)?1.:.19;
c+=sheenMask*(frost*(streak*.42+Swing*.23)+aqua*Swing*.4);
return c;
