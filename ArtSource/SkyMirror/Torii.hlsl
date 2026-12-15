// UV paint slots use the Season Atlas palette. Preserve the sunset colour
// from the front and the reflected view, with a dark wet band at the waterline.
float packed=floor(UV.x+.5);
float flag=floor((UV.y+.3)*.5);
float3 dye=float3(floor(packed/32.)/31.,fmod(packed,32.)/31.,saturate(UV.y-2.*flag));
float3 normal=normalize(Face.xyz+float3(.00001,0.,.00001));
float3 col=pow(max(dye,.001),2.2);
float3 p=Place.xyz;
float3 v=Eye.xyz-p;
float rangeCm=length(v);
float3 view=v/max(1.,rangeCm);
float incidence=dot(normal,normalize(float3(-.32,-.79,.48)));
float lit=.23+.24*smoothstep(-.54,-.43,incidence)+.34*smoothstep(.08,.14,incidence)
          +.22*smoothstep(.64,.72,incidence);
float3 skyFill=lerp(float3(.57,.45,.73),float3(1.1,.82,.56),lit);
float rim=pow(saturate(1.-abs(dot(view,normal))),3.);
if(flag<.5) {
    float2 grain=p.xy*.042;
    float h=p.z*.0037;
    float drift=sin(h+grain.x*.024)*1.53+.43*sin(h*3.2-grain.y*.043);
    float stripe=sin(grain.x*1.14+grain.y+drift)+.38*sin(grain.y*3.4-grain.x*2.7+h);
    float wood=.05*sin(grain.x*.32-grain.y*.14+h*.76)+.067*stripe;
    col*=float3(1.+wood,1.+1.45*wood,1.+1.67*wood);
}
float3 paint=col*skyFill*(.31+.78*lit)+float3(.020,.009,.028);
paint+=float3(.135,.064,.036)*rim*lit;
if(flag==1.)paint+=float3(.41,.186,.046)*(.08+.86*lit*lit+.26*rim);
if(flag==2.)paint+=float3(.023,.019,.058)*lit;
if(flag==3.)paint+=float3(.042,.078,.013)*lit;
if(flag==5.)paint+=float3(.31,.29,.226);
paint=lerp(paint*float3(.56,.63,.73),paint,smoothstep(0.,180.,p.z));
float distanceMist=smoothstep(6900.,56000.,rangeCm);
float3 haze=lerp(float3(.51,.256,.321),float3(.881,.456,.438),saturate(view.y*.65+.47));
float veil=.028+.49*distanceMist*distanceMist+.067*exp(-max(p.z,0.)*.00148);
return lerp(paint,haze,veil);
