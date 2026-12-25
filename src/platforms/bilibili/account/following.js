(async ({read,add,items})=>{
  let partial=false;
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
  return {items,partial};
})
