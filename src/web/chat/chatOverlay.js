((send)=>{
 // Both early video readiness and navigation completion may initialize this document.
 if(window.cloudOverlay)return;
 let panel,feed,field,notice,button,replaceButton,timer,busy=false,previous=[],draftPath='';
 let dirty=false,loadDraft=false,counter;
 function count(){
   const [used,max]=window.cloudChatLimit?.(field.value)||[field.value.length,0];
   const over=max>0&&used>max;
   const label=used+'/'+(max||'…');
   if(counter.textContent!==label)counter.textContent=label;
   counter.classList.toggle('over',over);
   counter.title=over?'已超出 '+(used-max)+' 个计数单位，草稿已保留':!max?'正在读取发言上限':
     location.hostname==='live.bilibili.com'?'英文计 1，汉字计 2，常见表情计 4':'汉字和英文计 1，常见表情计 2';
   field.disabled=!allowed;
   field.placeholder=allowed?(english?'Say something…':'说点什么…'):(english?'Sign in to chat':'登录后发言');
   panel.toggleAttribute('data-guest',!allowed);
   field.getRootNode().querySelector('.emoji').disabled=!allowed;
   button.disabled=replaceButton.disabled=!allowed||busy||over||!field.value.trim()||(!max&&!!window.cloudChatLimit);
   return !button.disabled;
 }
 function syncDraft(toPage){
   if(!allowed||!field||busy||draftPath&&draftPath!==location.pathname)return;
   const room=location.pathname.match(/^\/(?:blanc\/)?([\w-]+)\/?$/)?.[1];
   if(!room)return;
   if(toPage&&!dirty)return;
   if(!toPage&&dirty)return;
   const result=send([location.hostname,room,field.value,false,toPage?'sync':'read']);
   if(toPage){
     if(result==='synced'){dirty=false;notice.textContent=''}
     else notice.textContent=result==='draft-conflict'?'网页草稿有变化，已保留当前草稿。':result;
   }else if(typeof result?.value==='string'){
     field.value=result.value;
     draftPath=field.value?location.pathname:'';
     replaceButton.hidden=true;
     notice.textContent='';
     loadDraft=false;
   }
 }
 let pick=false,allowed=true,english=false;
 window.cloudAllowChat=(on,en)=>{
   allowed=on;english=en;
   document.documentElement.toggleAttribute('data-cloud-guest',!on);
   if(!on)pick=false;
   if(field)count();
 };
 window.cloudTakeEmojiRequest=()=>{const value=pick;pick=false;return value};
 window.cloudInsertEmoji=code=>{
   if(!allowed||!panel?.isConnected||!code)return;
   field.setRangeText(code,field.selectionStart,field.selectionEnd,'end');
   field.dispatchEvent(new Event('input'));
   field.focus({preventScroll:true});
 };
 function create(){
   panel=document.createElement('aside');
   panel.id='cloud-chat-overlay';
   const root=panel.attachShadow({mode:'closed'});
   root.innerHTML='<style>'+styles+'</style><header>直播聊天<button class="close" title="隐藏聊天" aria-label="隐藏聊天">×</button></header><section role="log"></section><small></small><button class="replace" hidden>替换网页草稿并发送</button><footer><button class="emoji" title="免费表情" aria-label="免费表情">☺</button><label><input placeholder="说点什么…" aria-label="弹幕输入"><output aria-label="字数"></output></label><button class="send">发送</button></footer>';
   feed=root.querySelector('section');field=root.querySelector('input');
   root.querySelector('.emoji').onclick=e=>{if(e.isTrusted)pick=true};
   counter=root.querySelector('output');
   notice=root.querySelector('small');button=root.querySelector('.send');
   root.querySelector('.close').onclick=()=>window.cloudChat?.collapse();
   replaceButton=root.querySelector('.replace');
   replaceButton.onclick=e=>{if(e.isTrusted)submit(true)};
   button.onclick=e=>{if(e.isTrusted)submit()};
   field.oninput=()=>{count();dirty=true;loadDraft=false;replaceButton.hidden=true;notice.textContent='';if(!field.value)draftPath='';else if(!draftPath)draftPath=location.pathname};
   field.onkeydown=e=>{
     if(e.isTrusted&&e.key==='Enter'&&!e.isComposing&&!e.repeat&&e.keyCode!==229){e.preventDefault();submit()}
   };
   for(const type of ['click','keydown','keyup','keypress','mousedown','wheel'])
     panel.addEventListener(type,e=>e.stopPropagation());
 }
 function submit(replace=false){
   const text=field.value.trim();
   if(!text||busy||!count())return;
   if(draftPath&&draftPath!==location.pathname){notice.textContent='房间已更换，请清空原草稿后再输入';return}
   const host=location.hostname,room=location.pathname.match(/^\/(?:blanc\/)?([\w-]+)\/?$/)?.[1];
   if(!room||!['live.bilibili.com','www.douyu.com','live.douyin.com'].includes(host)){notice.textContent='请重新进入直播间';return}
   replaceButton.hidden=true;
   const path=location.pathname,original=field.value;
   let status;
   try{status=send([host,room,text,replace])}
   catch{status='未能确认提交，请检查聊天记录'}
   if(status!=='submitted'){
     replaceButton.hidden=status!=='draft-conflict';
     notice.textContent=replaceButton.hidden?(status||'未能提交'):'网页里另有草稿，未发送。可切到网页查看，或确认替换。';
     field.focus({preventScroll:true});
     return;
   }
   const check=window.cloudChatSubmitted;
   busy=true;dirty=false;loadDraft=false;
   field.value='';draftPath='';notice.textContent='';count();
   const start=performance.now();
   field.focus({preventScroll:true});
   function confirm(){
     const elapsed=performance.now()-start;
     const ok=check?.(elapsed>=4000);
     if(ok===null){
       if(elapsed>=350&&!field.value)notice.textContent='正在等待平台处理…';
       setTimeout(confirm,elapsed<300?16:100);
       return;
     }
     busy=false;
     if(ok){
       notice.textContent='';
       if(!panel.isConnected&&dirty&&!document.querySelector('[data-cloud-below]')&&document.querySelector('[data-cloud-chat]'))syncDraft(true);
       if(panel.isConnected){
         update();
         for(const delay of [100,240,450])setTimeout(update,delay);
       }
     }else{
       if(!field.value){
         field.value=original;dirty=true;draftPath=path;
         notice.textContent=check?.error||'未确认发送，草稿已恢复，请先查看聊天记录';
       }else{
         notice.textContent=check?.error||'上一条未确认，请查看网页聊天。当前草稿已保留';
       }
     }
     count();
   }
   confirm();
 }
 function append([name,ink,parts]){
   const line=document.createElement('div');
   const span=(s,color,tag)=>{
     const el=document.createElement(tag);el.textContent=s;
     if(color)el.style.color=color;
     line.appendChild(el);
   };
   if(name)span(name+'：',ink,'b');
   for(const [s,c,url] of parts){
     if(!url){span(s,c,'span');continue}
     const img=document.createElement('img');
     img.alt=img.title=s;img.decoding='async';
     img.onerror=()=>img.replaceWith(document.createTextNode(s));
     img.src=url;
     line.appendChild(img);
   }
   feed.appendChild(line);
 }
 function update(){
   if(!panel?.isConnected)return;
   window.cloudLayer.open(panel);
   // A replacement video may have entered the top layer after the chat.
   if(document.elementFromPoint(innerWidth-36,innerHeight-32)?.hasAttribute('data-cloud-video')){
     const focused=field.matches(':focus');
     window.cloudLayer.close(panel);window.cloudLayer.open(panel);
     if(focused)field.focus({preventScroll:true});
   }
   if(loadDraft)syncDraft(false);
   count();
   const rows=window.cloudReadChat();
   if(!rows.length)return;
   let n=Math.min(previous.length,rows.length);
   while(n&&previous[previous.length-n]!==rows[0])n--;
   if(n===rows.length&&n===previous.length&&rows.every((r,i)=>r===previous[i]))return;
   if(n&&!rows.slice(0,n).every((r,i)=>r===previous[previous.length-n+i]))n=0;
   const end=feed.scrollHeight-feed.clientHeight-feed.scrollTop<8;
   if(!n)feed.replaceChildren();
   rows.slice(n).forEach(append);
   while(feed.childElementCount>100)feed.firstElementChild.remove();
   previous=rows;
   if(end)feed.scrollTop=feed.scrollHeight;
 }
 window.cloudOverlay=(on,native=false,immersive=false)=>{
   if(!on){
     pick=false;
     if(native)syncDraft(true);
     clearInterval(timer);timer=null;
     if(panel?.isConnected){window.cloudLayer.close(panel);panel.remove()}
     return;
   }
   if(!panel)create();
   panel.toggleAttribute("data-immersive",immersive);
   if(!panel.isConnected){
     document.body.appendChild(panel);
     loadDraft=!dirty;
   }
   window.cloudLayer.open(panel);
   if(!timer){update();timer=setInterval(update,850)}
 };
 const styles=String.raw`
 :host{font:14px/1.65 "Microsoft YaHei",sans-serif;color:white;text-align:left;color-scheme:dark}
 *{box-sizing:border-box}
 header,footer{display:flex;align-items:center;gap:8px;flex:none}
 header{justify-content:space-between;font-weight:700;font-size:16px}
 section{flex:1;min-height:0;overflow:auto;overscroll-behavior:contain;overflow-wrap:anywhere;padding-right:5px;scrollbar-width:thin;scrollbar-color:#ffffff60 transparent}
 section::-webkit-scrollbar{width:5px}
 section::-webkit-scrollbar-thumb{background:#ffffff60;border-radius:4px}
 section img{display:inline-block;width:22px;height:22px;object-fit:contain;vertical-align:middle;margin:0 1px}
 section:empty:before{content:'等待直播间消息…';color:#eee}
 div{margin:5px 0}
 header,section,small{text-shadow:0 1px 3px #000,0 0 4px #000,1px 0 1px #0009}
 b{font-weight:600;color:#aecff7}
 span{color:#fff}
 b[style],span[style]{text-shadow:0 0 2px white,0 1px 3px black,0 0 4px black}
 small{color:#ffe0de}small:empty{display:none}
 input,button{border:0;font:inherit;color:white;border-radius:18px;line-height:32px;padding:0 14px;background:#19192575}
 button{cursor:pointer;flex:none}button:hover{background:#c82641}
 .close{width:27px;line-height:27px;padding:0;font-size:20px}
 output{font-size:12px;font-variant-numeric:tabular-nums;flex:none;padding-right:10px;color:#fffd}
 output.over{color:#ff91a6;font-weight:bold}
 .emoji{font:22px/30px 'Segoe UI Symbol';padding:0;width:30px}
 footer{gap:5px}
 :host([data-guest]) footer{opacity:.74;filter:grayscale(1)}
 :host([data-guest]) footer :is(button,input){cursor:not-allowed}
 footer input{padding:0 5px 0 10px;flex:1;min-width:0;outline:none;background:transparent}
 .send{padding:0 10px;background:#eb3654}button:disabled{opacity:.6}
 footer label{display:flex;align-items:center;flex:1;min-width:0;border:1px solid #fff5;background:#19192575;border-radius:18px}
 footer label:focus-within{border-color:#fff}input::placeholder{color:#fffd}input:focus::placeholder{color:transparent}
 :host([data-immersive]) :is(button,footer label){background:rgba(19,21,31,.68);box-shadow:inset 0 0 0 1px #ffffff70;text-shadow:0 1px 2px #000}
 :host([data-immersive]) footer label{border-color:transparent}
 :host([data-immersive]) footer label:focus-within{border-color:#ff8797}
 :host([data-immersive]) :is(.send:enabled,button:hover:enabled){background:rgba(220,29,59,.88)}
 :host([data-immersive]) button:disabled{opacity:1;background:rgba(25,27,38,.61);color:#dddde4}
 :host([data-immersive]) :is(input,output){text-shadow:0 1px 2px #000}
 `;
})
