// Keep big, slowly moving swathes of soft shade in world coordinates.
// The warm, high-contrast leaf stencils remain the job of BattleCel.
float2 st=(Place.xy-float2(120.,4568.))*.00011;
float2 uv = float2(st.y-st.x*.42, st.x+st.y*.38);
uv = uv*float2(.132,.238)+float2(.24,.51)-Clock*float2(.00046,.00112);
float4 air=Texture2DSampleLevel(Field, FieldSampler, uv, 2.);
float shade=smoothstep(.18,.75,air.a*.66+air.b*.34);
return lerp(1.,.48,shade);