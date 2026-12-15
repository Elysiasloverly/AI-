// The last coral clouds face west. First light breaks on the opposite side.
float3 ray=normalize(-Parameters.CameraVector.xyz);
float lon=atan2(ray.y,ray.x+1.e-7)*.159154943;
float lat=clamp(degrees(asin(clamp(ray.z,-1.,1.))),.15,71.85)/72.;
float4 field=Texture2DSampleLevel(Field,FieldSampler,float2(lon-Clock*.00046,1.-lat),0);
float3 col=lerp(float3(.133,.168,.34),float3(.006,.008,.061),smoothstep(0.,.52,ray.z));
float3 cloud=lerp(float3(.018,.021,.069),float3(.17,.24,.44),field.g);
float d=length(ray-moon);
float low=1.-smoothstep(.02,.43,ray.z);
float west=exp(-length(ray-float3(.085,.996,.02))*2.2);
float east=exp(-length(ray-float3(.925,.378,.01))*2.25);
float3 embers=lastLight*float3(.39,.075,.102)*(.36+west);
float3 daybreak=dawn*float3(.93,.344,.184)*(.39+east);
col+=low*(embers+daybreak)+dawn*float3(.078,.141,.236);
cloud+=(embers+daybreak)*(.23+.91*field.g)*(.46+.54*low)+dawn*float3(.072,.069,.131);
col=lerp(col,cloud+float3(.31,.56,.89)*exp(-d*5.)*(.13+field.g)*moonPresence,field.r);
return col+moonPresence*float3(.31,.58,.99)*(.56*exp(-d*6.)+3.*(1.-smoothstep(.045,.048,d)))*(1.-field.r*.68);
