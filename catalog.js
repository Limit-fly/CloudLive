(()=>{
 const result=[],seen=new Set();
 let lastCard;
 const bili=location.hostname==='live.bilibili.com';
 for(const a of document.links){
   if(a.hostname!==location.hostname||!/^\/\d+\/?$/.test(a.pathname))continue;
   const id=a.pathname.split('/')[1];
   if(seen.has(id))continue;
   let title,author,cover;
   if(bili){
     const text=s=>a.querySelector('[class*="'+s+'"]')?.textContent.trim();
     title=text("roomTitle_");author=text("nickName_");
     const pics=[...a.querySelectorAll('[style*="background-image"]')].map(el=>el.style.backgroundImage.match(/^url\(["']?([^"')]+)/)?.[1]).filter(Boolean);
     cover=pics.find(p=>p.includes('live-key-frame/'))||pics[0];
   }else{
     const lines=a.innerText.split('\n').map(s=>s.trim()).filter(Boolean);
     title=a.querySelector('[data-e2e="livecard-title"]')?.textContent.trim()||lines[1];
     author=a.querySelector('[data-e2e="livecard-metatext"]')?.textContent.trim()||lines[2];
     const img=a.querySelector("img");
     cover=img?.currentSrc||img?.src||img?.dataset.src;
   }
   if(!cover?.startsWith("https://")||!title)continue;
   lastCard=a;
   seen.add(id);
   result.push({id,title,author,cover});
 }
 if(result.length<30){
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
