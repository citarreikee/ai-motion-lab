/**
 * Motion Lab compatibility host. Native WebGL 2 on capable browsers, otherwise
 * the original Bloub sampler drives the flat silhouette in Canvas 2D; complex
 * finishes use the real, static upstream README art and are explicitly labeled.
 * Copyright for Bloub, original engine and poster art: 2026 Jérémy Perret and
 * MeowSora; MIT (vendor/bloub/LICENSE.txt).
 */
import {mountAvatar as upstreamMount} from "./vendor/bloub/player/index.js";
import {resolveOptions} from "./vendor/bloub/player/options.js";
import {createSampler} from "./vendor/bloub/player/sampler.js";
import {resolveAction} from "./vendor/bloub/states/index.js";
import {trackPointer} from "./vendor/bloub/player/pointer.js";
let nativeWebGL=false;
try{
 const probe=document.createElement("canvas"),gl=probe.getContext("webgl2");
 nativeWebGL=!!gl;gl?.getExtension("WEBGL_lose_context")?.loseContext();
}catch{}
export {nativeWebGL};
const assets={};
function poster(type){if(!assets[type]){let image=new Image();image.src=new URL("./vendor/bloub/posters/"+type+".png",import.meta.url).href;assets[type]=image}return assets[type]}
function rgb(color){return "rgb("+color.map(x=>Math.round(x*255)).join(",")+")"}
function fallbackMount(canvas,initial){
 const context=canvas.getContext("2d"),sampler=createSampler(),pointer=trackPointer(canvas);
 let opts=resolveOptions(initial),gesture,request=0,discarded=false;
 function render(ms){
  if(discarded)return;
  const scene=opts.scene,dpr=Math.min(devicePixelRatio||1,2),size=scene.size,w=Math.max(1,Math.round(size*dpr));
  if(canvas.width!==w||canvas.height!==w){canvas.width=w;canvas.height=w}
  if(canvas.style.width!==size+"px"){canvas.style.width=size+"px";canvas.style.height=size+"px"}
  context.clearRect(0,0,w,w);
  const material=scene.material.type;
  if(material!=="flat"){
   const img=poster(material);if(img.complete&&img.naturalWidth){const scale=w*.68/Math.max(img.width,img.height);const a=img.width*scale,b=img.height*scale;context.drawImage(img,(w-a)/2,(w-b)/2,a,b)}
   sampler.suspend();
  }else{
   const frame=sampler.sample(opts,ms,scene.follow?pointer.read(true)?.gaze??null:null,gesture);gesture=undefined;
   const tr=frame.transform,sc=w/3.05;
   context.save();context.translate(w/2+tr.x*sc,w/2+tr.y*sc);context.rotate(tr.roll);context.scale(sc*tr.scaleX,sc*tr.scaleY);
   const radii=frame.body.radii;context.beginPath();for(let i=0;i<radii.length;i++){const a=i/radii.length*Math.PI*2,x=Math.cos(a)*radii[i],y=Math.sin(a)*radii[i];i?context.lineTo(x,y):context.moveTo(x,y)}context.closePath();context.fillStyle=rgb(scene.colors.body);context.fill();
   context.fillStyle=rgb(scene.colors.eyes);for(const eye of frame.eyes){context.beginPath();eye.points.forEach(({x,y},i)=>i?context.lineTo(x,y):context.moveTo(x,y));context.closePath();context.fill()}context.restore();
  }
  if(!scene.paused&&!document.hidden&&canvas.getClientRects().length)request=requestAnimationFrame(render);
 }
 function schedule(){cancelAnimationFrame(request);request=requestAnimationFrame(render)}
 function update(options){opts=resolveOptions(options,opts);if(opts.scene.follow&&!opts.scene.paused)pointer.start(false);else pointer.stop();schedule()}
 update(initial);
 // Posters may finish loading while paused.
 for(const key of ["plush","sticker","matrix"]){const img=poster(key);if(!img.complete)img.addEventListener("load",schedule,{once:true})}
 const observer=new IntersectionObserver(entries=>{if(entries.some(e=>e.isIntersecting))schedule();else{cancelAnimationFrame(request);sampler.suspend()}});observer.observe(canvas);
 return {canvas,update,play(action,direction){if(!opts.scene.paused&&opts.scene.state.allowActions){gesture={action:resolveAction(action,direction),direction};schedule()}},replay(){sampler.rewind();schedule()},destroy(){discarded=true;cancelAnimationFrame(request);pointer.stop();observer.disconnect()}};
}
export function mountAvatar(canvas,options){return nativeWebGL?upstreamMount(canvas,options):fallbackMount(canvas,options)}
