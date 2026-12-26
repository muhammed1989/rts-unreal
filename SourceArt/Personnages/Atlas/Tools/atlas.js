"use strict";
const $=id=>document.getElementById(id),D=JSON.parse($('data').textContent),P=D.peuples;
const R=['','I','II','III','IV'],A=['Tous les âges',...D.ages],short=['Ensemble','Sombre','Féodal','Châteaux','Impérial'];
const L=Object.keys(P).sort((a,b)=>P[a].nom.localeCompare(P[b].nom,'fr'));
const clean=s=>String(s).normalize('NFD').replace(/\p{Diacritic}/gu,'').replace(/[^a-z0-9]/gi,'').toLowerCase();
const escapeHTML=s=>String(s).replaceAll('&','&amp;').replaceAll('<','&lt;').replaceAll('>','&gt;').replaceAll('"','&quot;');
let age=1,selected=[],ticket=0,scene,opened,showing=false;
const svg=kind=>'<svg viewBox="0 0 30 30" fill="none" stroke="currentColor" stroke-width="1.7" stroke-linejoin="round">'+(kind==='Bâtiment'?'<path d="M3 27h24M5 26V13l-2-2V4h5v4h4V4h6v4h4V4h5v7l-2 2v13M5 14h20M12 27v-6a3 3 0 0 1 6 0v6"/>':'<path d="m4 3 5 2 15 16-3 3L5 8ZM16 25l9-9m-4 5 5 5M18 10l4-5 5-2-2 5-5 5M10 15l-5 6 3 3 5-6M4 16l9 9m-5-4-5 6"/>')+'</svg>';
$('links').innerHTML=D.sources.map((v,i)=>'<a target="_blank" rel="noopener" href="'+v+'">'+[...D.ages,'Répertoire officiel','AoE4 World · dépôt','Tables publiques'][i]+' ↗</a>').join('');
$('civ').innerHTML='<option value="base">Générique · les quatre âges</option><option value="all">Comparer les 25 civilisations</option><optgroup label="Civilisations et variantes">'+L.map(c=>'<option value="'+c+'">'+P[c].nom+'</option>').join('')+'</optgroup>';
const scope=x=>!age||x.age===age||$('cumul').checked&&x.age<age;
function choose(c,a=age,keep=false){
 $('civ').value=c;age=a;
 if(!keep){$('query').value='';$('what').value='';$('cumul').checked=false}
 render();window.scrollTo(0,0)
}
const action=(text,cmd,cls='linkbtn')=>'<button class="'+cls+'" onclick="'+cmd+'">'+text+'</button>';
const enter=(c,title,a=age)=>action(title,"choose('"+c+"',"+a+")");
const groups=(arr,fn)=>arr.reduce((m,x)=>{const k=fn(x);(m[k]??=[]).push(x);return m},{});
const reg=key=>key.split('_')[0].toLowerCase();
const imageTag=(key,alt,cls='')=>'<img loading="lazy" class="'+cls+'" src="Planches/'+key+'.png" alt="'+escapeHTML(alt)+'">';
function add(r,c){
 const keys=r.études||[r.modèle];
 const key=keys.filter(k=>Number(k.at(-1))<=(age||4)).at(-1)||keys[0];
 return [selected.push({r,c,keys,key})-1,key]
}
function row(x,c){
 let thumb='',status='';
 if(x.type==='Bâtiment'&&x.famille!=='Mécanique'&&P[c]){
  const href='../Architecture/Galerie.html?c='+c+'&a='+(age||x.age)+'&id='+x.id;
  thumb='<a class="mini" aria-label="Maquette 3D '+escapeHTML(x.nom)+'" href="'+href+'">'+svg('Bâtiment')+'<span>3D ↗</span></a>'
 }
 if(x.modèle){
  const [i,key]=add(x,c);
  thumb='<button class="mini" aria-label="Étude 3D '+escapeHTML(x.nom)+'" onclick="openArt('+i+')">'+imageTag(key,'')+'<span>3D ↗</span></button>'
 }
 if(x.statut&&x.statut!=='Générique'&&!['Monument','Merveille'].includes(x.famille))
 status='<span class="tag '+(['Anticipé','Décalé','Expérience'].includes(x.statut)?'warn':'')+'">'+x.statut+'</span>';
 return '<div class="row"><span class="r">'+R[x.age]+'</span><div><strong>'+escapeHTML(x.nom)+'</strong>'+status+
 (x.origine?'<p class="where">'+escapeHTML(x.origine)+'</p>':'')+(x.accès?'<p>'+escapeHTML(x.accès)+'</p>':'')+'</div>'+thumb+'</div>'
}
function columns(arr,c){
 return '<div class="columns">'+['Bâtiment','Unité'].map(kind=>{
  let rows=arr.filter(x=>x.type===kind);
  if(!rows.length)return '';
  let html='<div class="col"><h3>'+svg(kind)+kind+'s <b>'+rows.length+'</b></h3>';
  for(const [a,items] of Object.entries(groups(rows,x=>x.age))){
   if(!age||$('cumul').checked)html+='<div class="group">'+R[a]+' · '+A[a]+'</div>';
   for(const [family,part] of Object.entries(groups(items,x=>x.famille||''))){
    if(family)html+='<div class="group">'+family+'</div>';
    html+=part.map(x=>row(x,c)).join('')
   }
  }
  return html+'</div>'
 }).join('')+'</div>'
}
function browse(c,base=false){
 const search=clean($('query').value),what=$('what').value;
 let d=P[c],arr=base?D.générique:d.entrees;
 return arr.filter(x=>scope(x)&&(!what||what===x.type+'s'||what==='Monuments'&&['Monument','Merveille','Progression'].includes(x.famille)||what==='Spécificités'&&x.statut!=='Générique'||what==='Galerie 3D'&&x.modèle)&&(!search||clean([d?.nom,x.nom,x.id,x.famille,x.origine,x.accès,x.statut].join(' ')).includes(search)))
}
function aside(c){
 const d=P[c];
 if(!d)return '<div class="cover">'+['JA_A3','OT_A4','HR_A3'].map(k=>imageTag(k,'')).join('')+'</div><div><div class="label">Atelier du Seuil</div><h3>25 civilisations</h3><p>Choisissez un peuple pour voir ses exceptions et ouvrir ses figurines en 3D.</p><div class="legend">Accès direct</div><div class="menu">'+['ot','fr','hr'].map(t=>enter(t,t==='hr'?'Saint-Empire':P[t].nom)).join('')+'</div></div>';
 const keys=R.slice(1).map((_,i)=>c.toUpperCase()+'_A'+(i+1)),key=keys[(age||4)-1];
 const i=selected.push({c,keys,key,r:{nom:d.corps,famille:'Silhouette'}})-1;
 return '<button class="shot" onclick="openArt('+i+')">'+imageTag(key,d.corps)+'</button><div><div class="label">Étude du Seuil · '+R[age||4]+'</div><h3>'+d.corps+'</h3><div class="swatches">'+d.teintes.map(s=>'<span style="background:#'+s+'" title="#'+s+'"></span>').join('')+'</div>'+action('Voir les quatre tenues','openArt('+i+')','action wide')+'<p>Proposition originale pour le Seuil. Les vignettes dans la liste ouvrent les autres modèles.</p><p class="legend">Les chiffres romains indiquent le premier accès retenu. Les lieux de production peuvent ouvrir plus tard.</p></div>'
}
function gallery(codes){
 let html='';
 for(const c of codes){
  const rows=browse(c),seen=new Set();let tiles='';
  for(const r of rows){
   const [i,key]=add(r,c);
   if(seen.has(key))continue;
   seen.add(key);
   tiles+=action(imageTag(key,'')+'<b>'+r.nom+'</b><span>'+r.famille+' · tenue '+R[key.at(-1)]+'</span>','openArt('+i+')','portrait')
  }
  if(tiles)html+='<h3>'+P[c].nom+' · '+seen.size+' études</h3><div class="list">'+tiles+'</div>'
 }
 return html
}
function differences(c){
 const rows=P[c].entrees;
 let missing=[],shifted=[];
 for(const x of D.générique.filter(scope)){
  if($('what').value&&$('what').value!==x.type+'s')continue;
  const r=rows.find(y=>y.repère===x.id);
  if(!r)missing.push(x.nom);
  else if(r.age!==x.age)shifted.push(r.nom+' au '+R[r.age]);
 }
 if(!missing.length&&!shifted.length)return '';
 return '<details class="extra" open><summary>Écarts avec la liste générique</summary>'+(shifted.length?'<p><b>Autre âge</b> · '+shifted.join(' · ')+'</p>':'')+(missing.length?'<p><b>Absents sous cette forme</b> · '+missing.join(' · ')+'. Consulter les variantes et remplacements.</p>':'')+'</details>'
}
function render(){
 selected=[];
 const c=$('civ').value,all=c==='all',d=P[c],what=$('what').value,base=c==='base',q=$('query').value.trim();
 $('cumul').disabled=age===0;
 if(!age)$('cumul').checked=false;
 const title=age&&$('cumul').checked?'Du I au '+R[age]:A[age];
 $('ages').innerHTML=[1,2,3,4,0].map(i=>'<button class="age '+(i===age?'active':'')+'" aria-pressed="'+(i===age)+'" onclick="age='+i+';render()"><b>'+(R[i]||'∞')+'</b><span>'+short[i]+'<i>'+['I à IV','Dark Age','Feudal Age','Castle Age','Imperial Age'][i]+'</i></span></button>').join('');
 const shift=base&&['Galerie 3D','Spécificités','Monuments'].includes(what);
 const flat=base&&!shift;
 const heading=flat?'Tronc commun':d?d.nom:what==='Galerie 3D'?'Galerie du Seuil':'Les 25 civilisations';
 let desc=flat?'Repères génériques d’AoE IV. Les remplacements et les accès anticipés figurent dans chaque fiche.':d?d.note:'Chaque fiche tient compte des variantes locales. Affinez la sélection avec le champ de recherche.';
 if(what==='Galerie 3D')desc='Une figurine par équipement et tenue visibles. Pour les constructions, ouvrir la galerie des bâtiments en haut de page. Cliquez pour changer de rang, faire tourner le modèle et accéder au GLB. Les équipages et servants représentent les véhicules.';
 let html='<div class="intro"><div class="label">Aide de lecture · '+title+'</div><div class="bar"><h2>'+heading+'</h2>'+(age?'<a target="_blank" rel="noopener" href="'+D.sources[age-1]+'">Fiche '+R[age]+' ↗</a>':'')+'</div><p>'+desc+'</p>'+(age&&$('cumul').checked?'<p><strong>Cumul</strong> · Les choix alternatifs sont conservés.</p>':'')+'</div>';
 if(d)html+=enter('base','← Revenir au tronc commun')+action('Comparer les 25 peuples',"choose('all',age,true)"); 
 if(c!=='all'&&q)html+=action('Chercher dans les 25 peuples et les 4 âges',"choose('all',0,true)");
 if(d&&!q&&what!=='Galerie 3D')html+=differences(c);
 let results='';
 if(what==='Galerie 3D')results=gallery(d?[c]:L);
 else if(flat){
  const arr=browse(c,true);
  results=arr.length?columns(arr,c):''
 }else{
  for(const k of d?[c]:L){
   const rows=browse(k);
   if(rows.length)results+='<section class="pane">'+(d?'':'<div class="bar"><h3>'+P[k].nom+'</h3>'+enter(k,'Ouvrir la fiche →')+'</div>')+columns(rows,k)+'</section>'
  }
 }
 html+=results||'<div class="empty">Aucune entrée pour ces critères. '+action('Voir tous les âges','age=0;render()')+'</div>';
 if(flat)html+='<h2 class="arttitle">Choisir une civilisation</h2><div class="list">'+L.map(k=>action(imageTag(k.toUpperCase()+'_A'+(age||4),'')+'<b>'+P[k].nom+'</b><span>'+P[k].corps+'</span>',"choose('"+k+"')",'portrait')).join('')+'</div>';
 $('content').innerHTML=html;
 $('art').innerHTML=aside(c);
 document.title=heading+' · '+title+' | Atlas du Seuil'
}
function openArt(i){
 opened=selected[i];showing=false;
 $('title3').textContent=opened.r.nom;
 const f=opened.r.famille;
 const desc={Marine:'Membre d’équipage',Siège:'Servant',Contingents:'Représentant du contingent',Éléphants:'Accompagnateur à pied',Silhouette:'Étude de tenue'}[f]||'Interprétation du rôle';
 $('caption').textContent=P[opened.c].nom+' · '+desc+' du Seuil · modèle statique';
 $('viewer').showModal();selectKey(opened.key)
}
function selectKey(key){
 opened.key=key;
 $('ranks').innerHTML=opened.keys.map(k=>action('Tenue '+R[k.at(-1)],"selectKey('"+k+"')",'rank '+(k===key?'active':''))).join('');
 $('still').src='Planches/'+key+'.png';
 const m=typeof models==='undefined'?null:models[key];
 $('download').innerHTML=m?'<a href="'+m.chemin+'" download>GLB du personnage</a>'+(m.monture?' &nbsp; <a href="'+models[m.monture].chemin+'" download>Monture GLB</a>':''):'';
 displayModel()
}
async function displayModel(){
 const id=++ticket,key=opened.key;
 $('still').hidden=showing;$('canvas').hidden=!showing;
 $('switch3').textContent=showing?'Rendu fixe':'Tourner en 3D';
 $('recentre').hidden=!showing;
 $('help').textContent='Rendu Blender · '+key.replaceAll('_',' ');
 if(!showing)return;
 try{
  $('help').textContent='Chargement de la figurine…';
  scene??=makeView($('canvas'));
  const m=models[key];
  const parts=await Promise.all([model(key),...(m.monture?[model(m.monture)]:[])]);
  if(id!==ticket)return;
  scene.show(parts);
  $('help').textContent='Glisser pour tourner · molette pour zoomer · Maj + glisser pour déplacer';
  $('canvas').dataset.key=key
 }catch(e){
  if(id!==ticket)return;showing=false;displayModel();
  $('help').textContent='Vue 3D indisponible. Vérifiez WebGL 2 et la présence du dossier Vision.'
 }
}
$('switch3').onclick=()=>{showing=!showing;displayModel()};
$('recentre').onclick=()=>scene?.reset();
$('reset').onclick=()=>choose('base',1);
$('query').oninput=render;
for(const k of ['civ','cumul','what'])$(k).onchange=render;
const params=new URLSearchParams(location.search);
if(P[params.get('c')]||params.get('c')==='all')$('civ').value=params.get('c');
if(params.has('a')&&/^[01234]$/.test(params.get('a')))age=+params.get('a');
render();
