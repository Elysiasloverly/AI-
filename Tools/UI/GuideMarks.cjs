// Vector emblems for the four general reference pages, in reading order.
// Run with Node and sharp, passing the output directory as argument.
const sharp = require("sharp");
const ink="#282939",red="#ae3643",teal="#23677a",brass="#bb7d38",gold="#edbd66",blue="#88b6bf",cream="#ffefd2",rose="#d77966";
const path=(d,c="none",s=ink,w=3.1)=>`<path d="${d}" stroke="${s}" fill="${c}" stroke-width="${w}"/>`;
const disk=(x,y,r,c,s="none",w=2.8)=>`<circle cx="${x}" cy="${y}" r="${r}" stroke="${s}" fill="${c}" stroke-width="${w}"/>`;
const at=(x,y,body,scale=1,angle=0)=>`<g transform="translate(${x} ${y}) rotate(${angle}) scale(${scale})">${body}</g>`;
const radial=(n,body)=>Array.from({length:n},(_,i)=>at(0,0,body,1,360*i/n)).join("");
const star=path("M0 -15Q1 -2 13 0Q1 2 0 15Q-1 2 -13 0Q-1 -2 0 -15Z",gold,brass,1.5);
const coin=disk(0,0,20,gold,ink)+disk(0,0,15,"none",brass,2)+path("M-5 -5H5V5H-5Z",cream,ink,2);
const cross=path("M-6 -16H6V-6H16V6H6V16H-6V6H-16V-6H-6Z",teal,ink,2.5);
const pawn=disk(0,-13,11,cream,ink)+path("M-19 18Q-19 -1 0 -1Q19 -1 19 18Z",teal);
const scenes=[
 // Wave banner, hourglass, moon, and the final arena.
 path("M-22 35V-33",ink,ink,5)+disk(-22,-35,5,gold,ink,2)+path("M-20 -29C-1 -38 8 -14 32 -26L23 -9L30 7C10 17 -4 -3 -20 5Z",red)
 +at(4,-11,star,.81)+path("M-36 33H-7M-13 25H23M-2 18H32","none",brass,3),
 path("M-22 -28Q-21 -10 -5 0Q-21 10 -22 28H22Q21 10 5 0Q21 -10 22 -28Z",cream)+path("M-16 -16H16L0 -2ZM-17 23L0 10L17 23Z",gold,brass,1.6)
 +path("M0 1V9","none",red,2.4)+path("M-26 -31H26M-26 31H26","none",teal,7),
 path("M16 -33A35 35 0 1 0 34 14Q-8 21 1 -24Z",ink)+path("M16 -33A35 35 0 1 0 34 14A30 30 0 0 1 16 -33Z",gold)+at(23,-13,star,.9)+at(5,4,star,.55),
 disk(0,-5,28,rose)+path("M-20 25L-17 -22H-10L-14 25ZM20 25L17 -22H10L14 25Z",red,ink,2)+path("M-34 -28Q0 -19 34 -28L29 -20Q0 -14 -29 -20Z",ink)+path("M-27 -9H27M0 -18V-9","none",ink,5)+path("M-32 25H33M-20 33H19","none",teal,3),
 // Shop, coins, ice brick, permanent protection.
 path("M-27 -8H27V26H-27Z",gold)+path("M-34 -7L-22 -26H22L34 -7Z",teal)+path("M-26 -6V7L-13 9V-6ZM-12 -6V8L-1 7V-6ZM1 -6V8L12 7V-6ZM13 -6V9L26 7V-6Z",red,ink,2)+path("M-35 26H35M-19 15H-3V26H-19Z",ink),
 at(-13,9,coin,1.06,-14)+at(12,-7,coin,1.12,9)+at(-20,-23,star,.6),
 path("M-33 -16L6 -31L34 -14L34 14L-6 31L-33 15Z",blue)+path("M-33 -16L6 -31L34 -14L-6 3Z","#cbeaf0")+path("M-6 3V31L34 14V-14Z",teal,ink,2)+path("M-27 -5V10L-18 16M-16 -12L7 -21","none","#fffcdb",3)+at(28,-21,star,.8),
 path("M0 -34L28 -21L24 11Q18 25 0 34Q-18 25 -24 11L-28 -21Z",teal)+path("M0 -27L20 -17L16 9L0 25L-16 9L-20 -17Z","none",gold,2)+at(0,-2,star),
 // Pursuit, spread, warning and healing.
 at(-9,1,path("M-16 25L1 -26L23 25L1 13Z",red),1,40)+path("M-27 -12L-13 -25M-35 5L-17 -13M3 27L21 9","none",teal,4),
 [-42,0,42].map(deg=>at(0,25,path("M0 -6V-31","none",ink,3)+path("M0 -57Q-17 -32 0 -33Q17 -32 0 -57Z",red),1,deg)).join("")+disk(0,26,7,teal,ink,2),
 path("M-35 16a35 13 0 1 0 70 0a35 13 0 1 0 -70 0M-24 16a24 7 0 1 0 48 0a24 7 0 1 0 -48 0","none",red,3)+path("M-12 -33H12L5 -2H-5Z",gold)+disk(0,9,5,ink),
 radial(4,path("M0 -13Q-19 -16 -9 -31Q7 -39 12 -21L9 -13Z",blue,teal,2))+disk(0,0,17,cream)+at(0,0,cross,.82),
 // Group, revival, adjustments and HUD.
 at(-21,-7,pawn,.73)+at(21,-7,pawn,.73)+at(0,9,pawn,1.06),
 path("M0 30L-28 3C-46 -18 -12 -39 0 -16C12 -39 46 -18 28 3Z",red)+path("M-35 4H-12L-3 -9L6 14L12 4H35","none",cream,4)+at(28,-28,star,.62),
 path("M-30 -21H30M-30 0H30M-30 21H30","none",ink,4)+disk(-9,-21,8,red,ink)+disk(15,0,8,teal,ink)+disk(-17,21,8,gold,ink),
 path("M-34 -27H34V18H-34ZM0 19V29M-17 30H17",ink,ink,4)+path("M-27 -20H27V11H-27Z",blue,teal,2)+path("M-26 2H-16L-10 -9L0 6L7 -16L14 1H25","none",cream,3.6)
];
let buffer='<svg xmlns="http://www.w3.org/2000/svg" width="768" height="768" viewBox="0 0 512 512" stroke-linejoin="round" stroke-linecap="round">';
scenes.forEach((body,i)=>{
 const rim=disk(0,0,60,"#f2e2c9",brass,1.25)+disk(0,0,55,"none","#d5ac7e",1.2)+radial(4,path("M-5 -55L0 -59L5 -55L0 -51Z",brass,"none",0));
 buffer+=at(64+128*(i%4),64+128*Math.floor(i/4),rim+at(0,0,body,1.12));
});
sharp(Buffer.from(buffer+'</svg>'),{density:216}).resize(768).png().toFile((process.argv[2]||'.')+'/T_GuideMarks.png');
