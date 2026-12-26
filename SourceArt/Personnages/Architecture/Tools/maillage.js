// Construction en mètres. Faces orientées vers l’extérieur et normales planes.
function edifice(c,id,a,entree,nuances){
const teintes=()=>nuances;
const cfg=typeof module==='undefined'?{peuples,plans}:require('./profils');
const [style,facade,couverture,bois,pente,travees,trait]=cfg.peuples[c],plan=cfg.plans[id];
if(!plan||a<1||a>4)throw Error(c+id+a);
const pi=Math.PI,ta=pi*2,{sin,cos,hypot,min,max,abs}=Math;
const hash=s=>[...s].reduce((n,t)=>Math.imul(n^t.charCodeAt(0),16777619)>>>0,2166136261);
const seed=hash(id),pat=hash(c),v=seed%5,q=pat%6;
const est=['courbe','irimoya'].includes(style),aride=['terrasse','banco','bulbe'].includes(style),steppe=style==='yourte',nord=['izba','halle'].includes(style),sud=aride||style==='ottoman'||style==='romain';
const couleurs={enduit:facade,toit:couverture,poutre:bois,pierre:aride?'b89a77':nord?'868079':'a79b88',chaux:aride?'ffe1ac':'f6e2bc',ardoise:'444e5c',nuit:'252432',vitre:'354c55',ombre:'362729',acajou:'875037',bois:'b17a47',paille:'c69954',dore:'dfa743',cuivre:'477c78',bronze:'866042',rouge:'a44329',blanc:'f7e6c6',ble:'ebbf56',eau:'498f9c',if:'3e6548',vert:'72894a',lierre:'95a757',braise:'ffa132',mortier:'897867',sable:'b9a17c',sol:'998464',fonce:'544633',livree:'d7352b',tissu:teintes(c)[0],galon:teintes(c)[1],fond:teintes(c)[2]};
const T='tissu',L='livree',G='dore',F='fond',B='poutre',O='ombre',P='pierre',W='bois',E='enduit',C='chaux',R='toit',U='cuivre',D='ardoise',Y='paille',N='nuit',H='galon';
const shades=Object.fromEntries(Object.entries(couleurs).map(([k,h])=>[k,h.match(/../g).map(x=>parseInt(x,16)/255)]));
const pos=[],idx=[],col=[],nor=[],mat=[],tex=[],minima=[Infinity,Infinity,Infinity],maxima=[-Infinity,-Infinity,-Infinity];
const sub=(x,y)=>x.map((s,i)=>s-y[i]),cross=(x,y)=>[x[1]*y[2]-x[2]*y[1],x[2]*y[0]-x[0]*y[2],x[0]*y[1]-x[1]*y[0]],unit=x=>{let m=hypot(...x);return x.map(t=>t/m)};
const groups={livree:0,poutre:1,acajou:1,bois:1,ombre:1,pierre:2,mortier:2,enduit:nord?1:3,toit:4,ardoise:4,paille:5,cuivre:6,dore:6,bronze:6,eau:7,vitre:7};
let space=[0,0,0,1,0];
function local(x,y,z,angle,fn){
 const old=space,[X,Y,Z,k,s]=space;
 space=[X+x*k-z*s,Y+y,Z+x*s+z*k,k*cos(angle)-s*sin(angle),k*sin(angle)+s*cos(angle)];fn();space=old
}
function face(m,points,shade=1){
 const [x,y,z,k,s]=space,n=pos.length/3,normal=cross(sub(points[1],points[0]),sub(points[2],points[0])),len=hypot(...normal);
 if(len<1e-8)return;
 const [i,j,l]=normal.map(t=>t/len),nx=i*k-l*s,nz=i*s+l*k;
 const tone=shades[m];if(!tone)throw Error('Matière '+m);
 const g=groups[m]??8;
 const f=shade*(.98+.022*sin(n*33.22+pat%10));
 for(const [u,b,w] of points){
  const px=x+u*k-w*s,py=y+b,pz=z+u*s+w*k;
  pos.push(px,py,pz);nor.push(nx,j,nz);
  for(let t=0;t<3;t++){let p=[px,py,pz][t];minima[t]=min(p,minima[t]);maxima[t]=max(p,maxima[t])}
  let shadeY=f*(.79+.21*min(1,max(0,py)*1.25));
  col.push(...tone.map(h=>min(1,h*shadeY)));
  tex.push((abs(nx)>abs(nz)?pz:px)/1.52,(abs(j)>.86?(abs(nx)>abs(nz)?px:pz):py)/1.52);
 }
 for(let t=2;t<points.length;t++){idx.push(n,n+t-1,n+t);mat.push(g)}
}
function solid(m,p){
 for(const ids of [[0,3,2,1],[4,5,6,7],[0,1,5,4],[1,2,6,5],[2,3,7,6],[3,0,4,7]])face(m,ids.map(i=>p[i]))
}
function box(m,x,y,z,w,h,d){
 if(w<=0||d<=0||h<=0)throw Error('Dimension '+[c,id,m,w,h,d]);
 const i=x-w/2,j=x+w/2,k=y-h/2,l=y+h/2,u=z-d/2,r=z+d/2;
 solid(m,[[i,k,u],[j,k,u],[j,l,u],[i,l,u],[i,k,r],[j,k,r],[j,l,r],[i,l,r]])
}
function beam(m,u,v,w,d=w){
 const dir=unit(sub(v,u)),X=unit(cross(abs(dir[1])>.96?[0,0,1]:[0,1,0],dir)),Y=cross(dir,X);
 solid(m,[u,v].flatMap(p=>[[-1,-1],[1,-1],[1,1],[-1,1]].map(([i,j])=>p.map((t,r)=>t+(i*w*X[r]+j*d*Y[r])/2))))
}
function lathe(m,x,y,z,rows,n=12,ratio=1){
 const ring=([h,r])=>Array.from({length:n},(_,i)=>[x+sin(ta*i/n)*r,y+h,z+cos(ta*i/n)*r*ratio]);
 let prev=ring(rows[0]);face(m,prev.slice().reverse());
 for(let i=1;i<rows.length;i++){
  const cur=ring(rows[i]);
  for(let j=0;j<n;j++){let k=(j+1)%n;face(m,[prev[j],prev[k],cur[k],cur[j]])}
  prev=cur
 }
 face(m,prev)
}
function cyl(m,x,y,z,r,h,n=12){lathe(m,x,y,z,[[0,r],[h,r]],n)}
function disk(m,x,y,z,r,d,n=16){
 const ring=h=>Array.from({length:n},(_,i)=>[x+r*cos(ta*i/n),y+r*sin(ta*i/n),h]);
 let u=ring(z-d/2),b=ring(z+d/2);
 for(let i=0;i<n;i++){let j=(i+1)%n;face(m,[u[i],u[j],b[j],b[i]])}
 face(m,u.reverse());face(m,b)
}
const both=fn=>{fn(-1);fn(1)},repeat=(n,w,fn)=>{for(let i=0;i<n;i++)fn((i-(n-1)/2)*w/n,i)};
function flag(x,y,z,h=1.38){
 cyl(B,x,y,z,.035,h,8);cyl(G,x,y+h-.035,z,.063,.12,8);
 let last;
 for(let i=0;i<=6;i++){
  let t=i/6,r=x+.92*h*.7*t,b=z+.105*sin(t*7.2+q),l=y+h*(.92-.068*t+.025*sin(ta*t)),p=[[r,l-h*(.29-.07*t),b],[r,l,b]];
  if(last){face(i==2?H:L,[last[0],p[0],p[1],last[1]]);face(i==2?H:L,[last[1],p[1],p[0],last[0]])}last=p
 }
}
function banner(x,y,z,w=.44,h=.92){
 box(B,x,y,z,w+.14,.06,.085);box(L,x,y-h*.45,z,w,h*.88,.04);
 face(L,[[x-w/2,y-h*.87,z+.021],[x,y-h*1.1,z+.021],[x+w/2,y-h*.87,z+.021]]);
 box(H,x,y-h*.77,z+.024,w,.047,.03);
 for(let i=0;i<3+q;i++){let r=ta*i/(3+q);beam(H,[x,y-h*.38,z+.037],[x+w*.37*sin(r),y-h*.38+w*.37*cos(r),z+.037],.034)}
}
function steps(x,y,z,w,n=3){for(let i=0;i<n;i++)box(i%2?P:'mortier',x,y*(i+1)/n/2,z+.23*(n-i-.5),w+.08*(n-i),y*(i+1)/n,.25)}
function finial(x,y,z,r=.1){
 lathe(G,x,y,z,[[0,r*.65],[.11,r*1.13],[.19,r*.54],[.33,r*.75],[.56,.009]],8)
}
function tree(x,z,h=1.75,y=0,pine=false){
 cyl(B,x,y,z,.07,h*.62,7);
 if(pine)for(let i=0;i<3;i++)lathe(i===2?'vert':'if',x,y+h*(.16+.2*i),z,[[0,h*(.235-i*.04)],[h*.46,.018]],8);
 else for(let j=0;j<4;j++)lathe(['if','vert','lierre','vert'][j],x+.23*cos(j*2.7),y+h*(.44+j*.085),z+.22*sin(j*2.7),[[0,.17],[h*.11,.36],[h*.23,.26],[h*.29,.055]],7)
}
function wallArch(x,y,z,w,h,door=false){
 const r=w*.5,base=y+h-r,tx=door?B:'vitre',th=door?.095:.052;
 box(tx,x,(base+y)/2,z,w,base-y,.075);
 if(sud||a>=3&&!est&&!steppe){
  disk(tx,x,base,z,r,.07,12);
  for(let k=0;k<8;k++){let p=i=>[x+(r+th*.26)*cos(pi*i/8),base+(r+th*.26)*sin(pi*i/8),z+.042];beam(k===3||k===4?'pierre':C,p(k),p(k+1),th*1.2,th*1.25)}
 }else{
  box(tx,x,base+r/2,z,w,r,.075);box(B,x,base+r,z+.03,w+.18,th*1.8,.14)
 }
 both(k=>box(sud?C:B,x+k*r,(base+y)/2+(sud||a>=3&&!est&&!steppe?0:r/2),z+.045,th,base-y+(sud||a>=3&&!est&&!steppe?0:r),.118));
 if(door){
  for(let t of [.22,.72])box(W,x,y+h*t,z+.055,w,.054,.03);
  box(O,x,y+h*.42,z+.06,.04,h*.84,.03);
  both(k=>disk(G,x+k*.091,y+h*.44,z+.09,.045,.045,7))
 }else{
  box(C,x,y,z+.04,w+.16,.08,.18);box(H,x,y+h*.45,z+.052,.033,h*.88,.032);box(H,x,y+h*.54,z+.052,w,.036,.03)
 }
}
function dome(x,y,z,r,hue=U,mode=style){
 const bulb=mode==='bulbe'||mode==='izba',sy=bulb?1.27:.82;
 const profile=bulb?[[0,.91],[.22,1],[.48,.93],[.73,.72],[.93,.36],[1.13,.09],[1.28,.04]]:[[0,1],[.22,.96],[.44,.83],[.64,.61],[.78,.31],[.82,.05]];
 cyl('mortier',x,y,z,r*1.06,.12,20);
 lathe(hue,x,y+.095,z,profile.map(([b,s])=>[b*r,s*r]),20);
 for(let j=0;j<10;j++)for(let i=1;i<profile.length;i++){
  let p=k=>[x+profile[k][1]*r*sin(ta*j/10),y+.098+profile[k][0]*r,z+profile[k][1]*r*cos(ta*j/10)];
  beam(a===4?G:'bronze',p(i-1),p(i),.028)
 }
 finial(x,y+.09+r*sy,z,r*.087);
 return y+.09+r*sy+.56
}
function roof(x,y,z,w,d,high=1,m=R,force=''){
 const kind=force||style;
 if(['terrasse','banco'].includes(kind)){
  box('mortier',x,y+.05,z,w+.16,.16,d+.16);box('sable',x,y+.144,z,w,.055,d);
  both(k=>{
   box(E,x,y+.27,z+k*d/2,w+.14,.3,.16);
   box(E,x+k*w/2,y+.27,z,.16,.3,d);
   repeat(ceil(w/.55),w,u=>box(a===4?C:E,x+u,y+.47,z+k*d/2,.27,.25,.19));
   if(kind==='banco')repeat(ceil(w/.43),w,u=>box(B,x+u,y-.18,z+k*d/2,.1,.1,.56))
  });
  return y+.58
 }
 if(kind==='yourte'){
  let r=max(w,d)*.58;
  lathe('blanc',x,y,z,[[0,r],[.09,r],[high,r*.24]],16,d/w);
  cyl(T,x,y+high,z,r*.23,.16,16);return y+high+.15
 }
 const e=['courbe','irimoya'].includes(kind),gable=['pignon','halle','izba'].includes(kind),l=w/2+(e?.48:.245),b=d/2+(e?.45:.24),ridge=gable?l:max(.15,l-(kind==='irimoya'?b*.52:b*.86)),ht=high*(kind==='abri'?.54:1);
 const levels=e?[0,.2,.52,1]:[0,1];
 function corner(k,s,t){return [x+s*(l*(1-t)+ridge*t),y+ht*(e?(.65*t+.35*t*t):t)+(e?.21*(1-t)**3:0),z+k*b*(1-t)]}
 function mid(k,t,u){let r=corner(k,1,t);return [x+(r[0]-x)*u,r[1]-(e?.21*(1-t)**3*(1-u**4):0),r[2]]}
 both(k=>{
  const us=e?[-1,-.72,0,.72,1]:[-1,1];
  for(let i=1;i<levels.length;i++){
   let t=levels[i-1],s=levels[i];
   for(let j=1;j<us.length;j++){
    const u=us[j-1],r=us[j],pts=[mid(k,t,u),mid(k,t,r),mid(k,s,r),mid(k,s,u)];
    face(m,k===1?pts:pts.reverse());
    if(i===1)beam(e?T:B,mid(k,0,u),mid(k,0,r),.115,.115)
   }
   if(!gable){
    let pts=[corner(1,k,t),corner(-1,k,t),corner(-1,k,s),corner(1,k,s)];
    if(s===1)pts.pop();face(m,k===1?pts:pts.reverse());
    both(p=>beam(e&&a>=3?G:B,corner(p,k,t),corner(p,k,s),.08))
   }
  }
  if(gable){
   const f=x+k*w/2;
   let p=[[f,y,z+d/2],[f,y,z-d/2],[f,y+ht,z]];
   face(E,k===1?p:p.reverse());
   both(s=>beam(B,[f,y,z+s*d/2],[f,y+ht,z],.104));
   beam(B,[f,y,z],[f,y+ht,z],.105);
   if(trait==='degre')for(let j=0;j<4;j++)both(s=>box(P,f,y+ht*(j+.5)/4,z+s*b*(1-(j+.5)/4),.18,ht*.27+.15,b*.26))
  }
  if(e)beam(T,corner(1,k,0),corner(-1,k,0),.09);
  if(e||kind==='halle')both(s=>beam(e?G:W,[x+k*ridge,y+ht,z],[x+k*(ridge+.25),y+ht+.22,z+s*.038],.083));
  const n=ceil(b*1.85);
  for(let t=1;t<n;t++)beam(m===Y?'bois':m,mid(k,t/n,-.993),mid(k,t/n,.993),.038,.052);
  if(!e)repeat(ceil(w/.58),w,u=>box(B,x+u,y-.065,z+k*(b-.085),.094,.12,.34))
 });
 box(a>=3&&e?T:B,x,y+ht+.018,z,2*ridge+.19,.14,.155);
 if(trait==='lucarne'&&w>2.7&&a>=2)both(k=>{
  let X=x+k*w*.23,Z=z+b*.69;box(E,X,y+ht*.34,Z,.58,ht*.48,.6);box(N,X,y+ht*.4,Z+.31,.29,.36,.04);
  both(j=>beam(D,[X+j*.39,y+ht*.56,Z],[X,y+ht*.56+.29,Z],.1,.8))
 });
 return y+ht+.08
}
const ceil=Math.ceil;
function hall(x,z,w,d,h,opt={}){
 const b=opt.b||.14,mm=opt.m||E,top=b+h,old=a===1&&!est&&!sud,n=opt.n||max(2,Math.round(w/(c==='hr'?1.16:1.45))),levels=h>3.32?2:1;
 if(steppe&&!opt.square){
  const r=min(w,d)*.51;
  lathe(mm,x,b,z,[[0,r],[h*.83,r],[h,r*.93]],16,d/w);
  for(let j=0;j<16;j++){
   let at=(k,H)=>[x+sin(ta*k/16)*r,b+H,z+cos(ta*k/16)*r*d/w];
   beam(B,at(j,0),at(j+1,h*.65),.058);beam(B,at(j,h*.65),at(j+1,0),.058)
  }
  for(const [u,t] of [[.13,B],[.71,T],[.87,H]])lathe(t,x,b+h*u,z,[[0,r*1.012],[.107,r*1.012]],16,d/w);
  wallArch(x,b,z+r*d/w,1.08,min(1.86,h*.95),true);
  return roof(x,top,z,r*1.85,r*1.85*d/w,.41*r,'blanc','yourte')
 }
 box(mm,x,b+h/2,z,w,h,d);
 box(a>1?P:B,x,b+.165,z,w+.14,.33,d+.14);
 box(B,x,top-.12,z,w+.125,.18,d+.125);
 if(levels===2||a===4)box(est?T:W,x,b+h*(levels===2?.5:.84),z,w+.18,.115,d+.18);
 if(trait==='brique'||nord)for(let j=1;j<h/.32;j++)box(nord?W:'rouge',x,b+j*.32,z,w+.036,.055,d+.036);
 function front(width,depth,main,back=false){
  const count=main||back?n:max(2,Math.round(width/1.53)),side=width/count;
  for(let i=0;i<=count;i++){
   let X=-width/2+i*side;
   if(!sud||trait==='bois'||trait==='toron'||i===0||i===count){
    box(sud&&!est&&trait!=='bois'?P:est?'acajou':B,X,h/2,depth/2,.132,h,.14);
    if(est||a>=3)box(est?T:C,X,h-.225,depth/2,.246,.14,.245)
   }
   if(i===count)continue;
   X+=side/2;
   if(main&&abs(X)<.61)continue;
   if(!sud&&a>=2&&trait==='croix'&&(i===0||i===count-1)){
    both(k=>beam(B,[X-side*.42,.36,depth/2+.033],[X+side*.42,h*.87,depth/2+.033].map((r,j)=>j===1&&k<0?.36:r),.078));
    beam(B,[X-side*.42,h*.87,depth/2+.033],[X+side*.42,.36,depth/2+.033],.078)
   }else if(!old||main){
    for(let j=0;j<levels;j++)wallArch(X,j*h/levels+h/levels*.32,depth/2+.02,min(.55,side*.52),min(.96,h/levels*.49))
   }
  }
  if(main&&!opt.blank){
   wallArch(0,.02,depth/2+.063,min(1.08,width*.5),min(1.91,h*.89),true);
   if(a>1||est)box(T,0,min(2.02,h*.955),depth/2+.16,min(1.55,width),.11,.47);
   if(width>=3.5)banner(-width*.33,h-.2,depth/2+.115,.38,.82)
  }
 }
 local(x,b,z,0,()=>front(w,d,true));local(x,b,z,pi,()=>front(w,d,false,true));
 both(k=>local(x,b,z,pi*k/2,()=>front(d,w,false)));
 if(opt.flat)return top;
 let height=opt.haut||min(2.52,d*.46*pente);
 if(trait==='encorbellement'&&h>2.6){box(E,x,top-.49,z,w+.295,.88,d+.32);box(B,x,top-.96,z,w+.32,.1,d+.34);repeat(n,w,u=>box(T,x+u,top-.52,z+d*.5+.17,.36,.56,.035))}
 let apex=roof(x,top,z,w,d,height,opt.r||(old?Y:R),opt.kind);
 if((trait==='brique'||trait==='lucarne'||trait==='degre'||trait==='croix')&&w>2.75&&!opt.kind){
  const ch=max(.4,(apex-top)*.98);box(P,x-w*.31,top+ch/2,z-d*.2,.36,ch,.4);box('rouge',x-w*.31,top+ch,z-d*.2,.45,.16,.47)
 }
 return apex
}
function arcade(x,y,z,w,h,n){
 box(E,x,y+h,z,w+.14,.18,.55);box(T,x,y+h+.13,z,w+.18,.125,.6);
 for(let i=0;i<=n;i++){
  const u=x-w/2+w*i/n;
  cyl(C,u,y,z,.096,h,8);box(P,u,y+.105,z,.31,.21,.31);box(G,u,y+h-.16,z,.3,.135,.3);
  if(i===n)continue;
  const r=w/n/2;
  for(let j=0;j<8;j++){
   const p=t=>[u+r+r*cos(t*pi/8),y+h-r*.79+sin(t*pi/8)*r*.8,z];
   beam(j%2?C:P,p(j),p(j+1),.115,.21)
  }
 }
}
function tower(x,z,r,h,mode='tour',b=.14){
 const round=mode==='fleche'||mode==='minaret'||(!est&&mode!=='bois'&&(style==='croupe'||aride||style==='ottoman'||style==='romain'||nord)&&mode!=='carre');
 const wood=mode==='bois'||nord||steppe,mat1=wood?W:aride?E:P;
 const block=(m,y,size,height)=>round?cyl(m,x,b+y,z,size,height,12):box(m,x,b+y+height/2,z,size*2,height,size*2);
 block(mat1,0,r,h);block(wood?B:'mortier',0,r*1.13,.28);block(B,h-.47,r*1.15,.22);block(E,h-.25,r*1.13,.25);
 for(let j=0;j<4;j++)local(x,b,z,pi/2*j,()=>{
  box(N,0,h*.68,r+.01,.145,h*.19,.043);
  if(h>4)box(N,0,h*.35,r+.01,.14,.55,.04);
  if(!round)both(k=>box(wood?B:C,k*r*.92,h/2,r,.1,h,.11))
 });
 if(mode==='minaret'){
  block(T,h*.58,r*1.4,.15);block(G,h*.58+.15,r*1.31,.07);
  block(C,h,r*.7,.6);lathe(D,x,b+h+.57,z,[[0,r*.91],[.89,.02]],12);finial(x,b+h+1.4,z,.068);return b+h+1.96
 }
 if(mode==='creneau'||mode==='bastion'||aride&&mode!=='fleche'){
  block('mortier',h,r*1.12,.15);
  for(let j=0;j<(round?10:4);j++)local(x,b+h,z,ta*j/(round?10:4),()=>repeat(round?1:3,r*2,u=>box(mat1,u,.31,r,.39,.39,.2)));
  return b+h+.51
 }
 if(round){
  if(style==='izba')return dome(x,b+h,z,r*1.16,U);
  let ht=r*(mode==='fleche'?2.43:1.48);
  lathe(R,x,b+h,z,[[0,1.32*r],[.13,1.32*r],[ht,.055]],12);
  for(let j=0;j<8;j++)beam(a===4?G:B,[x+1.33*r*sin(ta*j/8),b+h+.09,z+1.33*r*cos(ta*j/8)],[x,b+h+ht,z],.05);
  finial(x,b+h+ht,z,.063);return b+h+ht+.54
 }
 return roof(x,b+h,z,r*2.15,r*2.15,r*1.18,wood&&a===1?Y:R,est?style:'croupe')
}
function enclosure(x,z,w,d,h=.9,m=B,gate=1.6){
 function section(len){
  repeat(ceil(len/1.16)+1,len+1.04,u=>box(m,u,.13+h/2,0,.112,h,.112));
  for(let y of [.36,.81])box(m,0,.13+h*y,0,len,.09,.079)
 }
 both(k=>{
  local(x+k*w/2,0,z,pi/2,()=>section(d));
  if(gate<w)local(x+k*(w+gate)/4,0,z+d/2,0,()=>section((w-gate)/2))
 });local(x,0,z-d/2,0,()=>section(w))
}
function pond(x,z,w,d,y=.14){
 box('eau',x,y+.108,z,w,.135,d);
 both(k=>{box(P,x,y+.14,z+k*d/2,w+.2,.28,.16);box('mortier',x+k*w/2,y+.14,z,.18,.28,d)});
 for(let j=0;j<5;j++)box('blanc',x+.31*w*sin(7*j),y+.181,z+.4*d*cos(5*j),.18+.04*j,.008,.036)
}
function jar(x,z,y=.14,r=.24,m='rouge'){lathe(m,x,y,z,[[0,r*.62],[r*.24,r*.83],[r*1.1,r],[r*1.66,r*.52],[r*1.86,r*.56]],9);cyl(O,x,y+1.86*r,z,r*.38,.015,8)}
function crate(x,z,y=.14,r=.55){
 box(W,x,y+r/2,z,r,r,r);
 both(k=>{box(B,x+k*.39*r,y+r/2,z,.06,r+.03,r+.034);box(B,x,y+r*(.5+k*.37),z,r+.05,.055,r+.06)});
 beam('acajou',[x-r*.41,y+.06,z+r*.52],[x+r*.41,y+r-.06,z+r*.52],.067)
}
function tent(x,z,w,d,m=T,high=1.64){
 both(k=>{box(B,x+k*(w/2-.14),.14+high/2,z,.095,high,.095)});
 repeat(7,w,(u,j)=>{
  let X=x+u,mat2=j%2?'blanc':m;
  both(k=>beam(mat2,[X,high+.35,z],[X,high-.09,z+k*d/2],w/7+.004,.082));
  box(mat2,X,high-.19,z+d/2,w/7,.24,.065)
 })
}
function bench(x,z,w=1.6){box(W,x,.91,z,w,.13,.61);both(k=>box(B,x+k*w*.4,.53,z,.13,.78,.49))}
function stall(x,z,w,m){
 tent(x,z,w,1.64,m,2.1);bench(x,z+.33,w-.18);
 repeat(5,w-.32,(u,i)=>jar(x+u,z+.33,.974,.14,['rouge','ble','vert','cuivre','paille'][i]))
}
function target(x,z,r=.43){
 both(k=>beam(B,[x+k*r*.84,.14,z+.1],[x,1.46,z],.09));
 for(let j=4;j>0;j--)disk(j%2?'rouge':C,x,1.19,z+(4-j)*.048,r*j/4,.062,16)
}
function wheel(x,y,z,r,n=10){
 for(let j=0;j<n;j++){
  const p=t=>[x+r*cos(t*ta/n),y+r*sin(t*ta/n),z];
  beam(B,[x,y,z],p(j),.068);beam(W,p(j),p(j+1),.12,.15)
 }
 disk(G,x,y,z,.145,.27,10)
}
function logs(x,z){
 for(let j=0;j<3;j++)for(let i=0;i<3-j;i++)disk(i%2?B:W,x+(i-(2-j)/2)*.34,.32+j*.29,z,.167,1.79+.1*sin(i+j),9)
}
function smith(x,z,h=3.76){
 box('rouge',x,.84,z,1.12,1.4,1.04);
 box(N,x,.71,z+.536,.74,.91,.06);box('braise',x,.49,z+.58,.56,.3,.06);
 box(P,x,1.62,z,1.29,.21,1.2);
 box('rouge',x,(h+1.64)/2,z,.72,h-1.6,.67);
 for(let k=0;k<3;k++)box(P,x,h-.39*k,z,.85,.11,.84);
 box(O,x,h+.065,z,.49,.035,.43)
}
function crane(x,z,h=2.93){
 both(k=>beam(B,[x+k*.6,.14,z],[x,h,z],.164));
 beam(W,[x-1.23,h-.31,z],[x+1.39,h+.24,z],.142);
 wheel(x-.61,1.17,z+.16,.42,8);
 beam(O,[x+1.17,h+.21,z],[x+1.17,.82,z],.031);
 box(W,x+1.17,.93,z,.41,.62,.48);box(D,x+1.17,1.12,z,.47,.074,.52)
}
function torii(x,z,w,h){
 both(k=>{cyl('rouge',x+k*w*.405,.14,z,.112,h,9);cyl(D,x+k*w*.405,.14,z,.15,.4,9)});
 box('rouge',x,h-.28,z,w,.15,.16);box(B,x,h+.09,z,w*1.36,.143,.27);box(T,x,h+.21,z,w*1.4,.09,.31);box(G,x,h-.095,z,.34,.32,.186)
}
function spire(x,z,r,levels,b=.14){
 for(let j=0;j<levels;j++){
  const w=r*2*(1-j/(levels*1.85));
  box(j%2?E:T,x,b+.57,z,w,1.14,w);
  both(k=>{box(B,x+k*w*.41,b+.56,z,.083,1.17,w+.09);box(C,x,b+.46,z+k*w/2,w+.08,.22,.07)});
  roof(x,b+1.1,z,w+.14,w+.14,.62,R,'courbe');b+=1.46
 }
 finial(x,b+.24,z,.135);return b+.8
}
function platform(w,d,y=.14){
 box('sol',0,y/2,0,w,y,d);
 both(k=>{
  box('mortier',0,y-.025,k*(d/2-.076),w,.062,.15);box('mortier',k*(w/2-.076),y-.025,0,.15,.062,d);
  repeat(ceil(w/.72),w,(u,i)=>box(i%2?P:'mortier',u,y-.01,k*(d/2-.085),w/ceil(w/.72)-.016,.055,.137))
 })
}
function parcel(){
const linear=['pieux','barriere','mur','portail','bastion','aqua'].includes(plan);
const big=['Monument','Merveille'].includes(entree.famille),wonder=entree.famille==='Merveille';
const ground=big?9.8:plan==='tour'?4.04:plan==='mine'?6.25:6.84;
const rise=.16*(a-1),delta=(pat%19)/145;
let peak=0;
if(linear){
 const gate=plan==='barriere'||plan==='portail',post=plan==='bastion',pike=plan==='pieux'||plan==='barriere',water=plan==='aqua',len=gate?6:post?3:water?6:3;
 const h=(pike?2.12:water?3.5:3.1)+rise+(id.includes('fortified')?.36:id.includes('danevirke')?.7:0);
 if(water){
  arcade(0,0,0,5.7,h,3);
  both(k=>box(E,0,h+.39,k*.33,6,.47,.12));box('eau',0,h+.34,0,6,.08,.56);
  banner(.95,h-.04,.25)
 }else{
  const side=w=>{
   if(pike){
    repeat(Math.round(w/.25),w,(u,i)=>{
     let ht=h+.08*sin(i*1.6+pat);lathe(i%3?W:B,u,0,0,[[0,.127],[ht,.128],[ht+.24,.008]],7)
    });for(let y of [.44,h-.44])box(B,0,y,.126,w,.142,.094);
    if(a>=2)box(D,0,h-.23,.139,w,.053,.065)
   }else{
    box(P,0,h/2,0,w,h,1.05);box('mortier',0,.23,0,w,.46,1.25);
    box(E,0,h-.18,0,w,.31,1.38);box(P,0,h+.08,.51,w,.21,.33);
    repeat(Math.round(w/.75),w,u=>box(E,u,h+.42,.51,.4,.49,.38));
    box(T,0,h-.34,.553,w,.14,.12)
   }
  };
  if(gate){
   both(k=>{local(k*2.25,0,0,0,()=>side(1.5));tower(k*1.92,0,.62,h+.83,pike?'bois':'carre',0)});
   box(B,0,h+.15,0,3.54,.34,1.18);box(T,0,h+.36,.36,3.45,.19,.53);
   banner(0,h+.38,.61);if(!pike||a>2)roof(0,h+.5,0,3.5,1.3,.52,R,est?style:'croupe')
  }else if(post){side(3);peak=tower(0,0,1.08,h+1.94,'creneau',0);banner(0,h+.92,1.1);flag(0,peak,0)}
  else{side(3);banner(0,h-.22,pike?.199:.58,.39,.78)}
 }
 return {sol:[len,water?1:gate||post?3:pike?.6:1.55],raccords:{gauche:[-len/2,0,0],droite:[len/2,0,0]},passage:gate?[2.48,h-.05]:null}
}
platform(ground,ground);
let width=ground,depth=ground;
function mark(x,z,h){flag(x,h,z,1.07+a*.104)}
function stand(x,z,h){box(P,x,.14+h/2,z,.86,h,.86);box(C,x,.15+h,z,1.02,.16,1.02);finial(x,.25+h,z)}
function estate(x,z,w,d,h,kind){
 let b=.36;box(P,x,.25,z,w+.33,.26,d+.3);steps(x,b,z+d/2,1.48);
 return hall(x,z,w,d,h,{b,kind})
}
function standPinnacle(x,y,z){lathe(C,x,y,z,[[0,.14],[.19,.12],[.73,.005]],5)}
function crossTop(x,y,z){box(G,x,y+.34,z,.074,.72,.083);box(G,x,y+.46,z,.42,.079,.084)}
function court(w,d){
 both(k=>{
  hall(k*w*.42,.46,w*.19,d,1.96+rise,{n:2});
  banner(k*w*.42,1.94,.46+d/2+.116)
 })
}
function stable(x,z,scale=1){
 const len=4.8*scale;
 box(E,x,1.16,z-1.11,len,2.04,.16);
 repeat(4,len+.12,(u,i)=>{
  box(B,x+u,1.18,z,.14,2.14,2.3);
  box(W,x+u,1.18,z+1.15,.16,2.15,.16);
  if(i<3){
   box('acajou',x+u+len/8,.63,z+1.13,len/4-.06,.94,.11);
   box('bois',x+u+len/8,1.03,z+1.13,len/4,.095,.15)
  }
 });
 roof(x,2.21,z,len+.22,2.36,.98,R,est?style:'pignon');
 for(let i=0;i<3;i++)cyl(Y,x+.88+i*.48,.14,z+1.8,.24,.63,10)
}
switch(plan){
 case 'logis':case 'maison':case 'chasse':case 'manoir':case 'nef':case 'hameau':case 'grange':case 'camp':{
  let h=1.96+rise+delta+(plan==='manoir'?.87:0),w=plan==='nef'?5.41:plan==='hameau'?3.02:3.78+delta;
  if(plan==='grange'){
   both(k=>{cyl(P,1.32*k,.14,-.27,1.1,2.53+rise,14);lathe(R,k*1.32,2.64+rise,-.27,[[0,1.24],[.14,1.23],[1.41,.03]],14);wallArch(k*1.32,.2,.83,.8,1.56,true)});bench(0,1.96);break
  }
  peak=hall(plan==='hameau'?-.96:0,-.55,w,plan==='nef'?3.85:3.07,h);
  if(plan==='hameau')hall(1.84,.93,1.84,2.63,h-.34);
  if(plan==='maison'){repeat(5,3.66,u=>box('ble',u,.29,2.35,.49,.3,1.46));}
  else if(plan==='chasse'){logs(2.42,1.62);tree(-2.41,1.92,2.5,0,true);both(k=>beam('blanc',[0,2.18,1.16],[k*.44,2.57,1.19],.077))}
  else if(plan==='nef')enclosure(0,0,6.17,5.86,.75);
  else if(plan==='manoir')tower(-2.04,-.43,.82,3.46+rise);
  else {tent(-1.3,1.64,1.74,1.13,T,1.82);jar(-1.53,1.63);jar(-.97,1.8,.14,.195,'cuivre');tree(2.49,-1.69,1.88,.14,nord)}
  if(plan==='camp'){repeat(4,4.87,(u,i)=>cyl(i%2?H:T,u,.14,2.63,.19,.49,9))}
  break
 }
 case 'capitale':case 'forum':case 'domaine':case 'ecole':{
  const cap=plan==='capitale',h=cap?3.1+rise:2.41+rise;
  peak=estate(0,-.77,4.23,3.14,h);
  if(sud||est||cap)arcade(0,.14,1.48,4.64,1.91+rise,4);
  if(cap||a>=3){
   if(sud){cyl(C,0,peak-.28,-.77,1.06,.53);peak=dome(0,peak+.19,-.77,1.13,style==='ottoman'?D:U)}
   else if(est)peak=spire(0,-.77,.84,1,peak-.41);
   else if(!steppe)peak=tower(-1.33,-.77,.74,peak+.15,'carre')
  }
  if(plan==='domaine'){
   if(id.startsWith('hojo'))both(k=>tower(k*2.39,1.53,.49,2.38,'creneau'));
   if(id.startsWith('oda'))both(k=>{target(k*2.11,1.78);target(k*1.52,2.14,.33)});
   if(id.startsWith('takeda'))both(k=>{enclosure(k*2.23,1.76,1.17,1.77,.68,B,1);cyl(Y,k*2.23,.14,1.5,.37,.77,9)});
   torii(0,2.29,2.75,2.38);banner(2.57,1.87,1.77);box(B,2.57,1.12,1.7,.085,2,.085)}
  else if(plan==='ecole'){both(k=>target(1.94*k,2.24));bench(0,2.22)}
  else{both(k=>{stand(2.48*k,2.39,1.04);tree(k*2.54,-2.16,2.35,.14,true)})}
  break
 }
 case 'champ':case 'oliviers':case 'eau':case 'paturage':case 'betail':{
  enclosure(0,0,6.26,6.12,.62);
  if(plan==='eau'){pond(-.44,0,4.9,5.51);repeat(7,2.2,u=>box(W,1.83+u,.46,1.12,.28,.13,1.09));tree(2.5,-1.84,2)}
  else if(plan==='oliviers'){repeat(3,5.9,u=>repeat(3,5.55,r=>tree(u,r,1.5+.09*a,.14)));}
  else if(plan==='champ'){
   repeat(10,5.66,(u,j)=>{
    box('fonce',u,.19,0,.5,.13,5.5);
    repeat(9,5.24,(r,i)=>{let H=.31+.23*sin(i*44+j*63)**2;box((j+a)%4?'ble':'vert',u,H/2+.23,r,.37,H,.45);if(j%2)beam(Y,[u,.24,r],[u+.09,H+.46,r],.068)})
   })
  }else{
   tent(0,-1.64,4,2.03,plan==='betail'?Y:T);pond(1.18,1.53,1.83,.71);
   for(let j=0;j<4;j++)cyl('ble',-1.55+.52*(j%2),.14,.36+Math.floor(j/2)*.6,.27,.68,9);
   if(id==='grassland')both(k=>tree(2.57*k,-1.32,2.27,.14,true))
  }
  break
 }
 case 'moulin':{
  let base=2.86+rise;
  if(sud||steppe||est){
   hall(-.69,-.74,3.36,2.99,base);pond(1.65,1.47,2.31,2.51);
   wheel(1.45,1.67,1.27,1.32,14);wheel(1.45,1.67,1.88,1.32,14);
   for(let j=0;j<14;j++)box(W,1.45+1.28*cos(ta*j/14),1.67+1.28*sin(ta*j/14),1.57,.18,.18,.79)
  }else{
   lathe(E,0,.14,-.53,[[0,1.57],[.28,1.58],[3.92+rise,1.09]],14);
   lathe(R,0,4+rise,-.53,[[0,1.47],[.16,1.47],[1.49,.026]],14);wallArch(0,.16,1.05,1,1.79,true);
   const y=3.67+rise;
   for(let j=0;j<4;j++){
    const u=j*pi/2+.57,p=(x,b)=>[x*cos(u)-b*sin(u),y+x*sin(u)+b*cos(u),1.18];
    beam(B,p(0,0),p(2.92,0),.125);beam('blanc',p(.76,.27),p(2.88,.27),.53,.056);
    for(let i=0;i<6;i++)beam(W,p(.76+i*.41,.02),p(.76+i*.41,.56),.05)
   }
   disk(G,0,y,1.18,.214,.38)
  }jar(-1.66,1.94,.14,.33,Y);break
 }
 case 'bois':case 'mine':case 'fosse':{
  hall(.11,-1.31,3.54,2.16,2.01+rise,{r:a===1?Y:R});
  if(plan==='bois'){
   logs(-1.74,1.64);bench(1.31,1.16,2.21);
   both(k=>tree(2.55*k,-1.89,2.38+rise,.14,true));
   if(a>1){disk(D,1.36,1.05,1.16,.5,.09);disk(G,1.36,1.05,1.21,.12,.08)}
  }else{
   crane(.61,1.29,2.69+rise);
   if(plan==='fosse'){for(let i=0;i<4;i++)cyl(i%2?O:'mortier',-1.48,.14+.082*i,1.27,1.24-.24*i,.092,9)}
   else{
    both(k=>box(D,-1.15+k*.42,.23,1.85,.075,.132,2.39));
    box(B,-1.15,.71,2.08,1.21,.66,1.09);both(k=>disk('bronze',-1.15+k*.42,.5,2.65,.23,.09,9));
    repeat(4,.98,(x,i)=>lathe(i%2?G:D,x-1.15,1.04,2.04,[[0,.22],[.2,.09]],6));
    if(c==='ot')box(B,-1.15,1.29,2.12,.26,.24,.26)
   }
  }break
 }
 case 'quai':{
  for(let i=0;i<17;i++)box(i%2?W:B,0,.29,-2.82+i*.34,5.86,.18,.32);
  both(k=>repeat(5,6.35,u=>cyl(B,k*2.74,0,u,.13,.8,9)));
  hall(-.7,-1.36,3.43,2.27,1.99+rise,{b:.4});
  crane(.77,1.46);crate(-2.02,.79,.38,.76);crate(-1.23,1.1,.38);crate(-1.94,1.61,.38);
  if(id==='harbor')tower(1.96,-1.39,.67,3.63);
  break
 }
 case 'marche':case 'fete':{
  stall(-1.46,-1.37,2.51,T);stall(1.36,-1.39,2.59,'rouge');
  stall(-1.65,1.32,2.24,'paille');stall(1.46,1.56,2.43,U);
  if(plan==='fete')torii(0,2.79,1.91,2.74);else{jar(0,.12,.14,.32);jar(-.54,.11)}
  break
 }
 case 'atelier':case 'forge':{
  hall(-.49,-1.25,3.88,2.63,2.24+rise);
  smith(1.81,-.32,3.45+rise);
  if(plan==='atelier'){wheel(-1.42,.97,2.08,.78);wheel(-1.42,.97,1.02,.78);box(B,-1.42,1.07,1.63,1.28,.25,1.08);beam(W,[-1.88,.93,1.53],[-.38,2.46,1.53],.16);crate(1.41,1.84)}
  else{bench(-1.58,1.71);box(D,-1.45,1.14,1.71,.56,.47,.38);box(D,-1.45,1.38,1.71,.98,.14,.41);cyl(B,.64,.14,2.02,.41,.76);disk(D,.64,1.09,2.02,.29,.12)}
  break
 }
 case 'tir':case 'caserne':case 'mercenaires':case 'ecurie':{
  if(plan==='ecurie'){stable(0,-.92);enclosure(0,0,6,5.36);pond(-1.57,1.95,1.86,.66)}
  else{
   if(plan==='mercenaires')both(k=>tent(1.38*k,-1.46,2.54,2.38,k<0?T:H,1.95+rise));
   else hall(0,-1.33,4.78,2.24,2.15+rise);
   if(plan==='tir'){
    repeat(3,4.92,u=>target(u,.75,.49));both(k=>box(C,1.8*k,.17,2.12,.07,.07,2.09))
   }else{
    both(k=>{box(W,k*1.73,.99,1.43,1.58,.133,.16);repeat(5,1.48,(u,i)=>{
     const x=k*1.73+u;beam(B,[x,.14,1.39],[x+.09,2.17,1.39],.057);
     lathe(D,x+.09,2.17,1.39,[[0,.08],[.34,.005]],6);
     if(i%2===0){disk(i===2?L:T,x,.88,1.59,.316,.12);disk(G,x,.88,1.69,.13,.12)}
    })})
   }
  }break
 }
 case 'tour':{
  peak=tower(0,0,1.12,4.26+rise*1.88,id==='tower-house'?'carre':a===1?'bois':id==='fortified-outpost'?'creneau':'tour');
  flag(0,peak,0);banner(0,3.42,1.17);
  if(id==='toll-outpost')box(W,0,.77,1.48,2.65,.19,.58);
  break
 }
 case 'fort':case 'donjon':case 'citadelle':case 'portes':{
  const size=big?3.41:2.23,high=big?3.99:2.93;
  if(plan!=='portes'){
   if(est)spire(0,-.56,1.49,big?4:3);
   else{peak=hall(0,-.69,size*1.22,size*1.01,high+1+rise,{square:true});flag(0,peak,-.69)}
  }else{box(P,0,high+.58,0,size*1.79,1.47,1.96);roof(0,high+1.31,0,6,2.23,1.38,R,est?style:'croupe');banner(0,high+1.24,1.03)}
  both(k=>{
   if(plan!=='portes'){
    box(P,size*k,1.31,0,.39,2.45,2*size);box(E,k*(size/2+.51),1.31,size,size-1.02,2.45,.49);
    repeat(ceil(size*2/.54),size*2,u=>box(E,size*k,2.74,u,.45,.44,.28))
   }
   both(t=>{
    let h=t>0?high+rise+.09*v:high+.5;
    tower(k*size,t*size*(plan==='portes'?.36:1),big?.83:.62,h,(v===2||id==='wooden-fortress')?'bois':id==='kremlin'||v===3?'fleche':a>=4?'tour':'creneau')
   })
  });
  if(id==='the-white-tower'){
   both(k=>both(j=>tower(k*1.67,j*1.34-.72,.52,6.24,'carre')));
   banner(0,4.46,1.11,.69,1.17)
  }
  if(plan!=='portes'){
   box(B,0,2.37,size,2.17,.41,.54);banner(0,2.56,size+.32);
   both(k=>box(B,k*.92,1.12,size,.16,2.16,.63))
  }break
 }
 case 'citerne':case 'aqueduc':{
  pond(0,.38,ground*.67,ground*.56);
  if(plan==='aqueduc'){arcade(0,.14,-2.83,7.14,3.38,5);arcade(0,3.63,-2.83,7.14,1.72,7)}
  else{arcade(0,.14,-1.66,4.36,1.94,4);roof(0,2.31,-1.66,4.54,.84,.42)}
  cyl(P,0,.14,.31,.3,.86);lathe(C,0,.97,.31,[[0,.37],[.23,1.03],[.34,1.02]],16);cyl('eau',0,1.31,.31,.92,.01);break
 }
 case 'pierres':case 'runes':case 'bassin':case 'jardin':{
  if(plan==='bassin'||id==='meditation-gardens')pond(0,0,ground*.54,ground*.5);
  for(let j=0;j<8;j++){
   let x=ground*.35*sin(ta*j/8),z=ground*.35*cos(ta*j/8);
   if(id==='deer-stones'||plan==='runes'){stand(x,z,1.37+.52*sin(j));banner(x,1.12+.32*sin(j),z+.454,.33,.48)}
   else if(j!==0)tree(x,z,1.92+rise,.14,plan==='bassin')
  }
  if(id==='the-silver-tree'){cyl(P,0,.14,0,.27,4.47);for(let j=0;j<9;j++){let x=sin(j*3.86),z=cos(j*3.86);beam(P,[0,1.9+.18*j,0],[1.67*x,3.6+.24*j,1.67*z],.17);finial(1.67*x,3.6+.24*j,1.67*z)}}
  else if(id==='sword-hunt-statue'){stand(0,0,1.42);box(D,0,3.05,0,.39,3.67,.31);box(G,0,4.34,0,1.75,.18,.43)}
  else if(id==='spirit-way')repeat(4,7.33,u=>torii(0,u,2.19,2.41));
  else if(id!=='meditation-gardens'){
   for(let i=0;i<6;i++)lathe(i%2?P:'mortier',0,.14+i*.36,0,[[0,1.52-i*.21],[.39,1.34-i*.21]],9);
   flag(0,2.36,0,1.83);if(id==='relic-ovoo'){both(k=>{cyl(G,k*.87,.14,1.54,.18,1.17,8);finial(k*.87,1.28,1.54)});box(G,0,1.24,1.54,1.92,.16,.28);banner(0,1.29,1.71)}
  }break
 }
 default:monument()
}
function monument(){
const t=big?3.47:2.34,bH=big?3.42:2.49,n=big?6:4,extra=(seed%13)*.045;
 switch(plan){
 case 'mosquee':case 'grandeMosquee':case 'basilique':{
  if(style==='banco'){
   const ht=big?4.5:2.8;
   hall(0,-.55,t*1.81,t*1.44,ht-.68,{square:true});
   const z=t*.59;
   repeat(9,t*1.87,(u,j)=>{
    let hi=ht+(j%4===0?1.69:j%2?.28:.64),r=j%4===0?.479:.213;
    function pt(k,y,width){return [u+k*width,y,z+width]}
    box(E,u,hi*.5+.14,z,1.34*r,hi,1.38*r);
    both(k=>beam(E,[u+k*r*.67,.15,z+.41],[u+k*r*.36,hi,z+.32],r*.69,.51));
    for(let b=.74;b<hi-.2;b+=.55)box(B,u,b,z+.35,.105,.115,1.19);
    lathe(E,u,hi+.09,z,[[0,r],[.47,r*.4]],5);finial(u,hi+.54,z,.072)
   });
   repeat(8,t*1.87,(u,j)=>wallArch(u,.16,z-.13,.44,1.72,true));
   both(k=>repeat(6,t*1.25,u=>{
    beam(E,[k*t,.135,u-.58],[k*t*.91,ht-.48,u-.58],.35,.27);
    for(let j=0;j<4;j++)box(B,k*(t+.12),.96+j*.62,u-.58,.85,.1,.1)
   }));
   if(big){both(k=>tower(k*t*.78,-t*.86,.52,4.35,'creneau'));arcade(0,.14,3.55,6.17,1.98,6)}
   break
  }
  const r=t*.79,top=bH+rise;
  hall(0,-.52,t*1.72,t*1.55,top,{flat:true,square:true});
  cyl(E,0,top+.13,-.52,r,.63,20);
  cyl(T,0,top+.54,-.52,r*1.04,.14,20);
  peak=dome(0,top+.71,-.52,r,style==='ottoman'?D:style==='romain'?R:U);
  both(k=>{
   tower(t*k,-t*.86,big?.41:.29,top+2.17+extra,plan==='basilique'?'fleche':'minaret');
   if(wonder&&id!=='great-mosque'&&id!=='prayer-hall-of-uqba')tower(t*k,t*.87,.37,top+1.67,'minaret');
   if(big)both(u=>dome(t*k*.71,top+.15,-.52+t*u*.6,.82,R));
  });
  const zz=t*.79+.4;
  arcade(0,.14,zz,1.64*t,1.95+rise,n);
  repeat(n,t*1.64,u=>dome(u,2.4+rise,zz,.42,style==='ottoman'?D:U,'romain'));
  
  break
 }
 case 'cathedrale':case 'eglise':case 'abbaye':{
  const y=estate(0,-.55,t*1.09,t*1.83,bH+rise+.54,'pignon');
  both(k=>{hall(k*t*.62,-.72,t*.59,t*1.44,bH*.63,{kind:'croupe'});if(big||id==='monastery')tower(k*t*.49,t*.63,t*.219,bH+rise+1.52+extra,id==='notre-dame'?'creneau':'fleche')});
  disk(C,0,bH+.04,t*.915-.51,.74,.12);disk('vitre',0,bH+.04,t*.915-.43,.61,.09);
  for(let j=0;j<12;j++)beam(G,[0,bH+.04,t*.915-.35],[.61*cos(j*pi/6),bH+.04+.61*sin(j*pi/6),t*.915-.35],.045);
  crossTop(0,y,-.55);
  if(plan==='cathedrale'){
   both(k=>repeat(4,4.77,u=>{
    const X=k*3.59;
    box(P,X,1.85,u-1.42,.41,3.43,.41);
    beam(C,[X,3.43,u-1.42],[k*1.77,4.38,u-1.42],.24,.18);
    lathe(R,X,3.55,u-1.42,[[0,.32],[.92,.025]],6);
    finial(X,4.46,u-1.42,.078)
   }));
   if(id==='notre-dame')both(k=>{
    const x=k*t*.49;box(P,x,5.64,2.14,1.57,2.08,1.54);
    repeat(3,1.43,u=>wallArch(x+u,5.29,2.93,.275,1.22));
    box(C,x,6.69,2.14,1.81,.16,1.72);
    both(j=>standPinnacle(x+j*.66,6.73,2.82))
   })
  }
  if(id==='dreki-stave-church')for(let j=0;j<3;j++)roof(0,y+j*.67,-.55,2.36-j*.59,2.21-j*.63,.86,R,'halle');
  break
 }
 case 'college':case 'academie':case 'palais':case 'cour':case 'imperial':{
  const w=t*1.72+extra,d=t*.89+.45,h=bH+rise+.43;
  peak=estate(0,-t*.51,w,d,h);
  court(t*2.15,t*1.08);arcade(0,.14,d*.5-t*.51+.64,t*1.51,2.23+rise,n);
  if(plan==='imperial'||est&&big){spire(0,-t*.51,1.37,2+Number(wonder),peak-.32);torii(0,t*.84,2.86,2.56)}
  else if(sud){
   dome(0,peak-.22,-t*.51,1.46,style==='romain'?R:U);
   if(plan==='academie'||style==='bulbe')both(k=>tower(k*t*.93,-t*.88,.28,5.1+rise+extra,'minaret'))
  }else if(plan==='palais'||wonder){
   both(k=>tower(k*t*.68,-t*.44,.79,4.83+rise+extra,v%2?'carre':'fleche'));
   tower(0,-t*.53,1.04,peak+.59,'carre')
  }
  if(id==='wynguard-palace'){both(k=>{tower(k*3.13,2.63,.69,3.81,'fleche');banner(k*3.13,3.43,3.36)});target(0,3.44)}
  if(id==='guardian-of-scotland'){stand(0,2.32,2.76);disk(T,0,2.28,2.79,.58,.12)}
  else if(!est&&plan!=='cour'){pond(0,t*.59,t*.53,t*.62);cyl(C,0,.16,t*.59,.15,.86);finial(0,1.02,t*.59)}
  else if(plan==='cour'){tent(0,2.47,2.13,1.21,T);bench(0,2.46)}
  if(big)both(k=>tree(k*1.78,2.63,2.22,.14,true));
  break
 }
 case 'pagode':case 'pyramide':case 'sanctuaire':case 'temple':case 'ile':{
  if(plan==='ile'){pond(0,0,8.85,8.85);torii(0,2.46,4.38,4.41);box(B,0,.44,0,1.78,.23,8.57);spire(0,-1.62,1.49,3,.54);break}
  if(plan==='pagode'||plan==='pyramide'){spire(0,0,1.72,plan==='pagode'?3:a+2);wallArch(0,.15,1.78,.82,1.27,true);if(big)both(k=>spire(3.21*k,id==='pagoda-forest'?1.61:-.91,.73,id==='pagoda-forest'?3:1))}
  else if(est){
   peak=estate(0,-1.12,t*1.63,t*.99,bH);
   roof(0,peak-.27,-1.12,t*1.24,t*.68,1.26,R,'courbe');
   if(id==='buddhist-temple'||id==='shaolin-monastery'){
     both(k=>spire(k*t*.71,t*.36,.59,big?3:2));arcade(0,.14,t*.81,2.79,1.86,2)
   }else torii(0,t*.72,2.34,2.03);
   if(id==='temple-of-the-sun'){disk(G,0,peak+1.01,-1.12,.88,.18,24);disk('rouge',0,peak+1.01,-1,.58,.13,20)}
   both(k=>stand(t*.79*k,t*.66,1.38))
  }else{
   hall(0,0,5.34,5.46,3.54);tower(0,0,.91,6.58,'carre');both(k=>stand(2.46*k,3.47,1.83))
  }break
 }
 case 'tente':case 'campRoyal':case 'stupa':{
  if(plan==='stupa'){
   for(let j=0;j<4;j++)cyl(j%2?P:C,0,.14+j*.36,0,3.26-.29*j,.39,8);
   dome(0,1.51,0,2.42,C,'romain');for(let j=0;j<10;j++)cyl(j%2?G:H,0,3.51+j*.3,0,.97-.082*j,.32,10);finial(0,6.52,0,.37);
   both(k=>both(l=>stand(k*3.34,l*3.34,1.8)))
  }else{
   hall(0,-.79,t*1.43,t*1.47,2.36+rise,{m:id==='golden-tent'?Y:E});
   if(big)both(k=>{hall(k*2.59,2.04,2,2,1.92);mark(k*3.82,-2.16,.14);box(B,k*3.82,1.36,-2.16,.11,2.46,.11)});
   if(id==='golden-tent')torii(0,2.01,2.54,2.32)
  }break
 }
 case 'horloge':case 'vigie':{
  const h=5.1+extra+rise;
  hall(0,-.79,6.46,3.22,2.95);
  if(est)spire(0,-.7,1.64,4,1.8);
  else peak=tower(0,-.83,1.66,h+1.2,id==='tower-of-victory'?'minaret':'fleche');
  if(id==='istanbul-observatory'){
   cyl(P,0,.14,2.23,1.09,1.93,16);cyl(U,0,2.04,2.23,1.26,.14,16);
   for(let j=0;j<3;j++)local(0,3.19,2.23,j*pi/3,()=>{for(let i=0;i<24;i++){let p=u=>[1.13*cos(ta*u/24),1.13*sin(ta*u/24),0];beam(G,p(i),p(i+1),.064)}});disk(G,0,3.19,2.23,.38,.53)
  }else if(id==='astronomical-clocktower'){disk(B,0,4.43,1.17,1.24,.4);disk(G,0,4.43,1.41,1.08,.14);disk(N,0,4.43,1.49,.94,.06);wheel(0,4.43,1.53,.91,12);beam(C,[0,4.43,1.72],[.48,5.02,1.72],.085)}
  else both(k=>tower(k*2.61,1.29,.82,3.12+v*.17,'carre'));break
 }
 case 'comptoir':case 'garnison':case 'arsenal':case 'vignoble':case 'carriere':case 'haras':{
  peak=estate(0,-1.91,6.42,3.31,3+rise+extra);
  if(plan==='comptoir'){both(k=>stall(k*2.18,1.36,3.23,k<0?T:Y));arcade(0,.14,3.56,7.88,2.25,6)}
  if(plan==='garnison'){both(k=>{tower(3.44*k,.34,.86,4.44,'carre');target(k*1.63,2.27)});bench(0,1.51)}
  if(plan==='arsenal'){smith(-2.39,1.22,5.62);crane(1.47,1.53);wheel(-.26,1.01,2.14,.86);crate(2.3,3.36)}
  if(plan==='vignoble'){both(k=>repeat(4,3.16,u=>{cyl(B,k*2.73,.14,u+2,.36,.91);cyl(G,k*2.73,.36,u+2,.38,.06);jar(k*1.62,u+2,.14,.36)}));tent(0,1.53,2.03,1.48)}
  if(plan==='carriere'){crane(1.61,1.43);for(let j=0;j<5;j++)box(j%2?P:E,-1.95,.36+j*.43,1.74,3.34-.36*j,.46,2.76-.38*j)}
  if(plan==='haras'){stable(0,1.57,1.23);enclosure(0,0,8.52,8.67)}
  break
 }
 case 'piste':{
  for(let j=0;j<24;j++)local(3.3*sin(ta*j/24),.14,3.34*cos(ta*j/24),-ta*j/24,()=>{
   for(let i=0;i<3;i++)box(i%2?P:C,0,.21+i*.33,i*.31,1.12,.4,.32)
  });
  both(k=>stand(0,k*2.2,1.39));box('mortier',0,.32,0,.6,.36,4.18);tent(0,-3.39,2.82,1.56,T,3.05);break
 }
 default:throw Error('Plan inconnu '+plan)
 }
}
if(!linear){
 const s=ground/2;
 const flat=['champ','eau','oliviers','paturage','betail','quai','tour','ile','piste','pierres','bassin','jardin','runes'].includes(plan);
 if(flat&&plan!=='tour'){
  const location=s-.59;
  if(a>=2)crate(location,-location,.16,.44);
  if(a>=3){crate(location,-location+.5,.16,.45);jar(location,-location,.61,.151,T)}
  if(a>=4)tent(location-.49,-location+.16,1.68,.78,T,1.7)
 }
 if(!flat){
  if(a>=2){for(let j=0;j<4;j++)box(j%2?P:'mortier',0,.166,s-.21-j*.316,1.25+.045*q,.04,.281)}
  if(a>=3)both(k=>{cyl(B,k*(s-.47),.14,s-.42,.066,1.48,7);box('braise',k*(s-.47),1.65,s-.42,.21,.33,.21);box(D,k*(s-.47),1.85,s-.42,.29,.12,.29)});
  if(a===4){both(k=>{jar(k*(s-.92),s-.48,.14,.19,U);lathe('if',k*(s-.92),.44,s-.48,[[0,.19],[.24,.24],[.72,.026]],9)})}
 }
 const x=-s+.31,z=plan==='tour'?.12:s-.28,h=1.23+.176*a+delta;
 cyl(B,x,.14,z,.049,h,8);flag(x,h+.14,z,1.01+a*.108);
 if(a>=2){cyl(P,x,.14,z,.175,.44,7);banner(x,h+.02,z+.08,.39,.66)}
 if(a>=3)box(T,x,.69,z,.22,.11,.21);
 if(a===4)finial(x,h+1.59,z,.073);
 if(big){
  const count=3+seed%5;
  repeat(count,ground*.75,(u,j)=>{if(abs(u)>.66){box(P,u,.24,-s+.28,.62,.22,.47);cyl(j%2?G:U,u,.35,-s+.28,.16,.3+.11*v,8)}});
  both(k=>{box(T,k*(s-.16),.172,0,.13,.066,ground-.3);box(H,k*(s-.29),.175,0,.067,.067,ground-.47)})
 }
}
return {sol:[width,depth],raccords:plan==='quai'?{terre:[0,0,-ground/2],eau:[0,0,ground/2]}:{entree:[0,0,depth/2]}}
}
const info=parcel();
if(!pos.length||!mat.includes(0))throw Error('Modèle incomplet '+id);
return {pos,nor,col,tex,idx,mat,minima,maxima,info,plan,style}
}
if(typeof module!=='undefined')module.exports=edifice;
