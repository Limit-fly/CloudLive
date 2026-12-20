(()=>{
 // Return only the current user's public display label, never the full response.
 const host=location.hostname;
 const name=(label,id)=>String(label||id||'').trim().slice(0,64);
 if(host==='www.douyu.com'&&location.pathname.startsWith('/directory/')){
   const menu=document.querySelector('.Header-login-wrap .UserInfo,.UserInfo');
   if(menu){
     const label=menu.querySelector('.User-nickname,.UserInfo-nickname,.UserInfo-name')?.textContent;
     if(label?.trim())return name(label);
     for(const el of [menu,menu.querySelector('.UserInfo-link')])for(const type of ['mouseenter','mouseover'])
       el?.dispatchEvent(new MouseEvent(type,{bubbles:true}));
     return '';
   }
   if(document.querySelector('.UnLogin-icon,.Header-login-wrap .UnLogin')&&document.readyState==='complete'&&performance.now()>5500)return '-';
   return '';
 }
 if(host==='live.douyin.com'&&location.pathname.startsWith('/categorynew/')){
   if(window.cloudSelfLabel)return window.cloudSelfLabel;
   if(!window.cloudChecking){
     const url=performance.getEntriesByType('resource').map(e=>new URL(e.name))
       .find(u=>u.origin===location.origin&&u.pathname==='/webcast/user/me/');
     if(url){
       window.cloudChecking=true;
       fetch(url,{credentials:'same-origin',cache:'no-store'}).then(r=>r.json()).then(d=>{
         const u=d.data?.user||d.data;
         if(d.status_code===0&&u)window.cloudSelfLabel=name(u.nickname,u.display_id||u.id_str);
         if(d.status_code===20003)window.cloudSelfLabel='-';
       }).catch(()=>{}).finally(()=>setTimeout(()=>window.cloudChecking=false,2000));
     }
   }
   return '';
 }
 if(host==='www.douyu.com'&&location.pathname.startsWith('/member/login'))return '-';
 let obj;
 try{obj=JSON.parse(document.querySelector?.('pre')?.textContent||document.body.innerText)}catch{
   if(host==='www.douyu.com'&&location.pathname.startsWith('/member/cp')){
     const account=document.querySelector('.UserInfo-name,.UserInfo-nickname,.HeaderUser-name,.user-info .nickname,.user-name .uname,#header .nickname,.user-nick,.userName .name');
     return name(account?.textContent);
   }
   return '';
 }
 const d=obj.data;
 if(host==='api.bilibili.com')return d?.isLogin?name(d.uname,d.mid):obj.code===-101||d?.isLogin===false?'-':'';
 if(host==='live.douyin.com'){
   if(obj.status_code===20003)return '-';
   const u=d?.user||d;
   if(obj.status_code===0&&u)return name(u.nickname,u.display_id||u.id_str);
 }
 if(host==='www.douyu.com'){
   if(obj.error===-99)return '-';
   const u=d?.userInfo||d?.user||d||obj;
   return name(u.nickname||u.nickName||u.nick_name||u.nn||u.uname,u.uid||u.user_id);
 }
 return '';
})()
