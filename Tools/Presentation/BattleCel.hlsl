// Source for /Game/GameAssets/Lighting/M_BattleCel. Rebuild with build_battle_cel.py.
// After tonemapping, in the deferred renderer. Custom stencil 101 is a player, 102 an enemy.
struct Cutout
{
    float hash(float2 p)
    {
        float3 p3 = frac(float3(p.xyx)*float3(.1031,.1030,.0973));
        p3 += dot(p3,p3.yzx+33.33);
        return frac((p3.x + p3.y)*p3.z);
    }
    float noise(float2 p)
    {
        float2 i = floor(p);
        float2 f = frac(p);
        f = f*f*(3.0-2.0*f);
        return lerp(lerp(hash(i),hash(i+float2(1,0)),f.x),
                    lerp(hash(i+float2(0,1)),hash(i+float2(1,1)),f.x),f.y);
    }
    float3 colors(float3 day, float3 evening, float3 midnight, float setting)
    {
        return setting < 0. ? midnight : lerp(day,evening,setting);
    }
    float leaf(float2 p, float2 seed, float k)
    {
        float2 q = p*k+seed;
        float2 cell = floor(q);
        float r = hash(cell);
        float2 v = frac(q)-float2(.28+.45*hash(cell+16.),.30+.4*r);
        float t = r*5.7 + .34;
        float2 xy = float2(dot(v,float2(cos(t),sin(t))),dot(v,float2(-sin(t),cos(t))));
        float shape = abs(xy.y)*6.8 + pow(abs(xy.x)*3.05, 1.65);
        return (1.-smoothstep(.73,1.13,shape))*step(.30,r);
    }
    float trace(float2 p, float2 a, float2 b, float wa, float wb)
    {
        float2 q = p-a, d = b-a;
        float f = saturate(dot(q,d) / dot(d,d));
        float dist = length(q-d*f)-lerp(wa,wb,f);
        return 1.-smoothstep(-.002,.002,dist);
    }
};
Cutout brush;
float Look = Night > .5 ? -1. : Dusk;
float2 uv = GetViewportUV(Parameters);
float3 src = max(Beauty.rgb, 0.);
if (Strength < .0001) return src;
float3 luma = float3(.24,.665,.095);
float y = dot(src,luma);
float2 scene = GetDefaultSceneTextureUV(Parameters, PPI_SceneDepth);
float2 pixel = View.BufferSizeAndInvSize.zw;
float tag = Tags.r;
float hero = 1.-step(.5,abs(tag-101.));
float subject = max(hero,1.-step(.5,abs(tag-102.)));
float depth = DepthData.r;
subject *= step(MarkedDepth.r,depth+2.);
float NearView = 1.-smoothstep(625.,980.,depth);
float3 n = Normals.xyz;
float3 base = sqrt(saturate(Albedo.rgb));
float3 rel = (Place.xyz - Anchor.xyz) / 2600.;
float2 w = float2(rel.y-rel.x, -rel.y-rel.x)*.7071;
w.x += rel.z * .30;
w.y += rel.z * .36;
// World-space dapple for each terrain. Keep shaft break-up on the same field.
float sky, stripe, light;
float3 reflectedSky = float3(1.,1.,1.);
{
    // Project onto a canopy in world space. The large clearings stay still while
    // only the tips of the foliage move. Lengths here are in units of 26 m.
    float2 slope = SunDir.xy / max(.38,SunDir.z);
    float2 p = rel.xy + (.29 - clamp(rel.z,-.12,.5))*slope;
    float2 warp = float2(brush.noise(p*1.42+19.62),brush.noise(p*1.63-7.7))-.5;
    float2 q = p + warp*.43;
    float2 crosswind = float2(.8*q.x+.6*q.y, .8*q.y-.6*q.x);
    float clearing = brush.noise(q*float2(1.11,1.42)+float2(4.39,8.72));
    float grove = brush.noise(crosswind*float2(2.71,3.22)-11.35);
    float airGap = lerp(.49,.53*clearing+.47*grove,.81);
    // Clustered penumbrae with a sharper leaf edge at close range.
    float clock = View.GameTime;
    float2 flutter = float2(sin(clock*.82 + q.y*4.3),cos(clock*.61 + q.x*6.7));
    float2 tips = q + flutter*.0024;
    float clumps = brush.noise(q*6.4+12.53);
    float leaves = brush.noise(float2(.6*tips.x-.8*tips.y,.8*tips.x+.6*tips.y)*16.6-8.23);
    float flecks = brush.noise((tips+flutter*.0011)*46.7+12.2);
    float soft = smoothstep(1900.,7100.,depth);
    float pinholes = brush.noise(crosswind*84.1+flutter*.185+2.3);
    float detailMask = (clumps-.5)*.251 + (leaves-.5)*.187 + (flecks-.5)*lerp(.125,.064,soft)
                     + (pinholes-.5)*lerp(.058,.006,soft);
    // Dapple and a broken warm pool by the bridge, never a screen-centred spot.
    float opening = 1.-smoothstep(.082,.51,length(rel.xy*float2(.93,1.09)+.09*warp));
    float field = airGap + detailMask + .212*opening;
    float feather = .021+.015*soft;
    float direct = smoothstep(.544-feather,.544+feather,field);
    float scattered = smoothstep(.355,.622,field);
    // Broken shafts under the crown and isolated leaves cutting into lit pools.
    float lace = .35*leaves + .40*flecks + .25*pinholes;
    float cracks = smoothstep(.637,.718,lace)*smoothstep(.31,.57,field);
    float occlusion = (1.-smoothstep(.262,.358,lace))*(1.-smoothstep(.56,.81,field));
    float through = saturate(.127+.511*direct+.246*scattered+.053*clumps);
    through += .47*cracks*(1.-through)*(1.-.63*soft);
    through *= 1.-.57*occlusion*(1.-.58*soft);
    light = lerp(through,through*through*.86,Night);
    light = lerp(light,light*(.86+.14*direct),Dusk);
    sky = .43*clumps+.57*grove;
    stripe = scattered;
    if (Projection > .5 && Projection < 1.5) {
        float seedLight = smoothstep(.44,.71,grove+.37*(flecks-.5));
        light = saturate(.82*light + .16*cracks + .16*seedLight);
        reflectedSky = float3(.64,1.03,.79);
    } else if (Projection > 1.5 && Projection < 2.5) {
        float blade = brush.leaf(tips*float2(.59,1.97),float2(7.1,2.8),8.5);
        float frond = brush.noise((crosswind+warp*.14)*float2(6.,29.));
        light *= 1.-(.42*blade+.22*smoothstep(.39,.73,frond))*(1.-.69*soft);
        reflectedSky = float3(.54,1.04,.94);
    } else if (Projection > 2.5 && Projection < 3.5) {
        float2 pane = q*3.8;
        float2 uvPane = frac(pane)-.5;
        float rose = saturate((.52-length(uvPane)) * 12.);
        float ruby = smoothstep(.25,.65,brush.hash(floor(pane)));
        reflectedSky = lerp(float3(.81,.62,.94),float3(1.42,.55,.55),ruby);
        light *= .87+.12*rose;
        light = saturate(light+.135*rose*scattered);
    } else if (Projection > 3.5 && Projection < 4.5) {
        float ripple = abs(brush.noise((q+.048*warp)*4.4+flutter*.026)-.51);
        light = lerp(light,.50+.26*scattered,.49)+.13*(1.-smoothstep(.008,.048,ripple))*(1.-soft);
        reflectedSky = lerp(float3(.56,1.08,1.27),float3(.88,.73,1.35),grove);
    }
}
float3 shade = brush.colors(float3(.165,.328,.429),float3(.158,.15,.274),float3(.033,.045,.127),Look);
float3 middle = brush.colors(float3(.44,.66,.698),float3(.515,.304,.473),float3(.154,.198,.377),Look);
float3 sun = brush.colors(float3(.998,.974,.791),float3(1.01,.752,.5),float3(.39,.675,.846),Look);
float3 key = brush.colors(float3(1.,.983,.849),float3(1.,.675,.413),float3(.685,.928,1.),Look);
float3 air = brush.colors(float3(.94,.97,.862),float3(1.,.587,.395),float3(.48,.79,1.),Look);
if (Projection>.5 && Projection<4.5) {
    float3 lantern = Projection<1.5 ? float3(1.12,1.01,.66) : Projection<2.5 ? float3(.84,1.07,.88)
                   : Projection<3.5 ? float3(1.18,.81,.66) : float3(.72,1.01,1.26);
    sun *= lerp(lantern,lerp(lantern,1.,.59),Night);
}
float3 shadow = lerp(shade,middle,(.2+.52*sky)*(.7+.3*stripe));
float3 stone = lerp(shadow,sun,light) * (.93+.13*sky)*lerp(reflectedSky,1.,light*.53);
float3 pnorm = normalize(n+float3(.0001,.0002,.0001));
float lightDot = dot(pnorm, normalize(SunDir.xyz));
float density = lerp(.48,.345,max(Night,Dusk));
float under = saturate(y / density);
float weight = .58+.42*smoothstep(.07,.91,under);
float3 env = stone * (.81 + .24*(under-.5)) * weight;
env += (src - y) * float3(.52,.52,.50);
env += (y-density) * .22;
float detail = .52+.28*smoothstep(.04,.12,lightDot)+.2*smoothstep(.38,.44,lightDot);
env *= lerp(detail,1.,.59);
float distanceFog = smoothstep(1250.,4600.,depth);
float vertical = smoothstep(.03,.46,abs(rel.z));
float3 farGrade = src*brush.colors(float3(.96,1.04,1.05),float3(1.15,.82,.83),float3(.67,.78,1.03),Look);
env = lerp(env,farGrade,.55*vertical);
float darkEdge = 0., silhouetteEdge = 0., rim = 0., glow = 0.;
// Transform the real key into this view so rotating a camera keeps the rim on the lit side.
float2 keyView = mul(SunDir.xyz,(float3x3)ResolvedView.TranslatedWorldToView).xy;
float2 direction = normalize(float2(keyView.x,-keyView.y-.25)+float2(.0001,0.));
float2 radius = pixel*clamp(View.ViewSizeAndInvSize.y/1080.,.82,1.6);
[unroll] for (int index=0; index<4; index++)
{
    float2 axis = float2(index==0?1.:(index==2?-1.:0.),index==1?1.:(index==3?-1.:0.));
    float2 q = ClampSceneTextureUV(scene+axis*radius,PPI_SceneDepth);
    float other = SceneTextureLookup(q,PPI_CustomStencil,false).r;
    float d = SceneTextureLookup(q,PPI_SceneDepth,false).r;
    float marked = SceneTextureLookup(q,PPI_CustomDepth,false).r;
    float neighbor = step(100.5,other)*step(other,102.5)*step(marked,d+2.);
    darkEdge = max(darkEdge, smoothstep(8.,42.,abs(d-depth)));
    silhouetteEdge = max(silhouetteEdge,neighbor*(1.-subject));
    float2 further = ClampSceneTextureUV(scene+axis*radius*2.25,PPI_SceneDepth);
    float reverse = SceneTextureLookup(further,PPI_CustomStencil,false).r;
    rim = max(rim,step(.5,abs(tag-reverse))*saturate(dot(direction,axis))*1.2);
    // Only sample toward the source of the glow. Discard silhouettes behind solid cover.
    float2 offset = (axis*3.2-direction*5.6)*radius;
    float2 haloUV = ClampSceneTextureUV(scene+offset,PPI_SceneDepth);
    float id = SceneTextureLookup(haloUV,PPI_CustomStencil,false).r;
    float sd = SceneTextureLookup(haloUV,PPI_CustomDepth,false).r;
    float gd = SceneTextureLookup(haloUV,PPI_SceneDepth,false).r;
    glow += .105*step(100.5,id)*step(id,102.5)*step(sd,gd+2.)*step(sd,depth+25.);
}
float3 ink = brush.colors(float3(.108,.121,.225),float3(.12,.085,.158),float3(.026,.038,.116),Look);
env = lerp(env,ink,.125*darkEdge);
float3 material = lerp(src,base,.74);
float3 chroma = lerp(dot(material,luma).xxx,material,1.115);
float form = lightDot;
float lit = .13*smoothstep(-.17,-.12,form)+.67*smoothstep(.22,.26,form)+.2*smoothstep(.80,.84,form);
float3 shadowTint = brush.colors(float3(.58,.655,.864),float3(.567,.524,.797),float3(.40,.497,.807),Look);
float3 figure = chroma*lerp(shadowTint,lerp(shadowTint*1.23,key*1.08,light),lit);
float skin = smoothstep(.012,.062,base.r-base.b) * smoothstep(.45,.63,base.g) * smoothstep(.42,.56,base.b);
float3 bounceTint = brush.colors(float3(.995,.796,.819),float3(1.,.695,.716),float3(.783,.749,.921),Look);
float3 face = lerp(bounceTint*(.76+.14*light),lerp(bounceTint,key,.63),lit*light);
figure = lerp(figure,face,skin*.83);
float hair = smoothstep(.08,.31,base.b-base.r)*smoothstep(.37,.72,base.g);
float brushStroke = smoothstep(.59,.63,form)*(1.-smoothstep(.66,.70,form));
figure += hair*light*(key*(brushStroke*.12+.031)+float3(.001,.115,.09)*(1.-lit));
float3 lightFringe = brush.colors(float3(1.,1.,.84),float3(1.,.59,.256),float3(.49,.877,1.),Look);
figure = lerp(figure,lightFringe, NearView*hair*light*lit*lerp(.22,.72,Dusk));
figure += (.054+.059*hero)*middle + light*lit*.080*key;
figure += smoothstep(.955,.978,form)*.083*key;
float edgeLight = saturate(1.-abs(dot(pnorm,Parameters.CameraVector.xyz))*3.9);
figure += edgeLight*smoothstep(.05,.6,form)*light*(.29+.12*NearView)*key;
figure = lerp(figure,ink,darkEdge*.20);
float rimAmount = smoothstep(.13,.89,light)*rim;
figure = lerp(figure,key,rimAmount*.94);
figure += rimAmount*.10*key;
float3 result = lerp(env,figure,subject);
result = lerp(result,ink,.58*silhouetteEdge);
result += glow*(1.-subject)*key*smoothstep(.12,.9,light)*(1.+.22*NearView);
float2 film = (uv-.5)*float2(1.,.73);
float slant = film.x+direction.x*film.y+.065;
float shaft = exp(-pow(abs(slant)*5.,2.))*.113 + exp(-pow(abs(slant-.16)*18.,2.))*.049;
shaft += exp(-pow(abs(slant+.21)*31.,2.))*.061;
// In the garden let the canopy break up the screen-space shafts as well.
shaft *= .14+.27*light;
result += air*shaft*pow(max(.01,1.-uv.y),.87)*(1.-.69*subject);
float maxChannel = max(src.r,max(src.g,src.b));
float bright = smoothstep(.62,.96,maxChannel);
float colorful = smoothstep(.145,.33,maxChannel - min(src.r,min(src.g,src.b)));
float warning = smoothstep(.15,.43,src.r-src.b)*smoothstep(.45,.75,src.r);
float energy = max(bright*.98,colorful*.90);
// Darker saturated terrain still receives the projection. Keep luminous particles and red telegraphs.
float floorTint = smoothstep(.20,.52,max(base.r,max(base.g,base.b))-min(base.r,min(base.g,base.b)));
float isEffect = max(smoothstep(.60,.86,maxChannel),smoothstep(.24,.42,src.r-src.g));
float terrain = floorTint * (1.-isEffect);
energy *= 1.-.82*terrain;
warning *= 1.-terrain;
float3 effects = src*(1.05+.1*bright);
effects = lerp(effects, float3(1.,src.g*.70,src.b*.52), warning*.82);
result = lerp(result,effects,max(energy,warning)*(1.-subject));
result = lerp(result,lerp(middle,air,.40),distanceFog*(.36+.13*NearView)*(1.-subject)*(1.-.56*energy));
// Preserve bright telegraphs above the environment. Keep the corners clear for HUD compositing.
float2 grainSpace = floor(uv*View.ViewSizeAndInvSize.xy);
result += (brush.hash(grainSpace)-.5)*.012;
result *= 1.-.14*smoothstep(.13,.38,dot(film,film));
return lerp(src,saturate(result),Strength);