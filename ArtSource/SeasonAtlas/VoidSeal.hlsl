// The three walls display eclipses. V is horizontal on the vertical projections.
[branch] if(mode<16.5){
 float2 v=p.yx;
 float eye=length(v*float2(3.4,1.));
 float rim=B.pen(r-.488,.009,aa);
 float disk=1.-smoothstep(.47,.50,r);
 float corona=exp(-abs(r-.48)*13.);
 float2 q=B.sector(r,a+t*.15,12.);
 float2 g=B.sector(r,a-t*.23,3.);
 float leaf=B.pen(length((q-float2(.485,0))*float2(.56,1.))-.134,.005,aa)*smoothstep(.475,.56,r);
 float crest=B.glyph((g-float2(.751,0))*float2(.64,1.),.125,aa);
 float dial=B.pen(r-.723,.004,aa)+B.pen(r-.694,.008,aa)*step(.48,frac((a+.12*t)*15.279));
 float moon=smoothstep(.38,.471,length(v+float2(.093,.043)))*disk;
 float slit=B.pen(eye-.284,.015,aa)+.51*B.pen(eye-.23,.009,aa)+1.73*B.star(v*float2(.67,1.),.223,aa);
 float iris=exp(-eye*5.)+.4*B.pen(r-.31,.007,aa);
 float beam=exp(-55.*abs(v.x))*(1.-smoothstep(.13,.98,r));
 float filament=.52*B.pen(r-.568-.047*sin(6.*a+2.*t),.006,aa);
 float dust=B.sparks(v,t,19.,aa);
 C=ink+plum*(.4*disk+.54*corona+iris+filament)+gold*(dial+crest+moon*1.46)+ice*(leaf+beam+rim+filament)+snow*(slit+rim*.4+.31*moon+dust+flash*.18);
 A=fade*(disk*.92+corona*.64+leaf+dial+crest+beam+filament+dust);
}else if(mode<17.5){
 float2 v=p.yx;
 float y=v.y,x=abs(v.x);
 float w=.36*(1.-smoothstep(.45,.90,y))*(.87+.13*cos(y*6.));
 float d=x-w;
 float pillar=(1.-smoothstep(0.,aa,d))*smoothstep(-1.,-.52,y);
 float etch=B.pen(d,.014,aa)+B.pen(x-w*.73,.009,aa);
 float sigil=B.glyph(v*float2(.72,2.1)-float2(0,.51),.18,aa);
 float band=B.pen(abs(y-.12-.084*x)-.225,.009,aa)*(1.-smoothstep(.31,.82,x));
 float ray=B.pen(x-.62,.008,aa)*(.52+.43*sin(y*13.-3.*t));
 float spark=B.sparks(v,t,9.,aa);
 C=ink+plum*(.18+.47*saturate(v.x*3.))+ice*(etch*.68+ray)+gold*(sigil+band)+snow*(spark+.61*B.star((v-float2(0,.81))*float2(.24,1.),.173,aa));
 A=(pillar+etch+sigil+band+ray+spark)*smoothstep(-1.,-.72,y)*(1.-smoothstep(.89,1.,y));
}else{
 float2 q=B.sector(r,a,3.);
 float k=.49*P+t*.19;
 float f=frac(r*2.35+t*1.53);
 float rim=B.pen(r-.827,.008,aa)+.66*B.pen(r-.874,.003,aa);
 float tri=B.pen(q.x-.416,.009,aa)+.5*B.pen(q.x-.383,.004,aa);
 float2 h=B.sector(r,a+3.1415926,3.);
 float gate=B.glyph(h-float2(.785,0),.124,aa);
 float spoke=B.pen(q.y,.007,aa)*(1.-smoothstep(.32,.46,r));
 float curl=B.pen(sin(3.*(a+r*1.85+k)),.021,.06)*smoothstep(.25,.45,r);
 float pull=B.pen(f-.62,.035,aa*2.)*B.pen(q.y,.068,aa)*(1.-P);
 float lines=(.38+.62*step(.53,frac((a-k)*11.459)))*B.pen(r-.634,.014,aa);
 float inner=B.pen(r-(.52-.27*P),.009,aa);
 float fog=exp(-abs(r-.416)*5.);
 C=plum*(fog*.64+curl)+gold*(tri+gate+lines)+ice*(rim+inner+curl+spoke)+snow*(gate*.42+pull+flash*(.32+rim));
 A=(.24*fog+tri+rim+gate+lines+inner+curl+spoke+pull+flash*.35)*fade*smoothstep(.13,.22,r);
}