// XY and HeightId are authored in mesh space, one id per solid.
// EffectState packs yaw cos/sin times scale and the vertical scale. Age starts at impact.
float id=round(HeightId.y);
float k=frac(52.982*frac((id+1.)*.06711056));
float s=max(0.,EffectTime);
float3 v=float3(XY.xy,HeightId.x);
float3 delta;
if(id<23.5){
    float lag=id<.5 ? 0. : (id<6.5 ? .023+.034*k : .003+.037*k);
    float growth=saturate((s-lag)/(.10+.032*k));
    growth=1.-pow(1.-growth,3.);
    float shrink=smoothstep(.183+.08*k,.417+.04*k,s);
    float opens=smoothstep(.033+.02*k,.234,s);
    float limb=lerp(.35,1.,growth)*(1.+.39*opens);
    float retract=shrink*shrink;
    delta.xy=v.xy*(limb+.18*shrink-1.);
    delta.z=v.z*(growth*(1.-.77*retract)-1.)-67.*(1.-growth)-57.*shrink;
}else{
    // Chips leave the opening fissures at different speeds and fall under gravity.
    float flight=saturate((s-.014-.085*k)/(.43+.19*k));
    float travel=flight*(2.-flight);
    float arc=4.*flight*(1.-flight);
    delta.xy=v.xy*(travel-.93+.08*arc);
    delta.z=(arc-1.)*v.z;
}
return float3(delta.x*EffectState.x-delta.y*EffectState.y,
              delta.x*EffectState.y+delta.y*EffectState.x,delta.z*EffectState.z);