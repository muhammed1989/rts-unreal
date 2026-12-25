(async()=>{
 const pause=ms=>new Promise(r=>setTimeout(r,ms));
 const ok=(x,msg)=>{if(!x)throw Error(msg)};
 try{
  ok($('cards').children.length>=16,'cartes');
  document.querySelector('[data-c="FR"]').click();
  document.querySelector('[data-age="3"]').click();
  $('query').value='Chevalier royal';$('query').dispatchEvent(new Event('input'));
  ok($('cards').children.length===1 && !$('horse').hidden,'filtre');
  $('query').value='';$('query').dispatchEvent(new Event('input'));
  interactive=true;await preview();
  ok(!$('scene').hidden,'chargement 3D');
  const gl=$('scene').getContext('webgl2');
  ok(gl.getError()===gl.NO_ERROR,'rendu WebGL');
  const data=new Uint8Array(4*gl.drawingBufferWidth*gl.drawingBufferHeight);
  gl.readPixels(0,0,gl.drawingBufferWidth,gl.drawingBufferHeight,gl.RGBA,gl.UNSIGNED_BYTE,data);
  ok(data.filter((x,i)=>i%4===3&&x>0).length>6000,'surface');
  $('plus').click();$('reset').click();
  document.title='SUCCESS';
 }catch(e){document.title='ERREUR '+e.message; $('info').textContent=document.title}
})();
