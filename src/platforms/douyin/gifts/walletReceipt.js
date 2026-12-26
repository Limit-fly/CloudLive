// WebView2 loads a separate first-party frame for the Douyin cashier.
// Relay only a visible settlement notice. Never access form values, QR
// images, URLs, amounts or order data. The parent checks origin and source.
(()=>{
 if(window===top||parent!==top||location.protocol!=='https:'||location.port)return;
 if(!/^(?:[a-z0-9-]+\.)*douyin\.com$/.test(location.hostname)&&
    !['lf-webcast-gr-sourcecdn.bytegecko.com','lf-webcast-platform.bytetos.com','lf3-webcast.bytetos.com'].includes(location.hostname))return;
 function start(){
   if(!document.body)return;
   let sent=false;
   const check=el=>{
     if(sent||!el||el.childElementCount>2||!el.getClientRects().length||
        !/^(?:订单|本次|您已)?(?:支付成功|付款成功|购买成功|交易成功|支付已完成)[！!。]?$/.test(el.textContent.trim()))return;
     if(getComputedStyle(el).visibility!=='visible')return;
     sent=true;
     observer.disconnect();
     top.postMessage({cloudLiveWalletPaid:true},'https://live.douyin.com');
   };
   const scan=root=>{
     if(!root||sent)return;
     check(root);
     for(const el of root.querySelectorAll('div,p,span,h1,h2,h3,strong,[role=status],[role=alert]'))check(el);
   };
   const observer=new MutationObserver(changes=>{
     for(const change of changes){
       if(change.type==='characterData')check(change.target.parentElement);
       else for(const node of change.addedNodes)node.nodeType===1?scan(node):check(node.parentElement);
     }
   });
   observer.observe(document.body,{subtree:true,childList:true,characterData:true});
   scan(document.body);
 }
 if(document.readyState==='loading')document.addEventListener('DOMContentLoaded',start,{once:true});
 else start();
})();
