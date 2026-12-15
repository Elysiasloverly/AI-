// The offline bake stores the highest surface on each light ray. Orthographic
// light-space xy is in world centimetres, at z=0. The depth texture is linear G16.
// PCF uses four gathers; compare height before filtering to avoid false silhouettes.
struct BakedOcclusion
{
    float visibility(Texture2D zmap, SamplerState smp, float3 world, float2 slope, float size)
    {
        float2 uv = .5 + (world.xy-world.z*slope)/36864.;
        if (any(abs(uv-.5)>.499)) return 1.;
        float2 coord = uv*size-.5;
        float2 center = (floor(coord)+1.)/size;
        float2 f = frac(coord);
        float width = 36864./size;
        float4 a = zmap.GatherRed(smp,center,int2(-1,-1));
        float4 b = zmap.GatherRed(smp,center,int2( 1,-1));
        float4 c = zmap.GatherRed(smp,center,int2(-1, 1));
        float4 d = zmap.GatherRed(smp,center,int2( 1, 1));
        // Height bias in cm, with a short penumbra on near-coplanar surfaces.
        float h = (world.z + 2048. + width*.37)*4.;
        float scale = 1./(width*3.2);
        a = saturate((a*65535.-h)*scale);
        b = saturate((b*65535.-h)*scale);
        c = saturate((c*65535.-h)*scale);
        d = saturate((d*65535.-h)*scale);
        float4 wx = float4(1.-f.x,2.-f.x,1.+f.x,f.x)*.25;
        float4 wy = float4(1.-f.y,2.-f.y,1.+f.y,f.y)*.25;
        float4 rows = float4(dot(wx,float4(a.wz,b.wz)),dot(wx,float4(a.xy,b.xy)),
                             dot(wx,float4(c.wz,d.wz)),dot(wx,float4(c.xy,d.xy)));
        return saturate(1.-dot(wy,rows));
    }
};
BakedOcclusion baked;
float vis = 1.;
[branch] if (Moonlight>.5)
{
    // NightArc runs from -1 (24°, -16°) via the original moon at 0 to
    // +1 (20°, 48°). Each PCF lookup must use its own baked ray direction.
    float blend = saturate(abs(NightArc));
    [branch] if (blend<1.)
        vis = baked.visibility(Lunar,LunarSampler,Place,float2(1.270397,.155986),4096.);
    [branch] if (NightArc<0.)
        vis = lerp(vis,baked.visibility(Moonrise,MoonriseSampler,Place,float2(2.159029,-.619092),3072.),blend);
    else [branch] if (NightArc>0.)
        vis = lerp(vis,baked.visibility(Moonset,MoonsetSampler,Place,float2(1.838421,2.041774),3072.),blend);
}
else
{
    [branch] if (Twilight<1.)
        vis = baked.visibility(Solar,SolarSampler,Place,float2(.900404,0.),4096.);
    [branch] if (Twilight>0.)
        vis = lerp(vis,baked.visibility(Sunset,SunsetSampler,Place,float2(0.,2.246037),3072.),Twilight);
}
// Keep the broad HanamiSun light function at a fixed time. The actual sky is animated.
float2 st=(Place.xy-float2(120.,4568.))*.00011;
float2 uv=float2(st.y-st.x*.42,st.x+st.y*.38)*float2(.132,.238)+float2(.24,.51)-float2(.00046,.00112);
float4 air=Texture2DSampleLevel(Field,FieldSampler,uv,2.);
float cloud=smoothstep(.18,.75,air.a*.66+air.b*.34);
return lerp(1.,.48,cloud)*vis;
