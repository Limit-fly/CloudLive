// Exercise the packaged quality observer with changing frame sizes and counters.
const assert=require('node:assert/strict');
const fs=require('node:fs'),vm=require('node:vm');
const source=fs.readFileSync(__dirname+'/../../src/web/playback/controls.js','utf8');
for(const [width,height,pass] of [[1600,1280,true],[1920,1080,true],[1280,720,false]]){
  let now=0,frames=1,tick;
  const selection={textContent:'720P 超清'};
  const video={readyState:4,videoWidth:1280,videoHeight:720,
    getVideoPlaybackQuality:()=>({totalVideoFrames:frames,droppedVideoFrames:0})};
  const choices=['720P 超清','1080P 原画（高帧率）'].map(textContent=>({
    textContent,querySelector:()=>null,classList:{contains:()=>false},
    click(){selection.textContent=textContent}
  }));
  const root={querySelector:()=>selection,querySelectorAll:()=>choices,dispatchEvent(){}};
  const window={};
  vm.runInNewContext(source,{window,location:{host:'live.bilibili.com'},
    document:{querySelector:s=>s==='.quality-wrap'?root:video},
    performance:{now:()=>now},setInterval(f,ms){if(ms===180)tick=f;return 1},
    clearInterval(){},MouseEvent:class{}});
  tick();
  window.cloudControls.choose(choices[1].textContent);tick();
  video.videoWidth=width;video.videoHeight=height;
  for(let n=0;n<65;n++){now+=200;frames+=4;tick()}
  const state=window.cloudControls.state();
  assert.equal(state[2],'');
  assert.equal(window.cloudControls.takePictureCheck(),pass);
  assert.equal(window.cloudControls.takePictureCheck(),false);
  assert.equal(state[3][2],pass?'':choices[1].textContent);
}
console.log('Source quality checks passed');
