(()=>{
 if(location.protocol!=="https:" || !["live.bilibili.com","www.douyu.com","live.douyin.com"].includes(location.host))return "waiting";
 if(location.hostname==="live.douyin.com")document.querySelectorAll("video").forEach(v=>{v.muted=true;v.pause()});
 const visible=e=>e&&e.offsetWidth>0&&e.offsetHeight>0;
 const first=s=>[...document.querySelectorAll(s)].find(visible);
 let root=first(".bili-mini-login-wrapper,.bili-mini-scan-qrcode,#login-passport-frame,#login-panel-new,#douyin-login-new-id");
 if(root?.id==="login-passport-frame" && new URL(root.src).origin!=="https://passport.douyu.com")return "waiting";
 if(root && location.hostname==="live.bilibili.com"){
   const scan=first(".bili-mini-scan-qrcode"), form=first(".bili-mini-login-wrapper");
   while(root.parentElement && root.parentElement!==document.body && root.parentElement.offsetWidth<=970 &&
         root.parentElement.offsetHeight<=680)root=root.parentElement;
   if(scan && !root.contains(scan))root=scan.parentElement;
   if(form && !root.contains(form) && root.parentElement!==document.body)root=root.parentElement;
 }
 const challenge='.geetest_panel,.geetest_panel_wrap,.geetest_holder.geetest_popup,.geetest_fullpage_click_wrap,.geetest_container,.geetest_popup_ghost,.captcha-verify-container,.secsdk-captcha-drag-wrapper,.bili-mini-login-verify,.dy-account-verify,#verify_bar,.geetest_panel_box,.geetest_box_wrap,.geetest_popup_wrap,.geetest_captcha,#captcha_container,#captcha-verify-container,.captcha_verify_container,.secsdk-captcha-wrapper,#tcaptcha_transform_dy,#tcaptcha_iframe,.yidun_popup,.yidun_modal,.bili-mini-verify,.bili-mini-login-agreement,.bili-mini-login-sms-verify,iframe[src*="captcha"],iframe[src*="geetest"],iframe[src*="/verify/"],iframe[src*="security.bilibili.com"]';
 const verification=first(challenge);
 if(root||verification){
   if(root)root.setAttribute("data-cloud-auth","");
   if(!document.getElementById("cloud-auth-filter")){
     const style=document.createElement("style");
     style.id="cloud-auth-filter";
     const parts=':is([data-cloud-auth],'+challenge+')';
     style.textContent=`
       html,body{background:#fff!important;overflow:hidden!important}
       body *:not(${parts}):not(${parts} *):not(:has(${parts})){
           opacity:0!important;pointer-events:none!important;visibility:hidden!important}
       body *:has(${parts}):not(${parts}):not(${parts} *){
           background:transparent!important;box-shadow:none!important;border-color:transparent!important}
       body video,body header:not(${parts} *):not(:has(${parts})),body nav:not(${parts} *):not(:has(${parts})){visibility:hidden!important}
     `;
     document.head.append(style);
   }
   const el=verification||root;
   const r=el.getBoundingClientRect();
   const hit=document.elementFromPoint(r.left+r.width/2,r.top+r.height/2);
   const interactive=!!hit && (el.contains(hit)||!!hit.closest(challenge));
   return [r.left/innerWidth,r.top/innerHeight,r.width/innerWidth,r.height/innerHeight,!!verification,interactive];
 }
 if(location.hostname==="live.douyin.com" && location.pathname.startsWith("/categorynew/")){
   const room=[...document.links].find(a=>a.hostname===location.hostname&&/^\/\d+$/.test(a.pathname));
   if(room)location.replace(room.pathname);
   return "waiting";
 }
 if(!%1)return "waiting";
 const label=e=>visible(e)&&e.innerText?.trim()==="登录";
 if(document.querySelector('input[type=password],input[autocomplete=one-time-code]'))return "waiting";
 const target=first(".header-login-entry,.UnLogin-icon,.MuteStatus-isLog")
   || [...document.querySelectorAll("span")].find(label) || [...document.querySelectorAll("button,a,[role=button]")].find(label)
   || [...document.querySelectorAll("div")].find(e=>!e.childElementCount&&label(e));
 if(!target)return "unavailable";
 target.click();
 return "clicked";
})()



