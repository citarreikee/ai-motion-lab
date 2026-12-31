/* Actual upstream Bloub player. Copyright 2026 Jérémy Perret and MeowSora; MIT (vendor/bloub/LICENSE.txt). */
import {mountAvatar,nativeWebGL} from "./bloub-host.js";
const presets={
 cloud:{shape:"cloud",material:"flat",color:"blue",expression:"smile",state:"idle"},
 plush:{shape:"octopus",material:"plush",color:"orange",expression:"curious",state:"idle"},
 sticker:{shape:"ghost",material:"sticker",color:"purple",expression:"unsure",state:"think"},
 matrix:{shape:"squircle",material:"matrix",color:"turquoise",expression:"focus",state:"work"}
};
const paused=matchMedia("(prefers-reduced-motion: reduce)").matches;const theme=()=>document.documentElement.dataset.theme==="light"?"light":"dark";
const entries=[];
if(!nativeWebGL)document.querySelector(".bloub-credit").textContent="MeowSora · MIT · 部分材质原版静态预览";
for(let tile of document.querySelectorAll("[data-bloub]")){
 const options={...presets[tile.dataset.bloub],size:56,paused,follow:false};
 const handle=mountAvatar(tile.querySelector("canvas"),{...options,theme:theme()});
 entries.push({handle,options});
}
new MutationObserver(()=>entries.forEach(({handle,options})=>handle.update({...options,theme:theme()}))).observe(document.documentElement,{attributes:true,attributeFilter:["data-theme"]});
addEventListener("pagehide",()=>entries.forEach(({handle})=>handle.destroy()),{once:true});
