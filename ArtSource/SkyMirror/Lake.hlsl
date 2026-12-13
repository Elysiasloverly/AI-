float3 eyeRay=normalize(-Parameters.CameraVector.xyz);
float2 p=Place.xy;
float distanceFade=smoothstep(.016,.32,-eyeRay.z);
float microLod=1.-smoothstep(.5,3.7,length(fwidth(p))*.12);
float t=Clock;
float2 sw=float2(dot(p,float2(.016,.004)),dot(p,float2(-.004,.026)));
float crossWind=sin(sw.x*.52+sw.y*.12+t*.76)+.41*sin(sw.y*.34-t*.64);
float capillary=sin(sw.x*2.44+sw.y*.57+crossWind+t*.98)*.56+sin(sw.x*4.52+sw.y*.29-t*.71)*.44;
float wave=sin(sw.x+1.07*crossWind-t*.82)*.62+sin(sw.x*1.65-sw.y*.21+t*1.18)*.38;
float roll=sin(sw.y*.53+t*.7+wave*.7);
float2 gradient=float2(wave+.39*capillary*microLod,roll*.45+crossWind*.29);
float2 ripples=0.;
float foam=0.;
float3 wakes[5]={Wake0.rgb,Wake1.rgb,Wake2.rgb,Wake3.rgb,Wake4.rgb};
[unroll] for (int i=0;i<5;i++)
{
    float3 circle=wakes[i];
    float2 d=p-circle.xy;
    float r=length(d)/max(.5,circle.z);
    float gate=step(.1,circle.z)*smoothstep(11.,41.,r)*(1.-smoothstep(60.,216.,r));
    float phase=6.28318*(r*.0121-t*.68+i*.115)+.143*roll;
    float crest=cos(phase);
    ripples+=gate*normalize(d+.001)*sin(phase);
    foam+=gate*(smoothstep(.950,.996,crest)+.37*smoothstep(.90,.992,cos(phase+1.04)))*(.61+.39*roll);
}
float2 slope=gradient*(.0035+.0020*distanceFade)*(.5+.29*crossWind)+.013*ripples;
float3 dir=reflect(eyeRay,normalize(float3(slope,1.)));
dir.z=abs(dir.z);
float mip=.45+distanceFade*.84;
// SKY
float3 glass=lerp(float3(.336,.338,.92),float3(.107,.135,.39),smoothstep(15.,75.,h));
float3 water=lerp(sky,glass,.058+.35*smoothstep(.0,.77,-eyeRay.z));
water*=lerp(float3(.966,.942,.989),float3(.686,.718,.815),distanceFade);
water+=float3(.013,.014,.042)*distanceFade;
float thread=sin(sw.x*.23+crossWind*.45+wave*.15+t*.77)*.5+.5;
float glints=smoothstep(.987,.998,thread)*smoothstep(.04,.48,roll)*microLod;
water+=float3(.61,.36,.34)*glints*(.34+warm);
water+=float3(.15,.075,.08)*(1.-distanceFade)*wave;
float sparkle=smoothstep(.78,.966,.65*wave+.35*capillary)*smoothstep(.14,.89,roll);
water+=float3(1.94,1.31,.846)*sparkle*microLod*(.075+.86*pool+.22*warm);
water+=float3(1.15,.88,.79)*foam*.75;
float2 screen=GetViewportUV(Parameters);
float2 portraitUV=float2(screen.x,1.-screen.y)+slope*.29;
float4 actors=Texture2DSampleLevel(Portraits,PortraitsSampler,saturate(portraitUV),0);
float opacity=saturate(1.-actors.a)*CaptureOn;
float3 reflection=clamp(actors.rgb,0.,2.)*float3(.292,.278,.452)+float3(.042,.031,.092);
water=lerp(water,reflection,opacity*(.82-.16*distanceFade));
return max(0.,water);
