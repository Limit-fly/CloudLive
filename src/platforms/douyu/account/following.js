(async ({read,add,items})=>{
  let partial=false;
  const d=await read('/wgapi/livenc/liveweb/follow/list');
  if(d.error===-99||d.error===-1)return {error:'guest'};
  if(d.error!==0||!Array.isArray(d.data?.list))throw Error();
  for(const r of d.data.list)
     add(r.room_id,+r.show_status===1&&!+r.videoLoop,r.nickname,r.room_name,r.room_src||r.avatar_small);
  partial=d.data.total>items.length;
  return {items,partial};
})
