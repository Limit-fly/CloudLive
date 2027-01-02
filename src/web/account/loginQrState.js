(()=>{
 // Inspect the site's login widget only. Do not read the ticket, image URL or input values.
 const host=location.origin;
 const fish=host==='https://passport.douyu.com';
 const bili=host==='https://live.bilibili.com';
 if(!fish&&!bili&&host!=='https://live.douyin.com')return '';
 const auth=fish?document.querySelector('.js-scancode-box'):document.querySelector('[data-cloud-auth]');
 const root=bili?auth?.querySelector('.bili-mini-scan'):auth;
 const visible=e=>{
   if(!e?.offsetWidth||!e.offsetHeight)return false;
   for(let p=e;p;p=p.parentElement){
     const s=getComputedStyle(p);
     if(s.visibility==='hidden'||s.opacity==='0'||s.display==='none')return false;
   }
   return true;
 };
 if(!visible(root))return '';
 const text=root.innerText.replace(/\s/g,'');
 const qr=[...root.querySelectorAll('img,canvas')].find(e=>visible(e)&&e.offsetWidth>=90&&Math.abs(e.offsetWidth-e.offsetHeight)<20);
 if([...document.querySelectorAll('.yidun_popup,.geetest_panel,.captcha-verify-container,.secsdk-captcha-wrapper,.dy-account-verify,#captcha_container,.bili-mini-login-verify,iframe[src*="captcha"]')].some(visible))
   return 'verifying';
 if(/已扫码|扫码成功|扫描成功|已扫描|请在.{0,15}(确认登录|确认授权)|等待.{0,10}确认/.test(text))return 'scanned';
 if(/二维码.{0,4}(过期|失效|无效)|扫码超时/.test(text)){
   // Douyin uses an overlay next to the QR image. Avoid unrelated controls
   // such as sending an SMS or refreshing a captcha on the same form.
   const refresh=bili?root.querySelector('.bili-mini-scan-refresh div')
       :fish?root.querySelector('.qrcode-mask .js-qrcode-refresh')
       :[...qr?.parentElement?.children||[]].find(el=>el.tagName==='DIV'&&visible(el)&&
           /^二维码已?(失效|过期)点击刷新$/.test(el.innerText.replace(/\s/g,'')));
   if(visible(refresh)&&/刷新/.test(text)){
     if(!window.cloudQrRetryAt){
       window.cloudQrRetryAt=Date.now();
       refresh.click();
     }
     if(Date.now()-window.cloudQrRetryAt<8000)return 'renewing';
   }
   return 'expired';
 }
 if(!qr)return '';
 window.cloudQrRetryAt=0;
 if(window.cloudLoginQrNode!==qr){
   window.cloudLoginQrChanged=!!window.cloudLoginQrNode;
   window.cloudLoginQrNode=qr;
   qr.addEventListener('load',()=>{if(window.cloudLoginQrNode===qr)window.cloudLoginQrChanged=true;});
 }
 if(window.cloudLoginQrChanged){
   window.cloudLoginQrChanged=false;
   return 'updated';
 }
 return 'ready';
})()
