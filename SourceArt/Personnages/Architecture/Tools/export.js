'use strict';
const fs=require('node:fs'),path=require('node:path'),zlib=require('node:zlib'),crypto=require('node:crypto'),assert=require('node:assert/strict');
const root=path.resolve(__dirname,'..'),file=(...p)=>path.join(root,...p);
const source=require(file('..','Atlas','Registre.json')),model=require('./maillage'),{peuples,plans,planches}=require('./profils');
const materials=['M_Faience','Chêne','Appareil','Chaux','Couverture','Chaume','Alliage','Verre et eau','Détails'];
const round=x=>Math.round(x*10000)/10000;
function png(style){
 const be=x=>{let b=Buffer.alloc(4);b.writeUInt32BE(x);return b};
 function chunk(name,buf){let bytes=Buffer.concat([Buffer.from(name),buf]);return Buffer.concat([be(buf.length),bytes,be(zlib.crc32(bytes))])}
 const size=64,p=Buffer.alloc(size*(size+1));
 for(let j=0;j<size;j++)for(let i=0;i<size;i++){
  const n=Math.sin(i*342.6+j*77.21)*818.7,noise=n-Math.floor(n)-.5;
  let v=241+noise*17;
  if(style===1)v+=6*Math.cos(j*.982+Math.sin(i*.196))+3*Math.sin(j*2.7+.3*i)-(j%12===0?16:0);
  if(style===2){let k=Math.floor(j/8);v+=((i+8*(k%2))%16===0||!(j%8))?-39:Math.cos(k*11+Math.floor((i+8*(k%2))/16))*8}
  if(style===4)v+=11*Math.sin(i*Math.PI/4)-(j%8===0?36:0);
  if(style===5)v+=9*Math.sin(i*2.16)-(j%16===0?23:0);
  p[j*(size+1)+i+1]=Math.min(255,Math.round(v))
 }
 return Buffer.concat([Buffer.from('89504e470d0a1a0a','hex'),chunk('IHDR',Buffer.concat([be(size),be(size),Buffer.from([8,0,0,0,0])])),chunk('IDAT',zlib.deflateSync(p)),chunk('IEND',Buffer.alloc(0))])
}
const textures=materials.map((_,i)=>png(i));
function build(key,g){
 let parts=[],size=0;
 const views=[],access=[],primitives=[],mats=[],images=[],texturesGL=[];
 function add(raw,target){
  const b=Buffer.isBuffer(raw)?raw:Buffer.from(raw.buffer,raw.byteOffset,raw.byteLength);
  const i=views.push({buffer:0,byteOffset:size,byteLength:b.length,target})-1;
  let fill=(4-b.length%4)%4;parts.push(b,Buffer.alloc(fill));size+=b.length+fill;return i
 }
 function attr(arr,n,type,more={},index=false){
  return access.push({bufferView:add(arr,index?34963:34962),componentType:type,count:arr.length/n,type:['','SCALAR','VEC2','VEC3','VEC4'][n],...more})-1
 }
 const n=g.pos.length/3,colors=Buffer.alloc(n*4),groups=materials.map(()=>[]);
 for(let i=0;i<n;i++){
  for(let j=0;j<3;j++)colors[i*4+j]=Math.round(255*Math.pow((g.col[i*3+j]+.055)/1.055,2.4));
  colors[4*i+3]=255
 }
 for(let i=0;i<g.mat.length;i++){
  let t=g.mat[i];
  for(let j=0;j<3;j++){
   let k=g.idx[3*i+j];
   groups[t].push(k);
   if(t===0)colors.set([255,64,48,255],k*4)
  }
 }
 const pos=new Float32Array(g.pos);
 const attributes={POSITION:attr(pos,3,5126,{min:g.minima.map(Math.fround),max:g.maxima.map(Math.fround)}),NORMAL:attr(new Float32Array(g.nor),3,5126),COLOR_0:attr(colors,4,5121,{normalized:true}),TEXCOORD_0:attr(new Float32Array(g.tex),2,5126)};
 for(const [i,ids] of groups.entries()){
  if(!ids.length)continue;
  const pbr={roughnessFactor:[.79,.79,.87,.83,.65,.95,.37,.31,.78][i],metallicFactor:i===6?.63:0};
  if(i===0)pbr.baseColorFactor=[.68,.145,.131,1];
  if(i>=1&&i<=5){
   const image=images.push({bufferView:add(textures[i]),mimeType:'image/png'})-1;
   pbr.baseColorTexture={index:texturesGL.push({source:image})-1}
  }
  const material=mats.push({name:materials[i],pbrMetallicRoughness:pbr,doubleSided:true})-1;
  const indices=n>65535?attr(new Uint32Array(ids),1,5125,{},true):attr(new Uint16Array(ids),1,5123,{},true);
  primitives.push({material,attributes,indices})
 }
 let doc={asset:{generator:'Atelier du Seuil / Architecture',version:'2.0'},scene:0,scenes:[{nodes:[0]}],nodes:[{name:key,mesh:0}],meshes:[{name:key,primitives}],accessors:access,bufferViews:views,buffers:[{byteLength:size}],materials:mats};
 if(images.length){doc.images=images;doc.textures=texturesGL}
 const meta=Buffer.from(JSON.stringify(doc)),padding=Buffer.alloc((4-meta.length%4)%4,32),s=meta.length+padding.length;
 const header=new Uint32Array([0x46546c67,2,28+s+size,s,0x4e4f534a]),bin=new Uint32Array([size,0x004e4942]);
 return Buffer.concat([Buffer.from(header.buffer),meta,padding,Buffer.from(bin.buffer),...parts])
}
const team=['09ABA6','D7352B','3376F1','F9CB2D','50B63E','924DDE','F47C27','EF68B5'];
const catalogue={ages:source.ages,equipes:team,civilisations:{},exclusions:[]},lignes=[],noms=new Set(),variants=new Map();
const buffer=[],test=process.argv.includes('--essai');
const add=(...x)=>buffer.push(x.map(s=>'"'+String(s).replaceAll('"','""')+'"').join(';'));
add('Code','Civilisation','Identifiant','Nom','Âge initial','Âge visuel','Fonction','Statut','Longueur X (m)','Profondeur Z (m)','Hauteur (m)','Triangles','Fichier');
for(const [c,p] of Object.entries(source.peuples)){
 const rows=p.entrees.filter(r=>r.type==='Bâtiment');
 const civ=catalogue.civilisations[c]={nom:p.nom,teintes:p.teintes,batiments:[]};
 const out=file('GLB',c.toUpperCase());fs.mkdirSync(out,{recursive:true});
 for(let r of rows){
  if(r.famille==='Mécanique'){catalogue.exclusions.push([c,r.id,r.nom]);continue}
  assert(plans[r.id],r.id);noms.add(r.id);
  const entry={id:r.id,nom:r.nom,age:r.age,famille:r.famille,statut:r.statut,condition:r.accès,variantes:[]};
  civ.batiments.push(entry);
  for(let a=r.age;a<=4;a++){
   let key=c.toUpperCase()+'_'+r.id.replaceAll('-','_')+'_A'+a;
   if(test&&!['OT_azure_mosque_A4','FR_capital_town_center_A4','JA_castle_A4','HR_house_A3','MO_ger_A2','AB_house_of_wisdom_A3','VIK_longhouse_A3','MA_great_mosque_A4','CH_pagoda_A4','FR_notre_dame_A4','RU_kremlin_A3','OT_mining_camp_A4','EN_mill_A3'].includes(key))continue;
   const g=model(c,r.id,a,r,p.teintes);
   assert(g.pos.every(Number.isFinite)&&g.nor.every(Number.isFinite)&&g.col.every(Number.isFinite)&&g.tex.every(Number.isFinite),key);
   assert(g.minima[1]>=-.001&&g.minima[1]<=.001,key+' '+g.minima[1]);
   let glb=build(key,g),filename='GLB/'+c.toUpperCase()+'/'+key+'.glb',dim=g.maxima.map((t,i)=>round(t-g.minima[i]));
   const sig=crypto.createHash('sha256').update(glb).digest('hex');
   let planche=c==='ot'?planches[r.id]:undefined;
   const scale=planche?(planche===1?1.67:planche===2?.91:planche===13?.77:1.12):1;
   if(r.id==='capital-town-center'||r.id==='town-center')assert(Math.max(...g.maxima.map(Math.abs),...g.minima.map(Math.abs).filter((t,i)=>i!==1))*scale<7.5||Math.max(...[0,2].flatMap(i=>[g.maxima[i],-g.minima[i]]))*scale<7.5,key);
   const item={code:key,civilisation:c,id:r.id,age:a,premierAge:r.age,plan:g.plan,style:g.style,fichier:filename,triangles:g.idx.length/3,dimensions:dim,min:g.minima.map(round),max:g.maxima.map(round),...g.info,plancheOS:planche,acteur:scale,sha256:sig};
   if(planche===13)item.convoyeurExterneCmUE={support:[-115,-212,141],axe:'X',tambour:[-115,-336,127],lattes:[-115,-331,156]};
   if(!test||!fs.existsSync(file(filename)))fs.writeFileSync(file(filename),glb);
   lignes.push(item);entry.variantes.push({age:a,code:key,fichier:filename,triangles:item.triangles,dimensions:dim,sol:g.info.sol});
   add(key,p.nom,r.id,r.nom,r.age,a,r.famille,r.statut,...dim,item.triangles,filename);
   let hash=crypto.createHash('sha256').update(Buffer.from(new Float32Array(g.pos).buffer)).update(Buffer.from(new Float32Array(g.col).buffer)).digest('hex');
   if(variants.has(hash))console.log('Doublon',variants.get(hash),key);
   variants.set(hash,key)
  }
 }
 console.log(c,lignes.length)
}
if(!test){
 assert.equal(noms.size,185);assert.equal(lignes.length,2151);
 const manifest={unite:'m',verticale:'+Y',facade:'+Z',pivot:[0,0,0],livree:{slot:0,nom:'M_Faience',parametre:'Livree',couleurs:team},rotationActeurOS:180,caseUEcm:300,modeles:lignes};
 fs.writeFileSync(file('Catalogue.js'),'const atlasBat='+JSON.stringify(catalogue)+';');
 fs.writeFileSync(file('Manifest.json'),JSON.stringify(manifest,null,1));
 fs.writeFileSync(file('Batiments.csv'),'\ufeff'+buffer.join('\r\n')+'\r\n');
 console.log('Variantes',variants.size,'Types',noms.size,'Lignes',Object.values(catalogue.civilisations).reduce((s,c)=>s+c.batiments.length,0))
}
