(()=>{
 const host=location.hostname;
 if(!['live.bilibili.com','www.douyu.com','live.douyin.com'].includes(host))return;
 window.cloudGifts?.stop();
 const abort=new AbortController(),result={path:location.pathname};
 let done=false,previous;
 function read(){
   if(previous&&previous.store===result.store&&previous.balance===result.balance&&previous.bag===result.bag&&previous.done===done)return 'same';
   previous={...result,done};
   return JSON.stringify(previous);
 }
 window.cloudGifts={stop(){abort.abort();delete window.cloudGifts},read};
 const pause=(delay=400)=>new Promise(resolve=>setTimeout(resolve,delay));
 async function wait(fn){
   for(let i=0;i<61&&!abort.signal.aborted;i++){
     const v=fn();if(v)return v;
     await pause(i<5?100:400);
   }
   throw Error();
 }
 const api=(path,origin=location.origin)=>wait(()=>{
   const entry=performance.getEntriesByType('resource').find(r=>r.name.split('?')[0]===origin+path);
   if(entry)return new URL(entry.name);
 });
 async function get(url){
   const response=await fetch(url,{credentials:'include',signal:abort.signal,redirect:'error'});
   if(!response.ok)throw Error();
   const x=await response.json();
   if((x.code??x.status_code??x.error??0)!=0||!x.data)throw Error();
   return x.data;
 }
 const number=x=>/^\d+(\.\d+)?$/.test(String(x));
 const price=(x,unit,scale=1)=>number(x)&&unit?Number(x)/scale+' '+unit:'标价未提供';
 const qty=x=>number(x)?'× '+x:'数量未提供';
 function rows(list){
   const seen=new Set();
   return list.filter(([name,,id])=>{
     if(!name||seen.has(id||name))return false;
     seen.add(id||name);return true;
   }).slice(0,2000).map(([name,value,id,image])=>[String(name).slice(0,48),value,String(id||''),image||'']);
 }
 async function bili(){
   const origin='https://api.live.bilibili.com';
   const path='/xlive/web-room/v1/giftPanel/roomGiftList';
   const url=new URL(path,origin);
   const original=performance.getEntriesByType('resource').find(r=>r.name.split('?')[0]===url.href);
   const params=original?new URL(original.name).searchParams:new URLSearchParams();
   const roomId=params.get('room_id')||location.pathname.match(/\/(\d+)(?:\/|$)/)?.[1];
   if(!roomId)return;
   url.searchParams.set('room_id',roomId);
   for(const key of ['area_id','area_parent_id'])url.searchParams.set(key,params.get(key)||'0');
   url.searchParams.set('platform','pc');
   url.searchParams.set('base_version','0');
   const id=url.searchParams.get('room_id');
   if(!/^\d+$/.test(id))return;
   await Promise.allSettled([
     get(url).then(d=>{
       const c=d.gift_config, index=new Map([...(c.base_config.list||[]),...(c.room_config||[])].map(g=>[String(g.id),g]));
       const panel=d.gift_data.room_gift_list;
       result.store=rows([...(panel.gold_list||[]),...(panel.silver_list||[])].map(item=>{
         const g=index.get(String(item.gift_id));
         return [g?.name,g?.coin_type==='gold'?price(g.price,'电池',100):price(g?.price,g?.coin_type==='silver'?'银瓜子':''),g?.id,g?.img_basic||g?.webp||g?.gif];
       }));
     }),
     get(origin+'/xlive/web-room/v1/gift/bag_list?room_id='+encodeURIComponent(id)).then(d=>{
       if(d.list===null||Array.isArray(d.list))
         result.bag=(d.list||[]).filter(g=>g.gift_num>0).map(g=>[g.gift_name||g.name||'礼物 '+g.gift_id,qty(g.gift_num),String(g.gift_id),g.img_basic||g.gift_img||g.gift_icon||d.gift_config?.[g.gift_id]?.img_basic||""]);
     }),
     api('/xlive/web-room/v1/index/getInfoByUser',origin).then(get).catch(()=>get(origin+'/xlive/web-room/v1/index/getInfoByUser?room_id='+id)).then(d=>{
       if(number(d.wallet?.gold))result.balance=price(d.wallet.gold,'电池',100);
     })
   ]);
 }
 async function douyu(){
   const cards=()=>[...document.querySelectorAll('.ToolbarGiftCard')].map(e=>[
     e.querySelector('.ToolbarGiftCard-name')?.textContent.trim(),
     e.querySelector('.ToolbarGiftCard-price')?.textContent.trim()||'标价未提供','',e.querySelector('img')?.src]);
   // The quick bar is only a subset. Read the expanded list once per refresh.
   let catalog=[],webCards=[];
   const merge=()=>{
     const byName=new Map(catalog.map(row=>[row[0],row]));
     for(const [name,cost,,icon] of webCards){
       const info=byName.get(name);
       byName.set(name,[name,cost==='标价未提供'&&info?info[1]:cost,info?.[2]||'',info?.[3]||icon]);
     }
     if(byName.size)result.store=rows([...byName.values()]);
   };
   await Promise.allSettled([
     (async()=>{
       await wait(()=>document.querySelector('.ToolbarGiftCard-name'));
       webCards=rows(cards());merge();
       if(window.cloudReadBag||abort.signal.aborted||window.cloudOrder?.pending)return;
       const more=document.querySelector('.ToolbarGiftArea-arrowMoreEnter');
       if(!more||more.closest('a,form')||/赠送|充值|购买/.test(more.textContent))return;
       const expanded=()=>document.querySelector('.GiftExpandPanel.is-show');
       const opened=!expanded();
       if(opened)more.click();
       try{
         for(let n=0;n<12&&!abort.signal.aborted;n++){
           await pause(150);
           if(window.cloudOrder?.pending||abort.signal.aborted)return;
           if(!expanded())continue;
           const full=rows(cards());
           if(full.length>webCards.length){webCards=full;merge();break}
         }
       }finally{
         if(opened&&more.isConnected&&expanded()&&!window.cloudOrder?.pending)more.click();
       }
     })(),
     api('/api/gift/v5/web/list').then(async url=>{
       try{return await get(url)}catch{
         await pause();return get(url);
       }
     }).then(d=>{
       catalog=rows(d.giftList.map(g=>[g.name,g.priceInfo?.priceType==='YUCHI'?price(g.priceInfo.price,'鱼翅',100):'标价未提供',g.id,g.basicInfo?.giftPic?.[0]?.src?g.picUrlPrefix+g.basicInfo.giftPic[0].src:'']));
       merge();
     }).catch(()=>{}),
     wait(()=>{
       const values=[...document.querySelectorAll('.InteractABAd-valueInfo--item')].map(e=>e.textContent.trim().match(/(鱼翅|鱼丸)\s*[:：]?\s*([\d,.]+[万亿]?)/)).filter(Boolean);
       if(values.length)result.balance=values.map(m=>m[2]+' '+m[1]).join('  ·  ');
       // The first paint contains two zero placeholders even for logged-in users.
       return values.length>=2&&values.some(m=>parseFloat(m[2])>0);
     }),
     (async()=>{
       if(!window.cloudReadBag)return;
       const button=await wait(()=>document.querySelector('.ToolbarGiftCard')&&document.querySelector('.ToolbarGiftArea-backpack'));
       if(!button.textContent.includes('背包')||button.closest('a,form')||abort.signal.aborted)return;
       const opened=!document.querySelector('.BackpackExpandPanel.is-show');
       if(opened){button.click();await pause(2100);}
       try{
         await wait(()=>{
           const panel=document.querySelector('.BackpackExpandPanel.is-show');
           if(!panel)return false;
           const items=[...panel.querySelectorAll('.ToolbarBackpack-giftItem,.ToolBarBackpack-giftItem')];
           if(!items.length&&!panel.querySelector('.ToolBarBackpack-giftEmpty')&&!/背包空空|暂无道具|背包为空|背包里还没有/.test(panel.textContent))return false;
           result.bag=items.map(e=>[e.querySelector('.ToolbarBackpack-giftItem--name,.ToolBarBackpack-giftItem--name')?.textContent.trim(),
             qty(e.querySelector('.ToolbarBackpack-giftItem--count,.ToolBarBackpack-giftItem--count')?.textContent.match(/\d+/)?.[0]),'',e.querySelector('img')?.src||'']).filter(x=>x[0]);
           return true;
         });
       }finally{if(opened&&button.isConnected&&document.querySelector('.BackpackExpandPanel.is-show'))button.click()}
     })()
   ]);
 }
 async function douyin(){
   await Promise.allSettled([
     api('/webcast/wallet/info/').then(get).then(d=>{
       if(number(d.diamond)&&d.user_id&&String(d.user_id)!=='0')result.balance=price(d.diamond,'抖币');
     }),
     api('/webcast/gift/list/').then(get).then(d=>{
       const pages=d.pages||[],bag=pages.filter(p=>/背包/.test(p.page_name));
       const all=ps=>ps.flatMap(p=>[...(p.gifts||[]),...(p.remaining_gifts||[])]);
       const list=pages.length?all(pages.filter(p=>!bag.includes(p))):d.gifts;
       result.store=rows(list.map(g=>[g.name,price(g.diamond_count,'抖币'),g.id,g.image?.url_list?.[0]]));
       if(bag.length){
         const gifts=all(bag);
         if(gifts.length||bag.every(p=>p.has_more_gifts===false&&!p.lite_gifts?.length))
           result.bag=rows(gifts.map(g=>[g.name,qty(g.gift_num??g.prop_count??g.count),g.id,g.image?.url_list?.[0]]));
       }
     })
   ]);
 }
 (host==='live.bilibili.com'?bili():host==='www.douyu.com'?douyu():douyin()).catch(()=>{}).finally(()=>done=true);
})()
