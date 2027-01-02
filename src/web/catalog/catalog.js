(()=>{
 const result=[],seen=new Set();
 let lastCard;
 const parseCard=CLOUD_PLATFORM_ADAPTER;
 for(const a of document.links){
   if(a.hostname!==location.hostname||!/^\/\d+\/?$/.test(a.pathname))continue;
   const id=a.pathname.split('/')[1];
   if(seen.has(id))continue;
   const {title,author,cover}=parseCard(a);
   if(!title)continue;
   if(location.hostname!=='live.douyin.com'&&!cover?.startsWith('https://'))continue;
   lastCard=a;
   seen.add(id);
   result.push({id,title,author,cover});
 }
 if(location.hostname==='live.douyin.com'){
   // Step through the viewport so lazy covers can mount before the next batch.
   // The feed starts new previews even after pagination has gone idle.
   // This document is used only for listing rooms, never for playback.
   if(!window.cloudQuietDirectory){
     const stop=media=>{
       media.muted=true;
       media.autoplay=false;
       media.preload='none';
       if(!media.paused)media.pause();
     };
     document.addEventListener('play',event=>{
       if(event.target instanceof HTMLMediaElement)stop(event.target);
     },true);
     window.cloudQuietDirectory=stop;
   }
   for(const v of document.querySelectorAll('video,audio'))window.cloudQuietDirectory(v);
   for(let node=lastCard?.parentElement;node;node=node.parentElement){
     if(node.scrollHeight<=node.clientHeight+4||!/auto|scroll/.test(getComputedStyle(node).overflowY))continue;
     node.scrollTop+=Math.ceil(node.clientHeight*.86);
     break;
   }
 }else if(result.length<30){
   lastCard?.scrollIntoView({block:'end'});
   for(let node=lastCard?.parentElement;node;node=node.parentElement){
     if(node.scrollHeight>node.clientHeight&&/auto|scroll/.test(getComputedStyle(node).overflowY)){
       node.scrollTop=node.scrollHeight;
       break;
     }
   }
 }
 return JSON.stringify(result);
})()
