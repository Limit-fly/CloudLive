(()=>{
 if(window.cloudControls)return;
 const $=s=>document.querySelector(s);
 const bili=location.host==='live.bilibili.com', fish=location.host==='www.douyu.com';
 const clean=e=>e?.textContent.trim().replace(/\s+/g,' ')||'';
 let lastWake=-Infinity,pictureCheck=false;
 let choices=[],selected='',wanted='',deadline=0,refresh=0;
 let request=null,failed='',lastClick=0;
 const canonical=s=>s.replace(/[（(]高帧率[）)]/g,'').replace(/\s/g,'').replace(/^自动.*/,'自动');
 const sizes=new Map();
 function sample(){
   const v=$('[data-cloud-video]');
   if(!v||v.paused||v.readyState<2||!v.videoWidth)return null;
   const q=v.getVideoPlaybackQuality();
   return {v,w:v.videoWidth,h:v.videoHeight,frames:q.totalVideoFrames-q.droppedVideoFrames};
 }
 function verify(){
   if(!request)return;
   const now=performance.now(),s=sample();
   if(now>deadline){
     failed=wanted;wanted='';request=null;return;
   }
   if(!s||canonical(selected)!==canonical(wanted)){request.first=null;return}
   const target=canonical(wanted),known=sizes.get(target);
   const explicit=target.match(/^(\d{3,4})[pP]/);
   // Bilibili's source tier may exceed its nominal height on non-16:9 streams.
   // Never accept a smaller frame for a higher requested tier.
   const shortEdge=Math.min(s.w,s.h);
   const mismatch=explicit&&(bili&&target.includes('原画')
     ?shortEdge<Number(explicit[1])-16
     :Math.abs(shortEdge-Number(explicit[1]))>16);
   if(mismatch||
      (known&&known!==s.w+'x'+s.h&&s.w===request.old?.w&&s.h===request.old?.h)){
     request.first=null;return;
   }
   const first=request.first;
   if(!first||first.v!==s.v||first.w!==s.w||first.h!==s.h||s.frames<first.frames){
     request.first={...s,at:now};return;
   }
   const changed=s.v!==request.old?.v||s.w!==request.old?.w||s.h!==request.old?.h;
   if(s.frames>first.frames+2&&now-first.at>=(changed?600:3000)){
     pictureCheck=true;
     sizes.set(target,s.w+'x'+s.h);
     request=null;wanted='';failed='';
   }
 }
 function hover(el){
   if(!el)return;
   const r=el.getBoundingClientRect();
   for(const type of ['pointerenter','pointerover','mouseenter','mouseover','mousemove'])
      el.dispatchEvent(new MouseEvent(type,{bubbles:true,clientX:r.x+2,clientY:r.y+3}));
 }
 function discover(){
   const root=$(bili?'.quality-wrap':fish?'[class^="rate-"]':'.QualitySwitchNewPlugin');
   if(!root)return [];
   let list=[],active='';
   if(bili){
     list=[...root.querySelectorAll('.list-it')].filter(e=>!e.querySelector('.video-enhance'));
     active=clean(root.querySelector('.selected-qn'));
   }else if(fish){
     list=[...root.querySelectorAll('ul li')];
     active=clean(root.querySelector('[class^=textLabel-]'));
   }else{
     const labels=[...root.querySelectorAll('div')].filter(e=>!e.childElementCount&&/^(原画|蓝光|高清|标清|超清|流畅|自动|[0-9]+[pPkK])/.test(clean(e)));
     active=clean(labels.shift());
     list=labels;
   }
   const rows=[];
   for(const el of list){
     const title=clean(el).replace(/自动[（(].*/,'自动').replace(/登录即享|登录后观看/g,'').trim();
     if(!title||title.length>24||/增强|线路|设置/.test(title)||rows.some(r=>r.title===title))continue;
     const locked=/登录即享|登录后观看|登录专享/.test(clean(bili||fish?el:el.parentElement));
     rows.push({title,locked,el});
     if(el.classList.contains('selected')||(!locked&&active===title))active=title;
   }
   if(rows.length)choices=rows.map(r=>[r.title,r.locked]);
   if(active)selected=choices.find(r=>canonical(r[0])===canonical(active))?.[0]||active;
   return rows;
 }
 function inspect(){
   let rows=discover();
   if(!rows.length){
     // Douyu mounts the rate menu lazily on the player container, which may
     // be several seconds later than the first frame.
     if(fish&&performance.now()-lastWake>750){
       lastWake=performance.now();
       for(const node of document.querySelectorAll('#room-html5-player,#__h5player,#__h5player [class*="video-container-"],video[data-cloud-video]')){
         for(const type of ['mouseenter','mouseover','mousemove','pointermove'])
           node.dispatchEvent(new MouseEvent(type,{bubbles:true,clientX:310,clientY:320,view:window}));
       }
     }
     $('[data-cloud-video]')?.dispatchEvent(new MouseEvent('mousemove',{bubbles:true,clientX:200,clientY:200}));
     hover($(bili?'.quality-wrap':fish?'[class^="rate-"]':'.QualitySwitchNewPlugin'));
     if(bili)hover($('.selected-qn'));
     rows=discover();
   }
   verify();
   if(request&&request.clicks<2&&(!request.clicks||
      (performance.now()-lastClick>4500&&canonical(selected)!==canonical(wanted)))){
     const target=rows.find(r=>r.title===wanted&&!r.locked);
     if(target){
       ++request.clicks;lastClick=performance.now();request.first=null;
       target.el.click();
     }
   }
 }
 function open(){
   if(refresh)return;
   let remaining=12;
   refresh=setInterval(()=>{
     inspect();
     if(!request&&(--remaining<=0||(choices.length&&remaining<7))){
       clearInterval(refresh);refresh=0;
       const root=$(bili?'.quality-wrap':fish?'[class^="rate-"]':'.QualitySwitchNewPlugin');
       root?.dispatchEvent(new MouseEvent('mouseleave'));
     }
   },180);
 }
 // Render only new public chat messages. Keep the layer independent of the chat sidebar.
 let layer,observer,source,enabled=false,next=0,lane=0;
 const item=bili?'.chat-item.danmaku-item .danmaku-item-right':fish?'.Barrage-content':'.webcast-chatroom___content-with-emoji-text';
 function post(el){
    const now=performance.now();
    if(now<next||!enabled||!layer)return;
    const message=clean(el).slice(0,90);
    if(!message)return;
    const line=document.createElement('span');
    line.textContent=message;
    const lanes=Math.min(9,Math.max(2,Math.floor(layer.clientHeight/54)));
    const y=10+32*(lane++%lanes);
    line.style.cssText='position:absolute;white-space:nowrap;color:white;font:bold 21px "Microsoft YaHei";text-shadow:1px 1px 3px black,-1px -1px 2px black;top:'+y+'px;left:0;visibility:visible;pointer-events:none';
    layer.append(line);
    const w=line.offsetWidth;
    next=now+Math.max(320,(w+50)*1000/(lanes*150));
    const a=line.animate([{transform:'translateX('+layer.clientWidth+'px)'},{transform:'translateX(-'+w+'px)'}],(layer.clientWidth+w)/.15);
    a.onfinish=()=>line.remove();
 }
 function sync(){
    if(!enabled&&!layer)return;
    const v=$('[data-cloud-video]');
    if(!enabled||!v){
       layer?.remove();layer=null;source=null;observer?.disconnect();return;
    }
    if(!layer){
       layer=document.createElement('div');layer.id='cloud-comments';
       layer.style.cssText='position:fixed;inset:0 auto auto 0;pointer-events:none;overflow:hidden;visibility:visible;background:transparent;border:none;padding:0;margin:0;z-index:2147483647';
       document.body.append(layer);window.cloudLayer.open(layer);
    }
    const w=v.clientWidth+'px',h=v.clientHeight+'px';
    if(layer.style.width!==w)layer.style.width=w;
    if(layer.style.height!==h)layer.style.height=h;
    const chat=$(bili?'#aside-area-vm':fish?'#js-player-asideMain':'#chatroom');
    if(chat===source)return;
    observer?.disconnect();source=chat;
    if(!chat)return;
    observer=new MutationObserver(events=>{
      for(const event of events)for(const n of event.addedNodes){
        if(n.nodeType!==1)continue;
        const e=n.matches(item)?n:n.querySelector(item);
        if(e)post(e);
      }
    });
    observer.observe(chat,{childList:true,subtree:true});
 }
 window.cloudControls={
   takePictureCheck(){const needed=pictureCheck;pictureCheck=false;return needed;},
   configure(volume,on){window.cloudPlayer.volume(volume/100);enabled=on;sync()},
   choose(title){
     const old=sample();
     if(old&&selected&&!request)sizes.set(canonical(selected),old.w+'x'+old.h);
     wanted=title;failed='';deadline=performance.now()+12000;
     request={old,clicks:0,first:null};open();
   },
   state(){
     if(!choices.length){inspect();open()}else discover();
     const s=sample();
     return [choices,selected,wanted,[s?.w||0,s?.h||0,failed]];
   }
 };
 open();
 setInterval(sync,450);
})()
