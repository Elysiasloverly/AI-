// Simple felt patches. Local centimetres follow the original blue-bow plush.
float3 P=float3(XY,ZT.x);
float x=abs(P.x), y=P.y, z=P.z, k=ZT.y;
float px=clamp(.5*max(length(ddx(P)),length(ddy(P))),.015,1.1);
float2 fw=fwidth(St)*.5;
float3 c=0;
float ao=Detail.x;
float feltFace=1.-step(1.5,k);
float3 cream=float3(1.,.986,.962);
float3 ink=float3(.065,.059,.109);
struct Felt
{
    float stroke(float2 p, float halfWidth, float r, float aa)
    {
        p.x=max(abs(p.x)-halfWidth,0.);
        return 1.-smoothstep(r-aa,r+aa,length(p));
    }
    // Flat top and round bottom. The two curves are the black edge and blue insert.
    float patch(float2 p, float2 size, float aa)
    {
        float2 a=abs(p)/size;
        float2 b=a*a;
        float d=dot(b,float2(1.,1.))-.336*b.x*b.y-1.;
        d*=.5*min(size.x,size.y);
        return 1.-smoothstep(-aa,aa,max(p.y,d));
    }
};
Felt felt;
[branch] if(k<1.5)
{
    c=lerp(float3(1.,.772,.658),float3(1.,.882,.765),smoothstep(17.,27.,z));
    if(k>.5)c=float3(1.,.843,.725);
    [branch] if(k<.5 && y>1.5)
    {
        float hairline=lerp(30.56,34.,smoothstep(.1,4.65,x))-4.9*smoothstep(5.,10.,x);
        ao*=1.-.085*smoothstep(hairline-1.4,hairline+.1,z)-.034*smoothstep(8.9,11.3,x);
        float2 cheek=float2((x-8.45)/1.79,(z-24.69)/.92);
        c=lerp(c,float3(1.,.633,.61),.33*exp(-dot(cheek,cheek)));
        // Match the twin level brows, eyelid and smile of the original face.
        float browX=x/1.055-(P.x>0.?4.76:5.06);
        float brows=felt.stroke(float2(browX,z-30.25),1.51,.058,px);
        brows=max(brows,felt.stroke(float2(browX,z-30.7),1.51,.07,px));
        float lip=felt.stroke(float2(P.x,z-22.38-.57*P.x*P.x),.66,.084,px);
        float features=max(.91*brows,lip);
        c=lerp(c,ink,features);
        float blink=lerp(1.-smoothstep(.022,.121,abs(frac((ClockT+.62)/4.14)-.5)*4.14),saturate(Blink),step(.5,Driver));
        float openAmount=1.-blink;
        float lidZ=lerp(26.88,29.64,openAmount);
        float dx=x/1.055-4.90;
        float2 eye=float2(dx,z-lidZ);
        float height=max(.035,openAmount);
        float border=felt.patch(eye,float2(2.45,4.61*height),px);
        float blue=felt.patch(eye+float2(0.,.26),float2(2.155,4.05*height),px);
        // The two dots sit on the same side of the face. Keep them inside the moving lids.
        float2 dotUV=float2(dx*sign(P.x)+1.19,z-28.56);
        float glint=1.-smoothstep(.553-px,.553+px,length(dotUV));
        float3 eyeColor=lerp(float3(.074,.264,.692),cream,glint);
        c=lerp(c,lerp(ink,eyeColor,blue),border*smoothstep(.036,.14,openAmount));
        float topLid=felt.stroke(eye,2.751,.177,px);
        c=lerp(c,ink,topLid);
        feltFace=1.-max(features,max(topLid,border*smoothstep(.036,.14,openAmount)));
    }
}
else if(k<4.5)
{
    // No painted streaks. Let broad curves and the scene light shape the bob.
    c=lerp(float3(.392,.749,.859),float3(.589,.938,.994),smoothstep(18.,40.,z));
    if(k>2.5)ao*=.91+.09*abs(sin(St.x*6.283185));
}
else if(k<5.5 || abs(k-7.)<.5)
{
    c=float3(.112,.286,.764);
}
else if(abs(k-8.)<.5 || abs(k-9.)<.5)
{
    c=float3(.143,.435,.856);
    if(k>8.5)
    {
        float a=abs(frac(St.x*12.-.045*St.y-.5)-.5)*2.;
        float aa=22.*fw.x+fw.y+.01;
        c=lerp(c,cream,smoothstep(.66-aa,.66+aa,St.y-.42*a));
    }
}
else if(abs(k-12.)<.5 || abs(k-22.)<.5)
{
    c=float3(.874,.086,.184);
}
else if(abs(k-14.)<.5)
{
    c=float3(.408,.837,.9);
}
else if(abs(k-16.)<.5 || abs(k-18.)<.5)
{
    c=lerp(float3(.297,.712,.824),float3(.561,.934,.985),saturate(.24+.74*St.x));
}
else c=cream;
float3 n=normalize(N);
float3 light=lerp(float3(.811,.837,.945),float3(1.,.994,.99),smoothstep(-.49,.58,n.z));
float3 pigment=pow(max(.002,c),2.12)*ao*light;
// BattleCel recognises skin from the diffuse colour. Leave a warm, light fabric
// under the chin and keep the eyes separate so the blue reads under moonlight.
float hair=step(1.5,k)*(1.-step(4.5,k));
float fill=.49+.102*hair+.269*feltFace;
FillColor=pigment*fill;
return pigment*(.468-.16*hair-.128*feltFace);
