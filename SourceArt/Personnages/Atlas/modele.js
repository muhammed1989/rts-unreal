/* Vue hors ligne, données métriques quantifiées du GLB. */
const jobs=new Map(), images=new Map();
async function unpackModel(key,parts,bounds,text){
 const job=jobs.get(key);
 try{
  const packed=Uint8Array.from(atob(text),x=>x.charCodeAt(0));
  const stream=new Blob([packed]).stream().pipeThrough(new DecompressionStream('deflate'));
  const buf=await new Response(stream).arrayBuffer();
  let i=0;
  const groups=parts.map(([n,count,col,metal,rough,image])=>{
   const pos=new Int16Array(buf,i,n*3);i+=n*6;
   const normal=new Int8Array(buf,i,n*3);i+=n*3;i+=i%2;
   const uv=new Uint16Array(buf,i,n*2);i+=n*4;
   const idx=new Uint16Array(buf,i,count);i+=count*2;
   if(image&&!images.has(image)){
    const tex=new Image();tex.src=maps[image];images.set(image,tex);
   }
   return {pos,normal,uv,idx,col,metal,rough,image};
  });
  if(i!==buf.byteLength)throw Error('données tronquées');
  await Promise.all(groups.filter(p=>p.image).map(p=>images.get(p.image).decode()));
  job.resolve({groups,bounds});
 }catch(err){job.reject(err)}
}
function model(key){
 if(jobs.has(key))return jobs.get(key).promise;
 const obj={};
 obj.promise=new Promise((ok,no)=>{obj.resolve=ok;obj.reject=no});
 jobs.set(key,obj);
 const tag=document.createElement('script');
 tag.src='Vision/'+key+'.js';
 tag.onerror=()=>obj.reject(Error(key));
 tag.onload=()=>tag.remove();
 document.head.appendChild(tag);
 if(jobs.size>10)jobs.delete(jobs.keys().next().value);
 return obj.promise;
}
function makeView(canvas){
 const gl=canvas.getContext('webgl2',{alpha:true,antialias:true,preserveDrawingBuffer:true});
 if(!gl)throw Error('WebGL 2');
 const prog=gl.createProgram();
 function shader(type,src){
  const sh=gl.createShader(type);gl.shaderSource(sh,'#version 300 es\n'+src);gl.compileShader(sh);
  if(!gl.getShaderParameter(sh,gl.COMPILE_STATUS))throw Error(gl.getShaderInfoLog(sh));
  gl.attachShader(prog,sh);
 }
 shader(gl.VERTEX_SHADER,`
 precision highp float;
 layout(location=0) in vec3 p;
 layout(location=1) in vec3 n;
 layout(location=2) in vec2 uv;
 uniform vec3 center;
 uniform vec2 angle,scale,shift;
 out vec3 N;
 out vec2 tex;
 vec3 spin(vec3 v){
   float a=angle.x,b=angle.y;
   float x=cos(a)*v.x-sin(a)*v.z,z=sin(a)*v.x+cos(a)*v.z;
   return vec3(x,cos(b)*v.y-sin(b)*z,sin(b)*v.y+cos(b)*z);
 }
 void main(){
   vec3 q=spin(p/8000.-center);
   gl_Position=vec4(q.xy*scale+shift,-q.z*.22,1.);
   N=spin(n);tex=uv;
 }`);
 shader(gl.FRAGMENT_SHADER,`
 precision highp float;
 in vec3 N;
 in vec2 tex;
 uniform sampler2D diffuse;
 uniform vec3 col;
 uniform vec2 spec;
 uniform bool mapped;
 out vec4 pixel;
 void main(){
   vec3 normal=normalize(N);
   vec3 base=col;
   if(mapped) base*=pow(texture(diffuse,tex).rgb,vec3(2.2));
   vec3 light=normalize(vec3(-.6,.8,.67)), eye=vec3(0,0,1);
   float lam=max(0.,dot(normal,light)),metal=spec.x,rough=spec.y;
   vec3 fill=vec3(.31,.35,.425)+.095*normal.y;
   vec3 color=base*(fill+lam*vec3(1.13,1.04,.93));
   float rim=pow(1.-abs(normal.z),3.);
   color+=rim*max(.0,dot(normal,normalize(vec3(.81,.45,-.58))))*vec3(.44,.38,.28);
   float shine=pow(max(0.,dot(normal,normalize(light+eye))),mix(95.,6.,rough));
   color+=mix(vec3(.05),base,metal)*shine*(1.9-rough);
   color=color/(1.+color*.36);
   pixel=vec4(pow(max(color,vec3(0)),vec3(.4545)),1.);
 }`);
 gl.linkProgram(prog);
 if(!gl.getProgramParameter(prog,gl.LINK_STATUS))throw Error('WebGL');
 gl.useProgram(prog);
 gl.enable(gl.DEPTH_TEST);
 const loc=name=>gl.getUniformLocation(prog,name);
 const textures=new Map();
 function texture(key){
   if(textures.has(key))return textures.get(key);
   const tex=gl.createTexture();gl.bindTexture(gl.TEXTURE_2D,tex);
   if(key)gl.texImage2D(gl.TEXTURE_2D,0,gl.RGBA,gl.RGBA,gl.UNSIGNED_BYTE,images.get(key));
   else gl.texImage2D(gl.TEXTURE_2D,0,gl.RGBA,1,1,0,gl.RGBA,gl.UNSIGNED_BYTE,new Uint8Array([255,255,255,255]));
   gl.generateMipmap(gl.TEXTURE_2D);
   textures.set(key,tex);return tex;
 }
 let groups=[],buffers=[],yaw=-.46,pitch=.12,span=2,zoom=1,c=[0,1,0],dx=0,dy=0;
 function draw(){
  if(!canvas.clientWidth)return;
  const dpr=Math.min(devicePixelRatio,2);
  const w=Math.round(canvas.clientWidth*dpr),h=Math.round(canvas.clientHeight*dpr);
  if(canvas.width!==w||canvas.height!==h){canvas.width=w;canvas.height=h}
  gl.viewport(0,0,w,h);gl.clear(gl.COLOR_BUFFER_BIT|gl.DEPTH_BUFFER_BIT);
  gl.uniform3fv(loc('center'),c);
  gl.uniform2f(loc('angle'),yaw,pitch);
  gl.uniform2f(loc('shift'),dx,dy);
  gl.uniform2f(loc('scale'),2*zoom*h/(span*w),2*zoom/span);
  for(const g of groups){
   gl.bindVertexArray(g.vao);
   gl.uniform3fv(loc('col'),g.col);
   gl.uniform2f(loc('spec'),g.metal,g.rough);
   gl.uniform1i(loc('mapped'),g.image?1:0);
   gl.bindTexture(gl.TEXTURE_2D,texture(g.image));
   gl.drawElements(gl.TRIANGLES,g.idx.length,gl.UNSIGNED_SHORT,0);
  }
  gl.bindVertexArray(null);
 }
 function show(models){
  groups.forEach(o=>gl.deleteVertexArray(o.vao));
  buffers.forEach(b=>gl.deleteBuffer(b));buffers=[];
  const low=[0,1,2].map(i=>Math.min(...models.map(o=>o.bounds[0][i])));
  const high=[0,1,2].map(i=>Math.max(...models.map(o=>o.bounds[1][i])));
  c=low.map((v,i)=>(v+high[i])/2);
  span=Math.max(high[1]-low[1],Math.hypot(high[0]-low[0],high[2]-low[2])*canvas.clientHeight/canvas.clientWidth)*1.13;
  groups=models.flatMap(o=>o.groups).map(data=>{
   const vao=gl.createVertexArray();gl.bindVertexArray(vao);
   function upload(values,target){
    const b=gl.createBuffer();buffers.push(b);gl.bindBuffer(target,b);gl.bufferData(target,values,gl.STATIC_DRAW);
   }
   [data.pos,data.normal,data.uv].forEach((a,i)=>{
    upload(a,gl.ARRAY_BUFFER);gl.enableVertexAttribArray(i);
    gl.vertexAttribPointer(i,i===2?2:3,[gl.SHORT,gl.BYTE,gl.HALF_FLOAT][i],i===1,0,0);
   });
   upload(data.idx,gl.ELEMENT_ARRAY_BUFFER);
   return {...data,vao};
  });
  reset();
 }
 function reset(){yaw=-.5;pitch=.12;zoom=1;dx=0;dy=0;draw()}
 function magnify(x){zoom=Math.min(4,Math.max(.55,zoom*x));draw()}
 let prev=null;
 canvas.onpointerdown=e=>{canvas.setPointerCapture(e.pointerId);prev=e};
 canvas.onpointermove=e=>{
  if(!prev)return;
  if(e.shiftKey){dx+=2*(e.clientX-prev.clientX)/canvas.clientWidth;dy-=2*(e.clientY-prev.clientY)/canvas.clientHeight}
  else {yaw-=(e.clientX-prev.clientX)*.013;pitch=Math.max(-1.45,Math.min(1.45,pitch+(e.clientY-prev.clientY)*.009))}
  prev=e;draw();
 };
 canvas.onlostpointercapture=()=>prev=null;
 canvas.onwheel=e=>{e.preventDefault();magnify(Math.exp(-e.deltaY*.0012))};
 canvas.onkeydown=e=>{
  if(e.key==='ArrowRight')yaw+=.3;else if(e.key==='ArrowLeft')yaw-=.3;else if(e.key==='Home')reset();else return;
  e.preventDefault();draw();
 };
 new ResizeObserver(draw).observe(canvas);
 return {show,reset,magnify,draw};
}
