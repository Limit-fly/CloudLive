// Offline fixtures only. No account, network or platform session is used.
const fs=require('node:fs'),vm=require('node:vm'),assert=require('node:assert/strict');
const load=(file,context)=>vm.runInNewContext(fs.readFileSync(__dirname+'/../../src/'+file+'.js','utf8'),context);
for(const [host,head,selector] of [
  ['live.bilibili.com','#head-info-vm .follow-ctnr','.not-yet-follow'],
  ['www.douyu.com','[class*="firstRowContainer__"] [class*="follow__"]','[class*="followButton__"]'],
  ['live.douyin.com','.__leftContainer','button[data-e2e="live-followbutton"]']
]){
  let clicks=0;
  const add={textContent:'关注',offsetWidth:60,closest:()=>null,click:()=>++clicks};
  const root={querySelector:s=>s===selector?add:null,querySelectorAll:()=>[]};
  const document={querySelector:s=>s===head?root:null};
  const location={origin:'https://'+host,pathname:'/123'};
  const action=load('web/account/relation',{document,location,window:{}});
  assert.equal(action([host,'123','state']),'off');
  assert.equal(action([host,'123','unfollow']),'off');
  assert.equal(action([host,'444','follow']),'unknown');
  add.offsetWidth=0;
  assert.equal(action([host,'123','state']),'unknown');
  action([host,'123','follow']);
  assert.equal(clicks,0);
  add.offsetWidth=60;
  assert.equal(action([host,'123','follow']),'pending');
  assert.equal(clicks,1);
}
const location={origin:'https://www.douyin.com',pathname:'/user/test_abc'};
const url=location.origin+location.pathname;
let count=0;
const button={offsetWidth:72,textContent:'关注',click:()=>++count};
const remove=load('platforms/douyin/account/remove',{document:{querySelectorAll:()=>[button]},location,window:{}});
assert.equal(remove([url,'unfollow']),'off');
button.textContent='已关注';
assert.equal(remove([url+'2','unfollow']),'unknown');
assert.equal(remove([url,'state']),'on');
assert.equal(count,0);
assert.equal(remove([url,'unfollow']),'pending');
remove([url,'unfollow']);
assert.equal(count,1);
console.log('PASS: room and profile binding, ambiguous state, one follow action per intent');
{
  const doc={body:{innerText:''},readyState:'complete',querySelectorAll:()=>[],getElementById:()=>true};
  const style={setProperty(){}};
  const panel={offsetWidth:373,offsetHeight:555,contentDocument:doc,isConnected:true,style,dataset:{}};
  let opens=0;
  const entry={offsetWidth:80,textContent:'粉丝团',closest:()=>null,click:()=>++opens};
  const document={
    querySelector:s=>s.includes('fansClubBox')?entry:s.includes('.FansClubPanel')?panel:null,
    querySelectorAll:()=>[],createElement:()=>({}),head:{append:e=>e.isConnected=true},
    elementFromPoint:()=>panel
  };
  const window={};
  const club=load('web/account/club',{document,window,addEventListener(){},innerWidth:1040,innerHeight:610,
    location:{origin:'https://www.douyu.com',pathname:'/123'}});
  assert.equal(club(['club','123','','www.douyu.com']),'');
  assert.equal(window.cloudClub(),'');
  doc.body.innerText='加载中…';
  assert.equal(window.cloudClub(),'');
  assert.equal(window.cloudClubSize,undefined);
  doc.body.innerText='主播的粉丝团';
  assert.equal(window.cloudClub(),'ready');
  assert.deepEqual(Array.from(window.cloudClubSize),[373,555]);
  assert.equal(opens,1);
  console.log('PASS: empty Douyu club frame stays in loading state until rendered');
}
