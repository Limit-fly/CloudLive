(({rows,seen,lines})=>{
 return link=>{
   let box,title,author;
     box=link.closest('.bili-live-card');
     if(!box)return null;
     const text=lines(box);
     title=box.querySelector('[class*="__title"]')?.textContent.trim()||text.at(-2);
     author=box.querySelector('[class*="__author"],[class*="__name"]')?.textContent.trim()||text.at(-1);
   return {box,title,author};
 };
})
