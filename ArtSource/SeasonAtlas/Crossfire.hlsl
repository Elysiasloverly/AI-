// M_Crossfire, NS_BossMonument. The sprite's local +X edge is U=0.
// Tint.r selects the volley, g = longitudinal extent in hit radii, b = released.
// Use the same remapped controller inputs on all three layers.
struct Lacquer
{
    float stroke(float x,float w,float aa) { return 1.-smoothstep(w,w+aa,abs(x)); }
    float seed(float x) { return frac(52.982*frac(x*.06711056)); }
};
Lacquer B;
float2 p=float2(1.-2.*UV.x,2.*UV.y-1.);
float t=EffectTime;
float form=EffectState.z;
float warm=saturate(EffectState.x);
float flash=saturate(EffectState.w);
float violet=Tint.r;
float3 midnight=lerp(float3(.109,.006,.024),float3(.043,.007,.154),violet);
float3 edge=lerp(float3(.80,.022,.016),float3(.40,.013,.81),violet);
float3 flame=lerp(float3(3.8,.39,.012),float3(2.65,.046,.69),violet);
float3 silk=lerp(float3(6.82,2.64,.132),float3(4.41,.70,3.70),violet);
float3 ivory=lerp(float3(18.,12.,3.97),float3(7.,10.3,18.),violet);
float3 white=float3(33.,25.,19.);
float3 paint=0.;
float alpha=0.;
[branch] if(form<13.5)
{
    // One chevron track per direction. Opposing salvos leave the centre open.
    float d=1.-abs(p.y);
    float side=p.y;
    float aa=clamp(fwidth(p.y)*.78,.014,.104);
    float lengthR=max(.001,Tint.g);
    float x=p.x*lengthR*.5;
    float speed=2.55+warm*1.17;
    float march=x-t*speed;
    float lanes=frac(march*.204+.12);
    float arc=abs(side-.36);
    float chevron=lanes+.246*arc;
    float tip=B.stroke(chevron-.55,.014,.019)* (1.-smoothstep(.218,.31,arc));
    float echo=B.stroke(chevron-.485,.008,.016)*(1.-smoothstep(.122,.219,arc));
    float border=B.stroke(d-.058,.025,aa);
    float ticks=step(.83,frac(march*.61))*B.stroke(d-.169,.055,aa);
    float onset=smoothstep(.1,.94,warm);
    float highlight=pow(saturate(.5+.5*cos((march*.204-.52)*6.283185)),8.);
    float halo=exp(-abs(d-.06)*8.);
    float foil=(.22+.78*onset)*(tip+echo*.66+ticks*.42);
    float red=border*(.67+.30*highlight);
    float ribbon=.035+.079*onset+.081*halo;
    paint=lerp(midnight,edge*.69,halo);
    paint=lerp(paint,flame*.74,saturate(red));
    paint+=silk*(.37*border*highlight+.51*foil)+ivory*(tip*.49+.108*echo);
    alpha=saturate(ribbon+.68*red+.95*foil)*smoothstep(0.,.04,d);
}
else if(form<14.5)
{
    // A hot seam, an offset ink edge and strips of turbulent flame.
    // Velocity is in units of the projectile radius so a short trail grows
    // out of the launch point without stretching its pattern.
    float s=UV.x;
    float u=s*Tint.g;
    float y=p.y;
    float a=clamp(fwidth(y),.006,.048);
    float phase=u*1.85-t*15.6;
    float sweep=u*1.04-t*6.4;
    float brush=sin(phase+sin(phase*.63)*.7)+.53*sin(phase*2.1+1.3*y)+.27*sin(phase*5.27+2.);
    float bend=(.031*brush+.072*sin(sweep))*(.22+s);
    float v=y-bend;
    float fade=pow(saturate(1.-s),.68);
    float envelope=.12+.46*exp(-s*4.4)+.038*brush;
    float w=fade*max(.065,envelope);
    float dark=B.stroke(v,w*1.24,a);
    float body=B.stroke(v,w,a);
    float hot=B.stroke(v+.046*fade*sin(phase*.57),.48*w,a);
    float streak=B.stroke(v-.053*sin(sweep*1.27)*fade,.064*fade,a*.69);
    float tongues=0., gold=0.;
    [unroll] for(int i=0;i<3;i++)
    {
        float q=sweep+2.0944*i;
        float c=(.48+.24*sin(s*7.+i))*sin(q)*(.52+.48*fade);
        float b=v-c;
        float gap=smoothstep(-.54,.37,cos(q*.75+1.1*i));
        float strokeW=(.016+.063*gap)*fade;
        tongues+=gap*B.stroke(b,strokeW,a);
        gold+=B.stroke(b+strokeW+.021,.009,a*.65)*(.45+.55*gap);
    }
    float specks=0.;
    [unroll] for(int j=0;j<2;j++)
    {
        float z=u*.74-t*(3.6+.78*j)+.45*j;
        float n=floor(z);
        float pick=B.seed(n+14.7*j);
        float height=(.22+.62*B.seed(n*2.37+6.01*j))*(j==0?1.:-1.);
        float spot=abs(frac(z)-.48)*.178+abs(y-height+.07*sin(2.*u+n))*.75;
        specks+=B.stroke(spot,.011+pick*.017,a*.5);
    }
    float aura=exp(-abs(v)*5.6)*fade;
    paint=lerp(midnight,edge,saturate(body)) + flame*(.50*body+1.12*tongues+.42*aura);
    float filaments=B.stroke(v+.07*sin(phase*.81)+.049*brush,.012,a)*fade;
    float wash=exp(-abs(v)*3.8)*fade;
    paint+=silk*(.53*hot+gold)+ivory*(.78*streak+specks+.19*filaments)+flame*wash;
    paint+=white*(.07*hot+.36*specks+.08*filaments);
    alpha=saturate(.84*dark+.33*aura+.91*tongues+.87*gold+specks+.39*wash+.47*filaments);
    alpha*=smoothstep(.00,.034,s)*(1.-smoothstep(.46,1.,s))*(1.-smoothstep(.83,1.,abs(y)));
}
else
{
    // Rotating three-comma crest on a molten disc. The thin outer pressure
    // wave and glints sit outside the solid, collision-sized disc.
    float r=length(p);
    float aa=clamp(fwidth(r)*.75,.005,.044);
    float a=atan2(p.y,p.x+.000001);
    float spin=(1.-2.*violet)*t*3.65;
    float angle=a+spin;
    float q=angle-4.5*r+.12*sin(5.*angle+t*3.);
    float lobes=.5+.5*cos(3.*q);
    float jag=.013*sin(9.*angle+2.9*t)+.009*sin(17.*a-9.*t)+.008*cos(26.*a+12.*t);
    float m=r+jag*.43;
    float halo=exp(-abs(m-.47)*7.5);
    float shell=1.-smoothstep(.49,.49+aa,m);
    float disk=1.-smoothstep(.424,.424+aa,m);
    float crest=smoothstep(.44,.64,lobes)*(1.-smoothstep(.29,.426,r));
    float blossom=B.stroke(lobes-.55,.047,aa)*disk;
    float ring=B.stroke(m-.46,.018,aa)*(.38+.62*smoothstep(-.56,.72,cos(a+.43)));
    float sun=B.stroke(m-.397,.007,aa)*smoothstep(-.86,.79,sin(3.*q));
    float heart=1.-smoothstep(.052,.114,r);
    float vapor=saturate(1.-r/.486);
    float glow=exp(-abs(m-.493)*6.1);
    float ember=pow(saturate(.55+.42*sin(q*3.)),2.4)*vapor;
    float side=1.-smoothstep(.0,.11,abs(r-.565-.048*sin(q*3.)));
    float arc=side*smoothstep(.28,.90,lobes);
    float rim=B.stroke(r-.609-.074*cos(3.*angle),.009,aa)*smoothstep(-.5,.62,sin(3.*angle));
    float bow=B.stroke(length(float2(p.x+.11,p.y*.84))-.744,.013,aa)*smoothstep(.13,.47,p.x);
    float dice=frac((a+3.14159)*3.81972+spin*.44);
    float dash=B.stroke(r-.707,.033,aa)*smoothstep(.8,.94,dice)*smoothstep(-.42,.25,p.x);
    float flare=exp(-abs(p.y)*53.-abs(p.x)*3.1)+.46*exp(-abs(p.x)*76.-abs(p.y)*5.);
    float corona=pow(saturate(.53+.44*sin(a*9.-t*9.+sin(a*6.+r*12.))),2.5)*glow;
    float embers=B.stroke(r-.66-.082*cos(a*7.-spin*2.),.014,aa)*smoothstep(.89,.97,cos(11.*a+spin));
    paint=lerp(edge,midnight,shell);
    paint+=disk*(flame*(.62*crest+.091)+edge*.36)+silk*(arc+blossom*.46)+ivory*(.64*ember+.13*vapor);
    paint+=flame*(glow*.68+corona)+silk*(.79*corona+embers);
    paint+=ivory*(ring+.46*sun+.67*rim+.62*bow+dash)+white*(heart+.69*flare+.18*flash*halo);
    alpha=saturate(shell+halo*.58+arc+rim+bow+dash+flare*.89+corona+embers);
    alpha*=(1.-smoothstep(.86,1.,r));
}
float person=step(100.5,Mask.r)*step(Mask.r,102.5);
// These volleys pass through scenery. Keep a subdued silhouette under
// foreground props and avoid shearing the base of a sun against the floor.
float behind=Parameters.ScreenPosition.w-SceneTextureLookup(GetDefaultSceneTextureUV(Parameters,PPI_SceneDepth),PPI_SceneDepth,false).r;
float occluded=smoothstep(86.,245.,behind);
alpha*=lerp(1.,form>14.5 ? .54 : .29,occluded);
OutColor=paint;
return saturate(alpha)*saturate(EffectState.y)*(1.-person*.83);