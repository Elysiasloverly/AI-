// Baka • Hanami. World-space view, degrees of azimuth and elevation.
// T_HanamiCloudFields stores light transport, not colours. Independent drift for
// cirrus, towers and the wisps beneath them. Never put the zenith seam in view.
float3 ray = normalize(-Parameters.CameraVector.xyz);
float h = degrees(asin(clamp(ray.z,-1.,1.)));
float u = atan2(ray.y,ray.x+1.e-7)*.159154943;
float3 key = ResolvedView.AtmosphereLightDirection[0].xyz;
float dusk = dot(key,key)>.1 ? saturate((.743145-key.z)*2.973) : 0.;
float hour = radians(SunAzimuth + 61.*dusk);
float altitude = radians(SunElevation - 5.2*dusk);
float3 sun = float3(cos(hour)*cos(altitude),sin(hour)*cos(altitude),sin(altitude));
float distanceToSun = length(sun-ray);
float aureole = exp(-distanceToSun*4.8);
float nearSun = exp(-distanceToSun*1.86);
float s = Clock * WindSpeed;
float2 coord = float2(u-s*.00046, 1.-clamp(h,.15,71.85)/72.);
float4 ice = Texture2DSampleLevel(Field, FieldSampler, float2(u-s*.00093+.072,coord.y),0);
float2 curl = float2(ice.b-.5,ice.a-.5);
float2 w = coord+curl*float2(.001,.0027);
float4 cum = Texture2DSampleLevel(Field, FieldSampler, w,0);
float4 wisp = Texture2DSampleLevel(Field, FieldSampler, float2(u-.042-s*.00029,1.-clamp(h*1.49+2.,.2,71.8)/72.),0);
float vapour = smoothstep(.34,.81,ice.a)*(.56+.44*ice.b);
float thin = smoothstep(.55,.92,wisp.b)*smoothstep(.28,.90,wisp.a);
float pole = 1.-smoothstep(54.,70.,h);
float atHorizon = 1.-smoothstep(-3.,18.,h);
float3 air = lerp(float3(.103,.367,.89),float3(.12,.101,.467),dusk);
float3 mid = lerp(float3(.505,.539,1.14),float3(.88,.24,.655),dusk);
float3 rose = lerp(float3(1.51,.585,.586),float3(1.55,.22,.234),dusk);
float3 cream = lerp(float3(2.34,1.31,.76),float3(1.72,.568,.229),dusk);
float3 col = lerp(mid,air,smoothstep(14.,63.,h));
col = lerp(col,rose,1.-smoothstep(3.,26.,h));
col = lerp(col,cream,1.-smoothstep(-3.,9.,h));
col += float3(.92,.52,.21)*nearSun+float3(.71,.525,.22)*aureole;
col += float3(.07,.036,.025)*(ice.b-.5)*pole;
float3 highCloud = lerp(float3(1.08,.75,.975),float3(.96,.405,.453),dusk);
col = lerp(col,highCloud+nearSun*float3(1.08,.82,.54),vapour*pole*.53);
col += thin*float3(.46,.354,.28)*pole;
float dist = smoothstep(-1.,5.9,h)*pole;
// Warm peach half-tones give way to lavender in the underside. A little
// posterisation on lit folds ties them into the painted trees and eaves.
float shade = saturate((cum.g-.13)*1.15);
shade = lerp(shade,(floor(shade*5.)+smoothstep(.3,.72,frac(shade*5.)))*.2,.28);
float3 base = lerp(float3(.174,.163,.465),float3(.134,.066,.265),dusk);
float3 soft = lerp(float3(.599,.425,.728),float3(.537,.172,.364),dusk);
float3 top = lerp(float3(1.68,1.14,.997),float3(1.57,.651,.42),dusk);
float3 cloud = lerp(base,soft,smoothstep(.04,.50,shade));
cloud = lerp(cloud,top,smoothstep(.32,1.,shade));
cloud *= .921 + .154*cum.b;
cloud += nearSun * lerp(float3(.169,.074,.079),float3(.95,.672,.394),shade);
cloud += float3(1.20,.68,.33)*aureole*(.25+.81*shade);
cloud = lerp(cloud,col,.37*atHorizon);
float alpha = cum.r*dist;
col = lerp(col,cloud,alpha);
float edge = cum.r*(1.-cum.r)*4.*dist;
col += float3(1.69,.802,.363)*edge*(.06+.39*nearSun)*(.21+.79*shade);
float3 amber = lerp(float3(1.,.65,.32),float3(1.,.36,.086),dusk);
float forward = 1.-alpha*.78;
float2 local = float2(dot(ray.xy,float2(-sin(hour),cos(hour))), ray.z-sun.z);
float angle = atan2(local.y,local.x+1.e-6);
float fan = .47+.26*sin(13.*angle+.62)+.19*sin(26.*angle+.19)+.08*sin(59.*angle);
col += amber*pow(max(0.,fan),2.8)*.53*exp(-distanceToSun*3.4)*forward;
float disk = 1.-smoothstep(.023*SunSize,.025*SunSize,distanceToSun);
col += (amber*(.87*exp(-distanceToSun*8.)+3.*exp(-distanceToSun*34.))+
       float3(10.,7.9,4.6)*disk)*forward;
col += amber*.13*smoothstep(.39,.74,wisp.b)*(1.-smoothstep(1.,5.,abs(h-5.)))*dist;
col = lerp(float3(.79,.427,.604),col,smoothstep(-8.,1.,h));
return max(0.,col*SkyEnergy);