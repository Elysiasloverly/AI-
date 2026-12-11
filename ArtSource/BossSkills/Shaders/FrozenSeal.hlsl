float2 p=(UV-.5)*2;float r=length(p),a=atan2(p.y,p.x);
float rim=1-smoothstep(.012,.03,abs(r-.88));
float spoke=pow(saturate(.5+.5*cos(a*6)),18)*(1-smoothstep(.58,.8,r))*smoothstep(.18,.35,r);
float lattice=1-smoothstep(.012,.035,abs(r-(.46+.09*cos(a*6))));
float alpha=max(rim*.8,max(spoke*.8,lattice*.7));
if(Style<.5)
{
    float clockRadius=lerp(.8,.16,Progress);
    float clock=1-smoothstep(.014,.03,abs(r-clockRadius));
    float ticks=(1-smoothstep(.018,.04,abs(r-.72)))*pow(saturate(.5+.5*cos(a*24)),8);
    alpha=max(alpha,max(clock*.85,ticks*.7));
}
else if(Style<1.5)
{
    float star=exp(-abs(p.x)*32)*exp(-abs(p.y)*3)+exp(-abs(p.y)*32)*exp(-abs(p.x)*3);
    alpha=max(star,alpha*.4);
}
else
{
    float waveRadius=lerp(.12,.96,Progress);
    alpha=max((1-smoothstep(.016,.055,abs(r-waveRadius)))*.95,spoke*(1-Progress)*.4);
}
float3 color=lerp(float3(.06,.37,.9),float3(.74,.98,1)*2.6,saturate(alpha));
return float4(color,saturate(alpha*Opacity*GroundFade));
