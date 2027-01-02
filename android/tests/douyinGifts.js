// Synthetic Douyin room. Never opens a live URL or uses an account.
const assert = require('node:assert/strict');
const vm = require('node:vm');
const fs = require('node:fs');
const source = fs.readFileSync(__dirname + '/../douyinGifts.js','utf8');
const origin = 'https://live.douyin.com', id = '7111111111111111111';
const list = origin + '/webcast/gift/list/', wallet = origin + '/webcast/wallet/info/';
const tick = () => new Promise(resolve => setImmediate(resolve));
function fixture(inventory = false, twoRooms = false) {
  const location = {origin, pathname:'/234'};
  const tasks = [], entries = [], requests = [];
  const gift = i => ({id:i,name:'flower '+i,diamond_count:i});
  const pages = [
    {page_name:'热门',gifts:Array.from({length:50},(_,i)=>gift(i+1))},
    {page_name:'背包',gifts:[{...gift(555),gift_num:2}]}
  ];
  const window = {cloudReadBag:inventory};
  const script = n => ({textContent:' '.repeat(2050)+'{"room":{"id":"'+n+'"}}'});
  const context = vm.createContext({
    location, window, AbortController, URLSearchParams, performance:{getEntriesByType:()=>entries},
    document:{scripts:twoRooms?[script(id),script('7222222222222222222')]:[script(id)]},
    setTimeout:f=>tasks.push(f),
    async fetch(url,options){
      assert.ok(url.startsWith(list+'?') || url.startsWith(wallet+'?'));
      assert.ok(!options.method || options.method==='GET');
      requests.push(url);
      entries.push({name:url});
      return {ok:true,json:async()=>({status_code:0,data:url.startsWith(list)?{pages}:{diamond:3,user_id:'1'}})};
    }
  });
  vm.runInContext(source,context);
  return {window, location, requests, entries, context,
    read:()=>JSON.parse(window.cloudGifts.read()),
    async advance(){
      entries.push({name:list+'?app_name=douyin_web&room_id='+id},{name:wallet+'?aid=6383'});
      tasks.splice(0).forEach(f=>f());
      await tick();
    }};
}
(async()=>{
  const r=fixture();
  await tick();
  const preview=r.read();
  assert.equal(preview.preview,true);
  assert.equal(preview.store.length,30);
  assert.equal(preview.bag,undefined);
  assert.equal(new URL(r.requests[0]).searchParams.get('room_id'),id);
  await r.advance();
  const ready=r.read();
  assert.equal(ready.preview,false);
  assert.equal(ready.store.length,50);
  assert.equal(ready.balance,'3 抖币');
  assert.equal(ready.done,true);
  assert.ok(!ready.bag);
  assert.equal(r.requests.filter(url=>url===r.requests[0]).length,1);
  const bag=fixture(true);
  assert.equal(bag.requests.length,0);
  await bag.advance();
  const stock=bag.read();
  assert.equal(stock.bag[0][1],'× 2');
  assert.equal(stock.store,undefined);
  const ambiguous=fixture(false,true);
  assert.equal(ambiguous.requests.length,0);
  await ambiguous.advance();
  assert.equal(ambiguous.read().store.length,50);
  const stale=fixture();
  stale.location.pathname='/235';
  await stale.advance();
  assert.equal(stale.window.cloudGifts.read(),'same');
  stale.window.cloudGifts.stop();
  assert.equal(stale.window.cloudGifts,undefined);
  console.log('PASS Douyin early catalogue, verified list, gift bag, ambiguous metadata and room change');
})().catch(e=>{console.error(e);process.exitCode=1;});
