(()=>{
 // Return only the current user's public display label, never the full response.
 const host=location.hostname;
 const name=(label,id)=>String(label||id||'').trim().slice(0,64);
 if(host==='live.douyin.com'&&location.pathname.startsWith('/categorynew/')){
   if(window.cloudSelfLabel)return window.cloudSelfLabel;
   if(!window.cloudChecking){
     const url=performance.getEntriesByType('resource').slice().reverse().map(e=>new URL(e.name))
       .find(u=>u.origin===location.origin&&u.pathname==='/webcast/user/me/');
     if(url||performance.now()>1800){
       window.cloudChecking=true;
       fetch(url||'/webcast/user/me/?aid=6383&app_name=douyin_web&device_platform=web&live_id=1',{redirect:'error',credentials:'same-origin',cache:'no-store'}).then(r=>r.json()).then(d=>{
         const u=d.data?.user||d.data;
         if(d.status_code===0&&u)window.cloudSelfLabel=name(u.nickname,u.display_id||u.id_str);
         if(d.status_code===20003&&url)window.cloudSelfLabel='-';
       }).catch(()=>{}).finally(()=>setTimeout(()=>window.cloudChecking=false,2000));
     }
   }
   return '';
 }
 let obj;
 try{obj=JSON.parse(document.querySelector?.('pre')?.textContent||document.body.innerText)}catch{
   return '';
 }
 const d=obj.data;
 if(host==='live.douyin.com'){
   if(obj.status_code===20003)return '-';
   const u=d?.user||d;
   if(obj.status_code===0&&u)return name(u.nickname,u.display_id||u.id_str);
 }
 return '';
})()
