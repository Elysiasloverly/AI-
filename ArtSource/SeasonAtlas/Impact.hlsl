// 26 charcoal meteor, 27 fractured impact, 28 ice needles, 29 six-point tracking seal.
if(mode<26.5){
 float2 q=B.sector(r,a+t*1.3,5.);
 float d=r-.405-.023*sin(11.*a+t);
 float crust=1.-smoothstep(.0,.03,d);
 float fireline=B.pen(d,.024,aa);
 float plates=B.pen(sin(6.*a+sin(16.*r+t)),.035,.059)*crust;
 float rock=smoothstep(.11,.35,r)*(.54+.31*sin(3.*a+13.*r+t*4.));
 float rays=B.glyph((q-float2(.61,0))*float2(.52,1.),.127,aa);
 float core=exp(-abs(d)*12.);
 float spark=B.sparks(p,t*3.,12.,aa);
 C=ink+fire*(core+.42*crust*rock+rays)+gold*(plates+rays*.7+spark)+snow*(fireline*.6+.25*plates);
 A=(crust+core+rays+spark)*fade;
}else if(mode<27.5){
 float2 q=B.sector(r,a,11.);
 float s=sin(29.*q.x+2.*floor(1.75*a));
 float fracture=B.pen(q.y-.047*s,.009,aa)*smoothstep(.18,.39,r);
 float pulse=B.pen(r-.26-.625*P,.022,aa)*(1.-P);
 float rim=B.pen(r-.749-.031*sin(9.*a+t*2.),.011,aa);
 float embers=B.sparks(p,t*2.,19.,aa);
 float shards=B.glyph((q-float2(.52+.38*P,0))*float2(.66,1.),.074,aa)*(1.-P);
 C=ink+fire*(.21+rim+fracture)+gold*(rim+shards+embers)+snow*(pulse+.21*flash+fracture*.26);
 A=(.35+fracture+rim+embers+shards+pulse)*fade;
}else if(mode<28.5){
 float2 v=p;
 float b=floor(v.x*4.+.5);
 float y=v.y+.69;
 float h=(1.64-.29*abs(b))*(.93+.07*cos(13.*b));
 float x=frac(.5+v.x*4.-.64*v.x*y)-.5;
 float k=abs(x)*.3+abs(y-h*.51)/h*.29;
 float shard=(1.-smoothstep(.111,.139,k))*step(0.,y);
 float facet=step(x,0.)*.43+step(.31,y)*.14;
 float edge=B.pen(k-.132,.004,aa*.45)*step(0.,y);
 float gleam=B.sparks(v,t*2.,11.,aa);
 C=ink+ice*(facet*shard+edge)+plum*.25+snow*(gleam+.24*edge+.23*flash);
 A=(shard*.82+edge+gleam)*(1.-smoothstep(.8,1.,max(abs(p.x),abs(p.y))));
}else{
 float2 q=B.sector(r,a,6.);
 float fern=B.pen(q.y,.009,aa)+B.pen(abs(q.y)-.87*abs(q.x-.45),.009,aa)*step(.45,q.x);
 float prong=B.glyph(q-float2(.66,0),.11,aa);
 float dial=B.pen(r-.74,.012,aa)+B.pen(r-.673,.006,aa);
 float tick=B.pen(r-.73+.55*P,.016,aa);
 C=ink+ice*(fern+dial)+snow*(prong+tick*.57+flash*.29);
 A=fade*(fern+prong+dial+tick+.15)*(1.-smoothstep(.76,.895,r));
}