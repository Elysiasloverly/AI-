// Shared ink edges, gold leaf and cold light. UV.x == 0 points along the local forward axis.
float2 p=float2(1.-UV.x*2.,UV.y*2.-1.);
float t=max(0.,EffectTime), r=length(p), a=atan2(p.y,p.x+.00001);
float px=clamp(max(fwidth(p.x),fwidth(p.y))*.81,.002,.053);
float person=step(100.5,Mask.r)*step(Mask.r,102.5);
float3 ink=float3(.009,.013,.09), violet=float3(.42,.09,1.57), azure=float3(.046,.44,2.);
float3 frost=float3(.09,2.1,3.9), jade=float3(.12,3.12,1.82), snow=float3(5.8,7.,8.);
float3 gilt=float3(4.7,2.13,.39), ruby=float3(2.,.043,.16), plum=float3(2.6,.115,.92);
float3 C=0.;
float A=0.;
struct Calligraphy {
    float rand(float k){return frac((k+9.472)*(k+2.65)*.317);}
    float band(float d,float w,float h){return 1.-smoothstep(w,w+h,abs(d));}
    float gate(float x,float start,float end,float h){return smoothstep(start,start+h,x)*(1.-smoothstep(end-h,end,x));}
    // A rotating sector of drifting diamond chips. Displace each independently in its own cell.
    float chips(float2 pos,float angle,float count,float flight,float size,float aa){
        float k=floor(angle*count/6.2831853+.5);
        float j=fmod(k+count,count);
        float h=rand(j+11.);
        float th=6.2831853*(k+(rand(j)-.5)*.52)/count;
        float2 axis=float2(cos(th),sin(th));
        float2 v=float2(dot(pos,axis)-flight*(.53+.44*h),dot(pos,float2(-axis.y,axis.x)));
        return (1.-smoothstep(size*(.44+h),size*(.44+h)+aa,.29*abs(v.x)+abs(v.y)))*(.57+.43*h);
    }
};
Calligraphy K;
