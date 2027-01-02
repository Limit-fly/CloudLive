// Offline checks using synthetic account data only.
const fs = require('fs'), assert = require('assert');
function check(hostname,pathname,data,expected) {
 const site=hostname.split('.')[1];
 const script=fs.readFileSync(__dirname+'/../../src/platforms/'+site+'/account/identity.js','utf8');
 const read = new Function('location','document','return '+script.trim());
 const profile={body:{innerText:JSON.stringify(data)},querySelector(){return null}};
 assert.strictEqual(read({hostname,pathname},profile),expected);
}
check('api.bilibili.com','/x/web-interface/nav',{data:{isLogin:true,uname:'测试昵称',mid:42}},'测试昵称');
check('api.bilibili.com','/x/web-interface/nav',{code:-101,data:{isLogin:false}},'-');
check('www.douyu.com','/member/login',{},'-');
check('www.douyu.com','/member/cp/get_user_info',{data:{nickname:'斗鱼示例',uid:111}},'斗鱼示例');
check('live.douyin.com','/webcast/user/me/',{status_code:0,data:{nickname:'抖音示例'}},'抖音示例');
check('live.douyin.com','/webcast/user/me/',{status_code:20003},'-');
check('live.douyin.com','/webcast/user/me/',{status_code:0,data:{id_str:'100000000000000001'}},'100000000000000001');
console.log('PASS: synthetic display names, fallback ID and guest state');

// A missing resource timing or a failed fallback must not decide that a
// just-confirmed account is a guest. Only the real site request can do that.
async function delayedDouyin(){
 const script=fs.readFileSync(__dirname+'/../../src/platforms/douyin/account/identity.js','utf8');
 const read=new Function('location','window','performance','fetch','setTimeout','return '+script.trim());
 const location=new URL('https://live.douyin.com/categorynew/4_103');
 let now=300,rows=[],requests=0,reply={status_code:20003},state={};
 const clock={now:()=>now,getEntriesByType:()=>rows};
 const request=async (url,options)=>{
   requests++;
   assert.strictEqual(new URL(url,location).origin,location.origin);
   assert.strictEqual(options.cache,'no-store');
   return {json:async()=>reply};
 };
 const poll=()=>read(location,state,clock,request,callback=>callback());
 const settle=()=>new Promise(resolve=>setImmediate(resolve));
 assert.strictEqual(poll(),'');assert.strictEqual(requests,0);
 now=1900;poll();poll();await settle();
 assert.strictEqual(requests,1);assert.ok(!state.cloudSelfLabel);
 rows=[{name:location.origin+'/webcast/user/me/'},{name:'https://example.org/webcast/user/me/'}];
 reply={status_code:0,data:{user:{nickname:'已确认'}}};
 poll();await settle();assert.strictEqual(poll(),'已确认');
 state={};reply={status_code:20003};
 poll();await settle();assert.strictEqual(poll(),'-');
 console.log('PASS: late Douyin sign-in, guest distinction and same-origin identity lookup');
}
delayedDouyin().catch(e=>{console.error(e);process.exitCode=1;});
