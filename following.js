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
   let partial=false;
   const add=(id,live,author,title,cover)=>{
     if(!author)return;
     items.push({id:String(id||''),live,author,title,cover:String(cover||'').replace(/^http:/,'https:').replace(/^\/\//,'https://')});
   };
   const read=async url=>(await fetch(url,{credentials:'include',cache:'no-store'})).json();
   if(host==='api.live.bilibili.com'){
     let d=JSON.parse(document.querySelector('pre')?.textContent||document.body.innerText);
     if(d.code===-101)return {error:'guest'};
     if(d.code!==0||!Array.isArray(d.data?.list))throw Error();
     const pages=d.data.totalPage||1;
     const seen=new Set();
     for(let p=1;p<=Math.min(pages,100);p++){
       if(p>1){
          try{d=await read('/xlive/web-ucenter/user/following?page='+p+'&page_size=10')}catch{partial=true;break}
          if(d.code!==0||!d.data?.list){partial=true;break}
       }
       const before=seen.size;
       for(const r of d.data.list){
         if(seen.has(r.uid))continue;
         seen.add(r.uid);
         add(r.roomid,+r.live_status===1,r.uname,r.title,r.room_cover||r.face);
       }
       if(p>1&&seen.size===before){partial=true;break}
     }
     partial ||= pages>100;
   }else if(host==='www.douyu.com'){
     const d=await read('/wgapi/livenc/liveweb/follow/list');
     if(d.error===-99||d.error===-1)return {error:'guest'};
     if(d.error!==0||!Array.isArray(d.data?.list))throw Error();
     for(const r of d.data.list)
        add(r.room_id,+r.show_status===1&&!+r.videoLoop,r.nickname,r.room_name,r.room_src||r.avatar_small);
     partial=d.data.total>items.length;
   }else if(host==='www.douyin.com'){
     const seen=new Set();
     const paths=performance.getEntriesByType('resource').map(r=>new URL(r.name)).filter(u=>
       u.protocol==='https:'&&u.hostname.endsWith('.douyin.com')&&u.pathname==='/aweme/v1/web/user/following/list/');
     if(!paths.length)throw Error();
     for(const url of paths.slice(-4).reverse()){
       const d=await read(url).catch(()=>null);
       if(d?.status_code!==0||!Array.isArray(d.followings))continue;
       seen.add('response');
       for(const a of d.followings){
         if(seen.has(a.sec_uid||a.uid))continue;
         seen.add(a.sec_uid||a.uid);
         let r={};try{r=JSON.parse(a.room_data)||{}}catch{}
         const id=r.owner?.web_rid||r.web_rid;
         add(id,+a.live_status===1,a.nickname,r.title||a.nickname,r.cover?.url_list?.[0]||a.avatar_medium?.url_list?.[0]);
       }
       partial=d.has_more||d.total>items.length;
       if(!partial)break;
     }
     if(!seen.has('response'))throw Error();
   }else throw Error();
   return {items,partial};
 })().then(result=>window.cloudFollowing=result).catch(()=>window.cloudFollowing={error:'network'});
 return null;
})()
