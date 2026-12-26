from peuples import ROOT
import json
from pathlib import Path
src=ROOT/'Tools'
d=json.loads((ROOT/'Registre.json').read_text('utf8'))
html=(src/'page.html').read_text('utf8').replace('__DATA__',json.dumps(d,ensure_ascii=False).replace('</','<\\/')).replace('__SCRIPT__',(src/'atlas.js').read_text('utf8'))
(ROOT/'Atlas.html').write_text(html,'utf8')
if (ROOT/'Recherche').exists():
    script="""const tests=async()=>{
  for(const c of L)for(const a of [1,2,3,4]){
   choose(c,a);
   if(document.querySelectorAll('.row').length!==P[c].entrees.filter(x=>x.age===a).length)throw Error(c+a);
   $('cumul').checked=true;render();
   if(document.querySelectorAll('.row').length!==P[c].entrees.filter(x=>x.age<=a).length)throw Error(c+'cumul'+a);
  }
  choose('all',0);
  $('query').value='janissaire';render();
  if(!document.querySelector('.row strong').innerText.includes('Janissaire'))throw Error('recherche');
  choose('fr',2);
  const el=selected.findIndex(x=>x.r.id==='royal-knight');
  openArt(el);
  showing=true;
  await displayModel();
  if($('canvas').dataset.key!==opened.key)throw Error($('help').innerText);
  document.title='OK-100-fiches-3D-'+opened.key;
 };
 tests().catch(e=>{document.title='ERREUR-'+e.message});"""
    (ROOT/'Test.html').write_text(html.replace('</body>','<script>'+script+'</script></body>'),'utf8')
