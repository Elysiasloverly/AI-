// 月符·凝辉. CPD keeps the lock age through a cosmetic refresh.
float2 p=(UV-.5)*2;
float r=length(p),a=atan2(p.y,p.x+.00001);
float progress=saturate((T-Birth)/max(.1,Duration));
float radius=.8*lerp(1.,EndRatio,smoothstep(0.,1.,progress));
float aa=max(fwidth(r),.004), width=max(Width,aa*1.22);
float d=abs(r-radius);
float axis=cos(4.*a);
float cut=1.-smoothstep(.89,.98,axis);
float ring=(1.-smoothstep(width,width+aa,d))*cut;
float edge=(1.-smoothstep(width+aa,width+2.*aa,d))*cut;
// Four diamond marks stay on the target's axes. Crescent arcs close around them.
float2 q=float2(max(abs(p.x),abs(p.y))-radius-.039,min(abs(p.x),abs(p.y)));
float tick=1.-smoothstep(.039,.039+aa,abs(q.x)*.60+abs(q.y));
float orbit=cos(2.*a+1.28*(T-Birth));
float arc=(1.-smoothstep(.009,.009+aa,abs(r-radius-.084)))*smoothstep(.06,.84,orbit);
float3 tint=lerp(float3(Red,Green,Blue)*2.25,float3(.09,.72,2.15),.45+.42*sin(a+T*.72));
float3 c=lerp(float3(.033,.016,.17),tint,ring)+float3(.50,.66,1.97)*arc+float3(1.12,1.75,2.85)*tick;
return float4(c,saturate(max(edge,max(tick,arc))*Opacity));
