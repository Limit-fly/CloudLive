(()=>{
 if(window.cloudChat)return;
 let enabled=false, below=false, panel=null,collapsed=false;
 const style=document.createElement("style");
 style.textContent=`
 html.cloud-watch body *:not(#cloud-chat-overlay):not(#cloud-comments):not(#cloud-comments *):not([data-cloud-video]):not([data-cloud-picture]):not([data-cloud-picture] *):not([data-cloud-chat]):not([data-cloud-chat] *){visibility:hidden!important}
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
 [data-cloud-chat]#chatroom{background:#1d1e25!important;color:white}
 `;
 document.head.append(style);
 function close(){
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
   e.preventDefault();e.stopImmediatePropagation();collapse();
 },true);
 function tick(){
   if(!enabled)return;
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
   if(below)return;
   if(panel.hasAttribute('popover')&&!panel.matches(':popover-open')){collapse();return}
   const r=panel.getBoundingClientRect();
   if(r.width<10||r.height<10||r.left>=innerWidth||getComputedStyle(panel).opacity==='0')collapse();
 }
 window.addEventListener('resize',tick);
 window.cloudChat={
   collapse,
   show(on,fill,bottom=false,overlay=false,immersive=false){
     below=bottom||overlay;
     if(below||!on)document.documentElement.style.setProperty('--chat-width','0px');
     window.cloudOverlay?.(on&&overlay&&!bottom,on&&!overlay&&!bottom,immersive);
     enabled=on;collapsed=false;
     document.documentElement.style.setProperty('--cloud-fit',(!on||overlay)&&fill?'cover':'contain');
     if(on)tick();else close();
   },
   collapsed(){return collapsed},
   stat(){
     const v=document.querySelector('[data-cloud-video]');
     return [panel?.id||'',panel?.getBoundingClientRect().width||0,!!panel&&window.cloudLayer.active(panel),!!panel?.contains(document.elementFromPoint(innerWidth-40,innerHeight/2)),panel?.getBoundingClientRect().x,panel?.getBoundingClientRect().y,document.elementFromPoint(innerWidth-40,innerHeight/2)?.tagName, v?.clientWidth,v&&getComputedStyle(v).objectFit,v?.clientHeight,innerHeight];
   }
 };
 setInterval(tick,650);
})()
