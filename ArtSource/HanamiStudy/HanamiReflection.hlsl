
// The water surface is marked tag 2 in the garden mesh. Keep koi, stone and
// foliage opaque. Reflect the same moving cloud field, softened by two ripples.
if(tag==2.){
    float2 xy=Pos.xy;
    float d=sin(dot(xy,float2(.092,.062))+Clock*1.65+sin(xy.y*.031));
    float r=sin(dot(xy,float2(.133,.105))-Clock*2.39+d*.67);
    float b=sin(dot(xy,float2(-.063,.088))+Clock*1.26+r*.32);
    float3 N=normalize(float3(.028*(b+d),.023*(r+d),1.));
    float3 view=normalize(Parameters.CameraVector.xyz);
    float3 ray=reflect(-view,N);
    float altitude=degrees(asin(saturate(ray.z)));
    float2 uvCloud=float2(atan2(ray.y,ray.x+1.e-7)*.159154943-Clock*.00046,
        1.-clamp(altitude,.15,71.85)/72.);
    float4 cum=Texture2DSampleLevel(Field,FieldSampler,uvCloud,1.24);
    float up=1.-smoothstep(52.,72.,altitude);
    float dusk=saturate((.743145-ResolvedView.AtmosphereLightDirection[0].z)*2.973);
    float a=radians(24.+dusk*61.);
    float scatter=pow(saturate(dot(normalize(ray.xy+.0001),float2(cos(a),sin(a)))),15.);
    float3 rose=lerp(float3(1.12,.49,.515),float3(.85,.23,.31),dusk);
    float3 reflected=lerp(rose,float3(.127,.246,.556),smoothstep(6.,51.,altitude));
    reflected=lerp(reflected,lerp(float3(.26,.213,.47),float3(1.38,.89,.74),cum.g),cum.r*up);
    reflected+=scatter*float3(.75,.39,.22)*(.51+.49*d)*up;
    float flash=smoothstep(.74,.985,d)*smoothstep(.61,.925,r);
    float fac=.116+.47*pow(1.-saturate(view.z),2.);
    return pigment*.24+fac*reflected+float3(1.25,.935,.59)*flash*(.12+1.*scatter);
}