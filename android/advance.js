(()=>{
 const links=Array.from(document.links).filter(a=>/^\/\d+\/?$/.test(a.pathname));
 const card=links[links.length-1];
 if(!card)return;
 card.scrollIntoView({block:"end"});
 let scroll=document.scrollingElement;
 for(let p=card.parentElement;p;p=p.parentElement){
   if(p.scrollHeight>p.clientHeight+10&&/auto|scroll/.test(getComputedStyle(p).overflowY)){scroll=p;break;}
 }
 scroll.scrollTop=scroll.scrollHeight;
})()
