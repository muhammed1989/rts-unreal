// Visionneuse locale. Chaque bâtiment est reconstruit avec les fonctions qui ont écrit son GLB.
function moteur(canvas,mini=false){
 const gl=canvas.getContext('webgl2',{antialias:true,alpha:true,preserveDrawingBuffer:true});
 if(!gl)throw Error('WebGL 2 indisponible');
 const vs=`#version 300 es
 layout(location=0) in vec3 p;
 layout(location=1) in vec3 n;
 layout(location=2) in vec3 tint;
 layout(location=3) in float kind;
 layout(location=4) in vec2 st;
 uniform mat3 view,light;
 uniform vec3 centre;
 uniform vec2 scale;
 uniform float size;
 out vec3 col,normal,world,sun;
 out vec2 uv;
 flat out int m;
 void main(){
  vec3 v=view*(p-centre);
  gl_Position=vec4(v.xy*scale,v.z/size,1.);
  col=tint;normal=n;world=p;uv=st;m=int(kind+.5);
  sun=light*(p-centre)/size*.5+.5;
 }`;
 const fs=`#version 300 es
 precision highp float;
 in vec3 col,normal,world,sun;
 in vec2 uv;
 flat in int m;
 uniform vec3 team,source;
 uniform highp sampler2DShadow depthmap;
 uniform float stepUV;
 uniform bool shade;
 out vec4 pixel;
 float h(vec2 p){return fract(sin(dot(p,vec2(53.71,17.26)))*347.291);}
 void main(){
  vec3 N=normalize(normal), c=col;
  float a=1.;
  float lit=1.;
  if(shade){
   lit=0.;
   for(int i=-1;i<=1;i++)for(int j=-1;j<=1;j++){
    lit+=texture(depthmap,vec3(sun.xy+vec2(float(i),float(j))*stepUV,sun.z-.0018));
   }
   lit/=9.;
  }
  if(m==9){
   if(lit>.99)discard;
   pixel=vec4(.17,.115,.065,.30*(1.-lit));return;
  }
  if(m==0)c=team;
  float detail=1.-smoothstep(.017,.086,length(fwidth(uv)));
  float rnd=h(floor(uv*95.));
  float t=1.+(rnd-.52)*.066;
  if(m==1)t+=.044*sin(uv.y*130.+sin(uv.x*10.));
  if(m==2){
   vec2 grid=uv*vec2(3.1,6.3);
   grid.x+=.5*mod(floor(grid.y),2.);
   vec2 cell=abs(fract(grid)-.5);
   t+=.075*(h(floor(grid))-.5)-.14*smoothstep(.417,.5,max(cell.x,cell.y));
  }
  if(m==4)t+=.045*sin(uv.x*55.)-.12*step(.91,fract(uv.y*8.));
  if(m==5)t+=.07*sin(uv.x*155.);
  float key=max(0.,dot(N,source));
  vec3 illumination=vec3(.69,.71,.745)+.094*N.y+vec3(.39,.34,.264)*key*(.06+.94*lit);
  c*=illumination*mix(1.,t,detail);
  if(m==6||m==7)c+=.145*pow(key,5.)*lit;
  pixel=vec4(c,a);
 }`;
 function program(frag){
  let pr=gl.createProgram();
  for(let [type,src] of [[gl.VERTEX_SHADER,vs],[gl.FRAGMENT_SHADER,frag]]){
   const sh=gl.createShader(type);gl.shaderSource(sh,src);gl.compileShader(sh);
   if(!gl.getShaderParameter(sh,gl.COMPILE_STATUS))throw Error(gl.getShaderInfoLog(sh));
   gl.attachShader(pr,sh);gl.deleteShader(sh)
  }
  gl.linkProgram(pr);if(!gl.getProgramParameter(pr,gl.LINK_STATUS))throw Error(gl.getProgramInfoLog(pr));
  return pr
 }
 const normal=program(fs),depth=program('#version 300 es\nprecision highp float;void main(){}');
 const frame=gl.createFramebuffer(),map=gl.createTexture(),M=mini?512:1536;
 gl.bindTexture(gl.TEXTURE_2D,map);
 gl.texStorage2D(gl.TEXTURE_2D,1,gl.DEPTH_COMPONENT24,M,M);
 for(const [a,b] of [[gl.TEXTURE_COMPARE_MODE,gl.COMPARE_REF_TO_TEXTURE],[gl.TEXTURE_COMPARE_FUNC,gl.LEQUAL],[gl.TEXTURE_WRAP_S,gl.CLAMP_TO_EDGE],[gl.TEXTURE_WRAP_T,gl.CLAMP_TO_EDGE],[gl.TEXTURE_MAG_FILTER,gl.LINEAR],[gl.TEXTURE_MIN_FILTER,gl.LINEAR]])gl.texParameteri(gl.TEXTURE_2D,a,b);
 gl.bindFramebuffer(gl.FRAMEBUFFER,frame);gl.drawBuffers([gl.NONE]);gl.readBuffer(gl.NONE);
 gl.framebufferTexture2D(gl.FRAMEBUFFER,gl.DEPTH_ATTACHMENT,gl.TEXTURE_2D,map,0);
 const shade=gl.checkFramebufferStatus(gl.FRAMEBUFFER)===gl.FRAMEBUFFER_COMPLETE;
 gl.bindFramebuffer(gl.FRAMEBUFFER,null);
 gl.enable(gl.DEPTH_TEST);
 const bufs=Array.from({length:6},()=>gl.createBuffer());
 let yaw=-.55,el=.49,zoom=1,centre,size,count,ground,lo,hi,team=[.84,.21,.17],loaded=false;
 function camera(y,e){
  let s=Math.sin(y),k=Math.cos(y),u=Math.sin(e),v=Math.cos(e);
  return [k,-s*u,-s*v,0,v,-u,-s,-k*u,-k*v]
 }
 const light=camera(-.86,.98),src=[-light[2],-light[5],-light[8]];
 function bind(pr,view,x,y){
  gl.useProgram(pr);const l=name=>gl.getUniformLocation(pr,name);
  gl.uniformMatrix3fv(l('view'),false,view);gl.uniformMatrix3fv(l('light'),false,light);
  gl.uniform3fv(l('centre'),centre);gl.uniform2f(l('scale'),x,y);
  gl.uniform1f(l('size'),size);gl.uniform3fv(l('source'),src);
  gl.uniform3fv(l('team'),team);gl.uniform1i(l('shade'),shade?1:0);
  gl.uniform1f(l('stepUV'),1/M)
 }
 function upload(g){
  lo=g.minima;hi=g.maxima;centre=hi.map((x,i)=>(x+lo[i])/2);
  size=Math.hypot(...hi.map((x,i)=>x-lo[i]))*.78;
  const n=g.pos.length/3,kind=new Float32Array(n+4);
  for(let i=0;i<g.idx.length;i++)kind[g.idx[i]]=g.mat[Math.floor(i/3)];
  kind.fill(9,n);
  const pts=Float32Array.from([...g.pos,-size,-.018,-size,-size,-.018,size,size,-.018,size,size,-.018,-size]);
  for(let [i,data,s] of [[0,pts,3],[1,[...g.nor,0,1,0,0,1,0,0,1,0,0,1,0],3],[2,[...g.col,...Array(12).fill(1)],3],[3,kind,1],[4,[...g.tex,...Array(8).fill(0)],2]]){
   gl.bindBuffer(gl.ARRAY_BUFFER,bufs[i]);gl.bufferData(gl.ARRAY_BUFFER,new Float32Array(data),gl.DYNAMIC_DRAW);
   gl.vertexAttribPointer(i,s,gl.FLOAT,false,0,0);gl.enableVertexAttribArray(i)
  }
  count=g.idx.length;ground=count+6;
  gl.bindBuffer(gl.ELEMENT_ARRAY_BUFFER,bufs[5]);gl.bufferData(gl.ELEMENT_ARRAY_BUFFER,new Uint32Array([...g.idx,n,n+1,n+2,n,n+2,n+3]),gl.DYNAMIC_DRAW);
  if(shade){
   gl.bindTexture(gl.TEXTURE_2D,null);gl.bindFramebuffer(gl.FRAMEBUFFER,frame);
   gl.viewport(0,0,M,M);gl.clear(gl.DEPTH_BUFFER_BIT);bind(depth,light,1/size,1/size);
   gl.drawElements(gl.TRIANGLES,count,gl.UNSIGNED_INT,0);gl.bindFramebuffer(gl.FRAMEBUFFER,null)
  }
  loaded=true;draw()
 }
 function draw(){
  if(!loaded)return;
  if(!mini){
   const k=Math.min(devicePixelRatio,2);
   const w=Math.max(2,Math.round(canvas.clientWidth*k)),h=Math.max(2,Math.round(canvas.clientHeight*k));
   if(w!==canvas.width||h!==canvas.height){canvas.width=w;canvas.height=h}
  }
  let w=canvas.width,h=canvas.height,view=camera(yaw,el),span=0;
  for(let k=0;k<2;k++){
   let len=0;for(let j=0;j<3;j++)len+=Math.abs(view[j*3+k])*(hi[j]-lo[j]);
   span=Math.max(span,len*(k?1:h/w))
  }
  span*=mini?1.013:1.04;
  gl.bindTexture(gl.TEXTURE_2D,map);gl.viewport(0,0,w,h);
  gl.clear(gl.COLOR_BUFFER_BIT|gl.DEPTH_BUFFER_BIT);bind(normal,view,2*h*zoom/(w*span),2*zoom/span);
  gl.drawElements(gl.TRIANGLES,ground,gl.UNSIGNED_INT,0)
 }
 function change(a,e,s){yaw=a;el=e;zoom=s;draw()}
 function scale(s){zoom=Math.max(.56,Math.min(3.2,zoom*s));draw()}
 if(!mini){
  let drag;
  canvas.onpointerdown=e=>{canvas.setPointerCapture(e.pointerId);drag=e};
  canvas.onlostpointercapture=()=>drag=null;
  canvas.onpointermove=e=>{if(!drag)return;yaw-=(e.clientX-drag.clientX)*.013;el=Math.max(.06,Math.min(1.54,el+(e.clientY-drag.clientY)*.008));drag=e;draw()};
  canvas.onwheel=e=>{e.preventDefault();scale(Math.exp(-e.deltaY*.0011))};
  canvas.onkeydown=e=>{if(['ArrowLeft','ArrowRight'].includes(e.key)){yaw+=e.key==='ArrowRight'?.2:-.2;draw();e.preventDefault()}};
  new ResizeObserver(draw).observe(canvas)
 }
 return {upload,draw,change,scale,teinte(hex){team=hex.match(/../g).map(x=>parseInt(x,16)/255);draw()}}
}
