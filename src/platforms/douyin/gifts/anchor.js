// Only the gold membership navigation in the live host's header.
(([mode,,,host])=>{
 if(mode!=='member'||host!=='live.douyin.com'||location.origin!=='https://live.douyin.com')return '';
 if(window.cloudCheckout)return window.cloudCheckout();
 const frames=()=>[...document.querySelectorAll('iframe')];
 let before,opened=false,panel,pressed=0;
 // Keep observing transient platform prompts even when a separate Lynx surface
 // is created between Qt/Android polling ticks. No order API is called here.
 const selector='iframe,[role="alert"],[role="dialog"],[aria-live],[class*="toast" i],[class*="modal" i],[class*="dialog" i],[class*="captcha" i],[class*="cashier" i]';
 let baseline=new Map(),status='',plansUntil=0,observer,initialDays,resourceStart=0;
 let checkAt=0,displayDays,observedDays,cashier=null,closed=false,closedAt=0,paidAt=0,opening=false,reviewStart=0;
 const confirmed=k=>k==='opened'||k==='renewed';
 const recharge=/^(去|立即|前往)?充值$|购买抖币/;
 const prompt=/确认支付|支付确认|选择支付|支付方式|收银台|支付密码|付款方式|是否确认|确认购买|确认扣款|安全验证|请完成验证|验证码|滑块验证|请先验证|扫一扫补差价|扫码补差价|用户支付协议/;
 // Settlement is not proof of an active subscription. Accept only a
 // completed action, not instructions such as "支付成功后自动开通".
 function classify(text,member=false){
   text=text.replace(/\s+/g,'');
   if(/已取消支付|取消了支付|支付已取消/.test(text))return 'cancelled';
   if(/失败|异常|稍后再试|稍后重试|请先登录|暂时无法|操作频繁|无法购买|系统繁忙|不支持续费|超过上限|请稍后再试/.test(text))return 'failed';
   if(/余额不足|抖币不足|钻石不足|钻不足|余额不够|余量不足|抖币余额不足|抖币不够|可用余额不足/.test(text))return 'balance';
   if(!/未成功|未开通|未续费|未支付|如果|若|成功后|完成后|成功时|成功了吗|[?？]/.test(text)){
     const receipt=text.split(/[!！。；,，\n]/)[0];
     if(member){
       if(/^(?:恭喜(?:你|您)?|您已|已)?(?:(?:主播|专属|抖音专属|直播间)?会员)?(?:续费成功|续费已完成|成功续费(?:.{0,32}会员)?)$/.test(receipt))return 'renewed';
       if(/^(?:恭喜(?:你|您)?|您已|已)?(?:(?:主播|专属|抖音专属|直播间)?会员)?(?:开通成功|成功开通(?:.{0,32}会员)?)$/.test(receipt))return 'opened';
     }
     if(/^(?:订单|已|您已|本次)?(?:支付成功|付款成功|已支付成功|购买成功|支付已完成|交易成功)$/.test(receipt))return 'paid';
   }
   if(prompt.test(text))return 'next';
   return '';
 }
 // "过期56天" counts upwards since expiry. It is never a positive balance.
 function remaining(label){
   const text=label.replace(/\s/g,'');
   if(!/^(?:\d{1,7}钻)?(?:主播|专属|抖音专属)?会员/.test(text))return;
   if(/(?:已?过期|已到期|已失效)(?:[：:]?\d+天)?$/.test(text)&&!/\d+天后/.test(text))return 0;
   const active=text.match(/(?:剩余|还剩|剩下|有效期(?:剩余)?)[：:]?(\d{1,5})天/)||
                text.match(/(\d{1,5})天后(?:到期|过期|失效)/);
   if(active)return Number(active[1]);
   const end=text.match(/会员[：:]?(\d{4})[.年/-](\d{1,2})[.月/-](\d{1,2})日?到期$/)||
             text.match(/(?:到期时间|有效期至|有效至)[：:]?(\d{4})[.年/-](\d{1,2})[.月/-](\d{1,2})/);
   if(end){
      const today=new Date();
      const start=Date.UTC(today.getFullYear(),today.getMonth(),today.getDate());
      const date=new Date(Date.UTC(+end[1],+end[2]-1,+end[3]));
      if(date.getUTCFullYear()!==+end[1]||date.getUTCMonth()+1!==+end[2]||date.getUTCDate()!==+end[3])return;
      return Math.max(0,(date.getTime()-start)/86400000);
   }
 }
 function inspect(doc,member=doc===panel?.contentDocument){
   if(!doc?.body)return {};
   const roots=[doc.body];
   let days,result='',payment=false;
   for(let i=0;i<roots.length&&i<512;i++){
      const root=roots[i];
      for(const el of root.querySelectorAll('*')){
         if(el.shadowRoot)roots.push(el.shadowRoot);
         if(el.childElementCount>4||!el.getClientRects().length||el.closest?.('[aria-hidden=true]'))continue;
         const label=el.textContent?.trim();
         if(!label||label.length>100)continue;
         if(recharge.test(label)){el.style.setProperty('display','none','important');continue}
         const active=remaining(label);
         if(active!==undefined&&(days==null||active>days))days=active;
         if(el.childElementCount>1)continue;
         const key=classify(label,member);
         if(key&&(!result||result==='next'||confirmed(key)))result=key;
         if(/支付|付款|验证|确认订单|确认续费|收银台|确认开通/.test(label))payment=true;
      }
   }
   return {days,result,payment};
 }
 function record(key){
   if(!key||confirmed(status)||status==='cancelled')return;
   if(key==='paid'&&!paidAt)paidAt=Date.now();
   if(status==='paid'&&!confirmed(key))return;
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
            if(inSheet||el.closest(selector)||/^(支付|付款|开通|续费|购买|会员|余额|抖币|钻石|请完成验证|安全验证)/.test(text)){
               record(classify(text,inSheet||!!el.closest('[role=alert],[aria-live],[class*="toast" i]')));
            }
         }
      }
   });
   watch(document.body);
   watch(panel?.contentDocument?.body);
   // Observation lasts for this attempt, including a long wait at the cashier.
 }
 function remember(plans=false,isOpening=false){
   if(cashier?.isConnected&&cashier.offsetHeight)return;
   closed=false;closedAt=paidAt=0;opening=isOpening;
   plansUntil=plans?Date.now()+5000:0;
   pressed=Date.now();status='';
   resourceStart=typeof performance!=='undefined'?performance.now():0;
   baseline=new Map();
   initialDays=observedDays=inspect(panel?.contentDocument).days;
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
   closed=true;closedAt=Date.now();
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
   if(confirmed(status)||status==='cancelled'){
      observer?.disconnect();return status;
   }
   if(status==='next')status='';
   const current=panel?.isConnected?inspect(panel.contentDocument):{};
   observedDays=current.days;
   if(initialDays!=null&&current.days>initialDays)record('renewed');
   else if(opening&&initialDays==null&&current.days>0)record('opened');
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
        record(classify(text,e.matches('[role=alert],[aria-live],[class*="toast" i]')));
        if(recharge.test(text)||text.includes('充值')||!prompt.test(text)&&!e.matches('[role=dialog]'))continue;
     }
     reveal(e);record('next');
   }
   if(cashier&&!confirmed(status)&&status!=='paid'&&status!=='cancelled')return 'cashier';
   if(status)return status;
   if(unsupported)return 'unsupported-sheet';
   if(closed)return Date.now()-closedAt<5500?'checking':'unknown';
   if(plansUntil)return Date.now()<plansUntil?'plans':'';
   if(elapsed<15000)return 'pending';
   // Network timing is only evidence of activity, never proof of payment.
   const entries=typeof performance==='undefined'?[]:performance.getEntriesByType('resource');
   const seen=entries.some(r=>r.startTime>=resourceStart&&/\/(?:order|pay|cashier|subscribe|subscription|vip|member)(?:\/|_|\?)/i.test(r.name.split('?')[0]));
   return seen?'unknown':'no-feedback';
 }
 // A wallet notification can only confirm payment, never membership.
 addEventListener('message',ev=>{
   if(!pressed||!ev.isTrusted)return;
   const source=cashier||frames().find(f=>f.contentWindow===ev.source&&memberFrame(f)&&baseline.get(f)!==f.src);
   if(!source||ev.source!==source.contentWindow||!memberFrame(source))return;
   if(ev.origin!==new URL(source.src).origin)return;
   const data=ev.data;
   if(data?.cloudLiveWalletPaid===true){record('paid');return;}
   const label=typeof data==='string'?data:data?.event||data?.type||data?.message;
   if(typeof label==='string'&&/^(?:pay(?:ment)?[_:-]?success|支付成功|付款成功|购买成功)$/i.test(label))record('paid');
 });
 window.cloudMemberState=follow;
 // A new GET of the room restores its official member card. Only a reason
 // code and previous remaining days cross the navigation, never a payment URL.
 // 1 activated, 2 renewed, 3 paid only, 4 dismissed without a result.
 window.cloudMemberFeedback=(reason=0,previous=-1)=>{
   const now=Date.now();
   let key=follow(),refresh=0;
   if(!pressed&&!reason){
      if(panel?.isConnected&&now>=checkAt){
         displayDays=inspect(panel.contentDocument).days;
         checkAt=now+(displayDays==null?1800:30000);
      }
      return [displayDays>0?'active':'',0,-1,displayDays??-1];
   }
   const days=pressed?observedDays:panel?.isConnected?inspect(panel.contentDocument).days:undefined;
   if(!pressed){
      if(!reviewStart)reviewStart=now;
      if(reason===1||reason===2)key=reason===1?'opened':'renewed';
      else if(previous>=0&&days>previous)key='renewed';
      else if(previous===-2&&days>0)key='opened';
      else if(reason===3)key=now-reviewStart<12000?'paid':'paid-unverified';
      else key=now-reviewStart<3000?'checking':'unknown';
   }else if(confirmed(key)){
      observer?.disconnect();
      refresh=key==='opened'?1:2;
   }else if(key==='paid'&&now-Math.max(closedAt,paidAt)>=4000){
      refresh=3;
   }else if(!cashier&&key==='unknown'&&closed){
      key='checking';refresh=4;
   }
   return [key,refresh,initialDays??(opening?-2:-1),days??-1];
 };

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
     // Active accounts use a different navigation label. Never match the renewal button.
     const btn=[...document.querySelectorAll('[class~="__leftContainer"] span,[class~="__leftContainer"] div,[class~="__leftContainer"] button')].reverse().find(el=>{
       const r=el.getBoundingClientRect();
       return /^(?:加会员|会员|我的会员|会员权益|已加会员|已是会员|已加入会员)$/.test(el.textContent.trim())&&!el.closest('form,a,#chatroom')&&r.width>0&&r.width<150&&r.top>=0&&r.top<165;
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
           if(ev.type==='pointerdown'||!pressed||plansUntil||Date.now()-pressed>1200)remember(false,labels.includes('确认开通')||labels.includes('立即开通'));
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
