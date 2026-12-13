// World-space clouds stay continuous across the wall's ground-following segments.
// Custom primitive data supplies ground, along-axis, origin projection and inradius.
struct VoidInk {
    float pen(float d,float w,float aa) {return 1.-smoothstep(w,w+aa,abs(d));}
    float seed(float2 p) {
        float3 f=frac(float3(p.xyx)*float3(.1031,.1030,.0973));
        f+=dot(f,f.yzx+33.33);
        return frac((f.x+f.y)*f.z);
    }
    float cloud(float2 uv) {
        float2 f=frac(uv), i=floor(uv);
        f=f*f*(3.-2.*f);
        return lerp(lerp(seed(i),seed(i+float2(1,0)),f.x),lerp(seed(i+float2(0,1)),seed(i+1.),f.x),f.y);
    }
};
VoidInk B;
float4 wall=GetPrimitiveData(Parameters).CustomPrimitiveData[0];
float radius=GetPrimitiveData(Parameters).CustomPrimitiveData[1].x;
float along=dot(wall.yz,wall.yz)>.5 ? dot(Position.xy,wall.yz)-wall.w : dot(Position.xy,float2(.773,.635));
float x=along/max(200.,VisualHeight);
float h=saturate((Position.z-GroundHeight)/max(100.,VisualHeight));
float t=EffectAge;
float p=saturate(Progress);
float elapsed=max(0.,t-WarningSeconds);
float impact=exp(-elapsed*4.8)*Phase;
float aa=clamp(fwidth(h)*.73,.0018,.017);
float3 ink=float3(.018,.008,.095);
float3 iris=float3(.39,.043,1.15);
float3 lilac=float3(1.28,.35,3.14);
float3 ice=float3(.49,2.29,3.65);
float3 pearl=float3(5.2,3.5,7.35);
float3 brass=float3(3.25,1.61,.43);
float3 color=0.;
float alpha=0.;
float limit=radius>0. ? 1.-.86*smoothstep(1.73,1.94,abs(along)/radius) : 1.;
[branch] if(Style<.5) {
    // Ink-wash ridges and luminous mist at the foot of each curtain.
    float2 q=float2(x,h);
    float cover=B.cloud(q*float2(2.39,3.65)+float2(.06*t,8.));
    float field=B.cloud(q*float2(5.36,5.82)+cover+float2(-t*.097,4.73));
    float grain=B.cloud(q*float2(21.,13.)+field*1.4+float2(-.14*t,.08*t));
    float veil=.44*cover+.38*field+.18*grain;
    float ridge=.181+.084*sin(x*7.1+2.)+.047*cos(x*12.7)+.119*grain;
    float distant=ridge+.102+.082*cos(9.7*x-.5);
    float mountains=(1.-smoothstep(ridge-.014,ridge+.012,h))*.73+
        (1.-smoothstep(distant-.018,distant+.006,h))*.24;
    float fog=exp(-abs(h-distant)*9.7)*(.35+veil);
    float aurora=.57+.12*sin(x*2.73+.53*t)+.07*sin(x*6.48-.41*t)+.072*veil;
    float stream=exp(-abs(h-aurora)*12.3)*smoothstep(.22,.81,veil);
    float filaments=.51+.33*sin(x*43.+field*2.3)+.13*cos(x*114.-t*1.9);
    float stars=0.;
    float2 grid=q*float2(12.,14.)-float2(.08,.45)*t;
    float2 cell=floor(grid);
    float b=B.seed(cell);
    float2 uv=frac(grid)-float2(.18+.63*frac(17.*b),.2+.58*frac(63.*b));
    stars=step(.67,b)*(.68+.31*sin(73.*b+t*2.1))*saturate(
        exp(-length(uv)*19.)*2.5+.8*B.pen(min(abs(uv.x),abs(uv.y)),.008,.035)*(1.-smoothstep(.04,.28,length(uv))));
    // Hanging links on two sloping spans, with a repeating paper seal.
    float span=frac(abs(x)*.58)-.5;
    float sag=.613+.83*span*span;
    float chainU=x*12.;
    float chainV=(h-sag)*13.;
    float linkH=length(float2((frac(chainU)-.5)*1.79,chainV*3.23));
    float linkV=length(float2((frac(chainU+.5)-.5)*1.87,chainV*6.08));
    float linkAA=clamp(aa*31.,.05,.39);
    float chain=max(B.pen(linkH-.74,.073,linkAA),B.pen(linkV-.71,.082,linkAA));
    float hanging=abs(span+.005*sin(t*1.54+x*2.)*saturate(1.-h));
    float sealD=max(hanging/.023,abs(h-.485)/.103);
    float paper=1.-smoothstep(.95,1.08,sealD);
    float trim=B.pen(sealD-.88,.032,aa*12.)+paper*B.pen(frac(h*34.)-.5,.082,.13)*step(.002,hanging);
    float strand=B.pen(hanging,.0012,aa)*smoothstep(.571,.598,h)*(1.-smoothstep(.608,.62,h));
    float block=abs(frac(x*.58)-.5);
    float pillar=B.pen(block,.008,aa)+.7*B.pen(block-.021,.0017,aa);
    float crest=.866+.062*cos(3.64425*x);
    float lineA=B.pen(h-crest,.0031,aa);
    float lineB=B.pen(h-crest+.029,.0018,aa);
    float diamond=B.pen(abs(h-crest+.014)+abs(frac(x*8.12)-.5)*.133-.035,.002,aa);
    float border=B.pen(h-.037,.0042,aa)+.72*B.pen(h-.064,.002,aa);
    float bars=saturate(pillar*.71+lineA+lineB*.72+border);
    float glints=saturate(stars+trim*.75+strand+diamond*.78);
    float edge=exp(-h*17.)+exp(-abs(crest-h)*27.);
    float3 sky=lerp(ink,iris*.63,smoothstep(.24,.74,veil));
    sky+=float3(.035,.27,.72)*fog+ice*.37*stream*(.43+filaments);
    sky=lerp(sky,ink*.31,saturate(mountains));
    color=lerp(sky,ink*.36,paper);
    color+=iris*(edge*.63+bars*.76)+brass*(chain*.76+trim*.61+diamond*.63);
    color+=ice*bars*.62+pearl*(glints*.61+lineA*.38+border*.53);
    // Preview low stakes, then lift the face of the wall in a travelling wave.
    float rise=smoothstep(0.,.54,elapsed);
    float top=lerp(.042+.081*p,1.04,rise)+(.025*sin(x*6.1-t*3.)+.018*grain)*(1.-rise);
    float curtain=1.-smoothstep(top-.018,top+.017,h);
    float lip=exp(-abs(h-top)*79.)*(1.-rise);
    float warning=(1.-Phase)*(.35+.65*p);
    float marker=B.pen(block,.003,aa)*(1.-smoothstep(.25,.54+p*.26,h));
    float installed=.49+.20*veil+.11*mountains+.18*stream;
    alpha=saturate(installed+bars*.58+paper*.46+glints*.65+chain*.68+edge*.21);
    alpha=(alpha*curtain*(1.-smoothstep(.922,1.,h)))*
         (.45+.55*Phase)+lip*.83+marker*warning;
    color+=pearl*(lip+warning*marker*.39)+lilac*impact*(.31+edge);
    // Thin only the part of the wall between the local camera and player.
    float3 sight=ViewTarget-CameraPosition;
    float z=dot(Position-CameraPosition,sight)/max(1.,dot(sight,sight));
    float distanceToSight=length(Position-(CameraPosition+saturate(z)*sight));
    float aperture=1.-smoothstep(FadeRadius*.84,FadeRadius*1.65,distanceToSight);
    float nearCamera=1.-smoothstep(55.,240.,length(Position-CameraPosition));
    float front=step(0.,z)*step(z,1.);
    alpha*=lerp(1.,WindowOpacity,max(aperture*front,nearCamera));
} else {
    float y=abs(UV.y*2.-1.);
    float aaFloor=clamp(fwidth(y)*.75,.022,.23);
    float flow=frac(abs(x)*3.4+t*.76);
    float chevron=B.pen(flow-.7*y-.15,.04,.052)*(1.-smoothstep(.6,.74,y));
    float spine=B.pen(y,.075,aaFloor);
    float border=B.pen(y-.81,.041,aaFloor);
    float pulse=.58+.42*sin(t*6.28+cos(x*6.));
    color=iris+pearl*(spine*.69+border*.34)+brass*chevron;
    alpha=(.33+spine+border*.62+chevron*.69)*lerp(.67+.33*pulse,1.,Phase)*(1.-smoothstep(.89,1.,y));
}
return float4(color,saturate(alpha*GroundFade)*limit);