/*
 * Motion Lab integration UI. The actual animation, geometry, material shaders and
 * player are the upstream Bloub engine, vendored at commit 5e8392623d2da16504d67ba6eeb36038963510d0.
 * See vendor/bloub/LICENSE.txt. Copyright (c) 2026 Jérémy Perret and MeowSora.
 */
import {SHAPES,COLORS,STATES,ACTIONS,EXPRESSIONS} from "./vendor/bloub/index.js";
import {MATERIALS} from "./vendor/bloub/player/index.js";
import {mountAvatar,nativeWebGL} from "./bloub-host.js";
const $=s=>document.querySelector(s);
const names={circle:"圆球",triangle:"三角",diamond:"菱形",squircle:"圆角方块",capsule:"胶囊",hexagon:"六边",pebble:"卵石",cloud:"云朵",droplet:"水滴",ghost:"幽灵",spark:"闪光",pentagon:"五边",octopus:"章鱼",flower:"花朵",flat:"平面",plush:"毛绒",sticker:"镭射贴纸",matrix:"点阵屏",idle:"待机",listen:"聆听",think:"思考",work:"执行",speak:"回答",sleep:"睡眠",natural:"自然",focus:"专注",curious:"好奇",unsure:"疑惑",smile:"微笑",surprise:"惊讶",concern:"担心",firm:"坚定",drowsy:"困倦",auto:"自动",center:"正前",up:"向上",side:"侧向",nod:"点头",shake:"摇头",tilt:"歪头",glance:"瞥一眼",startle:"吃惊",hop:"跳跃",laugh:"笑",wink:"眨眼",peek:"探头",stretch:"伸展",ink:"墨色",brown:"棕色",red:"红",orange:"橙",amber:"琥珀",green:"绿",turquoise:"青",blue:"蓝",purple:"紫",pink:"粉",gray:"灰"};
const galleryExpressions={circle:"natural",triangle:"smile",diamond:"focus",squircle:"curious",capsule:"focus",hexagon:"smile",pebble:"unsure",cloud:"smile",droplet:"surprise",ghost:"unsure",spark:"smile",pentagon:"smile",octopus:"curious",flower:"smile"};
const presets=[
 {id:"cloud",name:"云朵 · 平面",shape:"cloud",material:"flat",color:"blue",expression:"smile",state:"idle"},
 {id:"plush",name:"章鱼 · 毛绒",shape:"octopus",material:"plush",color:"orange",expression:"curious",state:"idle"},
 {id:"sticker",name:"幽灵 · 镭射",shape:"ghost",material:"sticker",color:"purple",expression:"unsure",state:"think"},
 {id:"matrix",name:"圆角 · 点阵",shape:"squircle",material:"matrix",color:"turquoise",expression:"focus",state:"work"}
];
let theme="dark";try{theme=localStorage.getItem("motion-lab-theme")==="light"?"light":"dark"}catch{}
let activePreset=presets.find(p=>p.id===new URLSearchParams(location.search).get("preset"))??presets[nativeWebGL?1:0];
let settings={...activePreset,view:"auto",follow:true,brush:true,paused:matchMedia("(prefers-reduced-motion: reduce)").matches,size:320,theme,level:undefined};
let chat=false,auto=false,autoTimer=null,main=null,small=null,previews=[];
const validStates=["idle","listen","think","work","speak","sleep"];
const supportsFollow=()=>STATES.some(s=>s.id===settings.state&&s.follow);
const opts=(s,size=s.size,paused=s.paused)=>({shape:s.shape,expression:s.expression,color:s.color,state:s.state,material:s.material==="plush"?{type:"plush",brush:!!s.brush}:s.material,view:s.view??"auto",follow:!!s.follow&&supportsFollow(),size,theme,paused,level:s.level,onRenderStatus(status){if(status==="unavailable"||status==="error"||status==="lost"){const el=$("#error");el.hidden=false;el.textContent=status==="lost"?"WebGL 上下文暂时丢失，正在等待恢复。":"设备当前无法运行 Bloub 原版 WebGL 2。可打开官方 Playground，也可以返回粒子库。"}else if(status==="ready")$("#error").hidden=true},onMaterialError(error){const el=$("#error");el.hidden=false;el.textContent="原版材质暂时无法载入，请重播或切换材质。";console.error("Bloub material",error)}});
function getSize(){return Math.min(settings.size,Math.max(120,$("#visual").clientWidth-10));}
function updatePlayers(){if(main)main.update(opts(settings,getSize(),settings.paused||chat));if(small)small.update(opts(settings,40,settings.paused||!chat));}
function patch(p){settings={...settings,...p};updatePlayers();sync();}
function group(id,values,fn){let target=$("#"+id);for(const v of values){let b=document.createElement("button");b.type="button";b.className="choice";b.dataset.value=v;b.textContent=names[v]??v;b.setAttribute("aria-pressed","false");b.onclick=()=>fn(v);target.append(b)}}
function mark(id,value){$("#"+id).querySelectorAll("button").forEach(e=>{if(e.hasAttribute("aria-pressed"))e.setAttribute("aria-pressed",String(e.dataset.value===value))});}
function choosePreset(p){activePreset=p;stopAuto();patch({...p,level:undefined,view:"auto",brush:true,paused:settings.paused})}
function stopAuto(){auto=false;clearTimeout(autoTimer);autoTimer=null;$("#auto").setAttribute("aria-pressed","false")}
function autoNext(){if(!auto)return;const cycle=["idle","listen","think","work","speak","sleep"],i=cycle.indexOf(settings.state),next=cycle[(i+1)%cycle.length];patch({state:next,level:undefined});autoTimer=setTimeout(autoNext,next==="think"?3500:2300)}
function sync(){
 document.documentElement.dataset.theme=theme;$("#theme").textContent=theme==="dark"?"亮色":"暗色";
 $("#currentName").textContent=names[settings.shape]+" · "+names[settings.material];
 $("#shapeName").textContent=names[settings.shape];
 $("#status").textContent=names[settings.state];$("#chat-state").textContent=settings.state==="think"?"正在思考":settings.state==="speak"?"正在回答":names[settings.state];
 const state=STATES.find(s=>s.id===settings.state);$("#duration").textContent=(state?.duration??0).toFixed(1)+" s";
 for(const [k,v] of Object.entries({shapes:settings.shape,materials:settings.material,states:settings.state,expressions:settings.expression,views:settings.view,colors:settings.color}))mark(k,v);
 $("#pause").textContent=settings.paused?"播放":"暂停";$("#pause").setAttribute("aria-pressed",String(settings.paused));
 $("#brushRow").hidden=settings.material!=="plush";$("#brush").checked=settings.brush;$("#follow").checked=settings.follow;$("#follow").disabled=!supportsFollow();
 $("#levelRow").hidden=!["listen","speak"].includes(settings.state);$("#levelValue").textContent=settings.level===undefined?"自动":Math.round(settings.level*100)+"%";if(settings.level!==undefined)$("#level").value=Math.round(settings.level*100);
 $("#size").value=settings.size;$("#sizeValue").textContent=settings.size;
 $("#hint").textContent=settings.material==="plush"?"拖动毛绒，感受原版梳理、按压与回弹。":"选择状态或单次动作，体验原版无缝过渡。";
 if(!nativeWebGL){const flat=settings.material==="flat";$("#error").hidden=false;$("#error").textContent=flat?"当前浏览器不支持 WebGL 2；平面使用 Bloub 原版动作引擎与轮廓数据，兼容绘制。":"当前浏览器不支持 WebGL 2；这里展示作者原版静态效果图。切换「平面」仍可体验原版动作，实时材质需要 WebGL 2。";$("#hint").textContent=flat?"原版姿态与动画，可切换状态和表情。":"作者原版效果图，不是自行重绘。";$("#render-mode").textContent=flat?"原版动作 · 兼容绘制":"原版静态效果图";}

 $("#presets").querySelectorAll("button").forEach(b=>b.setAttribute("aria-pressed",String(b.dataset.preset===activePreset?.id&&settings.shape===activePreset.shape&&settings.material===activePreset.material)));
 $("#actions").querySelectorAll("button").forEach(b=>{b.disabled=settings.paused||settings.state==="sleep"||(!nativeWebGL&&settings.material!=="flat")});
 const posterOnly=!nativeWebGL&&settings.material!=="flat";
 for(const id of ["shapes","colors","states","expressions","views"])$("#"+id).querySelectorAll("button").forEach(b=>b.disabled=posterOnly);
 for(const id of ["brush","customColor","pause","replay","auto","level","voiceAuto"])$("#"+id).disabled=posterOnly;
 $("#follow").disabled=posterOnly||!supportsFollow();
 if(posterOnly){stopAuto();$("#currentName").textContent=names[settings.material]+" · 原版效果图";$("#chat-state").textContent="原版静态效果图";$("#status").textContent="静态预览";}

 $("#colors").querySelectorAll("button").forEach(b=>{const c=COLORS.find(x=>x.id===b.dataset.value);b.style.setProperty("--color",c[theme])});
}
group("shapes",SHAPES.map(s=>s.id),v=>{activePreset=null;patch({shape:v,expression:galleryExpressions[v]??"natural",color:SHAPES.find(s=>s.id===v).color})});
group("materials",MATERIALS,v=>{activePreset=null;patch({material:v})});
group("states",validStates,v=>{stopAuto();patch({state:v,level:undefined})});
group("expressions",EXPRESSIONS.map(x=>x.id),v=>patch({expression:v}));group("views",["auto","center","up","side"],v=>patch({view:v}));
group("actions",ACTIONS.map(x=>x.id),v=>{(chat?small:main)?.play(v)});
for(const b of $("#actions").querySelectorAll("button"))b.removeAttribute("aria-pressed");
for(const col of COLORS){let b=document.createElement("button");b.type="button";b.className="swatch";b.dataset.value=col.id;b.title=names[col.id];b.setAttribute("aria-label",names[col.id]);b.setAttribute("aria-pressed","false");b.innerHTML="<i></i>";b.onclick=()=>patch({color:col.id});$("#colors").append(b)}
$("#customColor").oninput=e=>{patch({color:e.target.value});$("#hex").textContent=e.target.value.toUpperCase()};
$("#size").oninput=e=>patch({size:Number(e.target.value)});$("#brush").onchange=e=>patch({brush:e.target.checked});$("#follow").onchange=e=>patch({follow:e.target.checked});
$("#level").oninput=e=>patch({level:Number(e.target.value)/100});$("#voiceAuto").onclick=()=>{patch({level:undefined});(chat?small:main)?.replay()};
$("#pause").onclick=()=>{stopAuto();patch({paused:!settings.paused})};$("#replay").onclick=()=>{patch({paused:false});(chat?small:main)?.replay()};
$("#auto").onclick=()=>{if(auto){stopAuto();return}auto=true;$("#auto").setAttribute("aria-pressed","true");patch({state:"idle",paused:false,level:undefined});autoTimer=setTimeout(autoNext,1500)};
function switchView(toChat){chat=toChat;$("#visual").hidden=chat;$("#chat").hidden=!chat;$("#big").setAttribute("aria-pressed",String(!chat));$("#small").setAttribute("aria-pressed",String(chat));updatePlayers()}
$("#big").onclick=()=>switchView(false);$("#small").onclick=()=>switchView(true);
$("#theme").onclick=()=>{theme=theme==="dark"?"light":"dark";try{localStorage.setItem("motion-lab-theme",theme)}catch{};updatePlayers();previews.forEach(({handle,p})=>handle.update({...opts({...p,brush:false},84,false),follow:false,onRenderStatus:undefined,onMaterialError:undefined}));sync()};
const host=$("#presets");
for(const p of presets){let b=document.createElement("button");b.type="button";b.className="preset";b.dataset.preset=p.id;b.setAttribute("aria-pressed","false");let canvas=document.createElement("canvas");b.append(canvas);let label=document.createElement("span");label.textContent=p.name;b.append(label);host.append(b);b.onclick=()=>choosePreset(p);previews.push({p,handle:mountAvatar(canvas,{...opts({...p,brush:false},84,settings.paused),follow:false,onRenderStatus:undefined,onMaterialError:undefined})})}
main=mountAvatar($("#hero"),opts(settings,getSize(),settings.paused));small=mountAvatar($("#mini"),opts(settings,40,true));new ResizeObserver(()=>{if(!chat)updatePlayers()}).observe($("#visual"));
sync();
window.addEventListener("pagehide",()=>{stopAuto();main?.destroy();small?.destroy();previews.forEach(x=>x.handle.destroy())},{once:true});
