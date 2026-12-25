const $=id=>document.getElementById(id);
const families={all:'Tous les rôles',civ:'Civils',mer:'Marins',inf:'Infanterie',tir:'Tireurs',cav:'Cavalerie',foi:'Religieux',siege:'Servants de siège'};
const peoples={OT:'Ottomans',FR:'Français',GE:'Germains'};
const roman=['','I','II','III','IV'];
const clean=s=>s.toLowerCase().normalize('NFD').replace(/[\u0300-\u036f]/g,'').replaceAll('ı','i');
const fmt=n=>n.toLocaleString('fr-FR');
let selected=units.find(r=>r.code===location.hash.slice(1))||units.find(r=>r.code==='OT51_A4')||units[0];
let civ=selected.civ,age=selected.age,view=null,interactive=false,serial=0;
$('totals').textContent=new Set(units.map(r=>r.id)).size+' rôles  ·  '+units.length+' tenues  ·  4 âges';
for(const [id,title] of Object.entries(families))$('family').add(new Option(title,id));
function status(message){
 $('info').textContent=message;
}
async function preview(){
 const id=++serial,r=selected;
 $('scene').hidden=$('controls').hidden=true;
 $('photo').hidden=false;
 $('rotate').textContent=interactive?'Voir le rendu':'Voir en 3D';
 if(!interactive){
  status(fmt(r.triangles)+' triangles · '+(r.monture?'Monture séparée · ':'')+'Disponible dès l’âge '+roman[r.debut]);
  return;
 }
 status('Chargement du modèle…');
 try{
  const parts=await Promise.all([model(r.code),...(r.monture?[model(r.civ+r.age+'_'+r.monture)]:[])]);
  if(serial!==id)return;
  $('scene').hidden=$('controls').hidden=false;
  $('photo').hidden=true;
  view??=makeView($('scene'));
  view.show(parts);
  status('Glisser pour tourner · Molette pour zoomer · Maj + glisser pour déplacer');
 }catch(e){
  if(serial!==id)return;
  console.error(e);interactive=false;preview();
  status('Vue 3D indisponible. Ouvre la galerie décompressée dans un navigateur récent compatible WebGL 2.');
 }
}
function select(r,scroll=false){
 selected=r;
 $('panel').hidden=false;
 const base='GLB/'+r.civ+'/'+r.age+'/';
 $('name').textContent=r.nom;
 $('category').textContent=families[r.famille]+' · '+r.code;
 $('photo').src=$('png').href='Planches/'+r.code+'.png';
 $('photo').alt=r.nom;
 $('mesh').href=base+r.code+'.glb';
 $('horse').hidden=!r.monture;
 $('horse').href=base+r.monture+'.glb';
 $('blend').href='Blender/'+r.civ+'_Age'+r.age+'.blend';
 $('versions').replaceChildren();
 for(let n=1;n<5;n++){
  const b=document.createElement('button');
  b.textContent='Âge '+roman[n];b.disabled=n<r.debut;
  b.setAttribute('aria-pressed',n===age);
  b.onclick=()=>{age=n;$('new').checked=false;refresh(r.id)};
  $('versions').append(b);
 }
 for(const b of $('cards').children)b.setAttribute('aria-pressed',b.dataset.id===r.id);
 try{history.replaceState(null,'','#'+r.code)}catch{}
 preview();
 if(scroll&&innerWidth<=850)$('panel').scrollIntoView({block:'start'});
}
function refresh(id){
 document.documentElement.style.setProperty('--accent',{OT:'#8d302c',FR:'#244d83',GE:'#84520d'}[civ]);
 for(const b of $('civs').children)b.setAttribute('aria-pressed',b.dataset.c===civ);
 for(const b of $('ages').querySelectorAll('button'))b.setAttribute('aria-pressed',Number(b.dataset.age)===age);
 const query=clean($('query').value.trim()),fam=$('family').value;
 const all=units.filter(x=>x.civ===civ&&x.age===age);
 const found=all.filter(x=>(fam==='all'||x.famille===fam)&&(!$('new').checked||x.debut===age)&&clean([x.nom,x.code,x.objet,x.coupe].join(' ')).includes(query));
 $('counts').textContent=peoples[civ]+' · Âge '+roman[age]+'   /   '+found.length+' sur '+all.length;
 $('cards').replaceChildren();
 for(const r of found){
  const b=document.createElement('button');
  b.className='card';b.dataset.id=r.id;
  const pic=new Image();pic.loading='lazy';pic.src='Planches/'+r.code+'.png';pic.alt='';
  const caption=document.createElement('small');caption.textContent=families[r.famille]+' · '+r.id;
  const title=document.createElement('strong');title.textContent=r.nom;
  b.append(pic,caption,title);b.onclick=()=>select(r,true);
  $('cards').append(b);
 }
 if(found.length)select(found.find(x=>x.id===id)||found[0]);
 else{
  $('panel').hidden=true;
  const button=document.createElement('button');button.textContent='Aucun résultat · Effacer les filtres';
  button.onclick=()=>{$('family').value='all';$('query').value='';$('new').checked=false;refresh()};
  $('cards').append(button);
 }
}
for(const b of $('civs').children)b.onclick=()=>{
 civ=b.dataset.c;$('query').value='';refresh({OT:'OT51',FR:'FR40',GE:'GE47'}[civ]);
};
for(const b of $('ages').querySelectorAll('button'))b.onclick=()=>{age=Number(b.dataset.age);refresh(selected.id)};
for(const key of ['family','query','new'])$(key).oninput=()=>refresh(selected.id);
$('rotate').onclick=()=>{interactive=!interactive;preview()};
$('reset').onclick=()=>view.reset();
$('minus').onclick=()=>view.magnify(.8);
$('plus').onclick=()=>view.magnify(1.25);
refresh(selected.id);
