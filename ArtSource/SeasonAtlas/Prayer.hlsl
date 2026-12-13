// 19 eight wind vanes, 20 expanding string of linked prayer beads.
if(mode<19.5){
 float2 q=B.sector(r,a,8.);
 float2 v=q-float2(.59,0.);
 float w=abs(v.y+.36*v.x*abs(v.x))+.33*abs(v.x);
 float blade=1.-smoothstep(.088,.092+aa,w);
 float glint=B.pen(w-.099,.007,aa)+B.pen(v.y+v.x*.24,.006,aa)*blade;
 float diamond=B.glyph(v*float2(.77,1.),.068,aa);
 float star=B.star(q-float2(.874,0),.089,aa);
 float curl=B.pen(sin(a*4.+r*3.5),.018,.064)*smoothstep(.23,.58,r);
 float dial=B.pen(r-.344,.009,aa)+B.pen(r-.738,.004,aa)*step(.39,frac(a*10.186));
 float shine=.62+.38*sin(21.*r-9.*t);
 C=ink+ice*(.74*glint+star+curl+.24*blade)+plum*shine*blade+gold*dial+snow*(diamond+.35*star+flash*.18*glint);
 A=(.72*blade+glint+diamond+star+dial+curl*.82)*fade;
}else{
 float2 q=B.sector(r,a,16.);
 float d=length((q-float2(.723,0))*float2(.74,1.));
 float loop=B.pen(d-.116,.012,aa);
 float eye=B.star(q-float2(.723,0),.09,aa);
 float thread=B.pen(r-.71-.091*cos(8.*a+t),.007,aa);
 float silk=B.pen(r-.71+.091*cos(8.*a+t),.006,aa);
 float arcs=B.pen(r-.877,.012,aa)*step(.11,frac(a*2.546+t*.51));
 float wave=frac(r*2.-t*.98);
 float echo=B.pen(wave-.37,.039,aa)*smoothstep(.19,.52,r)*(1.-smoothstep(.49,.73,r));
 C=ink+gold*(thread+arcs+eye)+pink*(echo+loop)+snow*(.37*loop+eye+silk*.6)+fire*flash*thread;
 A=(loop+eye+thread+silk+arcs+echo*.57+.33*exp(-12.*abs(r-.723)))*fade;
}