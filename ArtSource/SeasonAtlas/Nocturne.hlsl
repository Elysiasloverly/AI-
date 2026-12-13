// Angular cloud coverage, waxing disc and a slow curtain over the frozen lake.
float3 ray=normalize(-Parameters.CameraVector.xyz);
float lon=atan2(ray.y,ray.x+1.e-7)*.159154943;
float lat=clamp(degrees(asin(clamp(ray.z,-1.,1.))),.15,71.85)/72.;
float4 field=Texture2DSampleLevel(Field,FieldSampler,float2(lon-Clock*.00046,1.-lat),0);
float3 col=lerp(float3(.133,.168,.34),float3(.006,.008,.061),smoothstep(0.,.52,ray.z));
float3 cloud=lerp(float3(.018,.021,.069),float3(.17,.24,.44),field.g);
float3 moon=normalize(float3(.8,.61,.224));
float d=length(ray-moon);
col=lerp(col,cloud+float3(.31,.56,.89)*exp(-d*5.)*(.13+field.g),field.r);
return col+float3(.31,.58,.99)*(.56*exp(-d*6.)+3.*(1.-smoothstep(.045,.048,d)))*(1.-field.r*.68);