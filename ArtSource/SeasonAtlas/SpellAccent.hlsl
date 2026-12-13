// Each family gets a different cut, palette and negative space at hand and target.
float k=saturate(t/max(.01,EffectState.y));
float e=1.-(1.-k)*(1.-k), envelope=1.-smoothstep(.38,1.,k);
float3 hue=motif==0?float3(.84,1.43,2.6):motif==1?ruby:motif==2?azure:motif==3?frost:motif==4?gilt:motif==5?float3(3.4,.33,.05):violet;
float3 trimColor=motif==6?frost:motif==3?jade:gilt;
float twist=(hit?-.25:.37)*e;
float radius=.19+.42*e;
float cut=0., detail=0.;
if(motif==0 || motif==6)
{
    float2 v=B.turn(p,motif==0?.73:-.61);
    cut=B.pen(v.y+.11*v.x*v.x,.036*(1.-k),px)*K.gate(v.x,-.81,.81,.37);
    float2 m=B.sector(r,a+twist,motif==0?3.:2.);
    detail=B.pen(length(m-float2(.24,0.))-radius*.67,.018,px)*smoothstep(.14,.22,m.x);
}
else if(motif==1)
{
    float2 m=abs(B.turn(p,.7854+twist));
    cut=B.pen(max(m.x,m.y)-radius*.68,.021,px);
    detail=B.pen(abs(m.x)+abs(m.y)-radius*.83,.012,px);
}
else if(motif==3)
{
    float2 m=B.sector(r,a+twist,6.);
    cut=B.pen(m.y,.014,px)*K.gate(m.x,.14,radius,.044);
    detail=B.pen(abs(m.y)+.41*abs(m.x-radius*.79)-.074,.015,px);
}
else
{
    float rays=motif==2?5.:motif==4?4.:8.;
    float2 m=B.sector(r,a+twist,rays);
    cut=B.pen(abs(m.y)+abs(m.x-radius)*.38-.086,.016,px);
    detail=B.pen(r-radius*.77,.012,px)*smoothstep(-.25,.2,sin(a*rays+twist));
}
float flash=B.star(B.turn(p,.38+twist),.64*(1.-e),px);
float sparks=K.chips(p,a,hit?11.:7.,.29+.65*e,.024,px);
float flare=exp2(-7.*r)*(1.-e);
C=ink+hue*(cut+sparks+.68*flare)+trimColor*detail+snow*(flash+sparks*.37+flare*.54);
OutColor=C*lerp(float3(1.,1.,1.),Tint.rgb,.14);
return saturate(cut+detail+flash+sparks+flare)*envelope*(1.-person*(hit?.58:.91))*(1.-smoothstep(.88,1.,r));
