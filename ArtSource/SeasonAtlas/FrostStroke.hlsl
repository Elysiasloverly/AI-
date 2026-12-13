// Local +X is the leading edge of the mesh. EffectTime already subtracts this checkout's game time.
float2 p = float2(1.-2.*UV.x, 2.*UV.y-1.);
float t=max(EffectTime,0.);
float life=saturate(t/max(.015,EffectState.y));
float r=length(p), a=atan2(p.y,p.x+.000001);
float aa=clamp(fwidth(r)*.86,.003,.063);
float3 midnight=float3(.008,.021,.145), iris=float3(.32,.105,1.28);
float3 blue=float3(.024,.42,2.41), aqua=float3(.064,2.46,4.55);
float3 pearl=float3(6.8,8.6,8.7), honey=float3(5.,2.31,.41);
float3 baseHue=lerp(float3(1.,1.,1.),max(Tint.rgb,.12),.24);
float person=step(100.5,Mask.r)*step(Mask.r,102.5);
float3 C=0.;
float A=0.;
