// Original vector scenery for the upgrade screen. Run with Node and sharp.
// The in-game 1920 x 1080 composition is centered inside a 320/180 px bleed.
const sharp = require('sharp');

let seed = 51113;
const rand = () => ((seed = (Math.imul(seed,1664525) + 1013904223) >>> 0) / 4294967296);
const f = n=> (+n).toFixed(1);
const p=(d,fill,o=1,stroke="none",width=1)=>`<path d="${d}" fill="${fill}" opacity="${o}" stroke="${stroke}" stroke-width="${width}" />`;
const line=(d,c,o=1,w=1)=>p(d,'none',o,c,w);
const circle=(x,y,r,c,o=1)=>`<circle cx="${x}" cy="${y}" r="${r}" fill="${c}" opacity="${o}"/>`;
const g=(t,body,o=1)=>`<g transform="${t}" opacity="${o}">${body}</g>`;
const gold='#e3b678',bone='#fce0a9',night='#10162b',water='#263857';
let svg=`<svg xmlns="http://www.w3.org/2000/svg" width="2560" height="1440" viewBox="-320 -180 2560 1440">
<defs>
<linearGradient id="sky" x2="0" y2="1">
<stop stop-color="#0d1327"/><stop offset=".18" stop-color="#161c32"/><stop offset=".54" stop-color="#19223e"/>
<stop offset=".69" stop-color="#323b59"/><stop offset=".73" stop-color="#695265"/><stop offset="1" stop-color="#10162b"/></linearGradient>
<radialGradient id="bloom">
<stop stop-color="#ffb36b" stop-opacity=".48"/><stop offset=".43" stop-color="#e18460" stop-opacity=".2"/><stop offset="1" stop-color="#df8160" stop-opacity="0"/></radialGradient>
<linearGradient id="moon" x2="0" y2="1"><stop stop-color="#f6d597"/><stop offset=".53" stop-color="#e2af78"/><stop offset="1" stop-color="#d87958"/></linearGradient>
<linearGradient id="water" x2="0" y2="1"><stop stop-color="#53607c"/><stop offset=".2" stop-color="#23334f"/><stop offset=".51" stop-color="#10162b"/></linearGradient>
<linearGradient id="veil" x2="0" y2="1"><stop stop-color="#10162b" stop-opacity="0"/><stop offset=".8" stop-color="#10162b"/><stop offset="1" stop-color="#10162b"/></linearGradient>
<linearGradient id="edge"><stop stop-color="#10162b"/><stop offset=".135" stop-color="#10162b" stop-opacity=".03"/><stop offset=".87" stop-color="#10162b" stop-opacity=".03"/><stop offset="1" stop-color="#10162b"/></linearGradient>
<pattern id="hemp" width="96" height="166.2769" patternUnits="userSpaceOnUse">
<path fill="none" stroke="#bdb1a7" stroke-width="1.1" d="M0 0L96 0 48 83.14 0 0V166.28L48 83.14H0M48 83.14L96 166.28V0M0 166.28H96M48 83.14H96 M0 0L48 27.71 96 0 M48 27.71V83.14L0 55.43 M48 83.14L96 55.43 M0 83.14L24 41.57 0 27.71 M96 83.14L72 41.57 96 27.71 M0 166.28L48 138.57 96 166.28 M48 138.57V83.14L0 110.85 M48 83.14L96 110.85 M0 83.14L24 124.71 0 138.57 M96 83.14L72 124.71 96 138.57"/>
</pattern>
<pattern id="sea" width="72" height="36" patternUnits="userSpaceOnUse">
<g fill="none" stroke="#acb5ce" stroke-width="1.25">
${[0,72,36].map((x,i)=>[6,12,18,24,30,36].map(r=>`<path d="M${x-r} ${i==2?36:18}a${r} ${r} 0 0 1 ${2*r} 0"/>`).join('')).join('')}
</g></pattern>
</defs>
<rect x="-320" y="-180" width="2560" height="1440" fill="url(#sky)"/>`;
// Printed textile and asymmetric strips of fine brocade.
svg+=p("M-320 -180H2240V1010H-320Z",'url(#hemp)',.048);
svg+=p("M1209 -180L2240 -180V620Q1835 422 1576 212Q1420 81 1209 -180Z",'url(#hemp)',.062);
svg+=p("M-320 14Q172 272 326 591L-320 875Z",'url(#hemp)',.044);
svg+='<!--near-->'+circle(249,774,432,'url(#bloom)')+'<!--endnear-->';
for(let i=0;i<480;i++){
 const x=rand()*2540-310, y=rand()*967-140;
 if(y<120 && x>60 && x<960)continue;
 svg+=circle(f(x),f(y),f(.34+rand()**3*1.5),bone,.11+rand()*.37);
}
// Thin gold inlay on horizontal clouds; rounded ends are cut out like layered paper.
function mist(x,y,s,opacity){
 const d="M0 0H93a7 7 0 0 0 0-14H70a7 7 0 0 1 0-14H212a6 6 0 1 1 0 12H173a5 5 0 1 0 0 10H314a6 6 0 0 1 0 12H236a6 6 0 0 0 0 12H263a6 6 0 1 1 0 12H75a5 5 0 1 1 0-10H117a4 4 0 0 0 0-8H0a6 6 0 0 1 0-12Z";
 return g(`translate(${x} ${y}) scale(${s})`,p(d,"#b28765",.22,gold,1.2)+line("M-72 5H66 M184 2H390 M113 -22H140 M260 22H335",gold,.85,1.2)+line("M15 21H52 M186 -35H248 M352 22H366",bone,.8,2),opacity);
}
svg+=mist(976,57,.92,.45)+mist(1077,26,.5,.32)+mist(642,192,.82,.34)+mist(787,165,.44,.33);
svg+=mist(-190,409,1.1,.45)+mist(-175,577,.86,.28)+mist(1713,729,1.2,.38);
svg+='<!--near-->';
// Moon, broken gold arcs, and wisps crossing its lower edge.
svg+=circle(237,752,88,"url(#moon)");
svg+=line("M135 788A108 108 0 0 1 282 654 M295 661A108 108 0 0 1 343 730 M145 805A101 101 0 0 1 224 652 M316 685A103 103 0 0 1 339 755",gold,.74,1.3);
svg+=mist(260,713,.61,.74)+mist(-35,759,.73,.68);
svg+=p("M126 719H263L221 721H140ZM181 743H387L351 748H215Z","#a16252",.37);
svg+='<!--endnear-->';
function ridge(points,col,shadow,alpha=1){
 let d="M"+points[0].join(' ');
 let side="";
 for(let i=1;i<points.length;i++){
  const [a,b]=points[i-1], [x,y]=points[i];
  const n=Math.ceil((x-a)/13);
  for(let j=1;j<=n;j++)d+="L"+f(a+(x-a)*j/n)+" "+f(b+(y-b)*j/n+(j==n?0:rand()*6-3));
  if(i<points.length-1&&y<b&&points[i+1][1]>y)
   side+=p(`M${x} ${y}l-20 34 -9 4 -7 17 -35 28 130 0 29 -21Z`,shadow,.3);
 }
 return g("",p(d+"V910H-320Z",col)+side+line(d,"#b2afba",.3,1.2),alpha);
}
svg+=ridge([[-320,710],[-20,730],[74,791],[165,765],[243,806],[386,744],[466,772],[551,736],[697,781],[806,699],[893,736],[956,680],[982,691],[1036,659],[1092,699],[1182,737],[1378,652],[1470,767],[1822,654],[2240,760]],"#4a516d","#262f4f");
svg+=ridge([[-320,601],[-90,672],[94,791],[211,817],[323,792],[389,780],[509,811],[622,757],[738,765],[861,730],[913,781],[1117,705],[1181,744],[1305,674],[1415,729],[1450,730],[1724,665],[2240,723]],"#344465","#1b2948");
svg+=ridge([[-320,692],[-88,748],[53,782],[193,831],[443,797],[571,817],[642,795],[795,822],[867,773],[984,804],[1092,752],[1135,768],[1291,715],[1435,747],[1781,773],[2010,679],[2240,721]],"#233354","#14203b");
svg+=p("M-320 839H2240V1260H-320Z","url(#water)");
for(let i=0;i<600;i++){
 let y=rand()**1.6*143,x=rand()*2250-215,w=7+rand()**2*(y+92);
 svg+=line(`M${f(x)} ${f(840+y)}h${f(w)}`,rand()>.2?"#a89eaa":"#141e38",rand()*.26,.65+rand()*1.7);
}
svg+='<!--near-->';
for(let i=0;i<126;i++){
 let y=rand()**1.45*145,x=237+(rand()-.5)*(208-y*.66);
 svg+=line(`M${f(x)} ${f(841+y)}h${f(8+rand()*53)}`,rand()>.3?gold:"#c36d59",.58-y*.003,1+rand()*2.6);
}
svg+='<!--endnear-->';
function pine(x,y,h,col){
 let c=p("M-1 0L0 -85L4 0Z",col);
 for(let i=0;i<8;i++){
  let w=rand()*10+8+i*2.45, sy=-92+i*10;
  c+=p(`M0 ${sy} q-6 10 -${f(w)} 18l8 0 -3 3 20 -3 ${f(w-4)} 1 -6 -4 5 -1Z`,col);
 }
 return g(`translate(${x} ${y}) scale(${h/100})`,c);
}
function bank(x,y,w,count,col){
 let t=p(`M0 0L${w*.14} -11L${w*.5} -19L${w*.8} -13L${w} 0Z`,col);
 for(let i=0;i<count;i++){
  let a=rand(); t+=pine(f(a*w),-1-f(Math.sin(a*Math.PI)*11),f(12+rand()*Math.sin(a*Math.PI)*38),col);
 }
 return g(`translate(${x} ${y})`,t);
}
svg+=bank(363,843,297,24,"#16223c")+bank(760,845,540,47,"#131e37")+bank(-134,847,273,24,"#122039");
svg+=mist(974,764,.90,.58)+mist(1153,725,.56,.47)+mist(689,817,.61,.35);

