(([mode,,,host])=>{
 if(mode!=='member'||host!=='www.douyu.com'||location.origin!=='https://www.douyu.com')return '';
 if(window.cloudCheckout)return window.cloudCheckout();
 const find=s=>document.querySelector(s);
 let opened=false,sheet;
 const css=document.createElement('style');
 css.textContent=`
 html,body{margin:0!important;overflow:hidden!important;background:#f8f9fc!important}
 body *{visibility:hidden!important;pointer-events:none!important}
 body [data-diamond-sheet],body [data-diamond-sheet] *{visibility:visible!important;pointer-events:auto!important}
 body *:has([data-diamond-sheet]){contain:none!important;transform:none!important;filter:none!important;overflow:visible!important;opacity:1!important}
 body [data-diamond-sheet]{position:fixed!important;inset:50% auto auto 50%!important;margin:0!important;opacity:1!important;
  transform:translate(-50%,-50%) scale(var(--fit))!important;transform-origin:center!important;z-index:2147483600!important;
  max-width:none!important;max-height:none!important;animation:none!important;transition:none!important}
 body [data-diamond-sheet] [href*="recharge" i],body [data-diamond-sheet] [data-no-charge]{display:none!important}`;
 function scale(){
   if(!sheet?.isConnected)return;
   const fit=Math.min((innerWidth-12)/sheet.offsetWidth,(innerHeight-12)/sheet.offsetHeight);
   sheet.style.setProperty('--fit',String(fit));
 }
 function update(){
   const goods=find('[class*="GoodsList_list-"]')||find('[class*="GoodsCard_goodsContent-"]');
   const payment=find('[class*="PayModule_payModule-"]');
   if(!goods||!payment){
     if(opened)return 'diamond-loading';
     const link=find('.DiamondsFansRankInfo-diamondsFansIcon');
     // Only navigate to plan details. Payment options and consent remain untouched.
     if(!link||!/^成为钻粉$/.test(link.textContent.trim())||link.closest('form,a')||!link.offsetWidth)return '';
     opened=true;
     link.click();
     return 'diamond-loading';
   }
   let root=payment;
   while(root&&!root.contains(goods))root=root.parentElement;
   if(!root||root===document.body||!root.offsetWidth||!root.offsetHeight)return 'diamond-loading';
   while(root.parentElement&&root.parentElement.offsetWidth<=980&&root.parentElement.offsetHeight<=650&&root.parentElement.offsetWidth>=root.offsetWidth&&root.parentElement!==document.body)root=root.parentElement;
   if(root!==sheet){
     sheet=root;
     sheet.dataset.diamondSheet='';
     if(!css.isConnected)document.head.append(css);
     document.querySelectorAll('video').forEach(v=>{v.muted=true;v.pause()});
   }
   for(const el of sheet.querySelectorAll('a,button,span,div'))if(!el.childElementCount&&/^(去|立即)?充值$/.test(el.textContent.trim()))el.dataset.noCharge='';
   scale();
   const r=sheet.getBoundingClientRect();
   if(!sheet.contains(document.elementFromPoint(r.x+r.width/2,r.y+r.height/2)))return 'diamond-loading';
   return 'diamonds';
 }
 window.addEventListener('resize',scale);
 window.cloudCheckout=update;
 return update();
})
