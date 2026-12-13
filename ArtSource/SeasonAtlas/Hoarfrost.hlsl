// A quiet six-point snow dial signals the friendly landing zone, its edge tied to the blast radius.
float k=saturate(t/max(.01,EffectState.x));
float2 b=B.sector(r,a-.37+k*.59,6.);
float edge=B.pen(r-.963,.007,px)*smoothstep(-.5,-.08,cos(a*6.+k*2.));
float spoke=B.pen(b.y,.007,px)*K.gate(b.x,.27,.89,.06);
float bud=B.pen(abs(b.x-.72)*.64+abs(b.y)-.105,.008,px);
float dial=B.pen(r-.19-.673*k,.008,px);
float star=B.star(p,.22,px);
C=ink+azure*.32+frost*(edge+spoke+bud)+violet*dial+gilt*star;
OutColor=C;
return (.055+saturate(.62*edge+spoke*.35+bud*.74+dial*.43+star))*(1.-.92*person)*(1.-smoothstep(.98,1.,r));
