// 21 a molten wheel, 22 streaming brushstrokes, 23 judgement stream, 24 sun gate, 25 crescent.
[branch] if(mode<21.5){
 float b=a-t*2.27+2.3*r;
 float flame=sin(b*9.+sin(b*4.+t)+sin(16.*a+t*4.)*.27);
 float temp=.48+.12*flame+.046*sin(17.*b+t*1.72);
 float corona=exp(-abs(r-temp)*13.);
 float core=1.-smoothstep(.43,.51,r);
 float shell=B.pen(r-.494,.013,aa);
 float chisel=B.pen(frac(1.5*r+.477465*a-.75*t+.06*sin(7.*b))-.5,.026,aa)*core;
 float2 q=B.sector(r,b,9.);
 float fan=B.pen(q.y,.016,aa)*smoothstep(.42,.62,r)*(1.-smoothstep(.63,.93,r));
 float heart=B.star(B.turn(p,.35*t),.313,aa);
 float iris=exp(-r*6.);
 float crescent=B.pen(length(p+float2(.063,.037))-.348,.009,aa)*smoothstep(.15,.4,r);
 float rim=B.pen(r-.677-.064*sin(3.*a-5.*t),.006,aa)*step(.2,frac(.95493*a+t));
 float sparks=B.sparks(p,t*3.,12.,aa);
 C=ink+float3(.41,.009,.016)*core+fire*(.51*corona+shell+fan)+gold*(corona*.18+iris+chisel*.46+rim)+snow*(heart+.67*shell+sparks+iris*.69+.09*flash*core+crescent*.53);
 A=(core+corona+fan+shell+rim+sparks)*fade;
}else if(mode<22.5){
 float x=saturate(.5+p.x*.5);
 float y=abs(p.y+.078*sin(12.*x+11.*t));
 float melt=sin(25.*x+14.*t+sin(18.*p.y))+sin(41.*x+11.*p.y+24.*t);
 float stroke=1.-smoothstep(.05,.65*x+.08,y+.045*melt);
 float fil=B.pen(y-.43*x-.08*sin(11.*x+9.*t),.008,aa);
 C=fire*(.41+stroke)+gold*(stroke*stroke+.6*fil);
 A=(stroke*.78+fil)*smoothstep(0.,.32,x)*(1.-smoothstep(.78,.99,x));
}else if(mode<23.5){
 // x is distance in beam half-widths. Constant wave scale even near a wall.
 float x=(1.-p.x)*.5*Tint.r;
 float y=abs(p.y);
 float u=sin(2.5*x-12.*t+sin(x*5.7-8.*t)*.32);
 float pulse=frac(.34*x-2.04*t);
 float wave=abs(p.y-.075*sin(3.*x-11.*t));
 float bolt=exp(-wave*9.);
 float foil=exp(-abs(wave-.255+.042*u)*48.);
 float petal=B.pen(y-.41-.17*u,.016,aa);
 float wire=B.pen(y-.64+.095*sin(3.7*x-13.*t),.009,aa);
 float spine=B.pen(y-.79,.012,aa);
 float sparks=step(.68,pulse)*B.pen(abs(p.y)-.87+.04*cos(12.*x),.009,aa);
 float chevron=B.pen(pulse+.26*y-.83,.035,.029)*smoothstep(.31,.45,y);
 C=fire*(.32+.22*u)+pink*.21+gold*(petal+wire+spine+foil+.26*chevron)+float3(28.,15.,2.8)*(bolt+.27*sparks+.16*chevron);
 A=(.58+.33*bolt+petal+wire+spine+sparks+chevron)*(1.-smoothstep(.63,.955,y))*smoothstep(0.,.022,UV.x);
}else if(mode<24.5){
 float2 q=B.sector(r,a-t*.82,6.);
 float b=abs(q.y)+abs(q.x-.54)*.42;
 float rays=B.pen(b-.13,.012,aa)+B.pen(b-.081,.007,aa);
 float wheel=B.pen(r-.61,.015,aa)+B.pen(r-.777,.008,aa)*step(.34,frac(18.*a+t));
 float lens=B.pen(r-.43-.045*cos(6.*a-5.*t),.018,aa);
 float bolt=B.star(p*float2(.48,1.),.42,aa);
 float core=exp(-r*4.6);
 C=ink+fire*(rays+core+wheel)+gold*(lens+rays*.5+wheel)+snow*(bolt+core*P+lens*.4);
 A=fade*(rays+wheel+lens+bolt+core*.72);
}else{
 float y=abs(p.y),x=p.x-.47+1.26*y*y;
 float taper=1.-smoothstep(.12,.94,y);
 float d=x+.018*sin(p.y*23.+17.*t);
 float edge=B.pen(d,.022,aa);
 float blade=smoothstep(-.32*taper-.01,0.,d)*(1.-smoothstep(.0,.036+aa,d));
 float fil=B.pen(x+.44*taper,.016,aa)+.62*B.pen(x+.57*taper,.008,aa);
 float splash=B.pen(d+.19-.089*sin(p.y*21.+t*17.),.017,aa)*step(.39,frac(p.y*6.4+.41*t));
 float embers=B.sparks(p.yx,t*4.,14.,aa)*step(x,-.14);
 C=ink+pink*blade+fire*(blade+.41*fil)+gold*(fil+.57*blade)+snow*(edge*.78+embers*.71+splash*.53);
 A=(blade+edge+fil+splash+embers)*(1.-smoothstep(.81,.99,y))*(1.-smoothstep(.93,1.,abs(p.x)));
}