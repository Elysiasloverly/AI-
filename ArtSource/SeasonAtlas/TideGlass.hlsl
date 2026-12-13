// Bevels stay cel-shaded; a bright caustic splits at the centre and runs along both wings.
float age=max(0.,ClockT-Drift.a);
float id=floor((UV.x+.25)*.5);
float u=UV.x-2.*id, v=UV.y;
float across=abs(SliceXY.y)/240.;
float f=across+.045*u;
float glint=abs(frac(f*.78-age*1.7+.42)-.5);
float light=1.-smoothstep(.012,.102,glint);
float bands=sin(SliceXY.y*.051+u*1.2-age*5.)*.5+.5;
float3 white=float3(3.6,5.6,6.2);
float3 cyan=float3(.093,2.12,3.41);
float3 night=float3(.009,.023,.16);
float3 blue=float3(.021,.284,1.36);
float3 lilac=float3(.53,.31,1.54);
float3 c=night;
if(id==0.) c=white;
if(id==1.) c=lerp(cyan,white,.08+.62*(1.-u));
if(id==2.) c=lerp(blue,cyan,.19+.56*bands);
if(id==3.) c=lerp(night,blue,.22+.68*bands);
if(id==4.) c=lerp(night,lilac,.16+.42*u);
if(id==5.) c=lerp(lilac,cyan,.42+.31*bands);
if(id==6.) c=lerp(float3(.18,.71,1.75),float3(1.45,3.12,3.62),u);
if(id==7.) c=lerp(night,blue,.1+.67*(1.-v));
if(id==8.) c=lerp(lilac,float3(.5,1.18,2.9),u);
if(id==9.) c=float3(3.,1.16,.32);
if(id<6.) c+=light*float3(.61,.88,1.82)*(.27+.68*u);
// Chisel a thin bright rim and angular secondary reflections into the broken edge.
float facetDistance=abs(u-.71+.18*v);
float reflectEdge=1.-smoothstep(.009,.045,facetDistance);
float split=step(.52,u-.16*v);
if(id>=2. && id<=8.) c+=cyan*(.043+.12*split)*(.3+.7*bands);
if(id>=6.) c+=float3(.46,1.12,1.54)*reflectEdge*.69;
if(id==2. || id==3.)
{
    float grain=frac(.015*SliceXY.y+.05*sin(.086*SliceXY.y));
    float slope=grain-(.21+.41*u);
    c*=lerp(.65,1.16,step(0.,slope));
    c+=cyan*(1.-smoothstep(.014,.058,abs(slope)))*.42;
}
float flare=1.-smoothstep(.0,.062,abs(frac(.008*SliceXY.x-.006*SliceXY.y+age*1.65)-.5));
c+=flare*float3(.26,.65,.83)*(.15+.85*step(1.5,id));
return c;
