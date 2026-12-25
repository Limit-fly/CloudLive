// Offline fixture for the shared Douyin membership script. Never opens a platform URL.
const vm=require('node:vm'),fs=require('node:fs'),assert=require('node:assert/strict');
const source=fs.readFileSync(__dirname+'/../../src/platforms/douyin/gifts/anchor.js','utf8');
const host='live.douyin.com',origin='https://'+host;
const window={},frames=[],clicked=[];
const button=text=>({textContent:text,closest:()=>null,getBoundingClientRect:()=>({top:32,width:76}),click:()=>clicked.push(text)});
const buttons=[button('确认开通'),button('确认续费'),button('粉丝团')];
const document={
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
const context=vm.createContext({document,window,location:{origin},innerWidth:360,innerHeight:620,addEventListener(){}});
const open=args=>{context.args=args;return vm.runInContext(expression,context)};
const run=()=>open(['member','','',host]);
assert.equal(run(),'');
assert.equal(clicked.length,0);
buttons.push(button('加会员'));
assert.equal(run(),'verified');
assert.equal(run(),'verified');
const doc={body:{textContent:''},documentElement:{dataset:{}},defaultView:{addEventListener(){}},querySelectorAll:()=>[],querySelector:()=>null};
frames.push({isConnected:true,src:'blob:'+origin+'/mock',offsetWidth:375,offsetHeight:807,dataset:{},style:{setProperty(){}},contentDocument:doc});
assert.equal(run(),'verified');
doc.body.textContent='专属会员 选择套餐 确认开通';
assert.equal(run(),'anchor');
assert.deepEqual(clicked,['加会员']);
console.log('Offline membership entry, pending and visible states passed');
