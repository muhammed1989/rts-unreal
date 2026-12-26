'use strict';
const $=id=>document.getElementById(id),R=['','I','II','III','IV'],A=['','Sombre','Féodal','Châteaux','Impérial'],Civ=atlasBat.civilisations;
const codes=Object.keys(Civ).sort((a,b)=>Civ[a].nom.localeCompare(Civ[b].nom,'fr'));
const clean=s=>s.normalize('NFD').replace(/\p{Diacritic}/gu,'').replace(/[^a-z0-9]/gi,'').toLowerCase();
const params=new URLSearchParams(location.search);
let c=codes.includes(params.get('c'))?params.get('c'):'ot',age=[1,2,3,4].includes(+params.get('a'))?+params.get('a'):4,key=params.get('id')||'azure-mosque',family='Tous',team=1;
const off=document.createElement('canvas');off.width=290;off.height=200;
let preview,small;
try{preview=moteur($('scene'));small=moteur(off,true)}catch(e){$('error').hidden=false;console.error(e)}
const btn=(text,handler,active=false)=>{const b=document.createElement('button');b.textContent=text;b.onclick=handler;b.classList.toggle('active',active);b.setAttribute('aria-pressed',active);return b};
const names=['Turquoise','Rouge','Bleu','Or','Vert','Violet','Orange','Rose'];
const opts=$('civil');
for(const k of codes)opts.add(new Option(Civ[k].nom,k));
opts.value=c;
const picker=()=>{document.querySelectorAll('#team button').forEach(x=>x.remove());atlasBat.equipes.forEach((v,i)=>{
 const b=btn('',()=>{team=i;preview?.teinte(v);small?.teinte(v);picker();render(false)},team===i);
 b.title=names[i];b.setAttribute('aria-label',names[i]);b.style.background='#'+v;$('team').appendChild(b)
})};
const fmt=x=>x.toLocaleString('fr-FR',{maximumFractionDigits:2});
const mesh=(x,k=c,a=age)=>edifice(k,x.id,a,x,Civ[k].teintes);
const generic=new Set('capital-town-center house mill farm lumber-camp mining-camp barracks dock outpost palisade palisade-gate town-center market archery-range stable blacksmith stone-wall stone-wall-gate stone-wall-tower siege-workshop monastery keep university mosque madrasa prayer-tent'.split(' '));
const group=x=>generic.has(x.id)?'Génériques':['Monument','Merveille','Progression'].includes(x.famille)?'Monuments':'Spécifiques';
const selected=()=>Civ[c].batiments.find(x=>x.id===key);
let thumbs;
function detail(x,scroll=false){
 if(!x)return;
 key=x.id;
 const v=x.variantes.find(v=>v.age===age);
 $('category').textContent=Civ[c].nom+' · '+R[age]+' / '+x.famille;
 $('name').textContent=x.nom;
 $('base').textContent=v.sol.map(fmt).join(' × ')+' m';
 $('height').textContent=fmt(v.dimensions[1])+' m';
 $('tri').textContent=fmt(v.triangles);
 $('glb').href=v.fichier;
 $('glb').download=v.code+'.glb';
 $('info').textContent='Dès le '+R[x.age]+' · '+x.statut+'. '+x.condition;
 $('variants').innerHTML='<span class="label">Comparer les âges &nbsp;</span>';
 for(let a=1;a<=4;a++){
  const b=btn(R[a],()=>{age=a;$('mode').value='cumul';render()},a===age);
  b.disabled=a<x.age;b.title=b.disabled?'Indisponible à cet âge':atlasBat.ages[a-1];$('variants').appendChild(b)
 }
 const g=mesh(x);if(g.idx.length!==v.triangles*3)throw Error('Géométrie inattendue '+key);
 preview?.upload(g);
 document.querySelectorAll('.tile').forEach(b=>{b.classList.toggle('active',b.dataset.id===key);b.setAttribute('aria-pressed',b.dataset.id===key)});
 document.title=x.nom+' · '+Civ[c].nom+' '+R[age]+' | Architecture';
 if(scroll&&innerWidth<=920)$('ages').scrollIntoView({block:'start',behavior:'smooth'});
}
function render(refresh=true){
 const civ=Civ[c],q=clean($('find').value),fresh=$('mode').value==='nouveau';
 $('listtitle').textContent=civ.nom;
 $('style').textContent=peuples[c][7]+'.';
 $('ages').replaceChildren();$('filters').replaceChildren();
 for(let a=1;a<=4;a++){
  const b=btn('',()=>{age=a;render()},age===a);
  b.innerHTML='<b>'+R[a]+'</b>'+A[a];$('ages').appendChild(b)
 }
 for(let f of ['Tous','Génériques','Spécifiques','Monuments'])$('filters').appendChild(btn(f,()=>{family=f;render()},f===family));
 const pool=civ.batiments.filter(x=>fresh?x.age===age:x.age<=age);
 const rows=pool.filter(x=>(family==='Tous'||family===group(x))&&(!q||clean([x.nom,x.id,x.famille,x.statut].join(' ')).includes(q)));
 $('count').textContent=rows.length+' sur '+pool.length;
 $('grid').replaceChildren();
 const current=rows.find(x=>x.id===key)||rows[0];
 if(thumbs)thumbs.disconnect();
 if(!rows.length){
  $('grid').innerHTML='<p class="empty">Aucun bâtiment dans ce filtre. La maquette montre un bâtiment disponible à cet âge.</p>';
  $('grid').appendChild(btn('Tout afficher',()=>{family='Tous';$('find').value='';$('mode').value='cumul';render()}));
  detail(pool.find(x=>x.id===key)||pool[0]);return
 }
 const byId=new Map(rows.map(x=>[x.id,x]));
 thumbs=new IntersectionObserver(items=>{
  for(const entry of items)if(entry.isIntersecting&&entry.target.isConnected&&small){
   let tile=entry.target;const x=byId.get(tile.dataset.id);if(!x)continue;
   small.upload(mesh(x));tile.querySelector('canvas').getContext('2d').drawImage(off,0,0);
   thumbs.unobserve(tile)
  }
 },{rootMargin:'80px'});
 for(const x of rows){
  const button=btn('',()=>detail(x,true),x===current);button.classList.add('tile');button.dataset.id=x.id;
  button.innerHTML='<em>'+R[x.age]+'</em><canvas width="290" height="200"></canvas><b>'+x.nom+'</b><small>'+x.famille+'</small>';
  $('grid').appendChild(button);thumbs.observe(button)
 }
 if(refresh)detail(current)
}
opts.onchange=()=>{c=opts.value;$('find').value='';family='Tous';render()};
$('find').oninput=()=>render();$('mode').onchange=()=>render();
$('reset').onclick=()=>preview?.change(-.55,.49,1);
$('plan').onclick=()=>preview?.change(0,1.54,1);
$('front').onclick=()=>preview?.change(0,.085,1);
$('plus').onclick=()=>preview?.scale(1.19);$('minus').onclick=()=>preview?.scale(.84);
if(selected()&&selected().age>age)age=selected().age;
picker();render();
