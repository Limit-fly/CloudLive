(()=>{
 const host=location.hostname,bili=host==='live.bilibili.com',fish=host==='www.douyu.com';
 const selector=bili?'#chat-history-list .danmaku-item,#chat-items .chat-item':
   fish?'#js-barrage-list .Barrage-listItem':'#chatroom .webcast-chatroom___item';
 let cache=new WeakMap();
 const icons=new Map();
 const safe=src=>{
   if(!src)return '';
   try{
     const u=new URL(src,document.baseURI);
     if(u.protocol==='http:')u.protocol='https:';
     if(u.protocol==='https:'&&!u.username&&!u.password&&!u.port&&
        /\.(hdslb\.com|biliimg\.com|douyucdn\.cn|douyinpic\.com|douyincdn\.com|byteimg\.com|douyinstatic\.com|pstatp\.com|bytegoofy\.com)$/.test(u.hostname))return u.href;
   }catch{}
   return '';
 };
 window.cloudSetChatIcons=entries=>{
   icons.clear();
   for(const [code,src] of entries){
     const url=safe(src);
     if(url)icons.set(code,url);
   }
   cache=new WeakMap();
 };
 const imageSelector='img,[style*="background-image"],[data-emoji]';
 const source=n=>safe(n.getAttribute('data-src'))||safe(n.getAttribute('src'))||safe(n.currentSrc)||
    safe(n.style.backgroundImage.match(/url\(["']?([^"')]+)/)?.[1]);
 // Keep chromatic text from the platform. Each renderer supplies accessible neutral tones.
 function color(el){
   const css=getComputedStyle(el);
   const rgb=(css.webkitTextFillColor||css.color).match(/^rgba?\((\d+),\s*(\d+),\s*(\d+)/);
   if(!rgb)return '';
   const values=rgb.slice(1).map(Number);
   return Math.max(...values)-Math.min(...values)<20?'':'#'+values.map(x=>x.toString(16).padStart(2,'0')).join('');
 }
 function parse(row){
   const raw=row.textContent,prev=cache.get(row);
   // Rich messages may load/change the image without changing textContent.
   const images=Array.from(row.querySelectorAll(imageSelector),n=>[n.getAttribute('src'),n.getAttribute('data-src'),n.alt,n.title,n.style.backgroundImage].join('|')).join(';');
   // A Bilibili face can swap its image and copy label without changing src or text.
   const layout=bili&&images?row.querySelector('.danmaku-item-right')?.innerHTML:'';
   if(prev&&prev.layout===layout&&prev.images===images&&prev.text===raw&&prev.cls===row.className&&prev.style===row.getAttribute('style'))return prev.data;
   if(row.querySelector('.webcast-chatroom__room-message,.Barrage-message--warning'))return;
   let nick,body;
   if(bili||fish){
     nick=row.querySelector(fish?'.Barrage-nickName:not(.is-colon)':'.user-name-text,.user-name');
     body=row.querySelector(fish?'.Barrage-content':'.danmaku-item-right');
   }else{
     const content=row.querySelector('[class*="webcast-chatroom___content-with-emoji"]');
     nick=[...row.querySelectorAll('span')].find(n=>!n.childElementCount&&/[:：]$/.test(n.textContent.trim())&&n.textContent.trim().length>1&&(!content||!content.contains(n)));
     body=content?.parentElement;
     if(body?.contains(nick||row))body=content;
     if(!body&&nick)body=nick.nextElementSibling;
   }
   let name=body&&nick?nick.textContent.trim().replace(/\s*[:：]\s*$/,'').slice(0,90):'';
   const parts=[];
   let remaining=400;
   function text(s,c){
     if(!s)return;
     const last=parts[parts.length-1];
     if(last?.length===2&&last[1]===c)last[0]+=s;else parts.push([s,c]);
   }
   function walk(node){
     if(!remaining)return;
     if(node.nodeType===3){
       const s=node.nodeValue.replace(/\s+/g,' ').slice(0,remaining);
       if(!s.trim())return;
       const c=node.parentElement?color(node.parentElement):'';
       let start=0;
       for(const match of s.matchAll(/\[[^\[\]\r\n]{1,64}\]/g)){
         const url=icons.get(match[0]);
         if(!url)continue;
         text(s.slice(start,match.index),c);
         parts.push([match[0],c,url]);start=match.index+match[0].length;
       }
       text(s.slice(start),c);remaining-=s.length;
     }else if(node.nodeType===1){
       // Bilibili pairs each visible image with a hidden span containing the same
       // [code]. Ignore only hidden descendants, never collapse identical faces.
       if(bili&&node!==body&&(node.hidden||getComputedStyle(node).display==='none'))return;
       if(node.matches(imageSelector)&&!node.querySelector('img')){
         const code=(node.alt||node.title||node.dataset.emoji||node.getAttribute('aria-label')||'[表情]').slice(0,68);
         const url=source(node)||icons.get(code);
         if(url||node.tagName==='IMG'){
           if(url)parts.push([code,'',url]);else text(code,'');
           remaining-=code.length;return;
         }
       }
       for(const child of node.childNodes)walk(child);
     }
   }
   if(body)walk(body);
   else if(raw.trim())walk(document.createTextNode(raw.trim()));
   if(!parts.length)return;
   const data=[name,name?color(nick):'',parts];
   cache.set(row,{images,layout,text:raw,cls:row.className,style:row.getAttribute('style'),data});
   return data;
 }
 window.cloudReadChat=()=>{
   const rows=document.querySelectorAll(selector),lines=[];
   for(let i=Math.max(0,rows.length-80);i<rows.length;i++){
     const line=parse(rows[i]);if(line)lines.push(line);
   }
   return lines;
 };
})()
