// Offline fixture for the shared Douyin membership script. Never opens a platform URL.
const vm=require('node:vm'),fs=require('node:fs'),assert=require('node:assert/strict');
const source=fs.readFileSync(__dirname+'/../../src/platforms/douyin/gifts/anchor.js','utf8');
const host='live.douyin.com',origin='https://'+host;
const window={},frames=[],clicked=[];
const button=text=>({textContent:text,closest:()=>null,getBoundingClientRect:()=>({top:32,width:76}),click:()=>clicked.push(text)});
const buttons=[button('确认开通'),button('确认续费'),button('粉丝团')];
const document={
    querySelector:()=>null,
    createElement:()=>({}),head:{append(){}},
    querySelectorAll:s=>s==='iframe'?frames:s.includes('__leftContainer')?buttons:[],
    elementFromPoint:()=>frames[0]
};
// Exercise the actual Android return expression. A leading // comment after a bare
// return would make JavaScript insert a semicolon and skip the entire adapter.
const java=fs.readFileSync(__dirname+'/../src/Membership.java','utf8');
const glue=java.match(/web\.script\("webTheme"\)\+";return ([^"]*)"\+web\.script\(module\)\+"([^"]*)"\+args\+"/);
assert.ok(glue,'Android adapter invocation changed');
const expression='(()=>{return '+glue[1]+source+JSON.parse('"'+glue[2]+'"')+'args);})()';
const context=vm.createContext({document,window,location:{origin},URL,innerWidth:360,innerHeight:620,addEventListener(){}});
const open=args=>{context.args=args;return vm.runInContext(expression,context)};
const run=()=>open(['member','','',host]);
assert.equal(run(),'');
assert.equal(clicked.length,0);
buttons.push(button('加会员'));
assert.equal(run(),'verified');
assert.equal(run(),'verified');
const listeners={};
const message={textContent:'',childElementCount:0,getClientRects:()=>[{}]};
const doc={body:{textContent:'',querySelectorAll:()=>[message]},documentElement:{dataset:{}},defaultView:{addEventListener(name,listener){listeners[name]=listener}},querySelectorAll:()=>[],querySelector:()=>null};
frames.push({isConnected:true,src:'blob:'+origin+'/mock',offsetWidth:375,offsetHeight:807,dataset:{},style:{setProperty(){}},contentDocument:null});
assert.equal(run(),'verified');
frames[0].contentDocument=doc;
assert.equal(run(),'verified');
doc.body.textContent='专属会员 选择套餐 确认开通';
assert.equal(run(),'anchor');
assert.deepEqual(clicked,['加会员']);
const event=(label,selector)=>({isTrusted:true,type:'pointerdown',button:0,composedPath:()=>[{textContent:label,matches:s=>s.includes(selector)}]});
listeners.pointerdown(event('续费','.renew-button-bg'));
assert.equal(window.cloudMemberState(),'plans');
listeners.pointerdown(event('确认续费','.join-btn'));
assert.equal(window.cloudMemberState(),'pending');
message.textContent='余额不足';
assert.equal(window.cloudMemberState(),'balance');
message.textContent='请完成验证';
listeners.pointerdown(event('确认续费','.join-btn'));
assert.equal(window.cloudMemberState(),'next');
message.textContent='续费成功';
assert.equal(window.cloudMemberState(),'reported');
assert.deepEqual(clicked,['加会员']);
// A newly inserted Lynx confirmation can have no text in its light DOM.
const second={tagName:'IFRAME',src:'blob:'+origin+'/second',offsetHeight:450,offsetWidth:350,
    closest:()=>null,contains:()=>false,hasAttribute:()=>false,dataset:{},matches:()=>false,
    setAttribute(){},showPopover(){this.visible=true},
    contentDocument:{body:{querySelectorAll:()=>[]},querySelector:s=>s==='lynx-view'?{}:null}};
message.textContent='';
document.querySelectorAll=s=>s==='iframe'?frames:s.startsWith('iframe,')?frames.slice(1):[];
listeners.pointerdown(event('确认续费','.join-btn'));
frames.push(second);
assert.equal(window.cloudMemberState(),'next');
assert.equal(second.visible,true);
frames.pop();
message.textContent='会员身份过期55天';
listeners.pointerdown(event('确认续费','.join-btn'));
message.textContent='会员身份过期85天';
assert.equal(window.cloudMemberState(),'renewed');
// A prompt that disappears before the next polling tick is still observed.
let observer;
context.MutationObserver=class {constructor(cb){observer=cb} observe(){} disconnect(){}};
context.setTimeout=()=>0;context.clearTimeout=()=>{};
message.textContent='';
listeners.pointerdown(event('确认续费','.join-btn'));
observer([{target:{nodeType:1,closest:()=>null},type:'childList',addedNodes:[
    {nodeType:1,textContent:'抖币余额不足',ownerDocument:doc,closest:()=>null}]}]);
assert.equal(window.cloudMemberState(),'balance');
let ms=100;context.Date={now:()=>ms};
listeners.pointerdown(event('确认续费','.join-btn'));
ms+=16000;
assert.equal(window.cloudMemberState(),'no-feedback');
message.textContent='支付成功';
assert.equal(window.cloudMemberState(),'reported');
assert.deepEqual(clicked,['加会员']);
console.log('PASS: membership entry, transient notices, late feedback, second Lynx overlay, expiry change and no replay');

// A newly mounted cross-origin payment iframe has no accessible DOM, and
// the host sometimes uses a generic web route instead of /pay/ or /cashier/.
const payment=src=>({...second,src,visible:undefined,isConnected:true,offsetHeight:711,offsetWidth:375,
    dataset:{},contentDocument:null,
    style:{setProperty(k,v){this[k]=v},removeProperty(k){delete this[k]}},
    hidePopover(){this.visible=false},removeAttribute(){},
    hasAttribute(k){return k==='data-anchor-next'&&'anchorNext' in this.dataset}
});
message.textContent='';
const existing=payment('https://www.douyin.com/other');
frames.push(existing);
listeners.pointerdown(event('确认续费','.join-btn'));
for(const url of ['https://douyin.com.invalid/wallet','https://www.douyin.com/recharge',
                   'http://www.douyin.com/member','https://evil.test/?ref=douyin.com']){
   const other=payment(url);frames.push(other);
   assert.equal(window.cloudMemberState(),'unsupported-sheet');
   assert.equal(other.visible,undefined);
   frames.pop();
}
assert.equal(existing.visible,undefined);
const wallet=payment('https://www.douyin.com/webcast/content/');
frames.push(wallet);
assert.equal(window.cloudMemberState(),'cashier');
assert.equal(wallet.visible,true);
assert.equal(+wallet.style['--cashier-scale'],620/711);
assert.equal(wallet.dataset.anchorCashier,'');
ms+=91000;
assert.equal(window.cloudMemberState(),'cashier');
frames.pop();wallet.isConnected=false;
assert.equal(window.cloudMemberState(),'unknown');
assert.equal(wallet.visible,false);
assert.equal(wallet.dataset.anchorCashier,undefined);
frames.pop();
assert.deepEqual(clicked,['加会员']);
console.log('PASS: cross-origin member payment, frame restrictions, scaling, dismissal and no replay');
