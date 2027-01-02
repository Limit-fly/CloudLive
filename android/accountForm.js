(panel=>{
 const passport=location.origin==='https://passport.douyu.com'&&location.pathname.startsWith('/member/login');
 if(!passport&&!Array.isArray(panel))return false;
 if(Array.isArray(panel)&&panel[4])return true;
 const root=passport?document.body:document.querySelector('[data-cloud-auth]');
 if(!root)return false;
 if(root.tagName==='IFRAME'){
   if(root.id==='login-passport-frame'&&new URL(root.src).origin==='https://passport.douyu.com')
     location.replace('https://passport.douyu.com/member/login');
   return false;
 }
 if(!document.getElementById('cloud-account-only')){
   const css=document.createElement('style');css.id='cloud-account-only';
   css.textContent='html,body{background:#fff!important;overflow:hidden!important} .bili-mini-scan,.scancode-login,[data-cloud-scan]{visibility:hidden!important;pointer-events:none!important} [data-cloud-scan] *{visibility:hidden!important} .bili-mini-sns-box,[data-cloud-other]{display:none!important}';
   document.head.append(css);
 }
 // Keep the site's own editor, validation and agreement elements mounted.
 const input=[...root.querySelectorAll('input')].find(el=>el.offsetWidth>70&&!['button','submit','hidden'].includes(el.type));
 if(!input)return false;
 let form=passport?input.closest('.loginNormal')||input.parentElement:input.parentElement;
 while(form&&form!==root&&!/密码登录|验证码登录|短信登录/.test(form.innerText))form=form.parentElement;
 if(!form||form===document.body)return false;
 if(passport){
   for(let p=form;p&&p!==document.body&&p.className!=='sign-container';p=p.parentElement)
     for(const sibling of p.parentElement.children)
       if(sibling!==p&&!sibling.matches('script,style,iframe,[role=dialog]')&&!sibling.querySelector('iframe')&&!/captcha|verify|yidun|geetest|popup|dialog/i.test(sibling.className)&&sibling.offsetWidth&&sibling.offsetHeight>20)
         sibling.style.setProperty('visibility','hidden','important');
 }
 for(const label of root.querySelectorAll('span,p,div')){
   if(!label.childElementCount&&/^(其他方式登录|其他登录方式)$/.test(label.textContent.trim())){
     let other=label;
     while(other.parentElement&&other.parentElement!==root&&other.parentElement!==form&&
       !other.parentElement.querySelector('input,iframe')&&!/协议|隐私/.test(other.parentElement.innerText))other=other.parentElement;
     other.setAttribute('data-cloud-other','');
   }
   if(label.childElementCount||!/^.{0,8}(扫码登录|扫描二维码登录)$/.test(label.textContent.trim()))continue;
   let box=label;
   while(box.parentElement&&box.parentElement!==root&&!box.parentElement.contains(input))box=box.parentElement;
   box.setAttribute('data-cloud-scan','');
 }
 const style=form.style;
 style.setProperty('translate','none','important');
 style.setProperty('scale','none','important');
 const r=form.getBoundingClientRect();
 if(!r.width||!r.height)return false;
 const scale=Math.min(1.35,(innerWidth-36)/r.width,(innerHeight-46)/r.height);
 style.setProperty('transform-origin','center','important');
 style.setProperty('scale',String(scale),'important');
 style.setProperty('translate',(innerWidth/2-r.x-r.width/2)+'px '+(innerHeight/2-r.y-r.height/2)+'px','important');
 form.setAttribute('data-cloud-account','');
 return true;
})
