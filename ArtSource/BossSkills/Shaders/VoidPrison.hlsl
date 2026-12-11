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
float3 ink=lerp(float3(.019,.014,.054),float3(.12,.049,.25),nebula);
float3 color=ink+float3(.14,.047,.24)*wisps+float3(.74,.50,.22)*star;
float alongWall = (Position.x * .73 + Position.y * .47) / 210.0;
float zigzag = abs(frac(alongWall - h * 5.0) - .5) + abs(frac(alongWall + h * 5.0) - .5);
float inlay = (1.0 - smoothstep(.023, .071, abs(zigzag - .53))) * smoothstep(.18, .35, nebula);
float rune = (1.0 - smoothstep(.02, .06, abs(frac(alongWall * .8) - .5))) *
    (1.0 - smoothstep(.06, .19, abs(frac(h * 9.0 - t * .75) - .5)));
float alpha=0;
if(Style<.5)
{
    float rise=smoothstep(WarningSeconds,WarningSeconds+.42,t);
    float curtain=1-smoothstep(rise-.025,rise+.035,h);
    float leading = exp(-abs(h - rise) * 40.0) * (1.0 - smoothstep(.90, 1.0, rise));
    float crest = exp(-abs(h - .83) * 145.0) + exp(-abs(h - .892) * 182.0) * .46;
    float floorLining = exp(-abs(h - .038) * 114.0);
    float pillars = 1.0 - smoothstep(.026, .084, abs(frac(alongWall * .40) - .5));
    float inkGrain = .78 + .22 * smoothstep(-.3, .41, sin(sky.x * 89 + sky.y * 101) * sin(sky.x * 53 - sky.y * 67));
    float weave = max(inlay * .29, rune * .46) + pillars * .21;
    float cloth = .34 + nebula * .17 + wisps * .105;
    alpha = lerp(.08, 1., Phase) * curtain * (1-smoothstep(.92,1,h))
        * saturate(cloth * inkGrain + weave + leading * .62 + crest * .58 + floorLining * .38);
    color = lerp(color, float3(.48,.31,1.04), saturate(leading * .68 + crest * .38 + inlay * .16));
    color += float3(.78,.48,.17) * saturate(rune * .61 + floorLining * .52 + star * .32 + crest * .52);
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
    float teeth = (1-smoothstep(.04,.105,abs(frac(alongWall*2)-.5-(saturate(y*1.26)-.5)*.43))) * smoothstep(.19,.37,y);
    float fills = .12 * (1-smoothstep(.7,.96,y));
    alpha=max(max(spine*.97,edge*.86),teeth*.75)+fills;
    alpha*=Phase>.5?1:(.67+.28*sin(t*8));
    color=lerp(float3(.63,.08,1.36),float3(2.4,1.26,.40),saturate(spine*.43+sparks*.37+teeth*.57));
}
return float4(color,saturate(alpha*GroundFade));
