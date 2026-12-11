float x=abs(UV.x*2-1),y=UV.y;
float threads=pow(saturate(.5+.5*cos(UV.x*31+sin(UV.y*13-EffectAge*7)*.8)),10);
float body=exp(-x*8)+threads*.35;
float ends=smoothstep(0,.11,y)*(1-smoothstep(.68,1,y));
float dash=.63+.37*sin(UV.y*33-EffectAge*15);
float3 color=lerp(float3(.035,.28,.8),float3(.83,.98,1)*3,exp(-x*12));
return float4(color,saturate(body*ends*dash*Opacity*GroundFade));
