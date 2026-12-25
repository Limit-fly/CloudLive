(({rows,seen,lines})=>{
 // A single Douyu streamer result uses a button and a visible room number.
 for(const card of document.querySelectorAll('[class*="card__"]')){
   const parts=lines(card),action=parts.indexOf("看直播");
   if(action<3)continue;
   const id=parts.find(t=>t.includes("关注")&&t.includes("视频"))?.match(/(?:房间号|靓号)\s*[:：]?\s*(\d{2,20})/)?.[1];
   if(!id||seen.has(id))continue;
   const pictures=[...card.querySelectorAll("img")].map(el=>el.currentSrc||el.src||el.dataset.src).filter(s=>s?.startsWith("https://"));
   const cover=pictures.find(u=>u.includes("rpic.douyucdn.cn"))||pictures[0]||"";
   rows.push({id,title:parts[action-1],author:parts[0],cover});seen.add(id);
 }
 return link=>{
   let box,title,author;
     box=link.closest('[class*="card__"]');
     if(!box)return null;
     const text=lines(box);
     author=lines(link)[0]||text[0];title=text[2]||text[1];
   return {box,title,author};
 };
})
