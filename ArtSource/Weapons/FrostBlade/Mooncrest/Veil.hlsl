// A folded translucent border and fine filaments travel along the sculpted veils.
float band=floor((UV.x+.25)*.5);
float u=saturate(UV.x-2.*band),v=UV.y;
float phase=ClockT*2.14-band*1.87;
float across=abs(u-.5)*2.;
float ripple=sin(v*17.-phase+u*2.75);
float raised=smoothstep(.45,.89,ripple);
float roll=.5+.5*cos(v*35.+phase-u*6.);
float curl=abs(u-.45-.26*sin(phase+v*14.3));
float filament=1.-smoothstep(.012,.081,curl);
float border=smoothstep(.74,.97,across);
float core=smoothstep(.42,.53,u)*(.39+.38*raised);
float cap=saturate(v*9.)*saturate((1.-v)*12.);
float3 sea=float3(.023,.26,.56);
float3 sky=float3(.145,.88,1.39);
float3 pearl=float3(.94,2.15,2.7);
float3 c=lerp(sea,sky,.42*roll+core+.32*u);
c+=pearl*(.34*filament+.48*border+.51*raised+.065*roll);
Alpha=cap*saturate(.31+.15*core+.30*border+.17*raised+.18*filament);
if(band==2.){c=lerp(sky,pearl,.25+.58*raised);Alpha=cap*(.56+.29*raised);}
if(band>=4.){c=lerp(sky,pearl,band==4.?.87:.10);Alpha=.64+.28*sin(ClockT*3.+XY.x*25.);}
return c*(1.+.36*Swing);
