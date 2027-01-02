(()=>{
 if(window.cloudChat)return;
 let enabled=false, below=false, panel=null,collapsed=false;
 let folded=false,reopen=false,handle=null,foldButton=null;
 const douyin=location.hostname==="live.douyin.com";
 const style=document.createElement("style");
 style.textContent=`
 html[data-cloud-guest] :is(#chat-control-panel-vm,.ChatSpeak,#chatInput){
   filter:grayscale(1)!important;opacity:.65!important;
 }
 html[data-cloud-guest] :is(#chat-control-panel-vm,.ChatSpeak,#chatInput) :is(textarea,[contenteditable=true],.ChatSend-button,.send-btn-wrapper,[data-e2e=chat-send]){
   pointer-events:none!important;
 }
 html.cloud-watch body *:not(#cloud-chat-fold):not(#cloud-chat-reopen):not(#cloud-chat-overlay):not(#cloud-comments):not(#cloud-comments *):not([data-cloud-video]):not([data-cloud-picture]):not([data-cloud-picture] *):not([data-cloud-chat]):not([data-cloud-chat] *){visibility:hidden!important}
 html.cloud-watch #cloud-chat-overlay[data-cloud-layer]{
   position:fixed!important;inset:0 0 auto auto!important;box-sizing:border-box!important;
   display:flex!important;flex-direction:column!important;gap:8px!important;
   visibility:visible!important;pointer-events:auto!important;opacity:1!important;
   width:clamp(265px,26vw,372px)!important;max-width:48vw!important;
   height:100vh!important;max-height:100vh!important;padding:16px!important;
   border:0!important;margin:0!important;overflow:hidden!important;
   background:transparent!important;color:white!important;z-index:2147483647!important;
 }
 html.cloud-watch body :is(#video-background-proxy-holder,#multi-voice-index)[data-cloud-picture][data-cloud-layer],
 html.cloud-watch body video[data-cloud-video][data-cloud-layer]{
   width:calc(100vw - var(--chat-width,0px))!important;
   min-width:0!important;max-width:calc(100vw - var(--chat-width,0px))!important;right:auto!important;
   object-fit:var(--cloud-fit,contain)!important;object-position:center!important;
 }
 /* A flush dock must not inherit site card corners or become a second scroll port. */
 html.cloud-watch :is(#aside-area-vm,#js-player-asideMain,#chatroom)[data-cloud-chat][data-cloud-layer]:not([data-cloud-below]){
   padding:0!important;border-radius:0!important;clip-path:none!important;
   background-clip:border-box!important;overflow:hidden!important;overflow:clip!important;
   scrollbar-gutter:auto!important;overflow-anchor:none!important;
   transition:none!important;animation:none!important;max-width:var(--chat-width)!important;
 }
 html.cloud-watch [data-cloud-chat]:not([data-cloud-below]) :is(#chat-control-panel-vm,.ChatSpeak,#chatInput) :is(textarea,[contenteditable=true]){
   box-sizing:border-box!important;max-width:100%!important;min-width:0!important;
   overflow-x:hidden!important;overflow-wrap:anywhere!important;
 }
 html.cloud-watch [data-cloud-chat]:not([data-cloud-below]) :is(#chat-control-panel-vm,.ChatSpeak,#chatInput, #chat-control-panel-vm *, .ChatSpeak *, #chatInput *)::-webkit-scrollbar:horizontal{
   height:0!important;
 }
 [data-cloud-chat][data-cloud-layer] {
   position:fixed!important;inset:0 0 auto auto!important;margin:0!important;
   border:0!important;box-sizing:border-box!important;
   width:var(--chat-width)!important;height:100vh!important;max-height:100vh!important;
   min-height:0!important;min-width:0!important;overflow:auto!important;
   visibility:visible!important;opacity:1!important;transform:none!important;
   background-color:white!important;color:#282934;
 }
 /* The native dock owns the visible area in multi-view. Keep site editors mounted. */
 [data-cloud-chat][data-cloud-layer][data-cloud-below]{
   inset:0 auto auto calc(100vw + 20px)!important;width:400px!important;height:680px!important;max-height:none!important;
   pointer-events:none!important;
 }
 [data-cloud-chat] #chat-history-list {overflow-y:auto!important}
 [data-cloud-chat] .TaskEntryPanel-container {display:none!important}
 #chatroom[data-cloud-chat] [data-cloud-share-icon]{
   visibility:hidden!important;pointer-events:none!important;
 }
 [data-cloud-chat]#chatroom{background:#1d1e25!important;color:white}
 html.cloud-watch body button:is(#cloud-chat-reopen,#cloud-chat-fold)[data-cloud-layer]{
   all:initial!important;position:fixed!important;inset:10px 8px auto auto!important;
   display:grid!important;place-items:center!important;visibility:visible!important;
   pointer-events:auto!important;cursor:pointer!important;z-index:2147483647!important;
   width:36px!important;height:36px!important;border-radius:12px!important;
   background:#20212ace!important;color:white!important;font:24px/1 "Segoe UI",sans-serif!important;
 }
 html.cloud-watch body button:is(#cloud-chat-reopen,#cloud-chat-fold)[data-cloud-layer]:is(:hover,:focus-visible){
   background:#ef3649!important;outline:1px solid white!important;
 }
 html.cloud-watch body button#cloud-chat-fold[data-cloud-layer]{
   inset:50% var(--chat-width) auto auto!important;transform:translateY(-50%)!important;
   width:20px!important;height:48px!important;border-radius:10px 0 0 10px!important;
 }
 `;
 document.head.append(style);
 function dockFoldButton(on){
   if(!on){
     if(foldButton){window.cloudLayer.close(foldButton);foldButton.remove();foldButton=null}
     return;
   }
   if(!foldButton){
     foldButton=document.createElement("button");
     foldButton.type='button';foldButton.id='cloud-chat-fold';foldButton.textContent='›';
     foldButton.title=document.documentElement.lang.startsWith('en')?'Hide chat':'隐藏聊天';
     foldButton.setAttribute('aria-label',foldButton.title);
     foldButton.onclick=e=>{e.preventDefault();e.stopPropagation();foldDock()};
     document.body.append(foldButton);
   }
   window.cloudLayer.open(foldButton);
 }
 function foldDock(){
   if(!enabled||!panel||below)return;
   folded=true;collapsed=true;below=true;dockFoldButton(false);tick();
 }
 function close(){
   dockFoldButton(false);
   shareObserver.disconnect();watchedHeader=null;
   document.documentElement.style.setProperty('--chat-width','0px');
   if(panel){
     window.cloudLayer.close(panel);
     panel.removeAttribute('data-cloud-below');panel.removeAttribute('popover');panel.removeAttribute('data-cloud-chat');
     panel=null;
   }
 }
 function collapse(){
   enabled=false;
   collapsed=true;
   window.cloudOverlay?.(false);
   close();
 }
 // Douyin's unlabeled fold icon changes the site's room session. Keep the
 // editor mounted offscreen and only switch the player's own dock state.
 function setHandle(on){
   if(!on){
     if(handle){window.cloudLayer.close(handle);handle.remove();handle=null}
     return;
   }
   if(!handle){
     handle=document.createElement('button');
     handle.type='button';handle.id='cloud-chat-reopen';handle.textContent='‹';
     handle.title=document.documentElement.lang.startsWith('en')?'Show chat':'显示聊天';
     handle.setAttribute('aria-label',handle.title);
     handle.onclick=e=>{e.preventDefault();e.stopPropagation();reopen=true};
     document.body.append(handle);
   }
   window.cloudLayer.open(handle);
 }
 // Douyin mounts the share action asynchronously. Its class names rotate,
 // so identify the small masked plane in the audience header, never #chatInput.
 let watchedHeader=null;
 const shareObserver=new MutationObserver(hideShareIcon);
 function hideShareIcon(){
   const header=panel.querySelector('path[d^="M12 17.75H4"]')?.closest('div')?.parentElement;
   if(header!==watchedHeader){
     shareObserver.disconnect();
     watchedHeader=header;
     if(header)shareObserver.observe(header,{childList:true,subtree:true});
   }
   if(!header||header.querySelector('[data-cloud-share-icon]'))return;
   for(const icon of header.querySelectorAll('i')){
     const mask=getComputedStyle(icon).maskImage;
     if(!mask.includes('8RiEQiT8QveawuGqN2pYwAAAAASUVORK5CYII='))continue;
     const button=icon.parentElement;
     if(button===header||button.closest('#chatInput')||button.contains(header))continue;
     button.setAttribute('data-cloud-share-icon','');
     break;
   }
 }
 function douyinFold(target){
   if(!douyin||panel?.id!=='chatroom'||below||!panel.contains(target))return false;
   const control=target.closest('div,button,[role=button]');
   if(!control||!control.querySelector('svg path'))return false;
   const r=control.getBoundingClientRect(),p=panel.getBoundingClientRect();
   return r.width>=16&&r.width<=48&&r.height<=48&&getComputedStyle(control).cursor==='pointer'&&
     (control.querySelector('path[d^="M12 17.75H4"]')||
       (r.left>=p.left&&r.right<=p.left+50&&r.top>=p.top&&r.bottom<=p.top+48&&
        control.parentElement?.textContent.includes('在线观众')));
 }
 window.addEventListener('click',e=>{
   if(!enabled||below||!panel||!(e.target instanceof Element))return;
   const native=panel.id==='aside-area-vm'&&e.target.closest('#aside-area-toggle-btn,.aside-area-toggle-btn .btn-slider');
   if(!native&&!douyinFold(e.target))return;
   e.preventDefault();e.stopImmediatePropagation();
   foldDock();
 },true);
 // Use one state for a site's own collapse action and the native toolbar.
 document.addEventListener('click',e=>{
   if(!enabled||!panel||!(e.target instanceof Element))return;
   const control=e.target.closest('[title],[aria-label],[data-title],[class*="collapse" i],[class*="asideToggle" i]');
   if(!control||control.closest('input,textarea,[contenteditable=true]'))return;
   const label=['title','aria-label','data-title'].map(k=>control.getAttribute(k)||'').join(' ');
   const edge=control.getBoundingClientRect();
   const near=Math.abs(edge.left+edge.width/2-panel.getBoundingClientRect().left)<44;
   if(!/(收起|隐藏|关闭)(右侧|右边)?(聊天|互动栏|侧栏|弹幕栏)/.test(label)&&
     !(near&&/collapse|asideToggle|收起侧边栏/i.test(String(control.className)+label)))return;
   if(below)return;
   e.preventDefault();e.stopImmediatePropagation();foldDock();
 },true);
 function tick(){
   if(!enabled)return;
   const locked=document.documentElement.hasAttribute('data-cloud-guest');
   for(const el of document.querySelectorAll('#chat-control-panel-vm textarea.chat-input,.ChatSpeak .ChatSend-txt,#chatInput [contenteditable=true],[data-cloud-locked]')){
     if(locked&&!el.hasAttribute('inert')){
       el.setAttribute('data-cloud-locked','');el.setAttribute('inert','');
     }else if(!locked&&el.hasAttribute('data-cloud-locked')){
       el.removeAttribute('data-cloud-locked');el.removeAttribute('inert');
     }
   }
   if(panel&&!panel.isConnected){
     close();
     if(!below&&!document.querySelector("#aside-area-vm,#js-player-asideMain,#chatroom")){collapse();return}
   }
   if(!panel)panel=document.querySelector("#aside-area-vm,#js-player-asideMain,#chatroom");
   if(!panel)return;
   const width=panel.id==='aside-area-vm'?300:panel.id==='chatroom'?397:380;
   if(panel.hasAttribute('data-cloud-below')!==below)panel.toggleAttribute('data-cloud-below',below);
   const target=Math.min(width,Math.floor(innerWidth*.48));
   const css=document.documentElement.style,desired=below?'0px':target+'px';
   if(css.getPropertyValue('--chat-width')!==desired)css.setProperty('--chat-width',desired);
   if(!window.cloudLayer.active(panel)){
     
     panel.setAttribute('data-cloud-chat','');
     window.cloudLayer.open(panel);
     if(getComputedStyle(panel).display==='none')panel.style.setProperty('display','block','important');
   }
   dockFoldButton(!below&&['aside-area-vm','js-player-asideMain'].includes(panel.id));
   if(below)return;
   if(douyin&&panel.id==='chatroom')hideShareIcon();
   if(panel.hasAttribute('popover')&&!panel.matches(':popover-open')){collapse();return}
   const r=panel.getBoundingClientRect();
   if(r.width<10||r.height<10||r.left>=innerWidth||getComputedStyle(panel).opacity==='0')collapse();
 }
 window.addEventListener('resize',tick);
 window.cloudChat={
   collapse,
   show(on,fill,bottom=false,overlay=false,immersive=false){
     folded=folded&&!on&&!bottom&&!overlay&&!immersive;
     if(!folded)reopen=false;
     setHandle(folded);
     below=bottom||overlay||folded;
     if(below||!on)document.documentElement.style.setProperty('--chat-width','0px');
     window.cloudOverlay?.(on&&overlay&&!bottom,on&&!overlay&&!bottom,immersive);
     enabled=on||folded;collapsed=false;
     document.documentElement.style.setProperty('--cloud-fit',(!on||overlay)&&fill?'cover':'contain');
     if(enabled)tick();else close();
   },
   collapsed(){return collapsed},
   reopenRequested(){return reopen},
   stat(){
     const v=document.querySelector('[data-cloud-video]');
     return [panel?.id||'',panel?.getBoundingClientRect().width||0,!!panel&&window.cloudLayer.active(panel),!!panel?.contains(document.elementFromPoint(innerWidth-40,innerHeight/2)),panel?.getBoundingClientRect().x,panel?.getBoundingClientRect().y,document.elementFromPoint(innerWidth-40,innerHeight/2)?.tagName, v?.clientWidth,v&&getComputedStyle(v).objectFit,v?.clientHeight,innerHeight];
   }
 };
 setInterval(tick,650);
})()
