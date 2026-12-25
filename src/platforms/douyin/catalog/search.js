(({rows,seen,lines})=>{
 return link=>{
   let box,title,author;
     box=link.parentElement?.parentElement;
     const text=lines(box);
     author=text.find(t=>t.startsWith('@'))?.slice(1);title=text.find(t=>!t.startsWith('@')&&t!=='直播中');
     if(!author)return null;
   return {box,title,author};
 };
})
