// Original procedural landscape, deterministic seed. No external artwork.
const fs=require('fs');
let seed=85311;
function rand(){seed=(Math.imul(seed,1664525)+1013904223)>>>0;return seed/4294967296}
const W=1600,H=900;
let art=[];
const add=s=>art.push(s);
const P=(x,y)=>x.toFixed(1)+','+y.toFixed(1);
function path(d,fill,extra=''){add('<path d="'+d+'" fill="'+fill+'" '+extra+'/>')}
function ellipse(x,y,rx,ry,fill,opacity=1){add('<ellipse cx="'+x+'" cy="'+y+'" rx="'+rx+'" ry="'+ry+'" fill="'+fill+'" opacity="'+opacity+'"/>')}
function line(x,y,x2,y2,c,w,o=1){add('<path d="M'+P(x,y)+' L'+P(x2,y2)+'" fill="none" stroke="'+c+'" stroke-width="'+w+'" opacity="'+o+'" stroke-linecap="round"/>')}
add('<svg xmlns="http://www.w3.org/2000/svg" width="1600" height="900" viewBox="0 0 1600 900"><defs>'+
'<linearGradient id="sky" x2="0" y2="1"><stop stop-color="#234e78"/><stop offset=".38" stop-color="#6eacc5"/><stop offset=".78" stop-color="#f6dbb5"/><stop offset="1" stop-color="#f8c8a4"/></linearGradient>'+
'<radialGradient id="sun"><stop stop-color="#fff5c8" stop-opacity=".8"/><stop offset=".3" stop-color="#ffe4ac" stop-opacity=".32"/><stop offset="1" stop-color="#ffd4a2" stop-opacity="0"/></radialGradient>'+
'<linearGradient id="lake" x2="0" y2="1"><stop stop-color="#b5d6d3"/><stop offset=".45" stop-color="#6d9fac"/><stop offset="1" stop-color="#346d7e"/></linearGradient>'+
'<linearGradient id="field" x2="0" y2="1"><stop stop-color="#638c69"/><stop offset=".48" stop-color="#2b6255"/><stop offset="1" stop-color="#143a42"/></linearGradient>'+
'<linearGradient id="cloud" x2="0" y2="1"><stop stop-color="#fff4dd"/><stop offset=".58" stop-color="#e4dce0"/><stop offset="1" stop-color="#95b5ce"/></linearGradient>'+
'<linearGradient id="spire" x2="1" y2=".3"><stop stop-color="#e8e6d6"/><stop offset=".45" stop-color="#8fadb4"/><stop offset="1" stop-color="#365e70"/></linearGradient>'+
'<filter id="blur"><feGaussianBlur stdDeviation="13"/></filter>'+
'<filter id="mist"><feGaussianBlur stdDeviation="7"/></filter>'+
'</defs><rect width="1600" height="900" fill="url(#sky)"/>');
ellipse(1180,268,440,340,'url(#sun)');
ellipse(1180,268,44,44,'#fff2ce',.9);
// Brushlike clouds, layered lobes with lit edges and faint wisps.
for(let k=0;k<19;k++){
 let x=rand()*1800-100,y=55+rand()*245,scale=.35+rand()*1.25;
 let d='M'+P(x-160*scale,y+28*scale);
 for(let j=0;j<12;j++){let xx=x-150*scale+j*30*scale, yy=y-(10+rand()*42)*scale;d+=' Q'+P(xx-12*scale,yy-25*scale)+' '+P(xx+15*scale,yy)}
 d+=' Q'+P(x+220*scale,y+27*scale)+' '+P(x+150*scale,y+30*scale)+' Q'+P(x,y+47*scale)+' '+P(x-160*scale,y+28*scale)+' Z';
 path(d,'url(#cloud)','opacity="'+(.25+rand()*.43)+'"');
 for(let j=0;j<10;j++){let xx=x+(rand()-.5)*310*scale,yy=y+20*scale+rand()*16;line(xx,yy,xx+40+rand()*110,yy-3,'#ffe9d5',1+rand()*3,.1+rand()*.25)}
}
// Distant mountain ranges: irregular ridges and directional painted facets.
function mountains(base,amp,color,light,shadow,count,offset){
 const points=[];
 for(let i=0;i<=count;i++){let x=i*W/count;let y=base-amp*(.3+.24*Math.sin(i*.72+offset)+.22*Math.sin(i*1.72+offset)+rand()*.25);points.push([x,y])}
 let d='M0,900 L'+points.map(p=>P(...p)).join(' L')+' L1600,900 Z';path(d,color);
 for(let i=1;i<points.length-1;i++){let [x,y]=points[i], [nx,ny]=points[i+1];let end=base+25+rand()*80;
  path('M'+P(x,y)+' L'+P(nx,ny)+' L'+P(x+(nx-x)*.12,end)+' L'+P(x-18,base+8)+' Z',i%3?shadow:light,'opacity="'+(.17+rand()*.3)+'"');
  if(y<base-amp*.51){path('M'+P(x,y)+' L'+P(nx,ny)+' L'+P(x+8,y+30+rand()*20)+' L'+P(x-14,y+43)+' Z',light,'opacity=".66"')}
  for(let j=0;j<7;j++){let yy=y+20+rand()*(end-y),xx=x+(rand()-.3)*30;line(xx,yy,xx-12-rand()*22,yy+11+rand()*26,light,.8+rand(),.13)}
 }
}
mountains(500,250,'#98afbe','#d5dfe0','#758fa5',47,0);
mountains(545,195,'#648d9f','#a8c6c7','#496b83',50,2);
mountains(587,155,'#487884','#8eb0ad','#2f596c',60,4);
ellipse(800,512,850,35,'#c7ddd4',.16);
// Flooded valley and reflection.
path('M0 560 Q440 532 790 562 T1600 556 L1600 900 L0 900Z','url(#lake)');
for(let i=0;i<1300;i++){let y=565+rand()*300,x=rand()*1600;let len=5+rand()*70*(y-500)/365;line(x,y,x+len,y+(rand()-.5)*1.5,i%4===0?'#ffe5bc':i%3===0?'#d1e4d5':'#497f90',.4+rand()*1.8,.07+rand()*.3)}
// Ancient, weathered futuristic structures on a distant peninsula.
path('M888 564 Q1000 535 1114 551 Q1210 563 1330 570 L1330 581 L888 582Z','#365e65');
for(let j=0;j<14;j++){let x=921+j*25+rand()*10,y=558-rand()*25,h=18+rand()*72;path('M'+P(x,y)+' L'+P(x,y-h)+' L'+P(x+9,y-h-5)+' L'+P(x+17,y-h)+' L'+P(x+17,y)+'Z','url(#spire)');line(x+4,y-h+10,x+4,y-5,'#d7e4d6',1,.6)}
path('M1090 558 L1098 376 L1110 345 L1121 375 L1130 558Z','url(#spire)');
path('M1104 558 L1108 383 L1113 361 L1115 558Z','#406775');
line(1111,343,1111,310,'#b4d7cc',2,.8);
path('M1010 525 Q1108 472 1210 526 L1200 532 Q1110 489 1020 532Z','#b7c9bd','opacity=".8"');
ellipse(1100,582,208,10,'#c4d2cc',.18);
// Curved near shore, terraced meadows, long blades and wildflowers.
path('M0 638 Q150 577 312 623 Q475 679 650 656 Q820 641 1005 708 Q1200 771 1600 688 L1600 900 L0 900Z','url(#field)');
path('M0 688 Q250 634 410 699 Q650 744 819 729 Q1040 712 1300 818 L1600 900 L0 900Z','#285346','opacity=".65"');
path('M0 724 Q160 671 330 752 Q515 803 690 778 Q1000 742 1200 880 L1600 900 L0 900Z','#254b44','opacity=".85"');
for(let i=0;i<4200;i++){let x=rand()*W,y=638+rand()*262;let edge=640+35*Math.sin(x/110)-18*Math.cos(x/53);if(y<edge+10)continue;let depth=(y-610)/290,hh=(3+rand()*23)*depth;let c=['#72946a','#a4b67a','#385f50','#1d4540','#58876a','#b9bd83'][i%6];let bend=(rand()-.3)*hh;path('M'+P(x,y)+' Q'+P(x+bend*.3,y-hh*.7)+' '+P(x+bend,y-hh)+' L'+P(x+2+depth,y)+'Z',c,'opacity="'+(.25+rand()*.6)+'"');if(i%77===0&&y>735){line(x,y,x+bend,y-hh-5,'#8fae80',1.2,.9);for(let z=0;z<4;z++){let ang=z*Math.PI/2;ellipse(x+bend+Math.cos(ang)*2.5,y-hh-5+Math.sin(ang)*2.5,2.4,1.8,i%2?'#f4dda9':'#cbdcf1',.9)}}}
// Framing pine trees, fine individual needles.
function tree(x,y,h){line(x,y,x+h*.025,y-h,'#233d42',Math.max(1,h*.027));for(let j=0;j<24;j++){let t=j/24,yy=y-h+t*h*.86,w=h*(.035+t*.24)*(0.8+rand()*.3);let c=['#294b49','#365b53','#416b5a','#244544'][j%4];path('M'+P(x,yy-h*.04)+' Q'+P(x-w*.4,yy+h*.035)+' '+P(x-w,yy+h*.09)+' Q'+P(x-w*.3,yy+h*.1)+' '+P(x,yy+h*.065)+' Q'+P(x+w*.45,yy+h*.12)+' '+P(x+w,yy+h*.095)+' Q'+P(x+w*.32,yy+h*.02)+' '+P(x,yy-h*.04)+'Z',c);for(let k=0;k<6;k++){let dx=(rand()-.5)*w*1.8;line(x+dx,yy+h*.075,x+dx*1.15,yy+h*.035,'#53786a',.6,.36)}}}
tree(1552,731,265);tree(1492,728,172);tree(1588,771,334);tree(72,692,105);tree(30,710,190);tree(108,676,80);
// Atmosphere: low sun rays and floating highlights.
for(let i=0;i<90;i++){let x=rand()*1600,y=350+rand()*490;ellipse(x,y,.4+rand()*1.5,.4+rand()*1.2,'#fff1c8',.15+rand()*.4)}
add('</svg>');fs.writeFileSync(process.argv[2]||'landscape.svg',art.join('\n'));
