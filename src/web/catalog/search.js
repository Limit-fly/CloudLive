(()=>{
 const rows=[],seen=new Set(),host=location.hostname;
 const bili=host==='search.bilibili.com',fish=host==='www.douyu.com';
 const expected=bili?'live.bilibili.com':fish?host:'live.douyin.com';
 const lines=node=>node?.innerText?.split('\n').map(t=>t.trim()).filter(Boolean)||[];
 const parseLink=(CLOUD_PLATFORM_ADAPTER)({rows,seen,lines});
 for(const link of document.links){
   if(link.hostname!==expected||!/^\/\d+\/?$/.test(link.pathname))continue;
   const id=link.pathname.split('/')[1];
   if(seen.has(id))continue;
   const entry=parseLink(link);
   if(!entry)continue;
   const {box,title,author}=entry;
   if(!title)continue;
   let cover='';
   for(const el of box.querySelectorAll('img,video,[style*="background"]')){
     let u=[el.poster,...(el.tagName==="VIDEO"?[]:[el.currentSrc,el.src,el.dataset.src]),el.style.backgroundImage.match(/url\(["']?([^"')]+)/)?.[1]].find(x=>x?.startsWith("https://"));
     if(u&&!new URL(u).hostname.endsWith(".douyinvod.com")){cover=u;break;}
   }
   if(!cover&&!fish&&!bili){
     for(let el of [link,...box.querySelectorAll('*')]){
       const u=getComputedStyle(el).backgroundImage.match(/url\(["']?(https:[^"')]+)/)?.[1];
       if(u){cover=u;break;}
     }
   }
   if(bili)cover=cover.split('@')[0];
   rows.push({id,title,author,cover});seen.add(id);
 }
 return JSON.stringify(rows);
})()
