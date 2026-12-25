(a=>{
  let title,author,cover;
  const lines=a.innerText.split('\n').map(s=>s.trim()).filter(Boolean);
  title=a.querySelector('[data-e2e="livecard-title"]')?.textContent.trim()||lines[1];
  author=a.querySelector('[data-e2e="livecard-metatext"]')?.textContent.trim()||lines[2];
  const img=a.querySelector("img");
  cover=img?.currentSrc||img?.src||img?.dataset.src;
  return {title,author,cover};
})
