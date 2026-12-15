// Baka / Frost dawn. Native print plate. Run with Node and sharp from this folder.
const fs = require('node:fs'), sharp = require('sharp')
process.chdir(__dirname)
let n=50231
const r=(a=0,b=1)=>a+(b-a)*((n=Math.imul(n,1664525)+1013904223>>>0)/4294967296), f=x=>+x.toFixed(2)
let svg='<svg xmlns="http://www.w3.org/2000/svg" xmlns:xlink="http://www.w3.org/1999/xlink" width="1920" height="1080" viewBox="0 0 1920 1080">\n<title>First light on the frozen lake</title>\n'
const a=x=>{svg+=x+'\n'}, color=c=>c[0]==='@'?'url(#'+c.slice(1)+')':'#'+c
function grad(name, stops, x=false){a('<linearGradient id="'+name+'" x2="'+(x?1:0)+'" y2="'+(x?0:1)+'">'+stops.map(([p,c,o=1])=>'<stop offset="'+p+'" stop-color="#'+c+'" stop-opacity="'+o+'"/>').join('')+'</linearGradient>')}
function p(d,c,op=1){a('<path d="'+d+'" fill="'+color(c)+'" opacity="'+f(op)+'"/>')}
function l(d,c,w=1,op=1){a('<path d="'+d+'" stroke="'+color(c)+'" fill="none" stroke-linecap="round" stroke-linejoin="round" stroke-width="'+f(w)+'" opacity="'+f(op)+'"/>')}
function dot(x,y,rx,ry,c,o=1){a('<ellipse cx="'+f(x)+'" cy="'+f(y)+'" rx="'+f(rx)+'" ry="'+f(ry)+'" fill="'+color(c)+'" opacity="'+f(o)+'"/>')}
const open=(x,y,s=1,angle=0,alpha=1)=>a('<g transform="translate('+f(x)+' '+f(y)+') rotate('+f(angle)+') scale('+f(s)+')" opacity="'+f(alpha)+'">')
const close=()=>a('</g>')
function jab(x,y,w,h,c,o=1) {p('M'+f(x)+' '+f(y)+'l'+f(w*.27)+' '+f(-h*.55)+' '+f(w*.68)+' '+f(.17*h)+' '+f(.05*w)+' '+f(h*.27)+' '+f(-w*.21)+' '+f(.37*h)+' '+f(-w*.41)+' '+f(.13*h)+'Z',c,o)}
a('<defs>')
grad('sky',[[0,'98bece'],[.15,'d5deda'],[.30,'ffdfc7'],[.50,'ffeed2'],[.69,'fff2dc'],[1,'faf1dc']])
grad('disc',[[0,'d1382e'],[.58,'e75a44'],[1,'ffaf6c']])
grad('stone',[[0,'839abd'],[.44,'b7c6d4'],[.83,'efdfd3'],[1,'ffe4c8']])
grad('hill',[[0,'4d7891'],[.72,'94b4bd'],[1,'d4d8ca']])
grad('lake',[[0,'f8dfbc'],[.11,'c8d7cf'],[.39,'8cb9c4'],[.76,'538da7'],[1,'376681']])
grad('veil',[[0,'fcf3df',.96],[.18,'fff8e9',.99],[.27,'fff9ec',.97],[.32,'fff9ea',.83],[.389,'fff5e2',.048],[.53,'ffebc5',0],[1,'fff7de',0]],true)
grad('tide',[[0,'d8e3db',0],[.3,'bbd4cc',.1],[.67,'5889a2',.31],[1,'234364',.57]])
grad('pine',[[0,'3e6579'],[1,'17384f']])
grad('rust',[[0,'d54f32'],[.7,'ac3528'],[1,'892f32']])
grad('snow',[[0,'fffce7'],[1,'cce0e1']])
a('<radialGradient id="flare"><stop stop-color="#ffe7aa" stop-opacity=".73"/><stop offset="1" stop-color="#fff3cf" stop-opacity="0"/></radialGradient>')
a('<pattern width="193" height="173" id="grain" patternUnits="userSpaceOnUse">')
for(let i=0;i<685;i++)jab(r(0,193),r(0,173),r(1,7),r(.41,1.4),i%2?'3d3945':'ffffff',r(.025,.11))
a('</pattern></defs>')
p('M0 0h1920v1080H0z','@sky')
dot(908,306,496,359,'@flare')
dot(895,283,82,82,'@disc')
function clouds(x,y,s,c,o){
open(x,y,s,0,o)
p('M-196 4 Q-149-2 -91-4 Q-68-18 -32-12 Q0-28 42-16 Q68-17 72-11 L170-3 Q199 0 211 3 L94 6 L-20 11 L-116 6 Z',c)
jab(-120,17,252,4,c,.85); jab(93,11,161,2,c,.69);jab(-224,12,99,1.7,c)
close()
}
clouds(735,308,1.17,'fff8dc',.84);clouds(1054,340,1.02,'fff9e6',.76)
clouds(474,104,1.93,'fdf3d8',.46);clouds(1831,287,1.59,'ffeedc',.66)
clouds(1516,194,1.74,'fff0d8',.36);clouds(1909,351,1.16,'fffcf1',.61)
for(let i=0;i<40;i++)jab(r(80,1800),r(44,410),r(26,260),r(.8,3.6),'fff5da',r(.26,.73))
for(let [x,y,s,t] of [[1038,187,.85,-12],[1079,213,.68,14],[989,150,.52,-9],[1102,161,.44,-10],[762,380,.42,11]]) {
 open(x,y,s,t)
 p('M-26 -10 Q-9 -10 0 0 Q8 -13 30 -10 C13 -8 9 -6 1 5 L-2 5 Q-10 -5 -26 -10','315467',.9)
 close()
}
// Carved ridges and flanks with narrow channels of exposed stone.
function contour(points,d=3.7){
 let z='M'+points[0].join(' ')
 function line(x,y,X,Y,k) {
  if(X-x<7||k<.36){z+='L'+f(X)+' '+f(Y);return}
  let mid=r(.34,.67),nx=x+(X-x)*mid,ny=y+(Y-y)*mid+r(-k,k)
  line(x,y,nx,ny,k*.68);line(nx,ny,X,Y,k*.68)
 }
 for(let i=1;i<points.length;i++)line(...points[i-1],...points[i],d)
 return z
}
const far=contour([[0,411],[292,378],[533,451],[683,358],[784,430],[851,418],[925,451],[1024,404],[1089,396],[1184,331],[1272,392],[1496,441],[1582,452],[1626,442],[1728,364],[1768,351],[1820,317],[1901,396],[1920,363]],5)
p(far+'V692H0Z','c9c9d0',.8)
p('M501 438L684 355 709 384 698 380 679 391 676 379 645 404 658 386Z M1616 452 1728 363 1766 352 1820 314 1888 383 1817 341 1827 358 1760 372 1772 358 1724 389 1725 377Z','fff1d4')
const ridge=contour([[0,585],[292,494],[519,437],[609,459],[682,480],[721,478],[786,520],[830,493],[874,484],[935,457],[990,434],[1010,411],[1069,388],[1110,350],[1141,363],[1163,371],[1210,429],[1259,462],[1402,519],[1502,490],[1551,446],[1594,419],[1641,385],[1687,425],[1716,437],[1804,503],[1920,469]],5.3)
a('<g id="peaks" transform="translate(-74 10)">')
p(ridge+'V702H0Z','@stone')
p('M720 550L892 514 954 490 991 446 1068 401 1110 351 1111 374 1102 392 1125 426 1091 414 1070 437 1072 422 1056 438 1028 455 1052 423 1003 457 988 475 943 491 956 480 870 526 905 501Z','fff1d7')
p('M1110 351L1165 375 1205 433 1156 398 1178 432 1133 390 1121 378 1131 419 1107 390Z M1494 491L1547 447 1641 385 1686 427 1634 405 1622 423 1624 409 1597 426 1563 460 1572 442Z','ffedd8')
p('M1108 350L1088 389 1069 405 1040 422 995 446 944 488 820 521 865 496 895 491 937 455 987 432 1008 411 1057 389Z','fbdec2')
p('M1112 362L1072 413 1094 400 1088 415 1054 429 1041 451 1000 490 958 511 1020 462 983 472 1077 394Z M1123 374L1154 434 1242 466 1169 421Z M1643 394L1585 463 1627 446 1594 477 1668 455Z','6b87a7',.57)
for(let i=0;i<90;i++){
 let x=r(906,1189),y=381+Math.abs(1107-x)*.59+r(-1,79),h=r(7,49)
 jab(x,y,r(4,34),r(1,4),'fff7df',.36)
 if (x<1110)l('M'+f(x)+' '+f(y)+'l-'+f(h)+' '+f(.7*h),'ffead0',r(.6,2.5),r(.26,.6))
}
close()
clouds(829,541,1.67,'fff6df',.65);clouds(1502,487,1.47,'fff4d7',.52)
const near=contour([[0,460],[362,438],[552,493],[617,523],[731,558],[802,588],[933,604],[1011,588],[1160,549],[1272,589],[1397,621],[1520,566],[1645,538],[1833,427],[1920,450]],7)
p(near+'V693H0Z','@hill',.9)
for(let i=0;i<19;i++) jab(r(517,1790),r(560,647),r(99,354),r(1,10),'ffeed1',r(.24,.65))
clouds(943,615,1.72,'fff1d1',.70)
clouds(1618,593,1.48,'ffebc7',.69)
function pine(x,y,h,c,angle=0,snow=true){
 open(x,y,h/100,angle)
 p('M-2 1L0-101 3 1Z',c)
 for(let i=0;i<6;i++){
  let mid=-93+i*14, w=7+i*3.95, side=r(.73,1.27)
  open(0,mid,w/22,r(-6,6))
  p('M0 -17 Q-4 -9 -18 -2l3 1L-26 5 L-15 4 -17 7 -8 5 -8 8 0 4 12 9 9 5 21 8 17 5 26 6 Q9 0 0 -17',c)
  if(snow)p('M-24 2L-18-1 -19-2 -9-5 -2-12 -5-6 2-10 6-5 17 2 12 1 8 2 0-3 -12 1 -10-2Z','eff4e6',r(.63,.92))
  close()
 }
 close()
}
function strand(x,y,x1,h,c,trees) {
 const pts=[]
 for(let q=0;q<=1;q+=.025){
  let v=Math.sin(q*Math.PI),xp=x+(x1-x)*q,yp=y-v*(.84+.15*Math.sin(10*q)+r(-.04,.06))*h
  pts.push([xp,yp])
  if(trees&&q>.04&&q<.97)pine(xp,yp+3,r(6,23)*v,c,0,false)
 }
 pts.push([x1,y])
 p(contour(pts,2.4)+'Z',c)
}
strand(463,674,997,51,'82a4af',true)
strand(884,667,1456,35,'87a8b3',true)
strand(1306,688,2215,98,'557e96',true)
strand(354,698,845,52,'4c7890',true)
strand(722,699,1510,23,'b1c2bd',false)
p('M0 688H1920V1080H0Z','@lake')
a('<use xlink:href="#peaks" transform="translate(0 1252) scale(1 -.81)" opacity=".18"/>')
dot(887,719,338,199,'@flare')
p('M0 688H1920V1080H0Z','@tide')
for(let i=0;i<460;i++){
 let y=r(688,1080), d=(y-688)/392, x=r(610,1920)
 jab(x,y,r(4,77)*(1+d),r(.36,1.68)*(1+d),i%3?'fffadd':'1e5d79',r(.13,.51))
}
for(let i=0;i<203;i++){
 let y=r(691,1070),q=(y-691)/379, width=49+q*120
 jab(881+r(-width,width),y,r(4,76),r(.7,2.8),i%4?'ffefbd':'fff5e2',r(.39,.98)*(1-q*.49))
}
// A small shrine gate, its stockings just submerged. Its reflection is printed
// again on thin strips so the negative breaks follow the water, not a blur.
a('<defs><g id="shrine">')
p('M-64-123H-48L-54 0H-73Z M64-123H48L54 0H73Z','@rust')
p('M-53-117L-58 0H-54L-48-117Z M63-114L69 0H73L64-113Z','792c32')
p('M-102-139Q-1-122 102-139L95-124Q20-110-95-124Z','1a3444')
p('M-95-126Q0-113 95-126L92-115Q0-103 -92-115Z','c03f28')
p('M-97-139Q-2-126 98-139L88-143Q55-139 17-138L-50-140 -84-143Z','fff6de')
p('M-79-97L79-97 79-86H-79Z','b23425')
p('M-78-97H78V-94H-78Z M-66-113H-48V-110H-66Z M66-113H48V-110H66Z','ed8152')
p('M-7-117H7V-95H-7Z M-72 0L-70-21H-53V0Z M72 0L70-21H53V0Z','243747')
p('M-8-110h16v15H-8z','793335')
p('M-5-109H5V-97H-5Z','dfa66a')
l('M-56-81Q-4-52 55-81','844631',2.4)
for(let x=-36;x<=36;x+=18){let y=-66.6-x*x*.0045;p('M'+x+' '+y+'l-3 5 4 1 -3 6 6-6 -4-2 3-4z','fffbe5')}
close();a('</defs>')
a('<g id="shore" transform="translate(-48 0)">')
strand(928,752,1189,48,'325a70',false)
for(let i=0;i<20;i++)pine(r(996,1186),726,r(28,86),'345873',r(-5,5))
pine(1047,706,120,'29485d',-5);pine(1080,717,133,'274963',4)
p('M916 752L955 738 992 736 1033 716 1071 721 1083 710 1120 710 1122 719 1185 725 1200 752Z','45657a')
p('M928 750L966 734 990 733 1017 720 1040 713 1063 719 1080 705 1111 706 1130 718 1094 713 1073 722 1089 725 1033 723 1017 732 994 737 979 744 953 744Z','fff7df')
p('M922 750L1010 743 1052 735 1110 740 1167 734 1222 756Z','24435c')
a('<use xlink:href="#shrine" transform="translate(870 752) scale(.975)"/>')
close()
a('<defs><clipPath id="lakeCut">')
let y=753;while(y<923){
 let h=r(1.1,7.2)
 p('M664 '+f(y)+'h545v'+f(h)+'H664Z','fff')
 y+=h+r(.8,2.4)
}
a('</clipPath></defs>')
a('<g clip-path="url(#lakeCut)">')
a('<use xlink:href="#shore" transform="translate(-2 1498) scale(1 -.99)" opacity=".52"/>')
close()
for(let i=0;i<120;i++){
 let yy=r(754,935),xx=r(746,1090)
 jab(xx,yy,r(12,102),r(.65,2.7),i%4?'ffeec8':'60949e',r(.27,.86))
}
jab(695,753,426,4.7,'fff1cd');jab(847,750,151,3.1,'fffbe1')
for(let i=0;i<11;i++)jab(r(766,968),r(898,913),r(7,48),r(.8,2.1),'ab5c46',r(.3,.6))
// Framing headland, drifted snow and heavy evergreen boughs.
strand(1484,724,2094,126,'375d72',true)
for(let i=0;i<20;i++){let x=r(1589,1946);pine(x,704-(x-1589)*.24,r(36,132)*(x-1500)/390,'335573',r(-4,5))}
for(let [x,y,h] of [[1743,658,158],[1777,631,204],[1842,590,235],[1914,581,272],[1875,622,236]])pine(x,y,h,'28495c',r(-5,5))
p('M1540 733L1680 697 1736 658 1780 654 1843 594 1935 547V1080H1581L1752 938 1694 819 1806 795 1783 757Z','@pine')
p('M1554 727L1664 695 1719 651 1758 648 1805 610 1851 583 1935 533 1930 584 1888 588 1841 605 1819 625 1768 640 1774 660 1717 668 1730 676 1658 700 1701 699 1648 714Z','a6c4cb')
p('M1560 723L1650 699 1687 678 1718 649 1753 646 1789 613 1829 593 1914 540 1932 537 1901 561 1849 579 1825 603 1782 624 1759 651 1723 656 1688 683 1654 704Z','fffae7')
p('M1546 726L1759 684 1812 641 1930 588V717L1899 710 1867 729 1819 721 1769 743 1793 703 1735 719Z','254962')
p('M1509 734L1728 720 1757 712 1811 720 1839 716 1857 735 1930 707V788L1848 772 1738 774 1770 744Z','@snow')
p('M1064 1080L1470 1034 1629 995 1739 947 1778 912 1829 783 1875 762 1920 726V1080Z','1f415c')
p('M1270 1080L1587 1017 1627 986 1716 963 1783 916 1820 804 1855 765 1920 733V775L1874 795 1814 909 1779 922 1800 931 1691 972 1640 1009 1512 1046Z','92b4c0')
p('M1193 1080L1542 1010 1639 972 1721 956 1768 908 1797 828 1848 759 1919 720 1920 742 1865 767 1816 827 1795 906 1740 960 1636 991 1601 1017Z','@snow')
// Keep the title column as exposed paper rather than a UI panel.
p('M0 0h1920v1080H0z','@veil')
// Red plum on a twisting twig; keep the face and the ribbon clear even at the high point.
function flower(x,y,scale,rotate,shade=0){
 open(x,y,scale,rotate)
 const c=['e76454','ce4233','f4ab88','ffebcf','b73a31'][shade]
 for(let j=0;j<5;j++) {
  open(0,0,r(.89,1.09),72*j+r(-4,3))
  p('M0 1 C-4 -4 -14 -12 -8 -18 Q-5 -22 -1 -20 L0 -18 Q5 -23 9 -17 C13 -8 3 -4 0 1Z',c)
  p('M-1 -2L-8 -13 -3 -8 -1 -14 1 -7 6 -10 1 -2Z','982332',.24)
  l('M0 0L0-10','ffe5a5',1.18)
  dot(-.2,-10.8,1.52,1.52,'fff0b8')
  close()
 }
 dot(0,0,4.1,4.1,'ffcf79')
 close()
}
function spray(){
 p('M1947 19Q1864 45 1827 68L1756 64 1673 103 1585 86 1497 104 1448 97 1428 102 1350 81 1298 84 1350 87 1434 113 1498 119 1589 102 1668 128 1749 109 1785 126 1858 99 1955 86Z','21354b')
 p('M1927 46L1862 71 1838 89 1789 88 1762 80 1695 108 1742 100 1784 115 1836 97 1841 101 1894 76Z','724947')
 p('M1941 11Q1922 7 1884 30L1833 59 1759 56 1734 64 1725 74 1673 97 1591 83 1561 84 1583 92 1676 107 1745 79 1830 77 1885 41 1941 26Z','fff8e9')
 const twigs=[
 ['M1863 92L1805 160 1755 184 1704 238 1652 253',10],
 ['M1802 156L1761 160 1724 156 1653 189 1591 184',6],
 ['M1690 119L1633 60 1570 24 1476 8 1436-22',8],
 ['M1594 94L1520 59 1432 60 1354 34',4],
 ['M1470 110L1426 116 1388 116 1343 131',4],
 ['M1760 91L1743 39 1693 5 1669-25',9],
 ['M1927 76L1901 136 1872 177 1851 227 1823 267',10],
 ['M1877 166L1819 216 1792 262 1751 282',5],
 ['M1885 150L1841 170 1811 172',4],
 ['M1765 173L1721 180 1692 195 1634 200',3],
 ['M1420 103L1371 72 1280 54 1238 21',3]]
 for(let [d,w] of twigs)l(d,'273548',w)
 for(let [x,y,s] of [[1694,112,1.1],[1813,142,1.33],[1651,190,.76],[1493,106,.89],[1419,59,.48],[1367,115,.51],[1614,44,.76],[1730,56,.8],[1853,222,.76],[1788,258,.68],[1334,80,.51],[1743,180,.7],[1582,88,.68],[1888,136,1.1],[1901,61,1.05],[1697,232,.68],[1288,56,.46],[1541,23,.52]]){
  for(let i=0;i<6;i++){
   let u=x+r(-47,40)*s,v=y+r(-37,32)*s
   l('M'+x+' '+y+'L'+f(u)+' '+f(v),'323249',2*s)
   if(i%2){dot(u,v,4.9*s,6.7*s,'bf4639');dot(u-1,v-2,2.4*s,2.8*s,'faa47a')}
   else flower(u,v,r(.52,.92)*s,r(0,70),Math.floor(r(0,4)))
  }
  flower(x,y,s,r(0,60),s>1.2?1:0)
 }
}
open(-54,-19,1.045,-.85);spray();close()
function leaf(x,y,h,angle,c){
 open(x,y,h/60,angle)
 p('M0 0Q7 -31 0 -64 Q-8 -45 -4 -21Z',c);close()
}
for(let i=0;i<97;i++){
 let x=r(1604,1975),y=1069-(x-1604)*.43+r(-32,47)
 leaf(x,y,r(38,142),r(-57,46),['23465d','335973','7598a3','ad9573','193752'][i%5])
}
for(let i=0;i<17;i++){
 let x=r(1570,1920),y=r(212,590)
 open(x,y,r(.23,.59),r(0,230),r(.54,.89))
 p('M0 1 C-4 -4 -14 -12 -8 -18 Q-5 -22 -1 -20 L0 -18 Q5 -23 9 -17 C13 -8 3 -4 0 1Z','d95044')
 close()
}
// Off-page snow and grass anchor the far left corner without enclosing the title.
p('M0 939L50 973 142 1006 196 1049 259 1053 336 1080H0Z','c4d4d1')
p('M0 942L55 974 136 1003 178 1039 240 1055 134 1036 78 1003 39 990Z','fffeef')
p('M0 957L52 992 77 996 126 1038 205 1070 295 1080H0Z','69869a')
for(let i=0;i<46;i++) {let x=r(-30,189);leaf(x,1017+x*.42,r(39,111),r(-40,58),['244962','3e677f','7f989a','bea07f'][i%4])}
p('M0 991Q34 1017 66 1017L128 1052 184 1060 227 1080H0Z','24435a')
p('M0 0h1920v1080H0z','@grain',.82)
a('</svg>')
fs.writeFileSync('T_DawnLake.svg',svg)
sharp(Buffer.from(svg),{density:144}).resize(1920,1080).png().toFile('T_DawnLake.png').catch(err=>{console.error(err);process.exitCode=1})
