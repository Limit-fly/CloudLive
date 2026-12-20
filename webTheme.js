(()=>{
 if(!['live.bilibili.com','www.douyu.com','live.douyin.com'].includes(location.hostname))return;
 if(document.getElementById("cloud-control-theme"))return;
 // Restrict the theme to visible app panels. Keep platform events and layout intact.
 const mount=(doc,scope='html')=>{
   if(!doc?.head||doc.getElementById('cloud-control-theme'))return;
   const style=doc.createElement('style');
   style.id='cloud-control-theme';
   const target=':is('+scope+','+scope+' *)';
   style.textContent=`
   ${scope}{--cloud-track:#f4f4f7;--cloud-thumb:#ef7889;--cloud-field:white;--cloud-text:#373842;--cloud-line:#e7e8ee}
   #chatroom[data-cloud-chat]{--cloud-track:#30313a;--cloud-thumb:#eb7588;--cloud-field:#292b35;--cloud-text:#f6f6fb;--cloud-line:#41434e}
   ${target}{scrollbar-width:auto!important;scrollbar-color:auto!important}
   ${target}::-webkit-scrollbar{width:9px!important;height:9px!important;background:transparent!important}
   ${target}::-webkit-scrollbar-track{background:var(--cloud-track)!important;border-radius:8px!important}
   ${target}::-webkit-scrollbar-thumb{background:var(--cloud-thumb)!important;border:0!important;border-radius:8px!important;min-height:34px;min-width:38px}
   ${target}::-webkit-scrollbar-thumb:hover{background:#f15468!important}
   ${target}::-webkit-scrollbar-thumb:active{background:#df2941!important}
   ${target}::-webkit-scrollbar-button{display:none!important;width:0!important;height:0!important}
   ${target}::-webkit-scrollbar-corner{background:transparent!important}
   ${scope} :is(.ps__thumb-y,.ps__thumb-x,.simplebar-scrollbar:before,.el-scrollbar__thumb,.os-scrollbar-handle,.bscroll-indicator){background:var(--cloud-thumb)!important;border-radius:8px!important}
   ${scope} select:not([multiple]):is(:not([size]),[size="1"]){
     appearance:none!important;box-sizing:border-box!important;border:1px solid var(--cloud-line)!important;
     color:var(--cloud-text)!important;background:var(--cloud-field) url("data:image/svg+xml,%3Csvg xmlns='http://www.w3.org/2000/svg' width='14' height='14' viewBox='0 0 14 14'%3E%3Cpath d='M3 5l4 4 4-4' stroke='%23e04a62' stroke-width='1.6' stroke-linecap='round' stroke-linejoin='round' fill='none'/%3E%3C/svg%3E") no-repeat right 7px center!important;
     padding-inline:9px 26px!important;border-radius:16px!important;cursor:pointer;
   }
   ${scope} select:is(:focus-visible,:hover){border-color:#ef7889!important}
   ${scope} select:disabled{opacity:.6;cursor:default}
   ${scope} [role=listbox]{border-radius:12px!important}
   ${scope} [role=option]:is(:hover,[aria-selected=true]){background:#ffedf0!important;color:#d92541!important;border-radius:7px!important}
   `;
   doc.head.append(style);
 };
 window.cloudPanelTheme=mount;
 mount(document,':is([data-cloud-chat],[data-gift-view],[data-cloud-auth],[data-official],[data-diamond-sheet],[data-anchor-next],[data-anchor-detail])');
})()
