// Sample-local print grade after the project's combat filter. Depth isolates the
// skydome from gameplay and the light wash fades out in the foreground.
float3 c=Beauty.rgb;
float z=DepthData.r;
float3 direction=normalize(Place.xyz-Eye.xyz+float3(0.,0.,.001));
float3 key=ResolvedView.AtmosphereLightDirection[0].xyz;
float evening=dot(key,key)>.1 ? saturate((.743145-key.z)*2.973) : 0.;
float hour=radians(24.+61.*evening),elevation=radians(13.5-5.2*evening);
float3 sun=float3(cos(hour)*cos(elevation),sin(hour)*cos(elevation),sin(elevation));
float r=length(sun-direction);
float day=1.-evening;
float3 honey=lerp(float3(1.,.698,.393),float3(1.,.537,.29),evening);
float lum=dot(c,float3(.296,.585,.119));

[branch] if(z>110000.) {
    // Deep violet in the underside, bloom into ivory through the warm band.
    float rise=saturate((lum-.315)*3.56);
    float chroma=c.r-c.b;
    float warmth=smoothstep(-.111,.082,chroma);
    float high=smoothstep(.24,.83,direction.z);
    float3 indigo=lerp(float3(.373,.349,.68),float3(.208,.337,.624),high);
    float3 mauve=lerp(float3(.942,.75,.892),float3(.477,.68,.977),high);
    float3 pink=lerp(float3(1.,.701,.744),float3(1.,.849,.736),warmth);
    float3 top=lerp(mauve,pink,smoothstep(-.083,.046,chroma));
    float3 lit=lerp(indigo,top,smoothstep(.03,1.,rise));
    lit+=float3(.108,.083,.071)*(rise-.69);
    lit+=.47*(c-lum);
    lit+=float3(.075,.033,.020)*smoothstep(.57,.66,lum);
    float3 duskTint=c*float3(1.12,1.17,1.27)+float3(.029,.032,.087);
    c=lerp(duskTint,lit,day);
    float halo=exp(-r*6.3);
    float2 delta=float2(dot(direction.xy,float2(-sin(hour),cos(hour))),direction.z-sun.z);
    float a=atan2(delta.y,delta.x+.000001);
    float streak=.43+.19*sin(a*14.)+.15*sin(a*31.)+.16*sin(a*7.)+.06*sin(a*61.);
    c+=honey*halo*(.135+.30*streak*streak);
    float3 shoulder=float3(.92,.756,.698);
    float3 headroom=float3(.104,.193,.219);
    c=min(c,shoulder)+headroom*(1.-exp(-max(c-shoulder,0.)/headroom));
    c+=float3(1.,.76,.48)*.128*exp(-r*21.);
    float disc=smoothstep(.693,.785,lum);
    c=lerp(c,float3(1.,1.,.978),disc);
    return saturate(c);
}
float distanceFade=smoothstep(1480.,6700.,z);
float glow=exp(-r*6.9)*smoothstep(625.,2480.,z);
float person=step(100.5,Mark.r)*step(Mark.r,102.5);
float safe=(1.-person)*(1.-smoothstep(.19,.39,c.r-c.g));
float skyLight=smoothstep(.35,.76,lum);
float3 bounce=lerp(float3(.059,-.012,.057),float3(.063,.011,-.018),skyLight);
c+=safe*day*bounce*(.36+.66*distanceFade);
float mist=distanceFade*(.17+.27*day);
c=lerp(c,lerp(float3(.738,.414,.49),float3(.903,.674,.767),day),mist*safe);
c+=honey*glow*.23;
return saturate(c);