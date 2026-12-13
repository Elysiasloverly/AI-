// Drift.xy is the forward direction multiplied by art scale. zw carry scale and local launch time.
// UV1 + UV2.x store offsets relative to each fragment's own centre.
float age=max(0.,ClockT-Drift.a);
float id=floor(Key.y+.5);
float3 delta=0.;
if(id>.5)
{
    float seed=frac((id+2.36)*(id+9.26)*.315);
    float j=frac(id*.7563+.324);
    float life=.116+.106*seed;
    float k=frac(age/life+j);
    float fade=smoothstep(0.,.19,k)*(1.-smoothstep(.46,1.,k))*smoothstep(.001,.078,age);
    float roll=k*(1.6+j*2.1);
    float3 rot=float3(Offset.x,Offset.y*cos(roll)-Key.x*sin(roll),Offset.y*sin(roll)+Key.x*cos(roll));
    delta=rot*fade-float3(Offset.xy,Key.x);
    delta.x+=44.-(108.+82.*seed)*k;
    delta.y+=(j-.5)*73.*k;
    delta.z+=4.*k*(1.-k)*(13.+27.*j)-k*k*29.;
}
else
{
    // A quick pressure ripple behind the lip. No lateral wobble at the leading edge.
    float along=abs(Offset.y)/240.;
    float edge=(.112-.54*along*along-.38*pow(along,6.))*240.;
    float back=saturate((edge-Offset.x)/110.);
    delta.z=back*(4.*sin(14.*along-age*16.)+9.*exp(-age*11.));
    delta.x=back*back*18.*(1.-smoothstep(0.,.09,age));
}
return float3(delta.x*Drift.x-delta.y*Drift.y,delta.x*Drift.y+delta.y*Drift.x,delta.z*Drift.z);
