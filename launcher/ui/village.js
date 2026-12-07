"use strict";
// Local procedural 3D geometry projected by a lightweight software renderer.
(()=>{const canvas=document.getElementById("village"),ctx=canvas.getContext("2d");if(!ctx)return;
let seed=1729;const rand=()=>{seed=(Math.imul(seed,1664525)+1013904223)>>>0;return seed/4294967296};
const faces=[],chimneys=[],people=[];const face=(pts,c)=>faces.push({pts,c});
function box(x,z,w,d,y,h,colors){const a=[x-w/2,y,z-d/2],b=[x+w/2,y,z-d/2],c=[x+w/2,y,z+d/2],e=[x-w/2,y,z+d/2],A=[a[0],y+h,a[2]],B=[b[0],y+h,b[2]],C=[c[0],y+h,c[2]],E=[e[0],y+h,e[2]];face([A,B,C,E],colors[0]);face([a,b,B,A],colors[1]);face([b,c,C,B],colors[2]);face([c,e,E,C],colors[1]);face([e,a,A,E],colors[2]);}
function house(x,z,w,d,h){box(x,z,w,d,0,h,["#ddbc8b","#aa8b64","#80654c"]);const l=x-w*.59,r=x+w*.59,f=z-d*.59,b=z+d*.59,top=h+1.05;face([[l,h,f],[x,top,f],[x,top,b],[l,h,b]],"#955e48");face([[r,h,f],[r,h,b],[x,top,b],[x,top,f]],"#c17c57");face([[l,h,f],[r,h,f],[x,top,f]],"#c09b6c");face([[l,h,b],[r,h,b],[x,top,b]],"#a1805f");box(x+w*.24,z+.15,.29,.29,h+.32,1,["#b9a489","#776d61","#99846d"]);chimneys.push([x+w*.24,h+1.45,z+.15]);face([[x-.24,0,z+d/2+.011],[x+.24,0,z+d/2+.011],[x+.24,.77,z+d/2+.011],[x-.24,.77,z+d/2+.011]],"#463b32");for(const dx of [-.7,.7])face([[x+dx-.16,.86,z+d/2+.012],[x+dx+.16,.86,z+d/2+.012],[x+dx+.16,1.18,z+d/2+.012],[x+dx-.16,1.18,z+d/2+.012]],"#efc67d");}
function tree(x,z){box(x,z,.22,.22,0,1.2,["#876b4d","#6c523b","#765b41"]);for(let j=0;j<3;j++){const h=.7+j*.48,r=1.05-j*.23;for(let i=0;i<6;i++){let a=i*Math.PI/3,b=(i+1)*Math.PI/3;face([[x+Math.cos(a)*r,h,z+Math.sin(a)*r],[x+Math.cos(b)*r,h,z+Math.sin(b)*r],[x,h+1.45,z]],["#426b53","#658361","#51775a"][i%3]);}}}
box(0,0,33,26,-1,1,["#80966b","#544d3d","#68604b"]);
for(let z=-12;z<12;z+=2)for(let x=-16;x<16;x+=2){const color=Math.abs(x)<2||Math.abs(z)<1.9?"#b7a283":["#81966b","#8da074","#758d65","#91a77a"][Math.floor(rand()*4)];face([[x,.012,z],[x+2,.012,z],[x+2,.012,z+2],[x,.012,z+2]],color);}
for(const [x,z,w,d,h] of [[-5,-3,3,2.4,1.6],[5,-4,3.8,2.8,2.2],[5,4,3.2,2.4,1.7],[-5,4,3,2.5,1.7],[-9,-5,2.4,2.4,1.5],[9,4,2.6,2.2,1.5],[0,-8,3.1,2.7,2.7],[10,-5,2.8,2.4,1.5]])house(x,z,w,d,h);
for(let i=0;i<28;i++){const x=(rand()-.5)*29,z=(rand()-.5)*23;if(Math.abs(x)>11||Math.abs(z)>9)tree(x,z);}
for(let i=0;i<13;i++)people.push({x:(rand()-.5)*19,z:(rand()-.5)*2,p:rand()*6.28,c:["#9b573d","#e0bd79","#4c6972"][i%3]});
let last=-1,phase=0,previous=0;
function draw(ts){requestAnimationFrame(draw);const visible=!document.hidden&&latest.visible!==false;if(!visible)return;const motion=document.getElementById("motion").checked, fps=Number(document.getElementById("fps").value)||30;const w=canvas.clientWidth,h=canvas.clientHeight;if(!w||!h)return;if(ts-previous<1000/fps&&last===scene)return;const dt=Math.min(.06,(ts-previous)/1000);previous=ts;if(motion)phase+=dt;
if(!motion&&last===scene&&canvas.width===Math.round(w)&&canvas.height===Math.round(h))return;last=scene;canvas.width=Math.round(w);canvas.height=Math.round(h);
const night=scene===1;let grad=ctx.createLinearGradient(0,0,0,h);grad.addColorStop(0,night?"#142a3d":"#789b9b");grad.addColorStop(.52,night?"#465a65":"#d6c6a0");grad.addColorStop(1,night?"#132b33":"#586d60");ctx.fillStyle=grad;ctx.fillRect(0,0,w,h);
const scale=Math.min(w/48,h/30),angle=-.55+Math.sin(phase*.15)*.13,cs=Math.cos(angle),sn=Math.sin(angle);const project=p=>{let x=p[0]*cs-p[2]*sn,z=p[0]*sn+p[2]*cs;return [w*.67+x*scale,h*.52+(z*.52-p[1])*scale,z+p[1]*.16]};let polys=faces.map(f=>({p:f.pts.map(project),c:f.c}));for(const p of people){const x=p.x+Math.sin(phase*.32+p.p)*2,z=p.z;polys.push({p:[[x-.12,0,z],[x+.12,0,z],[x+.12,.6,z],[x-.12,.6,z]].map(project),c:p.c});}
polys.sort((a,b)=>a.p.reduce((s,p)=>s+p[2],0)/a.p.length-b.p.reduce((s,p)=>s+p[2],0)/b.p.length);
for(const f of polys){ctx.beginPath();f.p.forEach((p,i)=>i?ctx.lineTo(p[0],p[1]):ctx.moveTo(p[0],p[1]));ctx.closePath();ctx.fillStyle=f.c;ctx.fill();if(night){ctx.fillStyle="#132f58";ctx.globalAlpha=.35;ctx.fill();ctx.globalAlpha=1;}}
for(const ch of chimneys)for(let i=0;i<5;i++){const a=(phase*.35+i*.21)%1,p=project([ch[0]+a*.8,ch[1]+a*2.7,ch[2]]);ctx.beginPath();ctx.arc(p[0],p[1],scale*(.13+a*.23),0,Math.PI*2);ctx.fillStyle=night?"#a8b7b9":"#f5e5ce";ctx.globalAlpha=(1-a)*.22;ctx.fill();ctx.globalAlpha=1;}
document.documentElement.classList.add("village-ready");if(!video.paused)video.pause();}
requestAnimationFrame(draw);})();
