// Isolate the official fan-club details. Purchase and join actions belong to the user.
(([mode,id,,host])=>{
 if(mode!=='club'||location.origin!=='https://'+host||!['/'+id,'/blanc/'+id].includes(location.pathname.replace(/\/$/,'')))return '';
 if(window.cloudClub)return window.cloudClub();
 const b=host==='live.bilibili.com',y=host==='www.douyu.com',d=host==='live.douyin.com';
 const q=(s,r=document)=>r?.querySelector(s),all=s=>[...document.querySelectorAll(s)];
 const follow=q(b?'#head-info-vm .not-yet-follow':y?'[class*="firstRowContainer__"] [class*="followButton__"]':'.__leftContainer [data-e2e=live-followbutton]');
 const entry=b?q('#head-info-vm .followed .left-part'):y?q('[class*="fansClubBox__"]'):d&&all('.__leftContainer button').find(e=>e.offsetWidth&&/^\s*(?:\d*|\+?加)粉丝团\s*$/.test(e.textContent));
 if(!entry?.offsetWidth)return follow?.offsetWidth?'follow-required':'';
 if(d){
   // Wait for the actual navigation label. The same area can rotate to a
   // paid badge offer; that offer is never an automatic action.
   if(document.readyState==='loading'||!document.querySelector('#chatroom'))return '';
 }
 const before=new Set(all('iframe'));
 const css=document.createElement('style');
 css.textContent=`
 html,body{overflow:hidden!important;margin:0!important;background:#f8f9fc!important}
 body *{visibility:hidden!important;pointer-events:none!important}
 body [data-club-panel],body [data-club-panel] *{visibility:visible!important;pointer-events:auto!important}
 body *:has([data-club-panel]){transform:none!important;filter:none!important;contain:none!important;overflow:visible!important;opacity:1!important}
 body [data-club-panel]{display:block!important;position:fixed!important;inset:50% auto auto 50%!important;transform:translate(-50%,-50%) scale(var(--club-fit,1))!important;transform-origin:center!important;max-width:none!important;max-height:none!important;margin:0!important;border-radius:14px!important;z-index:2147483600!important;opacity:1!important}
 body [data-club-panel] :is([href*="recharge" i],[class*="recharge" i],[data-no-charge]){display:none!important}
 `;
 let panel,measured=false;
 // Bilibili's iframe spans the page, while its actual fan card is narrower.
 // Douyin can reserve an entire player height below a short Lynx card.
 function measure(doc){
   let width=panel.offsetWidth,height=panel.offsetHeight;
   if(b){
     const card=doc?.querySelector('.container,.bg-container');
     width=card?.offsetWidth||495;
     height=card?.offsetHeight||680;
   }else if(d&&doc?.body){
     let bottom=0;
     const roots=[doc.body];
     for(let i=0;i<roots.length&&i<400;i++){
        for(const el of roots[i].querySelectorAll('*')){
           if(el.shadowRoot)roots.push(el.shadowRoot);
           if(el.childElementCount>2||!el.textContent?.trim()||el.textContent.length>60)continue;
           const rect=el.getBoundingClientRect();
           if(rect.width>0&&rect.height>0&&rect.top<height)bottom=Math.max(bottom,rect.bottom);
        }
     }
     if(bottom>280)height=Math.min(height,Math.max(590,Math.ceil(bottom+50)));
     else height=Math.min(height,620);
   }
   if(width<200||height<180)return false;
   panel.style.setProperty('width',width+'px','important');
   panel.style.setProperty('height',height+'px','important');
   window.cloudClubSize=[width,height];
   return true;
 }
 function fit(){
   if(!panel?.isConnected)return;
   panel.style.setProperty('--club-fit',String(Math.min(1,innerWidth/panel.offsetWidth,innerHeight/panel.offsetHeight)));
 }
 window.cloudClub=()=>{
    if(!panel?.isConnected)panel=b?q('iframe[src*="/p/html/live-app-fanspanel/"]'):y?q('.FansClubPanel.is-show iframe'):all('iframe').find(f=>!before.has(f)&&f.src.startsWith('blob:https://live.douyin.com/')&&f.offsetWidth>=330&&f.offsetWidth<=450&&f.offsetHeight>360);
    if(!panel||panel.offsetWidth<200||panel.offsetHeight<180)return '';
    if(!css.isConnected){
       window.cloudChat?.show(false,false);window.cloudPlayer?.watch(false);
       all('video,audio').forEach(v=>{v.muted=true;v.pause()});
       panel.style.setProperty('width',(b?495:panel.offsetWidth)+'px','important');
       panel.style.setProperty('height',(b?680:d?807:panel.offsetHeight)+'px','important');
       document.head.append(css);
       panel.dataset.clubPanel='';
       addEventListener('resize',fit);
    }
    fit();
    const doc=panel.contentDocument;
    if(doc&&(!doc.body||doc.readyState==='loading'))return '';
    // Douyu creates a full-size, empty iframe before its fan card mounts.
    // Keep the loading state until the frame actually paints its content.
    if(y&&doc){
       const text=doc.body.innerText?.trim();
       if(!text||/^(?:正在)?加载中[.…。]*$/.test(text))return '';
    }
    if(d&&doc&&!doc.querySelector('lynx-view')&&!doc.body.textContent.trim())return '';
    if(!measured){
       measured=measure(doc);
       if(!measured)return '';
       fit();
    }
    if(doc?.body){
       window.cloudPanelTheme?.(doc);
       for(const e of doc.querySelectorAll('button,span,a,div')){
         if(!e.childElementCount&&/^(去|立即)?充值$/.test(e.textContent.trim()))e.dataset.noCharge='';
       }
       if(!doc.getElementById('cloudClubCss')){
          const style=doc.createElement('style');style.id='cloudClubCss';
          style.textContent='[data-no-charge],[href*="recharge" i]{display:none!important}';
          doc.head.append(style);
       }
    }
    return document.elementFromPoint(innerWidth/2,innerHeight/2)===panel?'ready':'';
 };
 if(!entry.closest('a,form')&&!/赠送|支付|确认|开通|充值|钻石|鱼翅|电池/.test(entry.textContent))(b?entry.firstElementChild||entry:entry).click();
 return '';
})
