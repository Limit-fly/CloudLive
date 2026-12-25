(()=>{
 const q=s=>document.querySelector(s);
 const delay=n=>new Promise(done=>setTimeout(done,n));
 const hidden=()=>q('[data-cloud-chat][data-cloud-below]');
 const https=s=>s?.replace(/^http:/,'https:')||'';
 const free=e=>!e.closest('[class*=locked],[class*=disabled],[class*=premium],[class*=Diamonds],[class*=Vip],[class*=paid]');
 async function bili(){
   const toggle=q('#chat-control-panel-vm .emoticons-panel[title="表情包"]');
   if(!toggle||!hidden())return [];
   const opened=!toggle.classList.contains('active');
   try{
     for(let n=0;n<25&&hidden();n++){
       if(!n)for(const type of ["mouseover","mouseenter","mousemove"])toggle.dispatchEvent(new MouseEvent(type,{bubbles:true}));
       if(opened&&n%8===0&&!toggle.classList.contains('active'))toggle.click();
       await delay(160);
       const items=Array.from(document.querySelectorAll('.emoticons-pane .emoji-wrap .emoticon-item[title]'));
       const rows=items.filter(e=>free(e)&&/^\[[^\[\]]+\]$/.test(e.title)).map(e=>[e.title.slice(1,-1),e.title,https(e.querySelector('img')?.src)]);
       if(rows.length)return [['基础表情',rows]];
     }
   }finally{if(opened&&toggle.isConnected&&toggle.classList.contains('active'))toggle.click()}
   return [];
 }
 async function douyin(){
   const endpoint='https://live.douyin.com/aweme/v1/web/emoji/list';
   const url=performance.getEntriesByType('resource').find(e=>e.name.split('?')[0]===endpoint)?.name||endpoint;
   const response=await fetch(url,{credentials:'include',redirect:'error'});
   const d=await response.json();
   const items=d.emoji_list||d.data?.emoji_list||d.data||[];
   const rows=items.filter(e=>!e.hide&&!e.price&&!e.is_vip&&!e.is_paid&&/^\[[^\[\]]+\]$/.test(e.display_name))
     .map(e=>[e.display_name.slice(1,-1),e.display_name,https(e.emoji_url?.url_list?.[0])]);
   return rows.length?[['基础表情',rows]]:[];
 }
 const names={dy:'斗鱼',shayuniang:'鲨鱼娘',yuwan:'鱼丸',ruoji:'弱鸡',danmujun:'弹幕君',huojian:'火箭',tes:'TES'};
 async function douyu(){
   const toggle=q('.ChatEmotion .EmotionSwitcher[title="表情"]');
   if(!toggle||!hidden())return [];
   const opened=!q('.ChatEmotion .Emotion-wrap');
   const groups=[];
   try{
     if(opened)toggle.click();
     for(let i=0;i<20&&!q('.EmotionTab-item img');i++)await delay(120);
     const tabs=[...document.querySelectorAll('.EmotionTab-item')];
     for(const tab of tabs){
       const key=tab.querySelector('img')?.src.match(/\/([a-z]+)-tab_/i)?.[1];
       if(!names[key]||!hidden()||!tab.isConnected)continue;
       tab.click();await delay(130);
       const list=q('.ChatEmotion .EmotionList');
       if(!list||list.className.trim()!=='EmotionList'||/试用|钻粉|付费|开通/.test(list.textContent))continue;
       const rows=[];
       for(const el of list.querySelectorAll('.EmotionList-item')){
         const name=el.querySelector('.EmotionList-item-title')?.textContent.trim();
         const url=https(el.querySelector('img')?.src);
         if(!name||!free(el)||!url.startsWith('https://shark2.douyucdn.cn/front-publish/'))continue;
         rows.push([name,'['+name+']',url]);
       }
       if(rows.length)groups.push([names[key],rows]);
     }
   }finally{if(opened)q('.ChatEmotion .Emotion-close')?.click()}
   return groups;
 }
 let data=null,busy=false,retry=0,until=0;
 window.cloudFreeEmotes=()=>{
   if(data&&Date.now()<until)return data;
   if(!busy&&Date.now()>=retry){
     busy=true;
     const load=location.hostname==='live.bilibili.com'?bili:location.hostname==='www.douyu.com'?douyu:location.hostname==='live.douyin.com'?douyin:null;
     if(!load)return [];
     load().then(x=>{if(x.length){data=x;until=Date.now()+86400000}}).catch(()=>{}).finally(()=>{busy=false;retry=Date.now()+900});
   }
   return [];
 };
})()
