// A pair of quick open arcs, with the centre left clear around the player.
float k=saturate(t/max(.015,EffectState.y));
float e=1.-pow(1.-k,3.);
float2 q=B.sector(r,a-e*1.82-.31,2.);
float m=1.-smoothstep(.0,1.,k);
float cut=K.gate(q.y,-.55,.68,.24);
float d=r-.25-.52*e+.072*q.y;
float rim=B.pen(d,.042*cut*m,px)*cut;
float wire=B.pen(d+.109,.009,px)*cut;
float gems=K.chips(p,a,10.,.38+.57*e,.048*m,px);
C=ink+snow*rim*.55+gilt*wire+jade*gems;
A=saturate(rim+wire+gems)*(1.-smoothstep(.22,.99,k));
OutColor=C;
return A*(1.-person*.94);
