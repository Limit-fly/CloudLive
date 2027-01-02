(a=>{
  const text=key=>a.querySelector('[data-e2e="livecard-'+key+'"]')?.textContent.trim();
  const title=text('title'),author=text('metatext')?.replace(/^@/,'');
  // Home uses CSS backgrounds. Category cards mount their images lazily.
  const img=a.querySelector('img');
  const cover=[img?.currentSrc,img?.src,img?.dataset?.src,a.querySelector('video')?.poster,
    ...[...a.querySelectorAll('[style*="background"]')].map(e=>e.style.backgroundImage.match(/url\(["']?(https:[^"')]+)/)?.[1])]
    .find(u=>u?.startsWith('https://'));
  return {title:title||author,author,cover};
})
