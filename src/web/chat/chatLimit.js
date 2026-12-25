(()=>{
 if(window.cloudChatLimit)return;
 const bili=location.hostname==='live.bilibili.com',fish=location.hostname==='www.douyu.com';
 let max=0,loading=false,next=0,retryByRoom=false;
 const valid=n=>Number.isInteger(n)&&n>0&&n<=32767;
 // The Bilibili allowance depends on the user. Reuse the room's own URL and
 // retain only the numeric limit. Retry while the player is still loading.
 async function allowance(){
   if(max||loading||Date.now()<next)return;
   next=Date.now()+3000;
   const endpoint='https://api.live.bilibili.com/xlive/web-room/v1/index/getInfoByUser';
   const urls=performance.getEntriesByType('resource').filter(r=>r.name.split('?')[0]===endpoint);
   const room=location.pathname.match(/^\/(?:blanc\/)?(\d+)/)?.[1];
   const fallback=room?endpoint+'?room_id='+room:'';
   const url=(retryByRoom&&fallback)||urls[0]?.name||fallback;
   if(!url)return;
   loading=true;
   const controller=new AbortController(),timer=setTimeout(()=>controller.abort(),6000);
   try{
     const res=await fetch(url,{credentials:'include',redirect:'error',signal:controller.signal});
     const n=Number((await res.json()).data?.property?.danmu?.length);
     if(valid(n))max=n;
   }catch{
     // Leave the draft editable while offline.
   }finally{
     clearTimeout(timer);loading=false;
     if(!max)retryByRoom=!retryByRoom;
   }
 }
 window.cloudChatLimit=text=>{
   if(bili)allowance();
   else{
     const field=document.querySelector(fish?'.ChatSpeak .ChatSend-txt[contenteditable=true]':'#chatInput [contenteditable=true]');
     const n=Number(field?.getAttribute('maxlength')||field?.getAttribute('data-max-length'));
     max=valid(n)?n:50;
   }
   // Count UTF-16 units, with double weight for non-ASCII on Bilibili.
   const used=bili?text.replace(/[^\x00-\x7f]/g,'xx').length:text.length;
   return [used,max];
 };
 if(bili)allowance();
})()
