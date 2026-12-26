// Room header actions only. Never infer a follow from a hidden or missing button.
(([host,id,action])=>{
 if(location.origin!=='https://'+host||!/^\d+$/.test(id)||!['/'+id,'/blanc/'+id].includes(location.pathname.replace(/\/$/,'')))return 'unknown';
 const b=host==='live.bilibili.com',y=host==='www.douyu.com',d=host==='live.douyin.com';
 if(!b&&!y&&!d)return 'unknown';
 const q=(s,root=document)=>root?.querySelector(s),all=(s,root=document)=>[...(root?.querySelectorAll(s)||[])];
 const label=e=>e?.textContent.trim().replace(/\s/g,'');
 const head=q(b?'#head-info-vm .follow-ctnr':y?'[class*="firstRowContainer__"] [class*="follow__"]':'.__leftContainer');
 const add=q(b?'.not-yet-follow':y?'[class*="followButton__"]':'button[data-e2e="live-followbutton"]',head);
 const free=add?.offsetWidth>0&&(b||/^[+＋]?关注G?$/.test(label(add)));
 const club=b?q('.followed .left-part',head):y?q('[class*="fansClubBox__"]'):all('button',head).find(e=>e.offsetWidth&&/粉丝团|点亮|灯牌|入团/.test(label(e)));
 // On Douyin the fan badge rotates between the club label and a lighting
 // offer. Neither is a follow button and neither should be clicked to read state.
 const member=d&&all('span',head).some(e=>e.offsetWidth&&label(e)==='加会员');
 const state=free?'off':(b?q('.followed',head):y?club:head?.offsetWidth&&add&&!add.offsetWidth&&(club||member))?'on':'unknown';
 if(action==='state')return window.cloudRemoved===location.pathname?'removed':state;
 if(action==='follow'&&free&&!add.closest('form,a')){add.click();return 'pending'}
 if(action!=='unfollow'||state!=='on')return state;
 const path=location.pathname;
 const hover=e=>{for(const type of ['mouseenter','mouseover','mousemove'])e?.dispatchEvent(new MouseEvent(type,{view:window,bubbles:type!=='mouseenter'}))};
 // Retry only a lookup. Each UI action is dispatched at most once.
 const wait=(find,then,remaining=22)=>{
    if(location.pathname!==path||!head.isConnected)return;
    const element=find();
    if(element)then(element);
    else if(remaining>0)setTimeout(()=>wait(find,then,remaining-1),100);
 };
 const exact=(s,text,root)=>{const found=all(s,root).filter(e=>label(e)===text);return found.length===1?found[0]:null};
 if(y){
    hover(q('[class*="anchorName__"]'));
    wait(()=>q('[class*="anchorDetailPanel__"] [class*="unFollowBtn__"]'),button=>{
      hover(button);
      wait(()=>exact('.mantine-Menu-dropdown button','取消关注'),cancel=>{
         cancel.click();
         wait(()=>exact('button[class*="buttonOk__"]','确定',all('.mantine-Modal-body').find(e=>label(e)==='您确定取消关注吗？再想想确定')||null),ok=>ok.click());
      });
    });
    return 'pending';
 }
 if(b){
    // Resolve the room owner again immediately before the authenticated action.
    // Only a positive following relationship can be removed. No mutation retry.
    const read=async url=>(await fetch(url,{credentials:'include',cache:'no-store'})).json();
    const api='https://api.bilibili.com/x/relation';
    (async()=>{
       const room=await read('https://api.live.bilibili.com/room/v1/Room/room_init?id='+id);
       const uid=room.data?.uid;
       if(room.code!==0||![room.data?.room_id,room.data?.short_id].some(n=>String(n)===id)||!Number.isSafeInteger(uid)||uid<=0)return;
       const followed=await read(api+'?fid='+uid);
       if(followed.code!==0||![2,6].includes(followed.data?.attribute)||location.pathname!==path||!head.isConnected)return;
       const csrf=document.cookie.match(/(?:^|;\s*)bili_jct=([^;]+)/)?.[1];
       if(!csrf)return;
       const response=await fetch(api+'/modify',{method:'POST',credentials:'include',body:new URLSearchParams({fid:String(uid),act:'2',re_src:'11',csrf})});
       const result=await response.json();
       if(result.code===0&&(await read(api+'?fid='+uid)).data?.attribute===0)window.cloudRemoved=path;
    })().catch(()=>{});
    return 'pending';
 }
 if(d){
    const url=q('[data-e2e="live-room-nickname"]',head)?.href||'';
    if(/^https:\/\/www\.douyin\.com\/user\/[\w-]+(?:[?#].*)?$/.test(url))return url.split(/[?#]/)[0];
 }
 return 'unknown';
})
