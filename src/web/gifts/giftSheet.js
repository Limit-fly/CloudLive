(([host,path,group,id,name,icon,price,count,requestId])=>{
 if(location.protocol!=='https:'||location.hostname!==host||location.pathname!==path||!Number.isSafeInteger(count)||count<1||count>9999)return '房间或数量已变化，请重新选择';
 if(window.cloudOrder?.pending)return '上一笔赠送仍在处理';
 if(!['www.douyu.com','live.bilibili.com','live.douyin.com'].includes(host)||!name||!['bag','store'].includes(group))return '无法确认礼物信息';
 const began=Date.now();
 const bag=group==='bag',fish=host==='www.douyu.com',bili=host==='live.bilibili.com';
 const q=s=>document.querySelector(s),all=s=>[...document.querySelectorAll(s)];
 const text=e=>(e?.textContent||'').replace(/\s+/g,'').trim();
 const nameMatch=(el,s)=>el.querySelector(s)?.textContent.trim()===name;
 const visible=e=>e?.isConnected&&e.offsetWidth>0&&e.offsetHeight>0;
 const hover=e=>{
   const r=e.getBoundingClientRect();
   for(const type of ['pointerover','mouseover','mouseenter','mousemove'])
     e.dispatchEvent(new MouseEvent(type,{bubbles:true,clientX:r.left+r.width/2,clientY:r.top+r.height/2}));
 };
 const source=s=>{try{return new URL(s,location.href).pathname.split('~')[0]}catch{return ''}};
 const matchImage=e=>icon&&[...e.querySelectorAll('img')].some(im=>source(im.currentSrc||im.src)===source(icon));
 const enabled=e=>visible(e)&&!e.disabled&&!e.closest('a,[aria-disabled=true],.is-disabled,.disabled')&&!/充值|支付|开通|续费/.test(text(e));
 const box='.BackpackExpandPanel.is-show';
 const item='.ToolbarBackpack-giftItem,.ToolBarBackpack-giftItem';
 const label='.ToolbarBackpack-giftItem--name,.ToolBarBackpack-giftItem--name';
 const inventory=e=>Number(e?.querySelector('.ToolbarBackpack-giftItem--count,.ToolBarBackpack-giftItem--count')?.textContent.match(/\d+/)?.[0]);
 const backpack=()=>[...q(box)?.querySelectorAll(item)||[]].filter(e=>nameMatch(e,label)&&e.dataset.proptype+':'+e.dataset.propid===id);
 const watch=new AbortController();
 let receipt=null;
 if(fish&&bag&&(!window.cloudDouyuBag||!/^\d+:\d+$/.test(id)))return '背包信息不完整，请刷新背包';
 const open=e=>{if(!opened&&e&&!e.closest('a,form')&&!/充值|购买|赠送|送出|投喂/.test(text(e))){opened=e;e.click()}};
 let opened=null,card=null,field=null,initial,hoverAt=0,assignedAt=0,attempted=false,reason='平台未提供可用的赠送入口';
 let charge,confirmation,confirmed=false,confirmedAt=0;
 if(fish&&q('.SendGiftConfirm.is-show')){
   return '请核对上一笔斗鱼订单，重新进入直播间后再试';
 }

 const wallet=unit=>{
   const amounts=all('.InteractABAd-valueInfo--item').map(e=>text(e).replace(/,/g,'').match(/^(鱼翅|鱼丸)[:：]?(\d+(?:\.\d{1,2})?)$/)).filter(m=>m&&m[1]===unit);
   if(amounts.length===1)return Math.round(Number(amounts[0][2])*100);
 };
 const order=window.cloudOrder={pending:true};
 const finish=result=>{
   order.pending=false;
   watch.abort();
   if(confirmation?.isConnected&&!confirmed)
     confirmation.querySelector('.SendGiftConfirm-cancel')?.click();
   if(card?.isConnected)for(const type of ['mouseout','mouseleave'])card.dispatchEvent(new MouseEvent(type,{bubbles:true}));
   if(fish&&bag&&opened&&q(box)&&opened.isConnected&&opened.matches('.ToolbarGiftArea-backpack'))opened.click();
   if(fish&&!bag&&opened?.isConnected&&opened.matches('.ToolbarGiftArea-arrowMoreEnter.is-open')&&q('.GiftExpandPanel.is-show'))opened.click();
   window.cloudOrder=null;
   return result;
 };
 order.cancel=()=>finish(confirmation&&!confirmed?'已取消赠送':attempted?'已提交过一次，请核对库存，勿重复赠送':reason);
 const setNumber=el=>{
   if(!el||el.readOnly||el.disabled)return false;
   if(Number(el.value)===count)return true;
   if(field===el)return false;
   field=el;assignedAt=Date.now();
   Object.getOwnPropertyDescriptor(HTMLInputElement.prototype,'value').set.call(el,String(count));
   el.dispatchEvent(new Event('input',{bubbles:true}));
   el.dispatchEvent(new Event('change',{bubbles:true}));
   return false;
 };
 function locate(){
   if(fish&&bag){
     if(!q(box)){const b=q('.ToolbarGiftArea-backpack');if(text(b).includes('背包'))open(b);return}
     const rows=backpack();
     if(rows.length!==1){reason='背包中没有唯一匹配的礼物，请刷新库存';return}
     return rows[0];
   }
   if(fish){
     const c=all('.ToolbarGiftCard').find(e=>visible(e)&&nameMatch(e,'.ToolbarGiftCard-name'));
     if(!c&&!q('.GiftExpandPanel.is-show'))open(q('.ToolbarGiftArea-arrowMoreEnter'));
     return c;
   }
   if(bili){
     if(!/^\d+$/.test(id))return;
     const root=bag?'.gift-package-panel':'.base-panel';
     const c=all(root+' .gift-id-'+id).find(visible);
     if(!c)open(q(bag?'.gift-package-btn,.gift-package-entry':'.more-gift-section .gift-panel-switch'));
     return c;
   }
   const cards=all('[class*="gift_item_"]').filter(e=>visible(e)&&(matchImage(e)||[...e.querySelectorAll('div,span')].some(t=>!t.childElementCount&&t.textContent.trim()===name)));
   if(bag)return cards.find(e=>e.closest('[class*=backpack i],[class*=bag_panel]'));
   const c=cards.find(e=>!e.closest('[class*=backpack i],[class*=bag_panel]'));
   if(!c)open(all('[class*="gift"] button,[class*="gift"] div').find(e=>text(e)==='更多'&&visible(e)&&e.childElementCount<=1));
   return c;
 }
 function prepare(){
   if(fish&&bag){
     const n=inventory(card);
     if(!Number.isInteger(n)||n<count){reason='背包库存不足，未使用鱼翅';return}
     if(n!==Number(price.split(' ').pop())){reason='库存已变化，请刷新背包';return}
     const panel=q('.BackpackInfoPanel');
     if(!visible(panel)||!text(panel).includes(name.replace(/\s/g,'')))return;
     if(/鱼翅|支付|购买|补差|充值|消耗金额/.test(text(panel))){reason='背包面板含付费提示，已停止';return}
     const edit=panel.querySelector('input.BackpackInfoPanelBatchProp-customIpt');
     const go=panel.querySelector('.BackpackInfoPanelBatchProp-sendButton');
     if(!edit||!go){reason='该背包道具未提供可核对的赠送数量';return}
     if(!setNumber(edit)||Number(edit.value)!==count){reason='平台未接受该赠送数量';return}
     if(!edit.closest('.BackpackInfoPanelBatchProp-customTab.is-selected'))return;
     if(!enabled(go)||text(go)!=='赠送')return;
     initial=n;
     return go;
   }
   if(fish){
     const panel=q('.GiftInfoPanel.is-visible');
     if(!visible(panel)||!nameMatch(panel,'.GiftInfoPanel-name'))return;
     const opt=[...panel.querySelectorAll('.BatchGiveForm-num')].find(e=>text(e)===String(count));
     if(opt&&!opt.classList.contains('is-selected')){
       if(field!==opt){field=opt;assignedAt=Date.now();opt.click()}
       return;
     }
     if(!opt){
       const input=panel.querySelector('.BatchGiveForm input');
       if(!setNumber(input)||!input.closest('.BatchGiveForm-manual.is-selected')||panel.querySelector('.BatchGiveForm-num.is-selected')){
         reason='平台未选中自定义数量，请换用支持的数量';return;
       }
     }
     const unitPrice=price.replace(/\s+/g,'').match(/^(\d+(?:\.\d{1,2})?)(鱼翅|鱼丸)$/);
     const cardPrice=text(card.querySelector('.ToolbarGiftCard-price'));
     if(!unitPrice||cardPrice!==unitPrice[0]){reason='礼物单价已变动，请刷新';return}
     const unit=unitPrice[2],expected=Math.round(Number(unitPrice[1])*100)*count;
     const total=text(panel.querySelector('.BatchGiveDesc-price'));
     // Some panels (e.g. 赞) have no total for the manual single-item option.
     // Only accept that case if the separate detail price agrees with the card.
     const detail=text(panel).match(/[（(](\d+(?:\.\d+)?(?:鱼翅|鱼丸))[）)]/);
     if(total){
       const m=total.match(/^(\d+(?:\.\d{1,2})?)(鱼翅|鱼丸)$/);
       if(!m||m[2]!==unit||Math.round(Number(m[1])*100)!==expected){reason='网页合计与标价不符，请刷新礼物';return}
     }else if(count!==1||detail?.[1]!==cardPrice){
       reason='平台未提供可核对的合计，请选择其他数量';return
     }
     const funds=wallet(unit);
     if(!Number.isFinite(funds)||funds<expected){reason='无法核实可用余额或余额不足';return}
     initial=funds;
     charge={unit,expected};
     const button=panel.querySelector('.BatchGiveForm-btn');
     return text(button)==='赠送'?button:null;
   }
   if(bili){
     const p=q(bag?'.gift-package-panel .gift-sender-panel':'.gift-sender-panel');
     const displayed=text(card).match(/[\d.]+(?:电池|银瓜子)/)?.[0];
     if(!bag&&displayed!==price.replace(/\s/g,'')){reason='标价已变更，请刷新';return}
     if(bag&&/电池|支付|补差|购买|充值/.test(text(card)+text(p))){reason='该背包礼物存在付费提示';return}
     if(!bag&&count===1&&/投喂1个/.test(text(card)))return card;
     if(!visible(p)||!text(p).includes(name)){reason='未找到对应的数量控件';return}
     const edit=p.querySelector('input[type=text],input[type=number]');
     if(!setNumber(edit))return;
     return [...p.querySelectorAll('button,.send-btn,.gift-send-btn')].find(b=>/^(投喂|赠送|送出)$/.test(text(b)));
   }
   if(bag&&/钻|抖币|购买|支付|补差|充值/.test(text(card))){reason='该道具存在付费提示';return}
   if(!bag&&parseFloat(text(card).match(/[\d.]+(?=钻)/)?.[0])!==parseFloat(price)){reason='平台标价不匹配，已停止';return}
   if(count!==1&&!setNumber(card.querySelector('input[type=number]'))){reason='此卡片仅支持单个赠送，未重复扣款';return}
   return [...card.querySelectorAll('button,span,div')].find(e=>!e.childElementCount&&visible(e)&&text(e)==='赠送');
 }
 function matchesBill(modal){
   const expected='消耗'+charge.expected/100+charge.unit+'送出'+count+'个'+name.replace(/\s/g,'');
   return modal.isConnected&&!modal.querySelector('.is-multi')&&
     text(modal.querySelector('.SendGiftConfirm-desc'))===expected&&
     text(modal.querySelector('.SendGiftConfirm-send'))==='确定'&&
     text(modal.querySelector('.SendGiftConfirm-cancel'))==='取消';
 }
 // Only called by the dedicated Qt confirmation button, never from step().
 order.confirm=key=>{
   if(!requestId||key!==requestId||!order.pending||confirmed||!confirmation)return '';
   if(location.hostname!==host||location.pathname!==path||
      q('.SendGiftConfirm.is-show')!==confirmation||!matchesBill(confirmation)||
      Date.now()-began>=60000||wallet(charge.unit)!==initial)
     return finish('订单、房间或余额已变化，已停止确认');
   const send=confirmation.querySelector('.SendGiftConfirm-send');
   confirmed=true;
   confirmedAt=Date.now();
   send.click();
   return 'confirmed';
 };
 let lastButton=null;
 order.step=(commit=false)=>{
   if(location.pathname!==path||!order.pending)return finish('当前房间已切换');
   if(attempted){
     if(charge){
       const modal=q('.SendGiftConfirm.is-show');
       if(modal&&!confirmed){
         if(confirmation&&confirmation!==modal)return finish('斗鱼订单已更换，请重新核对');
         confirmation=modal;
         if(!matchesBill(modal))return finish('斗鱼确认金额、礼物或数量不匹配，已停止');
         return 'confirming';
       }
       if(confirmation&&!confirmed)return finish('确认已关闭，请核对斗鱼记录');
     }
     if(charge&&wallet(charge.unit)===initial-charge.expected)
       return finish('余额已减少 '+charge.expected/100+' '+charge.unit+'，请在平台核对记录');
     if(fish&&bag)return receipt?finish(receipt):'';
     if(confirmedAt&&Date.now()-confirmedAt>9000)return finish('已确认，未收到平台回执，请核对记录勿重复提交');
     const hint=all('[role=alert],.bl-message,[class*=toast i],.dy-Message-custom-content,.Message-content,.dy-Message-notice-content,[class*="GiftError"],[class*="GiftToast"]').filter(visible).map(text).find(t=>/赠送成功|赠送失败|余额不足|鱼翅不足|赠送受限|消费限额|请勿频繁|操作频繁|登录后|已过期|库存不足|请先登录/.test(t));
     return hint?finish(hint.slice(0,50)):'';
   }
   if(Date.now()-began>6000)return finish(reason);
   const next=locate();
   if(!visible(next))return '';
   if(card!==next){card=next;hoverAt=0;lastButton=null;field=null}
   if(!hoverAt||Date.now()-hoverAt>1600){hoverAt=Date.now();hover(card);return ''}
   const button=prepare();
   if(!enabled(button)||Date.now()-assignedAt<(fish&&bag?80:200)){lastButton=null;return ''}
   if(!commit||button!==lastButton){lastButton=button;return 'ready'}
   // Commit at most once. No retries, no clicks on a secondary confirmation or payment.
   attempted=true;button.click();
   if(fish&&bag){
     window.cloudDouyuBag.reconcile(path,id,name,initial,count,watch.signal).then(value=>{
       if(order.pending&&window.cloudOrder===order)receipt=value;
     }).catch(()=>{receipt={status:'背包读取失败，请刷新核对，勿重复赠送',unverified:true}});
   }
   return 'submitted';
 };
 return 'preparing';
})
