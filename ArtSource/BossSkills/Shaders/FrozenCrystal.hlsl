float facing=abs(dot(normalize(Normal),normalize(ViewDirection)));
float rim=pow(saturate(1-facing),1.6);
float2 p=UV*2-1;
float drift=.03*sin(UV.y*41)+.014*sin(UV.y*79+UV.x*13);
float seam=1-smoothstep(.003,.015,abs(frac(UV.x*4+UV.y*.37+drift)-.5));
float branches=1-smoothstep(.002,.009,abs(frac(UV.x*7-UV.y*.83+sin(UV.y*23+UV.x*29)*.025)-.5));
float fractures=pow(saturate(.5+.5*sin(UV.x*37+UV.y*53+sin(UV.y*17)*1.3)),19);
float facet=saturate(dot(normalize(Normal),normalize(float3(.4,-.3,.8)))*.5+.5);
float freeze=smoothstep(0,.32,EffectAge);
float urgency=smoothstep(.7,1,Progress);
float bright=saturate(rim*.8+seam*.6+branches*(.12+urgency*.28)+fractures*(.18+urgency*.4));
float3 color=lerp(float3(.025,.20,.42),float3(.16,.58,.85),facet)*1.25;
color=lerp(color,float3(.65,.95,1)*2.2,bright);
float alpha=(.38+facet*.15+bright*.36)*freeze;
if(Style>.5)
{
    color=lerp(float3(.025,.27,.58),float3(.86,1,1)*3.5,saturate(facet*.65+rim*.6+seam*.3));
    alpha=.91;
}
color+=float3(.32,.65,1)*Flash*.8;
return float4(color,saturate(alpha*Opacity*GroundFade));
