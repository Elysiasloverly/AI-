float2 p = (UV - .5) * 2.0;
float2 q = abs(p);
bool teammate = (Style > .5 && Style < 1.5) || (Style > 3.5 && Style < 4.5);
bool emphasis = (Style > 1.5 && Style < 2.5) || Style > 4.5;
float3 ink = float3(.025, .066, .13);
float3 silver = float3(.64, .87, .94);
float3 amber = float3(.96, .69, .33);

// The head mark still points down for the local player and shows a diamond for allies.
if (Style > 2.5)
{
    float strokeDist = teammate ? abs(q.x - .28) + q.y * 1.12 : abs(p.y - q.x * .79 + .17);
    float aa = max(.012, fwidth(strokeDist));
    float ends = 1.0 - smoothstep(.42, .51, q.x);
    float core = (1.0 - smoothstep(.055, .055 + aa, strokeDist)) * ends;
    float edge = (1.0 - smoothstep(.115, .115 + aa, strokeDist)) * ends;
    return float4(lerp(ink, teammate ? amber : silver, core), edge * (emphasis ? 1.0 : .93));
}

// Open arcs read as a player locator and leave gaps where hostile rings cross it.
float r = length(p);
float dist = abs(r - .78);
float radialAA = clamp(fwidth(r), .009, .055);
float diagonal = min(q.x, q.y) / max(r, .01);
float arc = 1.0 - smoothstep(.41, .49, diagonal);
float stroke = 1.0 - smoothstep(.019, .019 + radialAA, dist);
float keyline = 1.0 - smoothstep(.042, .042 + radialAA, dist);
float tick = 1.0 - smoothstep(.052, .073, q.x + abs(q.y - .78) * .92);

float allyDist = abs(q.x + q.y - .66);
float allyAA = clamp(fwidth(allyDist), .009, .055);
float allyReach = smoothstep(.34, .47, q.y);
float allyStroke = (1.0 - smoothstep(.013, .013 + allyAA, allyDist)) * allyReach;
float allyKeyline = (1.0 - smoothstep(.037, .037 + allyAA, allyDist)) * allyReach;
float core = max(teammate ? allyStroke : stroke * arc, tick);
float edge = teammate ? allyKeyline : keyline * arc;
float occlusion = 1.0 - smoothstep(25.0, 95.0, max(0.0, Pixel - Scene));
float opacity = max(core, edge * .74) * (emphasis ? .98 : .88);
return float4(lerp(ink, teammate ? amber : silver, core), opacity * occlusion);