// Two-colour block print of a torii, tied rope, folded papers and a narrow stone shore.
const gate=p('M-65 2L-53 -122H-40L-48 2ZM65 2L53 -122H40L48 2Z',"#341f34")
 +p('M-61 0L-51 -118H-45L-54 0ZM60 0L51 -118H44L53 0Z',"#883842")
 +p('M-77 -99H77V-89H-77ZM-10 -123H10V-91H-10Z',"#392738")
 +p('M-77 -97H77V-94H-77ZM-91 -133Q0 -113 91 -133L80 -119Q0 -103 -80 -119Z',"#a64840")
 +p('M-97 -142Q0 -120 97 -142L91 -131Q0 -110 -91 -131Z',"#1b1930")
 +p("M-68 -19H-46V2H-68ZM46 -19H68V2H46Z","#151a2d")
 +line('M-49 -88Q0 -55 49 -88M-96 -141Q0 -119 96 -141M-7 -112H7V-96H-7Z',gold,.9,1.35)
 +line('M-31 -77l2 4 -3 4 2 4 M-1 -72l2 4 -3 4 2 4 M31 -77l2 4 -3 4 2 4',bone,.94,2.4);
const arch=g("translate(186 858) scale(1.1)",gate)+g("translate(186 862) scale(1.1 -.52)",gate,.25);
svg+=`<!--gate-->${arch}<!--endgate-->`;
svg+='<!--near-->';
svg+=p("M-320 866L-320 791L-32 822L43 842L115 849L117 844H254V849L289 850L310 855L369 865Z",night);
svg+='<!--endnear-->';
svg+=pine(31,852,88,night)+pine(84,859,50,night)+pine(312,859,28,night);
for(const [x,y,r] of [[329,687,.53],[363,676,.61],[393,672,.37],[423,686,.48],[452,684,.39],[480,696,.31],[528,726,.4],[550,732,.3]]){
 svg+=g(`translate(${x} ${y}) scale(${r})`,p('M-16 -8Q-3 -7 0 0Q7 -7 18 -6Q6 -3 0 5Q-4 -2 -16 -8Z',"#141d32"));
}
svg+=p('M-320 885H2240V1260H-320Z','url(#veil)');
svg+=p('M-320 974Q-81 910 207 1007T778 1048T1205 1020T1872 965T2240 999V1260H-320Z','url(#sea)',.09);
svg+=line("M-320 966Q-81 902 207 999T778 1040T1205 1012T1872 957T2240 991 M-320 973Q-81 909 207 1006T778 1047T1205 1019T1872 964T2240 998",gold,.16,1);
function leaf(x,y,scale,rot){
 let art=p("M0 2 L-9 8 -14 8 -23 12 -21 7 -13 0 -23 -2 -36 -15 -27 -14 -30 -18 -12 -12 -18 -30 -23 -44 -12 -34 -12 -38 -3 -19 0 -44 7 -58 9 -42 13 -46 11 -24 12 -17 27 -34 32 -36 26 -23 27 -19 18 -11 31 -13 41 -19 36 -9 25 -3 29 -3 21 0 12 1 23 9 26 16 15 11 8 11Z",["#af4748","#8b3646","#c17452","#652f44"][Math.floor(rand()*4)]);
 art+=line("M-3 20L1 0 7 -48 M0 0L-18 -34 M0 0L24 -26 M0 0L-28 -12 M0 0L30 -9",gold,.67,1.1);
 return g(`translate(${x} ${y}) rotate(${rot}) scale(${scale})`,art);
}
let branch=p("M1986 -95L1808 -18L1764 -15L1660 4L1540 -2L1658 -4L1750 -30L1805 -37Z M1840 -21L1787 27L1699 60L1787 19L1833 -28Z M1952 -37L1911 108L1915 46Z","#5e3948");
for(const [x,y] of [[1840,10],[1930,84],[1758,3],[1627,1],[1889,8],[1936,129],[1948,193],[1511,-14],[1711,35]]){
 for(let i=0;i<7;i++)branch+=leaf(f(x+rand()*83-43),f(y+rand()*60-32),f(.26+rand()*.72),f(rand()*153+118));
}
svg+=g("translate(0 -18)",branch,.83);
for(const a of [[1477,21,.55,101],[1372,75,.35,67],[1231,139,.29,172],[1020,84,.34,-50],[975,226,.33,40],[701,166,.57,-32],[72,681,.37,-106],[415,853,.36,81],[818,727,.43,-50],[921,684,.6,40],[965,788,.51,72],[1121,828,.46,-40],[1248,691,.38,13],[1317,338,.44,28],[1896,439,.7,65],[109,915,.31,43],[709,910,.42,171]])svg+=g("",leaf(...a),.82);
svg+=p("M-320 -180H2240V1260H-320Z","url(#edge)");
svg+=g('translate(0 -180) scale(1 -1) translate(0 -180)',p("M-320 0H2240V180H-320Z","url(#veil)"));
svg+="</svg>";
async function saveScene(scene, name, crop){
 seed=140;
 const dir=process.argv[2]||'.';
 let renderer=sharp(Buffer.from(scene),{density:144}).resize(2560,1440);
 if(crop) renderer=renderer.extract(crop);
 const width=crop?.width || 2560, height=crop?.height || 1440;
 const raw=await renderer.removeAlpha().raw().toBuffer();
 for(let y=0;y<height;y++){
  const fiber=(rand()-.5)*1.7;
  for(let x=0;x<width;x++){
   const i=(y*width+x)*3;
   const xx=x+(crop?.left||0), yy=y+(crop?.top||0);
   const k=Math.min(1,xx/270,(2559-xx)/270,yy/158,(1439-yy)/158);
   const noise=(fiber+(rand()+rand()-1)*7)*k;
   for(let c=0;c<3;c++)raw[i+c]=Math.max(0, Math.min(255, Math.round(raw[i+c]+noise)));
  }
 }
 await sharp(raw,{raw:{width,height,channels:3}}).png().toFile(dir+'/'+name+'.png');
}
async function create(){
 // A separate near shore fits the naturally shorter first three-node branch.
 const distant=svg.replace(/<!--near-->.*?<!--endnear-->/gs,'').replace(/<!--gate-->.*?<!--endgate-->/s,'');
 await saveScene(distant,'T_MoonlitPass');
 await saveScene(svg,'T_ToriiShore',{left:0,top:520,width:1024,height:704});
}
create().catch(e=>{console.error(e);process.exit(1);});
