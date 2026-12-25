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
