// Synthetic DOM only. No network, accounts or live platform buttons.
const vm=require('node:vm'),fs=require('node:fs'),assert=require('node:assert/strict');
const source=fs.readFileSync(__dirname+'/../../src/web/gifts/giftSheet.js','utf8');
for(const hostname of ['live.bilibili.com','live.douyin.com']){
    const bili=hostname==='live.bilibili.com';
    for(const mode of ['valid','price','quantity','room','cancel','busy']){
        const location={hostname,protocol:'https:',pathname:'/321'};
        const window={};
        let clicks=0;
        const visible={offsetHeight:30,offsetWidth:30,isConnected:true,closest:()=>null};
        const button={...visible,childElementCount:0,textContent:'赠送',click:()=>clicks++};
        const name={textContent:'鲜花',childElementCount:0};
        const card={...visible,textContent:bili?'鲜花 5电池 投喂1个':'鲜花 5钻',dispatchEvent(){},
            getBoundingClientRect:()=>({}),click:()=>clicks++,querySelector:()=>null,querySelectorAll:()=>[name,button]};
        const document={querySelector:()=>null,querySelectorAll:s=>s.includes('gift-id')||s.includes('gift_item')?[card]:[]};
        const begin=vm.runInNewContext(source,{window,document,location,AbortController,MouseEvent:class{}});
        const args=[hostname,'/321','store','48','鲜花','',(mode==='price'?'6':'5')+(bili?' 电池':' 抖币'),mode==='quantity'?0:1,'key'];
        const result=begin(args);
        if(mode==='quantity'){assert.notEqual(result,'preparing');continue;}
        assert.equal(result,'preparing');
        const order=window.cloudOrder;
        if(mode==='busy')assert.notEqual(begin(args),'preparing');
        order.step(false);
        if(mode==='room')location.pathname='/322';
        if(mode==='cancel'){order.cancel();assert.equal(clicks,0);continue;}
        if(mode==='price'||mode==='room'){order.step(true);assert.equal(clicks,0);continue;}
        assert.equal(order.step(false),'ready');
        assert.equal(clicks,0);
        assert.equal(order.step(true),'submitted');
        order.step(true);order.step(true);
        assert.equal(clicks,1);
    }
    console.log(hostname,'local gift checks passed');
}
