// Android room WebView. Only the store catalogue can be requested early.
// The backpack, wallet and final catalogue always use this page's own requests.
(() => {
  if (location.origin !== 'https://live.douyin.com' || !/^\/\d{1,20}\/?$/.test(location.pathname)) return;
  window.cloudGifts?.stop();
  const path = location.pathname, listPath = '/webcast/gift/list/';
  const controller = new AbortController(), signal = controller.signal;
  const active = () => !signal.aborted && location.pathname === path;
  const result = {path};
  let dirty = true, official = false;
  window.cloudGifts = {
    stop() { controller.abort(); delete window.cloudGifts; },
    read() {
      if (!active() || !dirty) return 'same';
      dirty = false;
      return JSON.stringify(result);
    }
  };

  function nativeURL(endpoint) {
    const prefix = location.origin + endpoint + '?';
    const entry = performance.getEntriesByType('resource').find(e =>
      e.name.startsWith(prefix) && !(endpoint === listPath && window.cloudEarlyList &&
        (e.name === window.cloudEarlyList || e.name.startsWith(window.cloudEarlyList + '&')))
    );
    return entry?.name;
  }
  async function get(url) {
    const r = await fetch(url, {credentials:'include', redirect:'error', signal});
    if (!r.ok || !active()) throw Error();
    const body = await r.json();
    if ((body.status_code ?? body.code ?? 0) != 0 || !body.data || !active()) throw Error();
    return body.data;
  }
  async function original(endpoint) {
    for (let n = 0; active() && n < 80; ++n) {
      const url = nativeURL(endpoint);
      if (url) return get(url);
      await new Promise(resolve => setTimeout(resolve, n < 10 ? 100 : 340));
    }
    throw Error();
  }
  function earlyURL() {
    // Keep 64-bit IDs as strings. Only use an unambiguous room on this document.
    const ids = new Set();
    for (const el of document.scripts) {
      if (el.src || el.textContent.length < 2000) continue;
      const text = el.textContent.replace(/\\/g, '');
      for (const match of text.matchAll(/"room"\s*:\s*\{\s*"(?:id|id_str)"\s*:\s*"?(\d{17,20})\b/g))
        ids.add(match[1]);
    }
    if (ids.size !== 1) return;
    const params = new URLSearchParams({room_id:[...ids][0],aid:'6383',app_name:'douyin_web',
      device_platform:'web',live_id:'1',platform:'PC',channel:'channel_pc_web',
      webcast_sdk_version:'2450',gift_scene:'1',fetch_giftlist_from:'3'});
    return location.origin + listPath + '?' + params;
  }
  const numeric = value => /^\d+(\.\d+)?$/.test(String(value));
  const rows = (pages, inventory) => {
    const seen = new Set(), out = [];
    for (const page of pages) {
      for (const gift of [...(page.gifts || []), ...(page.remaining_gifts || [])]) {
        const id = String(gift.id || '');
        if (!gift.name || !id || seen.has(id)) continue;
        seen.add(id);
        const n = inventory ? gift.gift_num ?? gift.prop_count ?? gift.count : gift.diamond_count;
        const price = inventory ? (numeric(n) ? '× ' + n : '数量未提供') : (numeric(n) ? n + ' 抖币' : '标价未提供');
        out.push([String(gift.name).slice(0,48), price, id, gift.image?.url_list?.[0] || '']);
        if (out.length >= 2000) return out;
      }
    }
    return out;
  };
  function store(data, preview) {
    if (!active() || (preview && official)) return;
    const pages = data.pages?.filter(p => !/背包/.test(p.page_name));
    if (!pages?.length) return;
    const list = rows(pages,false);
    if (!list.length) return;
    if (!preview) official = true;
    result.store = preview ? list.slice(0,30) : list;
    result.preview = preview;
    dirty = true;
  }
  async function preview() {
    if (window.cloudReadBag || nativeURL(listPath)) return;
    const url = earlyURL();
    if (!url) return;
    window.cloudEarlyList = url;
    store(await get(url),true);
  }
  const wallet = original('/webcast/wallet/info/').then(d => {
    if (active() && numeric(d.diamond) && d.user_id && String(d.user_id) !== '0') {
      result.balance = d.diamond + ' 抖币';
      dirty = true;
    }
  });
  const full = original(listPath).then(d => {
    if (!active()) return;
    if (!window.cloudReadBag) {
      store(d.pages?.length ? d : {pages:[{gifts:d.gifts}]},false);
      return;
    }
    const bag = d.pages?.filter(p => /背包/.test(p.page_name));
    if (!bag?.length) return;
    const list = rows(bag,true);
    if (list.length || bag.every(p => p.has_more_gifts === false && !p.lite_gifts?.length)) {
      result.bag = list;
      dirty = true;
    }
  });
  Promise.allSettled([preview(),full,wallet]).then(() => {
    if (active()) { result.done = true; dirty = true; }
  });
})()
