// A single oblique cut, split by an offset gold hairline. Flecks decelerate and fall away.
float k=saturate(t/max(.01,EffectState.y));
float e=1.-(1.-k)*(1.-k), w=1.-k;
float2 q=B.turn(p,.69);
float x=q.x+.25-.39*e, y=q.y-.068*x*x;
float taper=saturate(1.-abs(x)*1.19);
float gate=K.gate(x,-.82,.83,.18);
float light=K.band(y,.044*w*taper,px)*gate;
float afterglow=K.band(y-.045*w,.091*taper*w,px)*gate;
float hair=K.band(y+.097*w,.01*w,px)*K.gate(x,-.74,.56,.24);
float shards=K.chips(p,a,11.,.19+.69*e,.054*w,px);
float flash=B.star(B.turn(p,.44),.39*w*w,px);
C=ink+float3(.018,.81,1.03)*afterglow+snow*(light+flash)+gilt*hair+lerp(gilt,jade,step(0.,q.y))*shards;
A=saturate(.59*afterglow+light+flash+hair+shards)*(1.-smoothstep(.36,1.,k));
OutColor=C;
return A*(1.-.34*person);
