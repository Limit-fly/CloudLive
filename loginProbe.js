(()=>{
 // Isolated guest tests only. Never read field values, click providers, send codes or submit.
 if(!['https://live.bilibili.com','https://passport.douyu.com','https://live.douyin.com'].includes(location.origin))return '';
 const root=location.host==='passport.douyu.com'?document.body:document.querySelector('[data-cloud-auth]');
 if(!root)return '';
 const hit=e=>{
   const r=e.getBoundingClientRect(),s=getComputedStyle(e);
   if(!r.width||!r.height||s.visibility==='hidden'||s.opacity==='0')return false;
   return e.contains(document.elementFromPoint(r.left+r.width/2,r.top+r.height/2));
 };
 const controls=[...root.querySelectorAll('span,li,a,button,div,p,label,[role=tab]')].filter(e=>e.childElementCount<3 && hit(e));
 const text=e=>e.innerText?.replace(/\s/g,'')||'';
 const report=[];
 const fields=[...root.querySelectorAll('input')].filter(e=>hit(e)&&!e.disabled&&!e.readOnly);
 for(const e of fields){
   const kind=e.type==='password'?'password':/验证码|动态码/.test(e.placeholder)?'code':/手机|电话/.test(e.placeholder)?'phone':e.type;
   if(!['text','password','tel','number','email','phone','code'].includes(kind))continue;
   e.focus({preventScroll:true});
   report.push(kind+(document.activeElement===e?'-focus':'-visible'));
 }
 const drawn=e=>{
    const r=e.getBoundingClientRect();
    if(!r.width||!r.height||r.top<0||r.left<0||r.bottom>innerHeight+1||r.right>innerWidth+1)return false;
    for(let a=e;a;a=a.parentElement){
      const s=getComputedStyle(a);
      if(s.visibility==='hidden'||s.opacity==='0')return false;
    }
    return true;
 };
 const sms=[...root.querySelectorAll('span,li,a,button,div,p,label,strong,em,i,b,[role=button]')].find(
    e=>drawn(e)&&text(e).length<=14&&/(获取|发送|重发|接收|免费).*(短信|验证码|动态码)/.test(text(e)));
 if(sms)report.push(hit(sms)&&!sms.disabled?'sms-entry':'sms-visible');
 else if([...root.querySelectorAll('[class*=send i],[class*=getcode i],[class*=get-code i]')].some(drawn))
   report.push('send-control');
 for(const [label,key] of [['微信','wechat'],['QQ','qq'],['微博','weibo'],['苹果','apple']]){
   if(controls.some(e=>[label,label+'登录'].includes(text(e)))||[...root.querySelectorAll('[class*="'+key+'" i],[title*="'+label+'"],[alt*="'+label+'"]')].some(e=>drawn(e)&&hit(e)))report.push(key+'-entry');
 }
 if([...document.querySelectorAll('iframe[src*="captcha"],.geetest_panel,.yidun_popup,.secsdk-captcha-wrapper')].some(hit))report.push('challenge');
 const tabs=[['sms',/^(短信|手机验证码|验证码|手机动态码|短信快捷)登录$/],['password',/^(密码|帐号|账号|账号密码|帐号密码|帐密|密码方式)登录$/]];
 const next=tabs[%1];
 if(next){
   const tab=controls.find(e=>next[1].test(text(e)) && !e.closest('form button,button[type=submit],a[href^="http"]') && !e.querySelector('input'));
   if(tab){report.push('tab-'+next[0]);tab.click();}
 }
 return report.join(',')||'panel';
})()
