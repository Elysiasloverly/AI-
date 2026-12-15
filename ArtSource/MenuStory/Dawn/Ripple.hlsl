// The printed reflection drifts by about a texel. Keep the real gate, horizon,
// foreground reeds, paper and camera edges stationary, even on very wide monitors.
float2 uv=GetViewportUV(Parameters);
float y=uv.y*1080.;
float ripple=smoothstep(753.,790.,y)*(1.-smoothstep(908.,1000.,y));
ripple*=smoothstep(.35,.44,uv.x)*(1.-smoothstep(.72,.85,uv.x));
float w=sin(y*.31+ClockS*1.52+uv.x*23.)+.48*sin(y*.83-ClockS*1.94);
return uv+float2(w*.00083,.00021*sin(y*.32+ClockS*.96))*ripple;
