// Blue fire on the ground. Duration and the blended edge come from the live field, including refresh.
float age=EffectState.x;
float tongues=sin(9.*a-2.6*age+3.*r)+.44*sin(19.*a+3.4*age-2.*r);
float d=r-.74-.085*tongues;
float blaze=B.pen(d,.043+.031*sin(a*8.+age),px);
float tips=B.pen(d+.12,.014,px);
float outer=B.pen(r-.956,.009,px)*smoothstep(-.7,.23,cos(4.*a+age));
float3 embers=float3(.16,1.08,2.95);
float2 q=B.sector(r,a+.23*age,6.);
float leaves=B.pen(abs(q.y)-.14*sin(q.x*4.8),.012,px)*K.gate(q.x,.1,.65,.08);
float flakes=K.chips(p,a,18.,.64+.24*sin(age*2.-r*3.),.016,px);
C=ink+azure*.31+embers*(blaze+outer)+jade*tips*.58+frost*leaves+gilt*flakes;
OutColor=C;
return (.1+saturate(blaze*.76+tips*.48+outer*.74+leaves*.6+flakes))*(1.-smoothstep(.96,1.,r))*EffectState.y*(1.-person*.88);
