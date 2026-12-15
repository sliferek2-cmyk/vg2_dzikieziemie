/** Resolve the active WebGL adapter, never a guess based on installed devices. */
const Graphics=(()=>{
 /** Driver strings may be deliberately unavailable. */
 function adapter(gl){
  if(!gl)return 'CPU · bez WebGL';
  const ext=gl.getExtension('WEBGL_debug_renderer_info');
  return (ext&&gl.getParameter(ext.UNMASKED_RENDERER_WEBGL))||'WebGL · nazwa karty niedostępna';
 }
 /** Keep software devices and explicit low-power selection on the lightweight path. */
 function choose(name,search,maxTexture,maxFilter){
  const flags=new URLSearchParams(search);
  const lite=flags.has('lite')||/swiftshader|llvmpipe|softpipe|microsoft basic render|software rasterizer/i.test(name);
  const ultra=!lite&&maxTexture>=3072&&(flags.has('ultra')||/\bRTX\s*4060\b/i.test(name));
  return {name,lite,ultra,shadow:ultra?3072:1536,grass:lite?1000:ultra?8000:3200,
   horizon:lite?100:ultra?480:320,filtering:Math.max(1,Math.min(maxFilter,lite?1:ultra?16:4))};
 }
 /** Use modest supersampling at 1080p and cap the frame buffer at a 1440p pixel budget. */
 function scale(profile,w,h,dpr=1){
  if(profile.lite)return Math.min(1,720/w);
  if(!profile.ultra)return 1;
  return Math.min(Math.max(1.25,dpr),2,Math.sqrt(2560*1440/(w*h)));
 }
 return {adapter,choose,scale};
})();
if(typeof module!=='undefined'&&module.exports)module.exports=Graphics;
