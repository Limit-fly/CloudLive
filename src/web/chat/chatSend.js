(([host,room,text,replace=false,mode="send"])=>{
 if(location.protocol!=='https:'||location.hostname!==host||!['/'+room,'/blanc/'+room].includes(location.pathname.replace(/\/$/,'')))
   return '直播间地址已变化，请重新选房';
 if(mode!=='read'&&document.documentElement.hasAttribute('data-cloud-guest'))return '登录后发言';
 const bili=host==='live.bilibili.com',fish=host==='www.douyu.com';
 const p=document.querySelector(bili?'#chat-control-panel-vm':fish?'.ChatSpeak':'#chatInput');
 const input=p?.querySelector(bili?'textarea.chat-input':fish?'.ChatSend-txt[contenteditable=true]':'[contenteditable=true]');
 const block=p?.querySelector('.MuteStatus');
 if(mode!=="read"&&block?.offsetHeight)return block.innerText.trim().slice(0,70)||'平台限制发言，请先确认登录状态';
 if(!input||(mode!=="read"&&(input.disabled||input.readOnly||!input.offsetHeight)))return '平台输入框不可用，请确认登录和发言权限';
 if(mode!=='read'){
   const [used,max]=window.cloudChatLimit?.(text)||[text.length,input.maxLength];
   if(max>0&&used>max)return '超过平台上限 '+(used-max)+' 个计数单位，草稿已保留';
   if(!max&&window.cloudChatLimit&&text)return '正在读取发言上限，草稿已保留，请稍后再试';
   if(input.maxLength>0&&text.length>input.maxLength)return '超出平台字数上限，请缩短后再发送';
 }
 // Read the editable value, not rendered placeholder/helper text or line breaks.
 const normalize=value=>String(value).replace(/[\u200b\ufeff\u2060]/g,'').replace(/\u00a0/g,' ').trim();
 const read=()=>{
   if(bili)return normalize(input.value);
   if(!input.querySelector('[data-slate-placeholder],[aria-hidden="true"],[class*="placeholder" i],img'))
     return normalize(input.textContent);
   const copy=input.cloneNode(true);
   copy.querySelectorAll('[data-slate-placeholder],[aria-hidden="true"],[class*="placeholder" i]').forEach(n=>n.remove());
   for(const img of copy.querySelectorAll('img'))img.replaceWith(img.alt||'\ufffc');
   return normalize(copy.textContent);
 };
 const snapshot=()=>bili?input.value:input.innerHTML;
 if(mode==='read'){
   const value=read();
   window.cloudChatDraft={input,snapshot:snapshot()};
   return {value};
 }
 if(mode!=='sync'&&mode!=='send')return '未知操作';
 const wanted=normalize(text);
 if(!wanted&&mode==='send')return '请输入消息';
 if(window.cloudChatSubmitted)return '上一条消息尚在确认，请稍后再试';
 input.focus({preventScroll:true});
 if(document.activeElement!==input)return '无法激活平台输入框，请检查发言权限';
 const previous=read(),owned=window.cloudChatDraft,conflict=window.cloudChatConflict;
 if(replace&&(!conflict||conflict.input!==input||conflict.snapshot!==snapshot()||conflict.text!==text))
   return '草稿已变化，未发送，请重新核对';
 if(previous&&previous!==wanted&&!replace&&!(owned?.input===input&&owned.snapshot===snapshot())){
   window.cloudChatConflict={input,snapshot:snapshot(),text};
   return 'draft-conflict';
 }
 delete window.cloudChatConflict;
 if(previous!==wanted){
   if(bili)input.select();
   else{
     const range=document.createRange();range.selectNodeContents(input);
     const selection=getSelection();selection.removeAllRanges();selection.addRange(range);
   }
   if(wanted)document.execCommand('insertText',false,text);
   else document.execCommand('delete',false);
 }
 if(read()!==wanted)return '输入内容与原文不一致，已取消发送';
 window.cloudChatDraft={input,snapshot:snapshot()};
 if(mode==='sync')return 'synced';
 const douyin=!bili&&!fish;
 const findButton=()=>p.querySelector(bili?'.send-btn-wrapper':fish?'button.ChatSend-button':
   '.webcast-chatroom___send-btn,[data-e2e=chat-send],button[type=submit]');
 const disabled=b=>!b||b.disabled||b.getAttribute('aria-disabled')==='true'||b.matches('.disable,.disabled');
 if(!findButton())return '未找到平台发送按钮，请切换网页聊天检查';
 if(!douyin&&disabled(findButton()))return '平台暂不允许发送，请稍后核对';
 // EditorKit reconciles the contenteditable and the SVG control separately.
 // Wait for readiness only before dispatch. Never retry a click.
 let dispatched=false;
 const path=location.pathname,start=performance.now();
 const check=(final=true)=>{
   if(window.cloudChatSubmitted!==check)return false;
   const cleared=dispatched&&input.isConnected&&location.pathname===path&&!read();
   if(!final&&!check.error&&!cleared)return null;
   if(cleared)delete window.cloudChatDraft;
   delete window.cloudChatSubmitted;
   return cleared;
 };
 const commit=()=>{
   if(window.cloudChatSubmitted!==check||dispatched||check.error)return;
   if(location.pathname!==path||!input.isConnected||!p.contains(input)||read()!==wanted){
     check.error='平台草稿或直播间已变化，未发送';return;
   }
   const button=findButton();
   if(disabled(button)){
     if(performance.now()-start<650){setTimeout(commit,16);return}
     check.error='平台发送按钮未启用，未发送';return;
   }
   dispatched=true;
   try{
     if(typeof button.click==='function')button.click();
     else button.dispatchEvent(new MouseEvent('click',{view:window,bubbles:true,cancelable:true,composed:true,detail:1}));
   }catch{check.error='无法确认提交，请检查聊天记录'}
 };
 window.cloudChatSubmitted=check;
 if(douyin)setTimeout(commit,16);
 else commit();
 return 'submitted';
})
