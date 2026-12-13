// Shared by the one-particle Niagara planes. Local +X is UV.x == 0.
struct Sumi {
 float pen(float d,float w,float aa){return 1.-smoothstep(w,w+aa,abs(d));}
 float seed(float n){return frac(52.982*frac(.06711056*n));}
 float2 turn(float2 v,float a){float s,c;sincos(a,s,c);return float2(c*v.x-v.y*s,v.x*s+c*v.y);}
 float2 sector(float r,float a,float n){float w=6.2831853/n;float b=(frac(a/w+.5)-.5)*w;return float2(cos(b),sin(b))*r;}
 float star(float2 p,float w,float aa){p=abs(p);return 1.-smoothstep(w,w+aa,max(p.x,p.y)+4.*min(p.x,p.y));}
 float glyph(float2 p,float w,float aa){return pen(abs(p.x)+abs(p.y)-w,.006,aa)+star(p,w*.71,aa);}
 float sparks(float2 p,float t,float n,float aa){
    float id=floor(p.x*n); float b=seed(id+37.);
    float2 q=float2(frac(p.x*n)-.5,frac(p.y*.51-t*(.09+b*.21)+b*17.)-.5);
    q.x/=n;q.y*=1.96;
    return star(q,float(.017)+.046*seed(id+4.),aa)*(.6+.4*cos(t*4.+id));
 }
};
Sumi B;