(()=>{
 if(window.cloudFollowing)return window.cloudFollowing;
 if(window.cloudFollowingBusy||!document.body)return null;
 const host=location.hostname;
 if(host==='www.douyin.com'){
   if(!window.cloudFollowBuffer){
     performance.setResourceTimingBufferSize(1600);
     window.cloudFollowBuffer=true;
   }
   document.querySelectorAll('video').forEach(v=>{v.muted=true;v.pause()});
   if(!performance.getEntriesByType('resource').some(r=>r.name.includes('/aweme/v1/web/user/following/list/')))return null;
 }
 if(host==='api.live.bilibili.com'&&!document.querySelector('pre')&&!document.body.innerText.trim())return null;
 window.cloudFollowingBusy=true;
 (async()=>{
   const items=[];
   const add=(id,live,author,title,cover)=>{
     if(!author)return;
     items.push({id:String(id||''),live,author,title,cover:String(cover||'').replace(/^http:/,'https:').replace(/^\/\//,'https://')});
   };
   const read=async url=>(await fetch(url,{credentials:'include',cache:'no-store'})).json();
   const load=CLOUD_PLATFORM_ADAPTER;
   return load({read,add,items});
 })().then(result=>window.cloudFollowing=result).catch(()=>window.cloudFollowing={error:'network'});
 return null;
})()
