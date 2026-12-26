(()=>{
 const native=typeof HTMLElement.prototype.showPopover==="function";
 window.cloudLayer={
   active(el){return el.hasAttribute('data-cloud-layer')},
   open(el){
     if(el.hasAttribute('data-cloud-layer')&&(!native||el.matches(':popover-open')))return;
     if(native){
       el.setAttribute('popover','manual');
       if(!el.matches(':popover-open'))el.showPopover();
       // Raising a replacement video must not bury the transparent chat or comments.
       if(el.hasAttribute('data-cloud-video')||el.hasAttribute('data-cloud-picture')){
         for(const layer of document.querySelectorAll('#cloud-comments[data-cloud-layer],#cloud-chat-overlay[data-cloud-layer]')){
           if(layer.matches(':popover-open')){layer.hidePopover();layer.showPopover()}
         }
       }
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
 html.cloud-watch :is(#video-background-proxy-holder,#multi-voice-index)[data-cloud-picture][data-cloud-layer],
 html.cloud-watch video[data-cloud-video][data-cloud-layer] {
   visibility:visible!important; display:block!important; position:fixed!important;
   inset:0!important;width:100vw!important;height:100vh!important;max-width:none!important;
   max-height:none!important;object-fit:contain!important;opacity:1!important;
   padding:0!important;margin:0!important;border:none!important;transform:none!important;
   background:#131419!important;cursor:pointer;pointer-events:auto!important;
 }
 html.cloud-watch video[data-cloud-video][data-cloud-layer][data-cloud-audio-only]{
   opacity:0!important;pointer-events:none!important
 }
 html.cloud-watch :is(#video-background-proxy-holder,#multi-voice-index)[data-cloud-picture] *{
   visibility:inherit!important;pointer-events:none!important
 }`;
 document.head.append(css);
 // Douyu and Bilibili voice rooms carry audio in a black placeholder video. The site's
 // background and speaker seats live in a separate layer, sometimes without
 // any animated canvas. Keep the audio element as the playback clock.
 let picture=null,voice=false,attachedAt=0;
 const douyu=location.hostname==='www.douyu.com';
 const bili=location.hostname==='live.bilibili.com';
 const biliSeats=()=>document.querySelector('#multi-voice-index:has(.multi-voice-users-ctnr)');
 function dropPicture(){
   if(picture){
     current?.removeAttribute('data-cloud-audio-only');
     window.cloudLayer.close(picture);
     picture.removeAttribute('data-cloud-picture');
     picture.removeEventListener('click',toggle);
   }
   picture=null;
   voice=false;
 }
 function syncPicture(){
   if(!douyu&&!bili)return;
   const holder=bili?biliSeats():document.querySelector('#video-background-proxy-holder');
   const isVoice=bili?!!holder:!!document.querySelector('#__h5player [class*="is-audio-"]');
   if(!isVoice){dropPicture();return}
   if(holder!==picture)dropPicture();
   voice=isVoice;
   if(!holder)return;
   if(!picture){
     picture=holder;
     current.setAttribute('data-cloud-audio-only','');
     picture.setAttribute('data-cloud-picture','');
     picture.addEventListener('click',toggle);
   }
   window.cloudLayer.open(picture);
 }
 function release(){
   dropPicture();
   if(!current)return;
   current.muted=true;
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
 function delivered(v){
   const quality=v.getVideoPlaybackQuality();
   return Math.max(0,quality.totalVideoFrames-quality.droppedVideoFrames);
 }
 function visible(v){
   if(!v?.isConnected||(v!==picture&&(!v.videoWidth||!v.videoHeight)))return false;
   const style=getComputedStyle(v);
   if(style.visibility!=='visible'||style.opacity==='0'||style.display==='none')return false;
   const rect=v.getBoundingClientRect();
   if(rect.width<8||rect.height<8)return false;
   // A floating notice or a transparent chat control may cover the center.
   const hit=(x,y)=>{
     const target=document.elementFromPoint(rect.left+rect.width*x,rect.top+rect.height*y);
     return target===v||(v===picture&&v.contains(target));
   };
   return hit(.5,.5)||hit(.24,.35)||hit(.24,.7);
 }
 function best(){
   if(bili&&biliSeats()){
     const mic=document.querySelector('#live-player > video');
     if(mic?.videoWidth&&mic.readyState>=2)return mic;
   }
   return [...document.querySelectorAll("video")].filter(v=>v.videoWidth>100 && v.readyState>=2)
      .sort((a,b)=>Number(a.paused)-Number(b.paused)||b.clientWidth-a.clientWidth)[0];
 }
 function tick(){
   if(interacting)return;
   // Scanning every video forces layout on some sites. Only search on handover.
   let v=current?.isConnected&&current.videoWidth&&!current.paused?current:best();
   if(current&&!userPaused){
     const frames=delivered(current);
     if(frames!==lastFrame){lastFrame=frames;lastProgress=performance.now()}
     if(!voice&&performance.now()-lastProgress>2400){
       const next=[...document.querySelectorAll('video')].find(el=>el!==current&&(location.hostname!=='www.douyu.com'||el.id.startsWith('__video'))&&
         !el.paused&&el.videoWidth>100&&el.readyState>=3&&delivered(el)>0&&el.clientWidth>=innerWidth*.4);
       if(next){release();v=next}
     }
   }
   if(current && (!current.isConnected || !current.videoWidth || (!userPaused && current.paused && v!==current && v && !v.paused)))release();
   if(!current && v){
     // Keep the platform video ID intact. Douyu uses it during stream handover.
     lastFrame=-1;
     current=v;
     attachedAt=performance.now();
     if(location.hostname==='www.douyu.com')
       originalWidth=[v.style.getPropertyValue('width'),v.style.getPropertyPriority('width')];
     current.setAttribute('data-cloud-video','');
     
     current.addEventListener("click",toggle);
     if(current.paused&&!userPaused){current.muted=true;current.play().catch(()=>{});}
   }
   if(current){
     if(!current.hasAttribute('data-cloud-video'))current.setAttribute('data-cloud-video','');
     window.cloudLayer.open(current);
     syncPicture();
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
   raisePicture(){
     if(interacting||userPaused||!current)return;
     const layer=picture||current;
     // Re-stack the live layer without changing its URL, quality or audio.
     if(layer.isConnected){
       window.cloudLayer.close(layer);
       window.cloudLayer.open(layer);
     }
     tick();
   },
   repair(){
     if(interacting||userPaused)return;
     // Restore the same media element, preserving the live stream and quality.
     if(picture&&!visible(picture))dropPicture();
     if(!picture&&current&&!visible(current)){
       window.cloudLayer.close(current);
       current.setAttribute('data-cloud-video','');
       for(const key of ['display','visibility','opacity','pointer-events','transform','width','height'])
         if(current.style.getPropertyPriority(key)==='important')current.style.removeProperty(key);
     }
     tick();
   },
   stat(monitor=false){
     if(!current||!current.isConnected)tick();
     // The voice flag arrives after the first black frames. Bound the wait
     // so an ordinary low-resolution stream can still start.
     const pendingVoice=douyu&&current?.videoWidth===320&&current.videoHeight===240&&
       !voice&&performance.now()-attachedAt<3000;
     const waiting=pendingVoice||(voice&&douyu&&(!picture||
       !picture.querySelector('canvas,img,[class*="App-wrapper"]')));
     const failed=current||(!current&&location.hostname==='live.douyin.com'&&document.querySelector('.douyin-player video'));
     return [document.visibilityState,current?.videoWidth||0,current?.currentTime||0,
      current?delivered(current):0,!waiting&&visible(picture||current),
      current?.paused,current?.muted,document.title.slice(0,55),
      location.hostname==="live.bilibili.com" && !document.querySelector("video,#live-player"),window.cloudChat?.collapsed(),userPaused,current?.readyState,failed?.error?.code,window.cloudTakeEmojiRequest?.(),
      current?!current.paused&&current.currentTime>0:[...document.querySelectorAll("video,audio")].some(v=>!v.paused&&v.currentTime>0),
      current?.volume,current?.webkitAudioDecodedByteCount,monitor&&window.cloudControls?.takePictureCheck?.(),window.cloudChat?.reopenRequested?.()];
   }
 };
 // A decoded frame can arrive between regular maintenance ticks.
 for(const event of ["loadeddata","playing"])
   document.addEventListener(event,e=>{if(e.target instanceof HTMLVideoElement)tick()},true);
 setInterval(tick,450);
})()
