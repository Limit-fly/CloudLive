(()=>{
 // Return only the current user's public display label, never the full response.
 const host=location.hostname;
 const name=(label,id)=>String(label||id||'').trim().slice(0,64);
 let obj;
 try{obj=JSON.parse(document.querySelector?.('pre')?.textContent||document.body.innerText)}catch{
   return '';
 }
 const d=obj.data;
 if(host==='api.bilibili.com')return d?.isLogin?name(d.uname,d.mid):obj.code===-101||d?.isLogin===false?'-':'';
 return '';
})()
