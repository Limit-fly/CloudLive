// Exercise the same resource aliases and adapter injection as Platform::script.
const fs = require('node:fs');
const path = require('node:path');
const vm = require('node:vm');
const assert = require('node:assert/strict');
const root = path.resolve(__dirname, '../../resources');
const qrc = fs.readFileSync(path.join(root, 'assets.qrc'), 'utf8');
const aliases = new Map([...qrc.matchAll(/<file alias="([^"]+)">([^<]+)<\/file>/g)]
    .map(([,name,file]) => [name, path.resolve(root,file)]));
function script(site, name) {
    const load = key => fs.readFileSync(aliases.get(key+'.js'), 'utf8');
    return load(name).replace('CLOUD_PLATFORM_ADAPTER', () => load(site+'/'+name));
}
async function check(site, host, search, follow, data) {
    const cover = 'https://example.org/p.jpg';
    const box = {
        innerText: site==='douyin' ? 'Title\n@Name' : site==='douyu' ? 'Name\nTitle' : 'Title\nName',
        querySelector: () => null,
        querySelectorAll: () => [{src:cover, dataset:{}, style:{backgroundImage:''}}]
    };
    const link = {
        hostname:host, pathname:'/123', innerText:'Name', closest:()=>box,
        parentElement:{parentElement:box}, scrollIntoView(){},
        querySelector: s => s==='img' ? {src:cover} : {textContent:/nickName|metatext/.test(s)?'Name':'Title'},
        querySelectorAll: () => [{style:{backgroundImage:'url("'+cover+'")'}}]
    };
    const context = {
        getComputedStyle:()=>({overflowY:'visible'}),
        HTMLMediaElement:class {pause(){this.paused=true;}},
        location:{hostname:search}, URL, window:{}, fetch:async()=>({json:async()=>data}),
        document:{body:{innerText:JSON.stringify(data)},links:[link,link],
                  addEventListener(type,listener){this[type]=listener;},
                  querySelector:()=>null,querySelectorAll:()=>[]},
        performance:{setResourceTimingBufferSize(){},getEntriesByType:()=>[
            {name:'https://www.douyin.com/aweme/v1/web/user/following/list/'}
        ]}
    };
    const expected = [{id:'123',title:'Title',author:'Name',cover}];
    const run = name => vm.runInNewContext(script(site,name),context);
    assert.deepEqual(JSON.parse(run('search')), expected);
    context.location.hostname = host;
    if(site!=='douyu') assert.deepEqual(JSON.parse(run('catalog')), expected);
    if(site==='douyin'){
        const preview=new context.HTMLMediaElement();
        context.document.play({target:preview});
        assert.ok(preview.paused&&preview.muted);
        const original=link.querySelector;
        link.querySelector=s=>s==='img'?null:original(s);
        assert.deepEqual(JSON.parse(run('catalog')),expected);
        link.querySelectorAll=()=>[];
        assert.deepEqual(JSON.parse(run('catalog')),[{id:'123',title:'Title',author:'Name'}]);
        link.querySelector=s=>s==='img'?{dataset:{src:cover}}:original(s);
        assert.deepEqual(JSON.parse(run('catalog')),expected);
    }
    context.location.hostname = follow;
    run('following');
    await new Promise(resolve=>setImmediate(resolve));
    const result = JSON.parse(JSON.stringify(context.window.cloudFollowing));
    assert.equal(result.items.length,1);
    assert.equal(result.items[0].author,'Name');
    assert.equal(result.items[0].live,true);
    assert.equal(result.items[0].id,'123');
    console.log(site,'adapter checks passed');
}
Promise.all([
    check('bilibili','live.bilibili.com','search.bilibili.com','api.live.bilibili.com',
        {code:0,data:{list:[{roomid:123,live_status:1,uname:'Name'}]}}),
    check('douyu','www.douyu.com','www.douyu.com','www.douyu.com',
        {error:0,data:{list:[{room_id:123,show_status:1,nickname:'Name'}]}}),
    check('douyin','live.douyin.com','www.douyin.com','www.douyin.com',
        {status_code:0,followings:[{nickname:'Name',live_status:1,room_data:'{"web_rid":"123"}'}]})
]).catch(e=>{console.error(e);process.exitCode=1});
