// Glass nib, two silk currents and a rippling gold hairline. World centimetres from the collision centre.
float2 q=float2((.68-p.x)*.5*EffectState.z,p.y*.5*EffectState.w);
float x=q.x, y=q.y, s=saturate(x/432.);
float px=clamp(.76*max(fwidth(y),fwidth(x)),.45,5.5);
float phase=t*14.5;
// A newly spawned shot only trails over the distance it has actually covered.
float reach=(1.-smoothstep(-14.,36.,x-t*abs(EffectState.x)))*(1.-smoothstep(.69,.99,s));
float onset=smoothstep(-32.,23.,x);
float u=sin(3.141593*s), speedLine=sin(12.*s-phase);
float spine=6.5*u*sin(s*8.-phase*.62);
float sweep=spine+u*(20.-9.*s)*speedLine;
float under=spine-u*(14.+7.*s)*sin(12.*s-phase+.67);
float stroke=(1.-s)*onset;
float wave=B.pen(y-sweep,(1.7+9.*stroke)*(1.-s),px);
float wash=B.pen(y-spine,16.*stroke+.8,px*2.);
float echo=B.pen(y-under,4.7*(1.-s),px);
float edge=B.pen(y-sweep+(5.+3.*speedLine)*(1.-s),.85+1.55*stroke,px);
float hairline=B.pen(y-spine,.2+2.5*stroke*stroke,px);
float gild=B.pen(y-under-u*12.,.9*(1.-s),px);
float haze=exp2(-abs(y-spine)*.065)*stroke;
float rim=B.pen(y-sweep,13.*(1.-s),px)*.86;
C=midnight + wash*lerp(blue,iris,s)*.56+echo*lerp(iris,float3(.27,.37,1.86),s)*1.1+wave*lerp(aqua,blue,s)*.53;
C+=edge*float3(.66,2.5,3.)+haze*aqua*.58+hairline*pearl*.85+gild*honey*.82;
A=saturate(max(max(rim,echo),max(wash,wave))+edge+hairline+gild+haze)*reach*onset*(1.-.36*s);

// A cool ink border keeps the bright moving strands separate from snow and glare.
float shell=max(B.pen(y-sweep,14.5*(1.-s)+.9,px),B.pen(y-under,6.5*(1.-s)+.75,px));
float contour=shell*reach*onset*(1.-s*.56);
C=lerp(midnight+float3(.062,.026,.24)*s,C,saturate(A*1.42));
A=max(A,contour*.92);

// Detached chips peel off the silk. Use a single cell per pixel even for dense volleys.
float cell=x/63.-t*13.;
float id=floor(cell);
float rnd=frac((id+17.13)*(id+2.77)*.743);
float skip=frac((id-7.16)*(id+.59)*.319);
float lift=frac((id+22.35)*(id+1.36)*.467);
float2 shard=float2((frac(cell)-.31-.36*skip)*63.,y-(14.+35.*lift)*sign(skip-.43)*(s+.42));
shard=B.turn(shard,(lift-.45)*.66);
float gem=1.-smoothstep(1.,1.+px*.32,abs(shard.x)/(4.+rnd*9.)+abs(shard.y)/(1.35+rnd*2.35));
float blink=B.star(shard,3.+rnd*7.,px);
float scatter=max(gem,blink*.84)*reach*onset*(.38+.62*rnd);
C*=onset*reach;
C=lerp(C,lerp(aqua,honey,step(.68,lift))+blink*pearl*.42,scatter);
A=max(A,scatter);

// Split facets under a milk-glass cutting edge. Distinct ink keyline even against the snow map.
float v=abs(y);
float profile=min((x+63.)*.305,(48.-x)*.46);
float dist=v-profile;
float outline=1.-smoothstep(2.3,3.2+px,dist);
float body=1.-smoothstep(-.8,.4+px,dist);
float facets=saturate(.5+.5*sign(y)*(x>5.+v*.68?-1.:1.));
float3 glass=lerp(float3(.06,.08,.85),aqua*.84,facets);
glass=lerp(glass,iris,.74*smoothstep(7.,43.,x));
float crown=B.pen(dist+2.,.74,px);
float split=B.pen(x-5.-v*.68,.72,px);
float core=1.-smoothstep(0.,px,v-min((x+61.)*.125,(24.-x)*.24));
float flare=B.star(B.turn(float2((x-9.)*.63,y),.27),24.+2.*sin(phase),px);
float glint=exp2(-length(float2(x*.56,y))*.068)*(1.-smoothstep(61.,84.,-x));
float2 fin=float2(x-28.,v-21.);
float barb=1.-smoothstep(0.,px,abs(fin.y-.29*fin.x)-min((fin.x+20.)*.25,(56.-fin.x)*.12));
float seam=B.pen(fin.y-.29*fin.x-1.2,.52,px)*barb;
float3 shardColor=glass+split*honey*.71+crown*float3(1.,2.,2.7)+core*pearl;
C=lerp(C,midnight,outline);
C=lerp(C,shardColor,body);
C=lerp(C,iris+seam*honey+float3(.08,.46,.91),barb);
C+=pearl*flare*.92+glint*aqua*.38;
A=max(A,max(max(outline,barb),saturate(glint*.77+flare)));
OutColor=C*baseHue;
return saturate(A)*(1.-person*.94);
