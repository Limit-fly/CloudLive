(keyword=>{
 if(location.hostname!=="live.douyin.com")return null;
 const input=document.querySelector('input[placeholder="搜索游戏名称"]');
 if(!input)return null;
 if(!window.cloudGameSearch){
   const state=window.cloudGameSearch={keyword:"",result:null};
   function accept(q,body){
     if(q!==state.keyword||!Array.isArray(body?.data?.SearchResult))return;
     state.result=body.data.SearchResult.map(r=>r.partition).filter(p=>p&&p.title&&/^\d+$/.test(p.id_str)&&/^\d+$/.test(p.type))
       .map(p=>[String(p.type),String(p.id_str),p.title]);
   }
   const send=XMLHttpRequest.prototype.send;
   XMLHttpRequest.prototype.send=function(...args){
     const q=state.keyword;
     this.addEventListener('load',()=>{
       try{
         if(!this.responseURL.startsWith(location.origin+"/webcast/"))return;
         accept(q,this.responseType==="json"?this.response:JSON.parse(this.responseText));
       }catch{}
     },{once:true});
     return send.apply(this,args);
   };
   const fetch=window.fetch;
   window.fetch=async function(...args){
     const q=state.keyword,res=await fetch.apply(this,args);
     if(res.url.startsWith(location.origin+"/webcast/")&&res.headers.get("Content-Type")?.includes("json")){
       res.clone().json().then(data=>accept(q,data)).catch(()=>{});
     }
     return res;
   };
 }
 const state=window.cloudGameSearch;
 if(state.keyword!==keyword){
   state.keyword=keyword;state.result=null;
   Object.getOwnPropertyDescriptor(HTMLInputElement.prototype,"value").set.call(input,keyword);
   input.dispatchEvent(new Event("input",{bubbles:true}));
 }
 return state.result;
})
