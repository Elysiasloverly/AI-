struct StoneNoise
{
    float Hash(float2 p)
    {
        p = frac(p * float2(123.34, 456.21));
        p += dot(p, p + 45.32);
        return frac(p.x * p.y);
    }

    float Value(float2 p)
    {
        float2 cell = floor(p);
        float2 f = frac(p);
        f = f * f * (3.0 - 2.0 * f);
        return lerp(lerp(Hash(cell), Hash(cell + float2(1, 0)), f.x),
                    lerp(Hash(cell + float2(0, 1)), Hash(cell + 1), f.x), f.y);
    }
} Stone;

float2 p = P.xy;
float2 axes = float2(dot(p, float2(.82, .57)), dot(p, float2(-.57, .82)));
float wash = Stone.Value(p * .0014 + 17.2);
float patina = Stone.Value(axes * float2(.0033, .0060) + 38.1);
float grain = dot(Grain.rgb, float3(.30, .59, .11));
float fine = dot(Fine.rgb, float3(.30, .59, .11));

// Damp pigment collects in broad, irregular patches. The fine deposits are
// short and broken so stone detail never resembles a combat outline.
float pigment = smoothstep(.19, .79, wash * .56 + patina * .44);
float damp = smoothstep(.54, .83, pigment) * smoothstep(.31, .75, patina);
float3 color = lerp(Tint.rgb, Accent.rgb, pigment * Strength);
color *= 1.0 + (grain - .64) * Detail * 2.8 + (fine - .65) * Detail * .54;
color *= lerp(float3(1, 1, 1), float3(.82, .87, .83), damp);

float shear = axes.y * .015 + wash * 4.0 + Stone.Value(p * .010) * .61;
float fracture = abs(frac(shear) - .5);
float seam = 1.0 - smoothstep(.014, .047 + fwidth(shear), fracture);
float continuity = smoothstep(.52, .75, Stone.Value(axes * float2(.009, .012) + 53.3));
color += color * .091 * seam * continuity;
float roughness = Rough + (grain - .62) * .19 + (fine - .65) * .14 - damp * .16;
return float4(saturate(color), clamp(roughness, .42, .96));
