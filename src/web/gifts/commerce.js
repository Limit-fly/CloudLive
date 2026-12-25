(([mode,,,host])=>{
 if(mode!=="member"||host!=="live.bilibili.com"||location.origin!=='https://'+host||!document.body)return '';
 if(window.cloudCheckout)return window.cloudCheckout();
 const q=s=>document.querySelector(s), all=s=>[...document.querySelectorAll(s)];
 const css=document.createElement('style');
 css.textContent=String.raw`
 html,body{overflow:hidden!important;background:#f7f7fb!important}
 body *{visibility:hidden!important;pointer-events:none!important}
 body [data-official],body [data-official] *{visibility:visible!important;pointer-events:auto!important}
 [data-official="entry"]{position:fixed!important;left:50%!important;top:calc(100% - 62px)!important;bottom:auto!important;right:auto!important;margin:0!important;transform:translate(-50%,-50%)!important;z-index:100003!important;border-radius:12px;background:#fff!important}
 [data-official="dialog"]{position:fixed!important;left:50%!important;top:50%!important;bottom:auto!important;right:auto!important;transform:translate(-50%,-50%)!important;z-index:100006!important;margin:0!important;max-width:96vw!important;max-height:96vh!important;overflow:auto!important}
 [data-official='entry'][data-member]{top:50%!important;width:max-content!important;min-width:100px!important;min-height:36px!important;display:flex!important;align-items:center!important;justify-content:center!important;color:#c82042!important;background:#fff1f4!important;box-shadow:0 3px 15px #aa344120;cursor:pointer}
 [data-official='entry'][data-member]{min-width:160px!important;min-height:60px!important;border-radius:30px!important;background:#ee354d!important;color:white!important;font:600 23px/1.3 "Microsoft YaHei UI"!important;text-indent:0!important;opacity:1!important;border:none!important}
 iframe[data-official='guard']{position:fixed!important;inset:0!important;width:min(100vw,504px)!important;height:min(100vh,680px)!important;max-height:100vh!important;margin:auto!important;z-index:2147483600!important;border:none!important;background:white!important}
 [data-official='entry'][data-member]{min-width:clamp(210px,23vw,335px)!important;height:clamp(62px,6.6vw,96px)!important;border-radius:70px!important;font-size:clamp(22px,2.35vw,34px)!important;line-height:1.3!important;box-shadow:0 12px 32px #d1204326!important}
 body *:has([data-official]){overflow:visible!important;transform:none!important;contain:none!important;filter:none!important}
 body [data-official] video,body [data-official] [class*='charge-btn' i],body [data-official] [class*='pay-entry' i],body [data-official] iframe[src*="recharge" i],body [data-official] [class*="recharge" i]:not(.giftRechargeContaner,.recharge-guard-ent),body [data-official] [href*="recharge" i],body [data-official] [data-no-pay],body [data-no-pay]{display:none!important}
 body [data-official] .is-hidden{visibility:hidden!important;pointer-events:none!important}
 body [data-official] .is-hidden *{visibility:hidden!important;pointer-events:none!important}
 `;

 const blocked=e=>/^(?:立即|去|前往|快速|账户|余额不足[，, ]*)?(?:充值|充币|购买鱼翅|购买电池|购买抖币|去充|充鱼翅|开通自动充值)/.test((e.textContent||'').trim());
 let openedGuard=false;
 function guardFrame(){
   const f=q('iframe[src*="/p/html/live-app-viceroy/"]');
   if(!f||new URL(f.src,location.href).origin!==location.origin)return false;
   const d=f.contentDocument;
   if(!d?.body||!d.body.textContent.includes('舰长'))return false;
   if(!d.querySelector('#cloudGuardStyle')){
      window.cloudPanelTheme?.(d);
      const style=d.createElement('style');style.id='cloudGuardStyle';
      style.textContent='[href*="recharge" i],[class*="recharge-btn" i],[data-cloud-charge]{display:none!important}';
      d.head.append(style);
      d.addEventListener('click',ev=>{
        if(ev.target.closest('[data-cloud-charge],a[href*="recharge" i]')||blocked(ev.target)){
           ev.preventDefault();ev.stopImmediatePropagation();
        }
      },true);
   }
   for(const el of d.querySelectorAll('button,a,span,div'))if(el.childElementCount<2&&blocked(el))el.dataset.cloudCharge='';
   if(!f.hasAttribute('data-official')){
     f.dataset.official='guard';
     let touched=false;
     for(const type of ['pointerdown','wheel','keydown'])d.addEventListener(type,()=>touched=true,{once:true,capture:true});
     setTimeout(()=>{
       if(touched||!f.isConnected)return;
       const captain=[...d.querySelectorAll('div,span')].find(e=>!e.childElementCount&&e.textContent.trim()==='舰长');
       for(let p=captain?.parentElement;p;p=p.parentElement)if(p.scrollTop>0)p.scrollTop=0;
     },650);
   }
   return true;
 }
 document.addEventListener('click',e=>{
   if((!e.isTrusted&&!(e.target===entry&&entry?.textContent.trim()==='大航海'))||!e.target.closest('[data-official]')||e.target.closest('[data-no-pay],a[href]:not([href^="#"]):not([href^="javascript:"]), [class*="recharge-btn" i]')||blocked(e.target)){
     e.preventDefault();e.stopImmediatePropagation();return;
   }

 },true);
 let entry,activated=false;
 const extra='.guard-buy-panel,.guard-panel,.guard-purchase,.guard-buy-dialog,.guard-dialog';
 function update(){
   if(guardFrame())return 'guard';
   if(!entry?.isConnected){entry=q('.m-guard-ent');activated=false}
   if(!entry)return '';
   if(!css.isConnected){
     window.cloudChat?.show(false,false);
     window.cloudPlayer?.watch(false);
     document.head.append(css);
     all('video').forEach(v=>{v.muted=true;v.pause()});
   }
   entry.dataset.official='entry';
   entry.dataset.member='';
   if(!activated){
     activated=true;
     // Only open the plan selector.
     if(!openedGuard&&entry.matches('.m-guard-ent')&&entry.textContent.trim()==='大航海'&&!entry.closest('a,form')){
       openedGuard=true;entry.click();
     }
   }
   for(const e of all(extra+', [role="dialog"],.bl-dialog,.dy-Modal,.dy-ModalContent,.semi-modal-content,[class*="dialog-content" i],[class*="modal-content" i]')){
     if(e===entry||e.contains(entry)||entry.contains(e)||!e.offsetWidth||!e.offsetHeight||e.parentElement.closest('[data-official]'))continue;
     if(!e.matches(extra)&&!/赠送|礼物|开通|钻粉|舰长|航海|会员|安全验证|支付|续费|背包/.test(e.textContent))continue;
     e.dataset.official='dialog';
   }
   for(const e of all('[data-official] :is(a,button,span,div)')){
      if(e.childElementCount<3&&blocked(e))e.dataset.noPay='';
   }
   const r=entry.getBoundingClientRect();
   if(!r.width||!r.height||getComputedStyle(entry).visibility!=='visible')return '';
   if(openedGuard&&!q('[data-official=guard]'))return 'opening';
   return 'ready';
 }
 window.cloudCheckout=update;
 setInterval(update,400);
 return update();
})
