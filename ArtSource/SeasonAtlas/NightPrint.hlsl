float3 c=Beauty.rgb;
float z=DepthData.r;
float3 d=normalize(Place.xyz-Eye.xyz+float3(0.,0.,.001));
float lum=dot(c,float3(.28,.58,.14));
float3 mist=SKY_TINT;
float3 alight=GROUND_TINT;
[branch] if (z>110000.) {
    float3 moon=normalize(float3(.8,.61,.224));
    float r=length(d-moon);
    float sky=smoothstep(.015,.64,d.z);
    float lumCloud=smoothstep(.125,.50,lum);
    float3 color=lerp(mist*.78,float3(.024,.045,.157),sky);
    color+=float3(.224,.206,.341)*(lumCloud-.38)+.32*(c-lum);
    float a=atan2(d.y,d.x+.00001);
    float2 p=float2(a,asin(clamp(d.z,-1.,1.)))*64.;
    float2 cell=floor(p);
    float3 seed=frac(cell.xyx*float3(.1031,.103,.0973));
    seed+=dot(seed,seed.yzx+33.33);
    float h=frac((seed.x+seed.y)*seed.z);
    float twinkle=.71+.29*sin(View.GameTime*1.9+56.*h);
    float2 starDelta=frac(p)-float2(.14+.76*frac(h*436.),.16+.74*frac(h*235.));
    float stars=(1.-smoothstep(.014,.102,length(starDelta)))*step(.824,h)*twinkle;
    color+=stars*smoothstep(.02,.24,d.z)*(1.-lumCloud*.96);
    if (AURORA) {
        float wind=View.GameTime*.071;
        float fold=.25+.096*sin(4.95*a+wind)+.045*sin(10.*a-wind)+.03*sin(16.*a);
        float v=d.z-fold;
        float band=smoothstep(-.026,.009,v)*exp(-abs(v)*7.);
        color+=lerp(float3(.08,.78,.58),float3(.42,.08,.63),smoothstep(.0,.22,v))*band*(.62+.16*sin(a*52.+wind)+.09*cos(a*189.));
    }
    color+=float3(.48,.78,.99)*(.39*exp(-6.*r)+.43*exp(-23.*r));
    color+=.064*exp(-abs(r-.108)*391.);
    float disc=1.-smoothstep(.044,.046,r);
    color=lerp(color,float3(.91,.99,1.),disc);
    return saturate(color);
}
float person=step(100.5,Mark.r)*step(Mark.r,102.5);
float safe=(1.-person)*(1.-smoothstep(.15,.41,c.r-c.g));
float fog=smoothstep(1650.,7550.,z);
float3 grade=c*alight+mist*.081;
return saturate(lerp(c,lerp(grade,mist,.42*fog),safe));