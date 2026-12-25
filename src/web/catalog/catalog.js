(()=>{
 const result=[],seen=new Set();
 let lastCard;
 const parseCard=CLOUD_PLATFORM_ADAPTER;
 for(const a of document.links){
   if(a.hostname!==location.hostname||!/^\/\d+\/?$/.test(a.pathname))continue;
   const id=a.pathname.split('/')[1];
   if(seen.has(id))continue;
   const {title,author,cover}=parseCard(a);
   if(!cover?.startsWith("https://")||!title)continue;
   lastCard=a;
   seen.add(id);
   result.push({id,title,author,cover});
 }
 if(result.length<30){
   lastCard?.scrollIntoView({block:'end'});
   for(let node=lastCard?.parentElement;node;node=node.parentElement){
     if(node.scrollHeight>node.clientHeight&&/auto|scroll/.test(getComputedStyle(node).overflowY)){
       node.scrollTop=node.scrollHeight;
       break;
     }
   }
 }
 return JSON.stringify(result);
})()
