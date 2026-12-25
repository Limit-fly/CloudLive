(a=>{
  let title,author,cover;
  const text=s=>a.querySelector('[class*="'+s+'"]')?.textContent.trim();
  title=text("roomTitle_");author=text("nickName_");
  const pics=[...a.querySelectorAll('[style*="background-image"]')].map(el=>el.style.backgroundImage.match(/^url\(["']?([^"')]+)/)?.[1]).filter(Boolean);
  cover=pics.find(p=>p.includes('live-key-frame/'))||pics[0];
  return {title,author,cover};
})
