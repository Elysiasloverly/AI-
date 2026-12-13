// Shattered star versus a glass snow lotus. Large shards open before the outer filaments dissolve.
float k=saturate(t/max(.02,EffectState.y));
float e=1.-pow(1.-k,3.);
float endFade=1.-smoothstep(.44,1.,k);
float N=comet?9.:6.;
float rot=comet?.3*e:-.24*e;
float2 q=B.sector(r,a+rot,N);
float cell=fmod(floor((a+rot)*N/6.2831853+.5)+N,N);
float h=K.rand(cell+8.);
float tip=(.18+e*.69)*(comet?.54+.46*h:.91+.08*h);
float base=.03+.28*k*k;
float taper=min((q.x-base)*.46,(tip-q.x)*(.19+.08*h));
float d=abs(q.y)-taper;
float shard=1.-smoothstep(0.,px,d);
float seal=B.pen(d+.009,.006,px);
float facet=B.pen(q.y,.005,px)*shard;
float split=step(0.,q.y)*shard;
float ring=B.pen(r-.23-.46*e,.011*(1.-k),px)*smoothstep(-.4,.49,sin(a*4.-e*2.2));
float lace=B.pen(r-.16-.628*e,.004,px)*smoothstep(-.21,.28,cos(a*6.+k));
float star=B.star(B.turn(p,comet?.34:-.4)*float2(.81,1.23),.77*(1.-e),px);
float dust=K.chips(p,a,27.,.19+.77*e,.014,px);
float hot=exp2(-6.6*r)*(1.-k);
float tendril=0.;
if (comet)
{
    float ripple=.43+.1*sin(a*8.+k*7.)+.05*sin(a*17.-k*9.);
    tendril=B.pen(r-ripple*e,.027*(1.-k),px);
    // The impact tears open into counter-rotating tongues of cobalt fire, rather than a second snowflake.
    float spin=a+3.9*r+.81*sin(a*3.+t*6.)-t*8.;
    float fireBand=abs(r-ripple*e);
    float bladeEdge=sin(spin*5.+2.7*cos(a*4.-r*8.));
    float curl=B.pen(fireBand,.025+.098*saturate(.5+bladeEdge*.5),px);
    float splitArc=B.pen(r-.19-.46*e-.13*sin(a*5.+t*8.),.009,px)*smoothstep(-.48,.61,cos(spin*5.));
    float plume=smoothstep(.09,.86,cos(spin*7.-r*13.))*K.gate(r,.16,.77*e+.19,.19);
    float fragment=B.pen(abs(q.y)+.19*abs(q.x-tip)-.037,.018,px);
    shard=plume+curl*.82;
    seal=splitArc;
    facet=fragment;
    split=curl;
    ring*=.31;
    lace*=.25;
}
else
{
    float2 m=B.sector(r,a+.5236+rot,6.);
    tendril=B.pen(abs(m.y)-.1*sin(m.x*7.4/max(.1,e)),.009,px)*K.gate(m.x,.09,.43*e,.076);
}
float3 hue=comet?float3(.08,.52,2.61):float3(.22,1.51,2.94);
float3 second=comet?float3(.27,.13,1.9):jade;
C=ink+shard*hue*.57+second*split*.6+frost*(seal+ring+hot+tendril)+snow*(star+facet*.31+hot*.62)+gilt*(lace+dust);
OutColor=C;
float behind=Parameters.ScreenPosition.w-SceneTextureLookup(GetDefaultSceneTextureUV(Parameters,PPI_SceneDepth),PPI_SceneDepth,false).r;
A=saturate(facet+shard*.76+seal+ring+star+lace+dust+tendril+hot);
return A*endFade*(1.-person*lerp(.58,.94,e))*(1.-smoothstep(90.,250.,behind))*(1.-smoothstep(.91,1.,r));
