(()=>{
 if(location.hostname!=='www.douyu.com')return;
 // Read-only endpoint used by the room's own backpack. Never submit through this API.
 async function read(path,signal){
   if(location.pathname!==path||!/^\/\d{1,20}\/?$/.test(path))throw Error('room');
   const id=path.split('/')[1];
   const abort=new AbortController(),cancel=()=>abort.abort();
   if(signal?.aborted)throw Error('cancel');
   signal?.addEventListener('abort',cancel,{once:true});
   const timer=setTimeout(cancel,1800);
   try{
     const response=await fetch('/japi/prop/backpack/web/v5?rid='+id,{
       method:'GET',credentials:'same-origin',cache:'no-store',redirect:'error',signal:abort.signal
     });
     if(!response.ok)throw Error('http');
     const d=await response.json();
     if(location.pathname!==path||signal?.aborted||d.error!==0||!Array.isArray(d.data?.list))throw Error('invalid');
     if(!d.data.list.length&&d.data.validNum>0)throw Error('incomplete');
     const items=[];
     for(const g of d.data.list){
       if(!Number.isSafeInteger(g.count)||g.count<0||!g.name||!/^\d+$/.test(String(g.id))||
          !/^\d+$/.test(String(g.propType)))throw Error('invalid item');
       if(!g.count)continue;
       const src=g.propPic?.[0]?.src||'';
       const icon=src.startsWith('/')&&!src.startsWith('//')?(g.picUrlPrefix||'')+src:src;
       items.push([g.name.trim(),'× '+g.count,g.propType+':'+g.id,icon]);
     }
     return items;
   }finally{clearTimeout(timer);signal?.removeEventListener('abort',cancel)}
 }
 async function reconcile(path,key,name,initial,count,signal){
   const expected=initial-count;
   let emptySeen=false;
   for(const delay of [90,180,350,700,1200,1800]){
     await new Promise(resolve=>setTimeout(resolve,delay));
     if(signal.aborted||location.pathname!==path)return;
     let rows;
     try{rows=await read(path,signal)}catch{emptySeen=false;continue}
     const hits=rows.filter(r=>r[2]===key);
     if(hits.length>1||hits.some(r=>r[0]!==name)||(!hits.length&&rows.some(r=>r[0]===name))){
       emptySeen=false;continue;
     }
     const remaining=hits.length?Number(hits[0][1].slice(2)):0;
     if(remaining!==expected){emptySeen=false;continue}
     // A missing row is meaningful only in a complete response. Confirm it twice.
     if(!remaining&&!emptySeen){emptySeen=true;continue}
     return {bag:rows,remaining,count,status:'库存已减少 '+count+' 个，剩余 '+remaining+' 个'};
   }
   return {status:'库存尚未确认，请刷新背包核对，勿重复赠送',unverified:true};
 }
 window.cloudDouyuBag={read,reconcile};
})()
