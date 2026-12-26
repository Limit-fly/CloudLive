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
const handlers={};
const context=vm.createContext({document,window,location:{origin},URL,innerWidth:360,innerHeight:620,addEventListener(n,f){handlers[n]=f}});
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
assert.equal(window.cloudMemberState(),'renewed');
assert.deepEqual(clicked,['加会员']);
// A newly inserted Lynx confirmation can have no text in its light DOM.
const second={tagName:'IFRAME',src:'blob:'+origin+'/second',offsetHeight:450,offsetWidth:350,
    closest:()=>null,contains:()=>false,hasAttribute:()=>false,dataset:{},matches:()=>false,
    setAttribute(){},showPopover(){this.visible=true},
    contentDocument:{body:{querySelectorAll:()=>[]},querySelector:s=>s==='lynx-view'?{}:null}};
message.textContent='';
document.querySelectorAll=s=>s==='iframe'?frames:s.startsWith('iframe,')?frames.slice(1):s.includes('__leftContainer')?buttons:[];
listeners.pointerdown(event('确认续费','.join-btn'));
frames.push(second);
assert.equal(window.cloudMemberState(),'next');
assert.equal(second.visible,true);
frames.pop();
message.textContent='会员身份剩余55天';
listeners.pointerdown(event('确认续费','.join-btn'));
message.textContent='会员身份剩余85天';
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
assert.equal(window.cloudMemberState(),'paid');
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
assert.equal(window.cloudMemberState(),'checking');
ms+=6000;
assert.equal(window.cloudMemberState(),'unknown');
assert.equal(wallet.visible,false);
assert.equal(wallet.dataset.anchorCashier,undefined);
frames.pop();
assert.deepEqual(clicked,['加会员']);
console.log('PASS: cross-origin member payment, frame restrictions, scaling, dismissal and no replay');

// Verify settlement separately from membership. A plain close must never
// turn into a success, even when the QR code was displayed for minutes.
const poll=(reason=0,before=-1)=>Array.from(window.cloudMemberFeedback(reason,before));
function begin(text='会员身份剩余55天',label='确认续费'){
    message.textContent=text;
    listeners.pointerdown(event(label,'.join-btn'));
    const frame=payment('https://www.douyin.com/webcast/content/');
    frame.contentWindow={};
    frames.push(frame);
    assert.equal(poll()[0],'cashier');
    ms+=400000;
    assert.equal(poll()[0],'cashier');
    return frame;
}
function dismiss(){
    frames.pop().isConnected=false;
    return poll();
}
const first=begin();
const notification={origin:'https://www.douyin.com',source:first.contentWindow,isTrusted:true,data:{cloudLiveWalletPaid:true}};
handlers.message({...notification,origin:'https://fake.example'});
handlers.message({...notification,source:{}});
assert.equal(poll()[0],'cashier');
handlers.message(notification);
assert.deepEqual(poll(),['paid',0,55,55]);
assert.equal(dismiss()[0],'paid');
ms+=5000;
assert.deepEqual(poll(),['paid',3,55,55]);
message.textContent='会员身份剩余85天';
assert.deepEqual(poll(),['renewed',2,55,85]);
begin();
assert.equal(dismiss()[0],'checking');
ms+=6200;
assert.deepEqual(poll(),['checking',4,55,55]);
begin('确认开通','确认开通');
message.textContent='支付成功后自动开通会员';
assert.equal(dismiss()[0],'checking');
message.textContent='支付成功';
assert.equal(poll()[0],'paid');
message.textContent='会员开通成功';
assert.deepEqual(poll(),['opened',1,-2,-1]);
begin();
dismiss();
message.textContent='会员续费成功';
assert.deepEqual(poll(),['renewed',2,55,-1]);
// Recreate the room as the native clients do after a read-only reload.
function reopen(label){
    frames.length=0;
    delete window.cloudCheckout;
    delete doc.documentElement.dataset.cloudMemberWatch;
    message.textContent=label;
    assert.equal(run(),'verified');
    frames.push({isConnected:true,src:'blob:'+origin+'/refresh',offsetWidth:375,offsetHeight:807,dataset:{},style:{setProperty(){}},contentDocument:doc});
    assert.equal(run(),'anchor');
}
reopen('会员身份剩余55天');
assert.deepEqual(poll(3,55).slice(0,2),['paid',0]);
ms+=13000;
assert.equal(poll(3,55)[0],'paid-unverified');
assert.equal(poll(4,55)[0],'unknown');
message.textContent='会员身份剩余85天';
assert.deepEqual(poll(3,55).slice(0,2),['renewed',0]);
assert.deepEqual(poll(2,55).slice(0,2),['renewed',0]);
reopen('会员身份剩余30天');
assert.deepEqual(poll(4,-2).slice(0,2),['opened',0]);
assert.deepEqual(poll(1,-2).slice(0,2),['opened',0]);
assert.ok(clicked.every(t=>t==='加会员'));
console.log('PASS: 400s checkout, verified source, delayed activation, refresh without replay, cancel and unchanged expiry');

