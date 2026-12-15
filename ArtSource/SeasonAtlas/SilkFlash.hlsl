// Separate gestures at the caster's hand. No full-screen flashes.
float k=saturate(t/max(.01,EffectState.y)),e=1.-(1.-k)*(1.-k);
float radius=.22+.52*e;
float th=hit?-.34:.45;
float2 q=B.turn(p,th*e);
float sparks=K.chips(q,atan2(q.y,q.x+.0001),hit?11.:7.,.23+.74*e,.043*(1.-k),px);
float shape=0.,stroke=0.,linework=0.;
if(motif==1) {
    float2 card=B.sector(r,a+th*e,hit?5.:4.)-float2(radius,0.);
    float2 paper=B.turn(card,.35+e*.46);
    float d=max(abs(paper.x)-.158,abs(paper.y)-.065);
    shape=1.-smoothstep(.0,px,d);
    stroke=B.pen(d+.019,.01,px)+B.pen(abs(paper.x)+abs(paper.y)-.047,.012,px)*shape;
    linework=B.pen(max(abs(q.x),abs(q.y))-radius*.68,.019,px);
    C=ruby*shape+gilt*stroke+plum*.75*linework;
} else if(motif==4) {
    float2 axes=B.sector(r,a-e*.57,4.);
    shape=B.star(B.turn(q,.43),.97-.31*e,px);
    stroke=B.pen(abs(axes.y)+abs(axes.x-radius)*.55-.096,.018,px);
    linework=B.pen(abs(q.x)+abs(q.y)-radius,.012,px);
    C=frost*shape+gilt*stroke+azure*linework;
} else {
    float bite=length(q-float2(.17,-.066));
    shape=(1.-smoothstep(radius,radius+px,r))*smoothstep(radius*.84-px,radius*.84+px,bite);
    float2 gems=B.sector(r,a-e*.78,4.)-float2(radius+.1,0.);
    stroke=B.pen(abs(gems.x)*.54+abs(gems.y)-.052,.016,px);
    linework=B.pen(r-radius-.064,.012,px)*smoothstep(-.1,.21,sin(a*4.-e*2.));
    C=lerp(azure,float3(1.23,.32,3.4),saturate(q.y+.56))*shape+frost*stroke+violet*linework;
}
float glint=B.star(q,.62*(1.-k),px);
OutColor=C+(motif==5?float3(.82,1.2,3.75):gilt)*sparks+snow*glint;
return saturate(sparks+shape+stroke+linework+glint)*(1.-smoothstep(.16,1.,k))*(1.-person*.9)*(1.-smoothstep(.86,1.,r));
