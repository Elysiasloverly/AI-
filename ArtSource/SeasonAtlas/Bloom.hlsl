// 30 lotus, 31 golden guardian, 32 crystal reliquary.
float3 jade=float3(.052,2.06,.79);
float motes=B.sparks(p,t*1.76,14.,aa);
if(mode<30.5){
 float2 q=B.sector(r,a,8.);
 float2 v=B.sector(r,a+.392699,8.);
 float d=abs(q.y)+1.65*pow(abs(q.x-.53),1.8)-.174;
 float h=abs(v.y)+2.2*pow(abs(v.x-.37),1.8)-.128;
 float fill=(1.-smoothstep(-.14,.017,d))*.56+(1.-smoothstep(-.12,.006,h))*.44;
 float petal=B.pen(d,.009,aa)+B.pen(h,.007,aa);
 float vein=B.pen(q.y,.006,aa)*smoothstep(.31,.58,r)*(1.-smoothstep(.68,.83,r));
 float bud=B.star(q-float2(.891,0),.088,aa);
 float nectar=exp(-abs(r-.31)*8.);
 C=ink+jade*(fill*.62+petal+nectar*.5)+gold*(vein+bud)+snow*(.36*petal+motes+flash*nectar*.18);
 A=(fill*.62+petal+vein+bud+nectar*.42+motes)*fade*smoothstep(.17,.25,r);
}else if(mode<31.5){
 float2 q=B.sector(r,a,8.);
 float wall=abs(q.x-.585)+.78*abs(q.y);
 float tile=B.pen(wall-.26,.009,aa);
 float plate=1.-smoothstep(.18,.25,wall);
 float signet=B.glyph(q-float2(.584,0),.124,aa);
 float band=B.pen(q.x-.79,.011,aa)+B.pen(q.x-.826,.004,aa);
 float crown=B.pen(q.x-.318,.012,aa);
 float shine=.5+.5*cos(3.*a-3.*t);
 C=ink+gold*(.42*plate+tile+band+signet)+fire*plate*.32+snow*(shine*tile+signet*.5+motes+crown*.67);
 A=fade*(plate*.73+tile+signet+band+motes+crown);
}else{
 float2 q=B.sector(r,a,6.);
 float branch=B.pen(abs(q.y)-abs(q.x-.44),.009,aa)*step(.44,q.x);
 float prism=B.pen(q.x-.587,.009,aa)+B.pen(q.x-.627,.004,aa);
 float crystals=B.glyph((q-float2(.56,0))*float2(.43,1.),.162,aa);
 float corona=B.pen(r-.77,.008,aa)*step(.33,frac(a*9.549));
 float gap=step(P,frac(a*.159155+.5));
 float count=B.pen(r-.722,.021,aa)*gap;
 float core=exp(-abs(r-.39)*11.);
 C=ink+plum*(.46*core+branch)+ice*(crystals+prism+corona+count+core*.28)+snow*(branch*.34+count*.48+motes);
 A=(crystals+prism+corona+branch+count+motes+.31*core)*fade*smoothstep(.2,.34,r);
}