// Shared by M_Nocturne and the five night colour passes. Recover the arc
// from the world's directional light, independent of the camera or local time.
float2 lunarKey = ResolvedView.AtmosphereLightDirection[0].xy;
float2 lunarAxis = lunarKey * rsqrt(max(1.e-7, dot(lunarKey,lunarKey)));
float offsetSin = dot(lunarAxis, float2(-.12186934,.99254615)); // angle from 7 degrees
float rising = saturate(-offsetSin / .39073113); // 23 degrees before transit
float setting = saturate(offsetSin / .65605903); // 41 degrees after transit
float dawn = smoothstep(.41,1.,setting);
float lastLight = smoothstep(.05,1.,rising);
float moonPresence = 1.-smoothstep(.77,1.,setting);
// Compress the elevation for the downward-looking combat camera. At transit
// the art-directed moon still sits at the original (0.8, 0.61, 0.224) direction.
float heading = radians(37.32552 - 23.*rising + 41.*setting);
float height = radians(12.55254 - 4.8*rising*rising - 11.7*setting*setting);
float3 moon = float3(cos(heading)*cos(height),sin(heading)*cos(height),sin(height));
