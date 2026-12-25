// Offline regressions for the actual player script. No account or network access.
const assert=require('node:assert/strict');
const vm=require('node:vm'),fs=require('node:fs');
const source=fs.readFileSync(__dirname+'/../../src/web/playback/player.js','utf8');
for(const hostname of ['live.bilibili.com','www.douyu.com','live.douyin.com']){
  let now=0,tick,blocked=false,order=0;
  class Element {
    attrs=new Set();
    contains(el){return this===el}
    hasAttribute(k){return this.attrs.has(k)}
    setAttribute(k){this.attrs.add(k)}
    removeAttribute(k){this.attrs.delete(k)}
    showPopover(){this.top=++order}
    hidePopover(){this.top=0}
    matches(){return !!this.top}
  }
  class Video extends Element {
    id='__video'; videoWidth=1280; videoHeight=720; clientWidth=1280;
    paused=false; readyState=4; currentTime=2; isConnected=true; frames=30;
    style={width:'',getPropertyValue(){return ''},getPropertyPriority(k){return this[k]?'important':''},
           setProperty(k,v){this[k]=v},removeProperty(k){this[k]=''}};
    getBoundingClientRect(){return {left:0,top:0,width:1280,height:720}}
    getVideoPlaybackQuality(){return {totalVideoFrames:this.frames,droppedVideoFrames:3}}
    addEventListener(_,fn){this.click=()=>fn({stopPropagation(){}})}
    removeEventListener(){this.click=null}
    pause(){this.paused=true}
    async play(){this.paused=false}
  }
  const v=new Video(),videos=[v],chat=new Element(),window={};
  let voice=false,holder=null;
  const seats=new Video();
  seats.videoWidth=seats.videoHeight=0;
  seats.querySelector=()=>seats.ready?{}:null;
  const document={
    title:'',visibilityState:'visible',documentElement:{classList:{toggle(){}}},
    createElement(){return {}},head:{append(){}},addEventListener(){},
    querySelector(s){
      if(s.startsWith('#multi-voice-index'))return voice?holder:null;
      if(s==='#live-player > video')return videos.at(-1);
      if(s.includes('is-audio-'))return voice?v:null;
      if(s==='#video-background-proxy-holder')return holder;
      return v;
    },querySelectorAll:s=>s.startsWith('#')?[chat]:videos,
    elementFromPoint:x=>blocked&&x===640?chat:holder?.hasAttribute("data-cloud-picture")?holder:videos.find(e=>e.hasAttribute('data-cloud-video'))
  };
  vm.runInNewContext(source,{document,window,location:{hostname},HTMLElement:Element,HTMLVideoElement:Video,
    performance:{now:()=>now},innerWidth:1280,setInterval:f=>tick=f,
    getComputedStyle:e=>({visibility:'visible',display:'block',opacity:e.style.opacity||'1'})});
  const p=window.cloudPlayer;
  p.watch(true);window.cloudLayer.open(chat);tick();
  assert.equal(p.stat()[3],27);
  const oldTop=v.top;p.raisePicture();
  assert.ok(v.top>oldTop&&chat.top>v.top);
  blocked=true;
  assert.equal(p.stat()[4],true);
  v.style.opacity='0';
  assert.equal(p.stat()[4],false);
  p.repair();
  assert.equal(p.stat()[4],true);
  assert.ok(chat.top>v.top);
  v.removeAttribute('data-cloud-video');tick();
  assert.equal(p.stat()[4],true);
  v.click();now+=12000;tick();p.repair();
  assert.ok(v.paused&&p.pausedByUser());
  v.click();assert.equal(v.paused,false);
  p.audio(true);
  const replacement=new Video();
  videos.push(replacement);now+=3000;tick();
  assert.ok(replacement.hasAttribute('data-cloud-video')&&!v.hasAttribute('data-cloud-video'));
  assert.ok(chat.top>replacement.top);
  assert.ok(v.muted&&!replacement.muted);
  p.volume(.24);
  replacement.volume=0;
  replacement.muted=true;
  replacement.webkitAudioDecodedByteCount=8192;
  tick();
  assert.equal(p.stat()[15],.24);
  assert.equal(p.stat()[16],8192);
  assert.equal(p.stat()[6],false);
  p.audio(false);tick();assert.ok(replacement.muted);
  p.volume(0);tick();assert.equal(replacement.volume,0);
  p.volume(.24);p.audio(true);tick();assert.ok(!replacement.muted);
  if(hostname==='www.douyu.com'){
    p.watch(false);
    replacement.videoWidth=320;replacement.videoHeight=240;v.paused=true;
    p.watch(true);assert.equal(p.stat()[4],false);
    now+=3100;assert.equal(p.stat()[4],true);
    voice=true;tick();
    assert.equal(p.stat()[4],false);
    holder=seats;tick();
    assert.equal(p.stat()[4],false);
    seats.ready=true;tick();
    assert.equal(p.stat()[4],true);
    assert.ok(chat.top>seats.top);
    p.repair();
    assert.ok(replacement.hasAttribute('data-cloud-audio-only')&&seats.top>replacement.top);
    seats.click();assert.ok(replacement.paused);
    seats.click();assert.ok(!replacement.paused);
    p.audio(false);assert.ok(replacement.muted);
    p.audio(true);assert.ok(!replacement.muted);
    voice=false;tick();
    assert.ok(!seats.hasAttribute('data-cloud-picture')&&!replacement.hasAttribute('data-cloud-audio-only'));
    assert.equal(p.stat()[4],true);
  }
  if(hostname==='live.bilibili.com'){
    p.watch(false);
    voice=true;holder=seats;replacement.videoWidth=100;replacement.videoHeight=178;
    p.watch(true);
    assert.ok(replacement.hasAttribute('data-cloud-video')&&seats.hasAttribute('data-cloud-picture'));
    assert.equal(p.stat()[4],true);
    p.watch(false);assert.ok(!seats.hasAttribute('data-cloud-picture'));
  }
  if(hostname==='live.douyin.com'){
    p.watch(false);videos.splice(0,1);replacement.readyState=1;
    v.error={code:3};p.watch(true);
    assert.equal(p.stat()[12],3);
    assert.equal(p.stat()[4],false);
  }
  console.log(hostname,'passed');
}
