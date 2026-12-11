// World-space clouds stay continuous across the wall's ground-following segments.
float h=saturate((Position.z-GroundHeight)/max(100,VisualHeight));
float t=EffectAge;
float2 sky=float2((Position.x*.73+Position.y*.47)*.0017,Position.z*.00185);
float cloud=.5+.23*sin(sky.x*2.3+sin(sky.y*3.1-t*.31))+ .18*sin(sky.x*4.9-sky.y*3.7+t*.39);
float nebula=smoothstep(.25,.8,cloud);
float wisps=pow(saturate(.5+.5*sin(sky.x*4.1+sky.y*7.0+sin(sky.x*3.7-t*.2)*1.8-t*.7)),8);
float2 cells=float2((Position.x*.73+Position.y*.47)/110,Position.z/130);
float2 cell=floor(cells),q=frac(cells)-.5;
float hash=frac(sin(dot(cell,float2(127.1,311.7)))*43758.5453);
float star=step(.956,hash)*(1-smoothstep(.015,.12,min(abs(q.x),abs(q.y))))*(1-smoothstep(.07,.28,length(q)));
star*=.7+.3*sin(t*1.7+hash*41);
float3 ink=lerp(float3(.025,.004,.08),float3(.24,.028,.51),nebula);
float3 color=ink+float3(.18,.035,.3)*wisps+float3(.95,.64,.22)*star*1.2;
float alpha=0;
if(Style<.5)
{
    float rise=smoothstep(WarningSeconds,WarningSeconds+.42,t);
    float curtain=1-smoothstep(rise-.025,rise+.035,h);
    alpha=lerp(.035,.94,Phase)*curtain*(1-smoothstep(.93,1,h));
    float3 sight=ViewTarget-CameraPosition;
    float along=dot(Position-CameraPosition,sight)/max(1,dot(sight,sight));
    float distanceToSight=length(Position-(CameraPosition+saturate(along)*sight));
    float window=(1-smoothstep(FadeRadius*.62,FadeRadius,distanceToSight))*step(0,along)*step(along,1);
    float nearCamera=1-smoothstep(65,200,length(Position-CameraPosition));
    alpha*=lerp(1,WindowOpacity,max(window,nearCamera));
    color+=float3(.31,.055,.62)*exp(-h*38)*.6;
}
else
{
    float y=abs(UV.y*2-1);
    float spine=1-smoothstep(.05,.18,y),edge=1-smoothstep(.015,.07,abs(y-.79));
    float sparks=pow(saturate(.5+.5*cos((Position.x*.73+Position.y*.47)*.038-t*3.0)),20);
    alpha=max(spine*.97,edge*.86)*(Phase>.5?1:(.55+.4*sin(t*8)));
    color=lerp(float3(.31,.035,.78),float3(.95,.69,.32),saturate(spine*.55+sparks*.3));
}
return float4(color,saturate(alpha*GroundFade));
