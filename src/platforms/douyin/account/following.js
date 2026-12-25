(async ({read,add,items})=>{
  let partial=false;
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
  return {items,partial};
})
