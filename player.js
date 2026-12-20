(()=>{
 const native=typeof HTMLElement.prototype.showPopover==="function";
 window.cloudLayer={
   active(el){return el.hasAttribute('data-cloud-layer')},
   open(el){
     if(el.hasAttribute('data-cloud-layer')&&(!native||el.matches(':popover-open')))return;
     if(native){
       el.setAttribute('popover','manual');
       if(!el.matches(':popover-open'))el.showPopover();
     }
     el.setAttribute('data-cloud-layer','');
   },
   close(el){
     if(native&&el.matches(':popover-open'))el.hidePopover();
     el.removeAttribute('popover');
     el.removeAttribute('data-cloud-layer');
   }
 };
 if(!native)document.documentElement.classList.add('cloud-compat');

 if(window.cloudPlayer) return;
 let lastFrame=-1,lastProgress=0;
 let originalWidth;
 let current, volume=1, sound=false, interacting=false, userPaused=false, resumeAt=0;
 const css=document.createElement("style");
 css.textContent=`
 html.cloud-compat.cloud-watch body *:has([data-cloud-layer]) {
   transform:none!important;filter:none!important;perspective:none!important;
   contain:none!important;will-change:auto!important;overflow:visible!important;clip-path:none!important;
 }
 html.cloud-compat.cloud-watch [data-cloud-layer] {z-index:2147483647!important}
 html.cloud-watch,html.cloud-watch body {background:#131419!important;overflow:hidden!important}
 html.cloud-watch body {visibility:hidden!important}
 /* The unseen website should not keep animating decorative layers behind the player. */
 html.cloud-watch body :where(canvas,img,svg,[style*="animation"]):not([data-cloud-chat] *):not(#cloud-comments *){
   animation-play-state:paused!important;transition:none!important;will-change:auto!important;
   backdrop-filter:none!important;
 }
 html.cloud-watch video[data-cloud-video][data-cloud-layer] {
   visibility:visible!important; display:block!important; position:fixed!important;
   inset:0!important;width:100vw!important;height:100vh!important;max-width:none!important;
   max-height:none!important;object-fit:contain!important;opacity:1!important;
   padding:0!important;margin:0!important;border:none!important;transform:none!important;
   background:#131419!important;cursor:pointer;
 }`;
 document.head.append(css);
 function release(){
   if(!current)return;
   window.cloudLayer.close(current);
   current.removeAttribute("popover");
   if(originalWidth)current.style.setProperty('width',...originalWidth);
   originalWidth=null;
   current.removeAttribute("data-cloud-video");
   current.removeEventListener("click",toggle);
   current=null;
 }
 function toggle(e){
   e.stopPropagation();
   userPaused=!current.paused;
   if(!userPaused)current.play().catch(()=>{});
   else current.pause();
 }
 function best(){
   return [...document.querySelectorAll("video")].filter(v=>v.videoWidth>100 && v.readyState>=2)
      .sort((a,b)=>Number(a.paused)-Number(b.paused)||b.clientWidth-a.clientWidth)[0];
 }
 function tick(){
   if(interacting)return;
   // Scanning every video forces layout on some sites. Only search on handover.
   let v=current?.isConnected&&current.videoWidth&&!current.paused?current:best();
   if(current&&!userPaused&&location.hostname==='www.douyu.com'){
     const frames=current.getVideoPlaybackQuality().totalVideoFrames;
     if(frames!==lastFrame){lastFrame=frames;lastProgress=performance.now()}
     if(performance.now()-lastProgress>2400&&current.readyState<3){
       const next=[...document.querySelectorAll('video')].find(el=>el!==current&&el.id.startsWith('__video')&&
         !el.paused&&el.videoWidth>100&&el.readyState>=3&&el.getVideoPlaybackQuality().totalVideoFrames>0);
       if(next){release();v=next}
     }
   }
   if(current && (!current.isConnected || !current.videoWidth || (!userPaused && current.paused && v!==current && v && !v.paused)))release();
   if(!current && v){
     // Keep the platform video ID intact. Douyu uses it during stream handover.
     lastFrame=-1;
     current=v;
     if(location.hostname==='www.douyu.com')
       originalWidth=[v.style.getPropertyValue('width'),v.style.getPropertyPriority('width')];
     current.setAttribute('data-cloud-video','');
     
     current.addEventListener("click",toggle);
     if(current.paused&&!userPaused){current.muted=true;current.play().catch(()=>{});}
   }
   if(current){
     window.cloudLayer.open(current);
     // Douyu applies its own width on the original player ID when chat is toggled.
     if(originalWidth&&!current.style.width.includes('--chat-width'))
       current.style.setProperty('width','calc(100vw - var(--chat-width, 0px))','important');
     if(current.muted===sound)current.muted=!sound;
     if(Math.abs(current.volume-volume)>0.001)current.volume=volume;
     if(!userPaused && current.paused && !current.ended && current.readyState>=2 && performance.now()>resumeAt){
       resumeAt=performance.now()+2500;
       current.play().catch(()=>{});
     }
   }
 }
 window.cloudPlayer={
   watch(on){interacting=!on;document.documentElement.classList.toggle("cloud-watch",on); if(!on)release();else tick()},
   volume(n){volume=n;if(current&&Math.abs(current.volume-n)>.001)current.volume=n;},
   pausedByUser(){return userPaused;},
   audio(on){
     sound=on;
     for(const v of document.querySelectorAll('video')){
       const muted=!sound||v!==current;
       if(v.muted!==muted)v.muted=muted;
     }
   },
   stat(){
     return [document.visibilityState,current?.videoWidth||0,current?.currentTime||0,
      current?.getVideoPlaybackQuality().totalVideoFrames||0,
      !!current && document.elementFromPoint(innerWidth/2,innerHeight/2)===current,
      current?.paused,current?.muted,document.title.slice(0,55),
      location.hostname==="live.bilibili.com" && !document.querySelector("video,#live-player"),window.cloudChat?.collapsed(),userPaused,current?.readyState,current?.error?.code,window.cloudTakeEmojiRequest?.()];
   }
 };
 // A decoded frame can arrive between regular maintenance ticks.
 document.addEventListener("loadeddata",e=>{if(e.target instanceof HTMLVideoElement)tick()},true);
 setInterval(tick,450);
})()



