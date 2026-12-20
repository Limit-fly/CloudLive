(()=>{
 const rows=[],seen=new Set(),host=location.hostname;
 const bili=host==='search.bilibili.com',fish=host==='www.douyu.com';
 const expected=bili?'live.bilibili.com':fish?host:'live.douyin.com';
 const lines=node=>node?.innerText?.split('\n').map(t=>t.trim()).filter(Boolean)||[];
 // A single Douyu streamer result uses a button and a visible room number.
 if(fish)for(const card of document.querySelectorAll('[class*="card__"]')){
   const parts=lines(card),action=parts.indexOf("看直播");
   if(action<3)continue;
   const id=parts.find(t=>t.includes("关注")&&t.includes("视频"))?.match(/(?:房间号|靓号)\s*[:：]?\s*(\d{2,20})/)?.[1];
   if(!id||seen.has(id))continue;
   const pictures=[...card.querySelectorAll("img")].map(el=>el.currentSrc||el.src||el.dataset.src).filter(s=>s?.startsWith("https://"));
   const cover=pictures.find(u=>u.includes("rpic.douyucdn.cn"))||pictures[0]||"";
   rows.push({id,title:parts[action-1],author:parts[0],cover});seen.add(id);
 }
 for(const link of document.links){
   if(link.hostname!==expected||!/^\/\d+\/?$/.test(link.pathname))continue;
   const id=link.pathname.split('/')[1];
   if(seen.has(id))continue;
   let box,title,author;
   if(bili){
     box=link.closest('.bili-live-card');
     if(!box)continue;
     const text=lines(box);
     title=box.querySelector('[class*="__title"]')?.textContent.trim()||text.at(-2);
     author=box.querySelector('[class*="__author"],[class*="__name"]')?.textContent.trim()||text.at(-1);
   }else if(fish){
     box=link.closest('[class*="card__"]');
     if(!box)continue;
     const text=lines(box);
     author=lines(link)[0]||text[0];title=text[2]||text[1];
   }else{
     box=link.parentElement?.parentElement;
     const text=lines(box);
     author=text.find(t=>t.startsWith('@'))?.slice(1);title=text.find(t=>!t.startsWith('@')&&t!=='直播中');
     if(!author)continue;
   }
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
