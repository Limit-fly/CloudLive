// Only an exact, previously verified official profile can remove a follow.
(([url,action])=>{
 if(!/^https:\/\/www\.douyin\.com\/user\/[\w-]+$/.test(url)||location.origin+location.pathname!==url)return 'unknown';
 const buttons=document.querySelectorAll('button[data-e2e="user-info-follow-btn"]');
 if(buttons.length!==1||!buttons[0].offsetWidth||buttons[0].disabled)return 'unknown';
 const button=buttons[0],label=button.textContent.trim();
 if(/^\+?\s*关注$/.test(label))return 'off';
 if(!/^(已关注|互相关注)$/.test(label))return 'unknown';
 if(action==='unfollow'&&!window.cloudProfileClicked){
   window.cloudProfileClicked=true;
   button.click();
   return 'pending';
 }
 return 'on';
})