// Windows relays a boolean only for a visible, unambiguous wallet receipt.
const receiptScript=fs.readFileSync(__dirname+'/../../src/platforms/douyin/gifts/walletReceipt.js','utf8');
function receiptNotices(text,visible=true,hostname=host){
    const replies=[];
    const top={postMessage:(event,target)=>replies.push([event.cloudLiveWalletPaid,target])};
    const body={childElementCount:1,getClientRects:()=>[],querySelectorAll:()=>[{
        textContent:text,childElementCount:0,getClientRects:()=>visible?[{}]:[]
    }]};
    vm.runInNewContext(receiptScript,{window:{},parent:top,top,document:{body,readyState:'complete'},
        location:{hostname,protocol:'https:',port:''},getComputedStyle:()=>({visibility:'visible'}),
        MutationObserver:class{observe(){}disconnect(){}}});
    return replies;
}
assert.deepEqual(receiptNotices('支付成功'),[[true,origin]]);
assert.deepEqual(receiptNotices('购买成功'),[[true,origin]]);
assert.deepEqual(receiptNotices('支付成功后会自动续费'),[]);
assert.deepEqual(receiptNotices('会员续费成功'),[]);
assert.deepEqual(receiptNotices('支付成功',false),[]);
assert.deepEqual(receiptNotices('支付成功',true,'www.douyin.com.invalid'),[]);
console.log('PASS: wallet sends settlement notice only, no hidden or unrelated notices');

// The official expired badge gets larger at midnight with no purchase.
begin('会员身份过期55天');
message.textContent='会员身份过期56天';
assert.equal(dismiss()[0],'checking');
ms+=6200;
assert.deepEqual(poll(),['checking',4,0,0]);
reopen('会员身份过期56天');
assert.equal(poll(4,0)[0],'checking');
ms+=6000;
assert.equal(poll(4,0)[0],'unknown');
message.textContent='会员身份30天后到期';
assert.deepEqual(poll(4,0),['renewed',0,-1,30]);
message.textContent='会员身份剩余30天';
assert.equal(poll(3,0)[0],'renewed');
console.log('PASS: elapsed days since expiry are never treated as remaining days');

// An existing member gets a different navigation button and an absolute date.
buttons.pop();
buttons.push(button('会员'));
context.Date=class extends Date{
    constructor(...args){if(args.length)super(...args);else super(2029,11,15,12);}
    static now(){return ms}
};
reopen('100钻会员2030.01.15到期');
assert.deepEqual(poll(),['active',0,-1,31]);
assert.deepEqual(poll(3,0),['renewed',0,-1,31]);
assert.deepEqual(poll(4,0),['renewed',0,-1,31]);
assert.equal(clicked.at(-1),'会员');
begin('100钻会员2030.01.15到期');
handlers.message({isTrusted:true,origin:'https://www.douyin.com',source:frames.at(-1).contentWindow,data:'购买成功'});
assert.deepEqual(poll(),['paid',0,31,31]);
ms+=4500;
assert.deepEqual(poll(),['paid',3,31,31]);
reopen('100钻会员2030.01.15到期');
assert.equal(poll(3,31)[0],'paid');
message.textContent='100钻会员2030.02.15到期';
assert.equal(poll(3,31)[0],'renewed');
message.textContent='100钻会员2030.02.31到期';
assert.equal(poll(3,31)[0],'paid');
assert.ok(clicked.every(t=>t==='加会员'||t==='会员'));
assert.deepEqual(receiptNotices('购买成功'),[[true,origin]]);
console.log('PASS: active member navigation, actual date format, stale and invalid date rejected, no renewal click');
