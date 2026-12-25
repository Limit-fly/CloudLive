// Offline only. Run with node verify-backpack.js
const vm=require('node:vm'),fs=require('node:fs'),assert=require('node:assert/strict');
const script=file=>fs.readFileSync(__dirname+'/../../src/'+(file==='douyuBag'?'platforms/douyu/gifts/':'web/gifts/')+file+'.js','utf8');
async function check(initial,responses,options={}){
 let clicks=0,reads=0;
 const visible={offsetWidth:1,offsetHeight:1,isConnected:true,closest:()=>null};
 const name='粉丝荧光棒';
 const card={...visible,dataset:{propid:'23',proptype:'1'},dispatchEvent(){},getBoundingClientRect(){return {}},
   querySelector:s=>({textContent:s.includes('count')?String(initial):name})};
 const button={...visible,textContent:'赠送',click(){clicks++}};
 const panel={...visible,textContent:name+(options.fee?'购买鱼翅':'赠送'),
   querySelector:s=>s.includes('customIpt')?{value:'1',closest:()=>true}:button};
 const document={querySelector:s=>s.includes('ExpandPanel')?{querySelectorAll:()=>[card]}:s==='.BackpackInfoPanel'?panel:null};
 const location={hostname:'www.douyu.com',protocol:'https:',pathname:'/999'};
 const window={};
 const fetch=async(url,opts)=>{
   assert.equal(url,'/japi/prop/backpack/web/v5?rid=999');
   assert.equal(opts.method,'GET');
   const n=responses[Math.min(reads++,responses.length-1)];
   if(n===null)throw Error('offline');
   const row={id:23,propType:1,count:n,name};
   const list=n===0?[]:options.duplicate?[row,row]:[row];
   return {ok:true,json:async()=>({error:0,data:{list}})};
 };
 const context=vm.createContext({location,window,document,fetch,AbortController,MouseEvent:class{},
   setTimeout:f=>setTimeout(f,0),clearTimeout});
 vm.runInContext(script('douyuBag'),context);
 const begin=vm.runInContext(script('giftSheet'),context);
 assert.equal(begin([location.hostname,'/999','bag',options.id||'1:23',name,'','× '+initial,1,'test']),'preparing');
 const order=window.cloudOrder;
 order.step(false);
 if(options.fee||options.id){
   assert.equal(order.step(true),'');assert.equal(clicks,0);order.cancel();return;
 }
 assert.equal(order.step(false),'ready');
 assert.equal(order.step(true),'submitted');
 if(options.cancel){
   order.cancel();await new Promise(r=>setTimeout(r,8));assert.equal(reads,0);return;
 }
 for(let i=0;i<80;i++){
   const result=order.step(true); // Even repeated commit requests cannot send twice.
   assert.equal(clicks,1);
   if(result)return {...result,reads};
   await new Promise(r=>setTimeout(r,2));
 }
 throw Error('no receipt');
}
(async()=>{
 const partial=await check(8,[8,7]);
 assert.equal(partial.bag[0][1],'× 7');assert.equal(partial.reads,2);
 const last=await check(1,[0,1,0,0]);
 assert.equal(last.bag.length,0);assert.equal(last.reads,4);
 for(const result of [await check(2,[2]),await check(2,[null]),await check(2,[1],{duplicate:true})]){
   assert.equal(result.unverified,true);assert.equal(result.bag,undefined);
 }
 await check(1,[0],{cancel:true});await check(1,[0],{fee:true});await check(1,[0],{id:'3:23'});
 console.log('Backpack checks passed');
})().catch(e=>{console.error(e);process.exitCode=1});
