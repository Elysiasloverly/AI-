float2 p=(UV-.5)*2;float r=length(p),a=atan2(p.y,p.x);
float rim=1-smoothstep(.012,.03,abs(r-.88));
float spoke=pow(saturate(.5+.5*cos(a*6)),18)*(1-smoothstep(.58,.8,r))*smoothstep(.18,.35,r);
float lattice=1-smoothstep(.012,.035,abs(r-(.46+.09*cos(a*6))));
float crystalRadius = .57+.24*pow(abs(cos(a*3)),1.7);
float crystalPetal = 1-smoothstep(.007,.025,abs(r-crystalRadius));
float bevel = 1-smoothstep(.005,.019,abs(r-(.36+.17*abs(cos(a*6)))));
float alpha=max(rim*.8,max(spoke*.8,lattice*.7));
if(Style<.5)
{
    float clockRadius=lerp(.8,.16,Progress);
    float clock=1-smoothstep(.014,.03,abs(r-clockRadius));
    float ticks=(1-smoothstep(.018,.04,abs(r-.72)))*pow(saturate(.5+.5*cos(a*24)),8);
    float rank=pow(saturate(.5+.5*cos(a*12+Progress*.75)),9)*(1-smoothstep(.012,.037,abs(r-.94)));
    alpha=max(max(alpha,max(clock*.85,ticks*.7)),max(max(crystalPetal*.86,bevel*.60),rank));
}
else if(Style<1.5)
{
    float star=exp(-abs(p.x)*32)*exp(-abs(p.y)*3)+exp(-abs(p.y)*32)*exp(-abs(p.x)*3);
    alpha=max(star,max(alpha*.52,crystalPetal*.82));
}
else
{
    float waveRadius=lerp(.12,.96,Progress);
    alpha=max((1-smoothstep(.016,.055,abs(r-waveRadius)))*.95,spoke*(1-Progress)*.4);
}
float pressure=smoothstep(.68,1,Progress);
float3 color=lerp(float3(.08,.46,1.15),float3(.77,.98,1)*lerp(2.15,3.05,pressure),saturate(alpha));
return float4(color,saturate(alpha*Opacity*GroundFade));
