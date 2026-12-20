// Only the gold membership navigation in the live host's header.
(([mode,,,host])=>{
 if(mode!=='member'||host!=='live.douyin.com'||location.origin!=='https://live.douyin.com')return '';
 if(window.cloudCheckout)return window.cloudCheckout();
 const frames=()=>[...document.querySelectorAll('iframe')];
 let before,opened=false,panel,pressed=0;
 // Lynx can reuse a hidden dialog or put feedback inside a shadow tree.
 const selector='iframe,[role="alert"],[role="dialog"],[class*="toast" i],[class*="modal" i],[class*="dialog" i]';
 let baseline=new Map(),status='';
 function messages(doc){
   if(!doc?.body)return '';
   const roots=[doc.body],texts=[];
   for(const root of roots){
     if(roots.length>32)break;
     for(const el of root.querySelectorAll('*')){
       if(el.shadowRoot)roots.push(el.shadowRoot);
       if(el.childElementCount||!el.getClientRects().length)continue;
       const label=el.textContent?.trim();
       if(!label||label.length>100)continue;
       if(/^(去|立即)?充值$/.test(label)){
          el.style.setProperty('display','none','important');
          continue;
       }
       if(/不足|失败|异常|稍后重试|验证|开通成功|续费成功|支付成功|请先登录/.test(label))texts.push(label);
     }
   }
   return texts.join(' ');
 }
 function classify(text){
   if(/余额不足|抖币不足|钻石不足|抖币余额不足/.test(text))return 'balance';
   if(/开通成功|续费成功|支付成功/.test(text))return 'reported';
   if(/失败|异常|稍后重试|请先登录/.test(text))return 'failed';
   if(/验证/.test(text))return 'next';
   return '';
 }
 function remember(){
   pressed=Date.now();status='';
   baseline=new Map();
   for(const e of document.querySelectorAll(selector)){
     if(!e.offsetWidth||!e.offsetHeight)continue;
     baseline.set(e,e.tagName==='IFRAME'?e.src:e.textContent);
   }
 }
 function follow(){
   if(!pressed)return '';
   const inside=classify(messages(panel?.contentDocument));
   if(inside)status=inside;
   for(const e of document.querySelectorAll(selector)){
     if(e===panel||e.contains(panel)||e.closest('#chatroom')||!e.offsetHeight||!e.offsetWidth)continue;
     const frame=e.tagName==='IFRAME';
     if(baseline.get(e)===(frame?e.src:e.textContent))continue;
     if(frame&&(!e.src.startsWith('blob:https://live.douyin.com/')||e.offsetHeight<120))continue;
     const text=frame?messages(e.contentDocument):e.textContent;
     if(!frame&&(!/会员|开通|续费|支付|验证|失败|不足|请稍后/.test(text)||text.length>1800))continue;
     const result=classify(text);
     if(result)status=result;
     if(/充值|购买抖币/.test(text)||status==='balance')continue;
     e.dataset.anchorNext='';
     return status||'next';
   }
   return status||(Date.now()-pressed>6000?'unknown':'pending');
 }
 window.cloudMemberState=follow;
 const style=document.createElement('style');
 style.textContent=`
 html,body{overflow:hidden!important;margin:0!important;background:#f8f9fc!important}
 body *{visibility:hidden!important;pointer-events:none!important}
 body [data-anchor-next],body [data-anchor-next] *{visibility:visible!important;pointer-events:auto!important}
 body [data-anchor-next]{position:fixed!important;inset:50% auto auto 50%!important;transform:translate(-50%,-50%)!important;max-width:98vw!important;max-height:98vh!important;overflow:auto!important;z-index:2147483647!important}
 body [data-anchor-next] [class*="recharge" i],body [data-anchor-next] [href*="recharge" i]{display:none!important}
 body *:has([data-anchor-next]),body *:has(iframe[data-anchor-detail]){transform:none!important;filter:none!important;contain:none!important;overflow:visible!important;opacity:1!important}
 body iframe[data-anchor-detail]{visibility:visible!important;pointer-events:auto!important;display:block!important;position:fixed!important;
   inset:50% auto auto 50%!important;margin:0!important;padding:0!important;border:none!important;width:375px!important;height:var(--sheet-height)!important;
   max-width:none!important;max-height:none!important;transform-origin:center!important;transform:translate(-50%,-50%) scale(var(--sheet-scale))!important;
   background:white!important;opacity:1!important;z-index:2147483600!important;border-radius:16px!important}
 `;
 function fit(){
   const scale=Math.min(innerWidth/375,innerHeight/807);
   panel.style.setProperty('--sheet-scale',String(scale));
   panel.style.setProperty('--sheet-height',Math.floor(innerHeight/scale)+'px');
 }
 function update(){
   if(!opened){
     const btn=[...document.querySelectorAll('[class~="__leftContainer"] span,[class~="__leftContainer"] div,[class~="__leftContainer"] button')].reverse().find(el=>{
       const r=el.getBoundingClientRect();
       return el.textContent.trim()==='加会员'&&!el.closest('form,a,#chatroom')&&r.width>0&&r.width<150&&r.top>=0&&r.top<165;
     });
     if(!btn)return '';
     before=new Set(frames());
     opened=true;
     btn.click();
     return 'verified';
   }
   if(!panel?.isConnected){
     panel=frames().find(f=>!before.has(f)&&f.src.startsWith('blob:https://live.douyin.com/')&&f.offsetWidth>=330&&f.offsetWidth<=460&&f.offsetHeight>360);
     if(!panel)return 'verified';
     window.cloudChat?.show(false,false);
     window.cloudPlayer?.watch(false);
     document.querySelectorAll('video').forEach(v=>{v.muted=true;v.pause()});
     document.head.append(style);
     panel.dataset.anchorDetail='';
     fit();
   }
   const doc=panel.contentDocument;
   if(doc?.body){
     window.cloudPanelTheme?.(doc);
     for(const e of doc.querySelectorAll('button,a,span,div')){
       if(e.childElementCount<=1&&/^(去|立即)?充值$/.test(e.textContent.trim()))e.style.setProperty('display','none','important');
     }
     // Lynx renders the official sheet inside a web component. Its text is not
     // necessarily part of the document's light DOM.
     if(!doc.documentElement.dataset.cloudMemberWatch){
       doc.documentElement.dataset.cloudMemberWatch='1';
       const observe=ev=>{
         if(!ev.isTrusted)return;
         const labels=ev.composedPath().map(e=>e.textContent?.trim()).filter(t=>t&&t.length<45);
         if(labels.some(t=>/^(去|立即)?充值$/.test(t))){ev.preventDefault();ev.stopImmediatePropagation();return}
         if(labels.some(t=>/确认开通|确认续费|立即开通|确认支付/.test(t))||
             ev.clientY>doc.defaultView.innerHeight-96){
           if(ev.type!=='click'||!pressed||Date.now()-pressed>900)remember();
         }
       };
       // Some Lynx controls consume pointer events without emitting a DOM click.
       doc.defaultView.addEventListener('pointerdown',observe,true);
       doc.defaultView.addEventListener('click',observe,true);
     }
     const root=doc.querySelector('lynx-view');
     const rendered=root&&root.getBoundingClientRect().height>300&&doc.readyState==='complete';
     if(!rendered&&!/专属会员|专享权益|选择套餐|会员专享内容|确认续费|会员权益/.test(doc.body.textContent))return 'verified';
   }
   return document.elementFromPoint(innerWidth/2,innerHeight/2)===panel?'anchor':'verified';
 }
 addEventListener('resize',()=>{if(panel?.isConnected)fit()});
 window.cloudCheckout=update;
 return update();
})
