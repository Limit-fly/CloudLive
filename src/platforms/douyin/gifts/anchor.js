// Only the gold membership navigation in the live host's header.
(([mode,,,host])=>{
 if(mode!=='member'||host!=='live.douyin.com'||location.origin!=='https://live.douyin.com')return '';
 if(window.cloudCheckout)return window.cloudCheckout();
 const frames=()=>[...document.querySelectorAll('iframe')];
 let before,opened=false,panel,pressed=0;
 // Keep observing transient platform prompts even when a separate Lynx surface
 // is created between Qt/Android polling ticks. No order API is called here.
 const selector='iframe,[role="alert"],[role="dialog"],[aria-live],[class*="toast" i],[class*="modal" i],[class*="dialog" i],[class*="captcha" i],[class*="cashier" i]';
 let baseline=new Map(),status='',plansUntil=0,observer,stopTimer,initialDays,resourceStart=0;
 let cashier=null,closed=false;
 const recharge=/^(去|立即|前往)?充值$|购买抖币/;
 const prompt=/确认支付|支付确认|选择支付|支付方式|收银台|支付密码|付款方式|是否确认|确认购买|确认扣款|安全验证|请完成验证|验证码|滑块验证|请先验证|扫一扫补差价|扫码补差价|用户支付协议/;
 function classify(text){
   if(/余额不足|抖币不足|钻石不足|钻不足|余额不够|余量不足|抖币余额不足|抖币不够|可用余额不足/.test(text))return 'balance';
   if(/开通成功|续费成功|支付成功|购买成功|续费已完成/.test(text))return 'reported';
   if(/已取消支付|取消了支付|支付已取消/.test(text))return 'cancelled';
   if(/失败|异常|稍后再试|稍后重试|请先登录|暂时无法|操作频繁|无法购买|系统繁忙|不支持续费|超过上限|请稍后再试/.test(text))return 'failed';
   if(prompt.test(text))return 'next';
   return '';
 }
 function inspect(doc){
   if(!doc?.body)return {};
   const roots=[doc.body];
   let days,result='',payment=false;
   for(let i=0;i<roots.length&&i<512;i++){
      const root=roots[i];
      for(const el of root.querySelectorAll('*')){
         if(el.shadowRoot)roots.push(el.shadowRoot);
         if(el.childElementCount>1||!el.getClientRects().length)continue;
         const label=el.textContent?.trim();
         if(!label||label.length>100)continue;
         if(recharge.test(label)){el.style.setProperty('display','none','important');continue}
         const active=label.match(/会员(?:身份)?(?:过期|到期|剩余|有效期)[^0-9]{0,6}(\d+)天/);
         if(active)days=Number(active[1]);
         const key=classify(label);
         if(key&&(!result||result==='next'))result=key;
         if(/支付|付款|验证|确认订单|确认续费|收银台|确认开通/.test(label))payment=true;
      }
   }
   return {days,result,payment};
 }
 function record(key){
   if(!key||status==='reported'||status==='renewed')return;
   if(key==='next'&&['balance','failed','cancelled'].includes(status))return;
   status=key;
 }
 function watchPrompts(){
   if(typeof MutationObserver==='undefined')return;
   observer?.disconnect();
   const watched=new WeakSet();
   function watch(root){
     if(!root||watched.has(root))return;
     watched.add(root);
     observer.observe(root,{subtree:true,childList:true,characterData:true});
     for(const el of root.querySelectorAll('*'))if(el.shadowRoot)watch(el.shadowRoot);
   }
   observer=new MutationObserver(changes=>{
      for(const change of changes){
         const parent=change.target.nodeType===1?change.target:change.target.parentElement;
         if(parent?.closest('#chatroom,[data-cloud-chat],video,[class*="danmaku" i]'))continue;
         const nodes=change.type==='characterData'?[change.target]:change.addedNodes;
         for(const node of nodes){
            if(node.nodeType!==1&&node.nodeType!==3)continue;
            if(node.shadowRoot)watch(node.shadowRoot);
            const el=node.nodeType===1?node:parent;
            if(!el||el.closest('script,style,#chatroom'))continue;
            const text=node.textContent?.trim();
            if(!text||text.length>160)continue;
            const inSheet=el.ownerDocument===panel?.contentDocument;
            if(inSheet||el.closest(selector)||/^(支付|开通|续费|购买|会员|余额|抖币|钻石|请完成验证|安全验证)/.test(text)){
               record(classify(text));
            }
         }
      }
   });
   watch(document.body);
   watch(panel?.contentDocument?.body);
   clearTimeout(stopTimer);
   stopTimer=setTimeout(()=>observer.disconnect(),90000);
 }
 function remember(plans=false){
   if(cashier?.isConnected&&cashier.offsetHeight)return;
   closed=false;
   plansUntil=plans?Date.now()+5000:0;
   pressed=Date.now();status='';
   resourceStart=typeof performance!=='undefined'?performance.now():0;
   baseline=new Map();
   initialDays=inspect(panel?.contentDocument).days;
   for(const e of document.querySelectorAll(selector)){
     if(!e.offsetWidth||!e.offsetHeight)continue;
     baseline.set(e,e.tagName==='IFRAME'?e.src:e.textContent);
   }
   watchPrompts();
 }
 // The PC member sheet opens a separate, cross-origin 375 x 711 wallet
 // frame. Its DOM is private to Douyin and its route need not contain /pay/.
 // Only consider newly displayed first-party sheets after a trusted action.
 function sheetSize(e){
   return Math.abs(e.offsetWidth-375)<=3&&e.offsetHeight>=600&&e.offsetHeight<=900;
 }
 function memberFrame(e){
   if(e.offsetWidth<330||e.offsetWidth>460||e.offsetHeight<340||e.offsetHeight>1050)return false;
   if(e.src.startsWith('blob:https://live.douyin.com/'))return false;
   let url;
   try{url=new URL(e.src)}catch{return false}
   if(url.protocol!=='https:'||url.port||url.username||url.password)return false;
   if(!/^(?:[a-z0-9-]+\.)*douyin\.com$/.test(url.hostname)&&
      !['lf-webcast-gr-sourcecdn.bytegecko.com','lf-webcast-platform.bytetos.com','lf3-webcast.bytetos.com'].includes(url.hostname))return false;
   // Do not expose the standalone top-up, login or storage bridge pages.
   if(/^\/(?:recharge|buy_coin|login|ucenter|pay)\/?$/i.test(url.pathname)||
      /storage-bridge|passport|\/login\//i.test(url.pathname))return false;
   return sheetSize(e)||
          /cashier|wallet|content[_-]?trade|member[_-]?pay|pay[_-]?panel/i.test(url.pathname);
 }
 function fitCashier(){
   if(!cashier)return;
   const scale=Math.min(1,innerWidth/cashier.offsetWidth,innerHeight/cashier.offsetHeight);
   cashier.style.setProperty('--cashier-scale',String(scale));
 }
 function releaseCashier(){
   if(!cashier)return;
   if(cashier.dataset.anchorPopover!==undefined){
     try{cashier.hidePopover()}catch{}
     cashier.removeAttribute('popover');
     delete cashier.dataset.anchorPopover;
   }
   delete cashier.dataset.anchorNext;
   delete cashier.dataset.anchorCashier;
   cashier.style.removeProperty('--cashier-scale');
   cashier=null;
   closed=true;
 }
 function reveal(e){
   if(e.hasAttribute('data-anchor-next'))return;
   e.dataset.anchorNext='';
   // Promote an official confirmation from its original stacking context,
   // keeping the same live DOM and event handlers. Never replay a click.
   if(e.showPopover&&!e.hasAttribute('popover')&&!e.matches('dialog')){
      try{e.setAttribute('popover','manual');e.showPopover();e.dataset.anchorPopover=''}catch{e.removeAttribute('popover')}
   }
 }
 function follow(){
   if(!pressed)return '';
   const elapsed=Date.now()-pressed;
   if(cashier&&(!cashier.isConnected||!cashier.offsetHeight||!cashier.offsetWidth||!memberFrame(cashier)))releaseCashier();
   if(['reported','renewed','cancelled'].includes(status)||elapsed>90000&&!cashier){
      observer?.disconnect();return status==='next'&&elapsed>90000?'unknown':status||'unknown';
   }
   if(status==='next')status='';
   const current=panel?.isConnected?inspect(panel.contentDocument):{};
   if(initialDays!=null&&current.days>initialDays)record('renewed');
   record(current.result);
   let unsupported=false;
   for(const e of document.querySelectorAll(selector)){
     if(e===panel||e.contains(panel)||e.closest('#chatroom,[data-cloud-chat]')||!e.offsetHeight||!e.offsetWidth)continue;
     const frame=e.tagName==='IFRAME';
     const old=baseline.get(e);
     if(old===(frame?e.src:e.textContent)&&!e.hasAttribute('data-anchor-next'))continue;
     if(frame){
        if(!cashier&&memberFrame(e)){
           cashier=e;
           e.dataset.anchorCashier='';
           reveal(e);
           fitCashier();
        }
        if(e===cashier)continue;
        const blob=e.src.startsWith('blob:https://live.douyin.com/');
        if(!blob&&sheetSize(e)&&!e.contentDocument&&!/\/(verify|captcha)(?:[/?#]|$)/i.test(e.src)){
           unsupported=true;
           continue;
        }
        const official=/^https:\/\/(?:[\w-]+\.)*douyin\.com\/(?:[^?#]*\/)?(?:verify|captcha|cashier|payment|pay)(?:[/?#]|$)/i.test(e.src);
        if((!blob&&!official)||/recharge|buy_coin/i.test(e.src)||e.offsetHeight<90)continue;
        const extra=inspect(e.contentDocument);
        record(extra.result);
        if(extra.result==='balance'||extra.result==='failed')continue;
        // A Lynx frame may have no light-DOM text at all.
        if(!official&&!extra.payment&&!e.contentDocument?.querySelector('lynx-view'))continue;
     }else{
        const text=e.textContent.trim();
        if(!text||text.length>1500||e.querySelector('iframe')||!(/会员|续费|确认开通|订单|支付|验证|余额不足|抖币不足|稍后再试|补差价/.test(text)))continue;
        record(classify(text));
        if(recharge.test(text)||text.includes('充值')||!prompt.test(text)&&!e.matches('[role=dialog]'))continue;
     }
     reveal(e);record('next');
   }
   if(cashier&&!['reported','renewed','cancelled'].includes(status))return 'cashier';
   if(status)return status;
   if(unsupported)return 'unsupported-sheet';
   if(closed)return 'unknown';
   if(plansUntil)return Date.now()<plansUntil?'plans':'';
   if(elapsed<15000)return 'pending';
   // Network timing is only evidence of activity, never proof of payment.
   const entries=typeof performance==='undefined'?[]:performance.getEntriesByType('resource');
   const seen=entries.some(r=>r.startTime>=resourceStart&&/\/(?:order|pay|cashier|subscribe|subscription|vip|member)(?:\/|_|\?)/i.test(r.name.split('?')[0]));
   return seen?'unknown':'no-feedback';
 }
 window.cloudMemberState=follow;
 const style=document.createElement('style');
 style.textContent=`
 html,body{overflow:hidden!important;margin:0!important;background:#f8f9fc!important}
 body *{visibility:hidden!important;pointer-events:none!important}
 body [data-anchor-next],body [data-anchor-next] *{visibility:visible!important;pointer-events:auto!important}
 body [data-anchor-next]{margin:0!important;border:0!important;padding:0!important;position:fixed!important;inset:50% auto auto 50%!important;transform:translate(-50%,-50%)!important;max-width:100vw!important;max-height:100vh!important;overflow:auto!important;z-index:2147483647!important}
 body iframe[data-anchor-cashier]{inset:auto auto 0 50%!important;transform:translateX(-50%) scale(var(--cashier-scale,1))!important;transform-origin:bottom center!important;max-width:none!important;max-height:none!important;opacity:1!important;background:transparent!important;border-radius:14px!important;box-shadow:0 0 0 200vmax rgba(0,0,0,.38)!important}
 body:has(iframe[data-anchor-cashier]) iframe[data-anchor-detail]{pointer-events:none!important}
 body [data-anchor-next] [class*="recharge" i],body [data-anchor-next] [href*="recharge" i]{display:none!important}
 body *:has([data-anchor-next]),body *:has(iframe[data-anchor-detail]){transform:none!important;filter:none!important;contain:none!important;overflow:visible!important;opacity:1!important}
 body iframe[data-anchor-detail]{visibility:visible!important;pointer-events:auto!important;display:block!important;position:fixed!important;
   inset:50% auto auto 50%!important;margin:0!important;padding:0!important;border:none!important;width:375px!important;height:var(--sheet-height)!important;
   max-width:none!important;max-height:none!important;transform-origin:center!important;transform:translate(-50%,-50%) scale(var(--sheet-scale))!important;
   background:white!important;opacity:1!important;z-index:2147483600!important;border-radius:16px!important}
 `;
 function fit(){
   const scale=Math.min(1,innerWidth/375,innerHeight/807);
   panel.style.setProperty('--sheet-scale',String(scale));
   panel.style.setProperty('--sheet-height',Math.floor(innerHeight/scale)+'px');
 }
 function update(){
   if(!opened){
     const btn=[...document.querySelectorAll('[class~="__leftContainer"] span,[class~="__leftContainer"] div,[class~="__leftContainer"] button')].reverse().find(el=>{
       const r=el.getBoundingClientRect();
       return el.textContent.trim()==='加会员'&&!el.closest('form,a,#chatroom')&&r.width>0&&r.width<150&&r.top>=0&&r.top<165;
     });
     if(!btn){
       const follow=document.querySelector('.__leftContainer [data-e2e="live-followbutton"]');
       return follow?.offsetWidth&&follow.textContent.includes('关注')?'follow-required':'';
     }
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
     // Releasing the player is enough. Pausing the official room can tear
     // down its membership session while the renewal sheet is still open.
     document.querySelectorAll('video').forEach(v=>{v.muted=true;v.volume=0});
     document.head.append(style);
     panel.dataset.anchorDetail='';
     fit();
   }
   const doc=panel.contentDocument;
   // The iframe can be hit-testable one tick before its document is ready.
   // Keep polling until the actual sheet has an event observer installed.
   if(!doc?.body)return 'verified';
   {
     window.cloudPanelTheme?.(doc);
     for(const e of doc.querySelectorAll('button,a,span,div')){
       if(e.childElementCount<=1&&/^(去|立即)?充值$/.test(e.textContent.trim()))e.style.setProperty('display','none','important');
     }
     // Lynx renders the official sheet inside a web component. Its text is not
     // necessarily part of the document's light DOM.
     if(!doc.documentElement.dataset.cloudMemberWatch){
       doc.documentElement.dataset.cloudMemberWatch='1';
       const observe=ev=>{
         if(!ev.isTrusted||ev.button>0)return;
         const labels=ev.composedPath().map(e=>e.textContent?.trim()).filter(t=>t&&t.length<45);
         if(labels.some(t=>/^(去|立即)?充值$/.test(t))){ev.preventDefault();ev.stopImmediatePropagation();return}
         const path=ev.composedPath();
         const confirm=path.some(el=>el.matches?.('.join-btn,.join-btn-wrapper,.join-btn-text'))||
              labels.some(t=>/^(确认开通|确认续费|立即开通|确认支付)$/.test(t));
         if(confirm){
           if(ev.type==='pointerdown'||!pressed||Date.now()-pressed>1200)remember();
           return; // Never synthesize, replay or replace a payment event.
         }
         if(labels.includes('续费')||path.some(el=>el.matches?.('.renew-button-bg,.renew-button-text'))){
           if(pressed&&Date.now()-pressed<15000)return;
           remember(true);
           const roots=[doc];
           for(const tree of roots){
             const plans=tree.querySelector('.one-step-join-panel,.content-item-body');
             if(plans){
               if(ev.type==='click')plans.scrollIntoView({block:'nearest'});
               plans.animate?.([{outline:'2px solid #ef3649'},{outline:'2px solid transparent'}],{duration:1600});
               break;
             }
             for(const el of tree.querySelectorAll('*'))if(el.shadowRoot)roots.push(el.shadowRoot);
           }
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
 addEventListener('resize',()=>{if(panel?.isConnected)fit();fitCashier()});
 window.cloudCheckout=update;
 return update();
})
