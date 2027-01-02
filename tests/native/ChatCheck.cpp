#include "browser/Scripts.h"
#include "playback/Room.h"
#include <QApplication>
#include <memory>

// Only exercise synthetic controls on a fresh blank document. Never open a live room.
int checkChatControls(){
    auto web=new QWebView;
    web->muteReader();
    std::unique_ptr<QWidget> host(QWidget::createWindowContainer(web));
    host->resize(640,440);
    host->show();
    QObject::connect(web,&QWebView::loadingChanged,host.get(),[web](const QWebViewLoadingInfo &info){
        if(info.url()!=QUrl("about:blank"))return;
        QString code=R"JS((()=>{
          if(location.href!=='about:blank')return 1;
          const targets=[
            '<div id="chat-control-panel-vm"><textarea class="chat-input"></textarea><span class="send-btn-wrapper"></span></div>',
            '<div class="ChatSpeak"><div contenteditable="true" class="ChatSend-txt"></div><button class="ChatSend-button"></button></div>',
            '<div id="chatInput"><div class="editor-kit-container" contenteditable="true"></div><svg class="webcast-chatroom___send-btn btn-icon"></svg></div>'
          ];
          // Stress site-like cards with oversized content and focus-triggered overflow.
          document.documentElement.classList.add('cloud-watch');
          window.cloudLayer={
            active:n=>n.hasAttribute('data-cloud-layer'),
            open:n=>n.setAttribute('data-cloud-layer',''),
            close:n=>n.removeAttribute('data-cloud-layer')
          };
          CHAT_LAYOUT;
          for(const [i,id] of ['aside-area-vm','js-player-asideMain','chatroom'].entries()){
            document.body.innerHTML='<aside id="'+id+'" style="border-radius:16px;padding:4px;overflow:auto">'+targets[i]+'</aside>';
            const panel=document.getElementById(id),editor=panel.querySelector('textarea,[contenteditable]');
            window.cloudChat.show(true,false);
            const rect=()=>[panel.offsetLeft,panel.offsetTop,panel.clientWidth,panel.clientHeight,editor.offsetTop].join(',');
            const before=rect();
            editor.focus();
            const long='测试ABC'.repeat(100);
            if(i)editor.textContent=long;else editor.value=long;
            editor.dispatchEvent(new Event('input',{bubbles:true}));
            const extra=document.createElement('div');
            extra.style.cssText='width:120%;height:110vh';
            panel.append(extra);
            panel.scrollLeft=80;panel.scrollTop=30;
            if(getComputedStyle(panel).borderTopLeftRadius!=='0px'||panel.scrollTop||panel.scrollLeft||
               before!==rect()||panel.clientWidth!==panel.offsetWidth||panel.clientHeight!==innerHeight)return 190+i;
            window.cloudChat.show(false,false);
          }
          document.documentElement.classList.remove('cloud-watch');
          delete window.cloudLayer;
          for(const [i,host] of ['live.bilibili.com','www.douyu.com','live.douyin.com'].entries()){
            document.body.innerHTML=targets[i];
            const field=document.querySelector('textarea, [contenteditable]');
            field.style.cssText='width:220px;height:36px';
            const button=document.querySelector('button,span,svg');
            const later=window.setTimeout,queue=[];
            window.setTimeout=fn=>queue.push(fn);
            let events=0,received='';
            (button||field).addEventListener(button?'click':'keydown',e=>{
              if(!button&&e.key!=='Enter')return;
              events++;
              received=i?field.innerText:field.value;
              field.value='';field.textContent='';
            });
            const send=location=>SEND_SCRIPT;
            const raw=send({hostname:host,protocol:'https:',pathname:i?'/123':'/blanc/123'});
            const mock=args=>{
              const result=raw(args);
              if(i===2&&result==='submitted')queue.shift()();
              return result;
            };
            const message='本地模拟 '+i;
            mock([host,'456',message]);
            if(events!==0)return 10+i;
            if(mock([host,'123',message])!=='submitted')return 20+i;
            if(events!==1||received!==message||!window.cloudChatSubmitted())return 30+i;
            if(!i)field.value='';else field.innerHTML='<span aria-hidden="true" class="placeholder">说点什么</span>&#8203;';
            if(mock([host,'123','你好'])!=='submitted'||events!==2||received!=='你好')return 70+i;
            if(!mock([host,'123','你好']).includes('尚在确认')||events!==2||!window.cloudChatSubmitted())return 73+i;
            const setDraft=t=>{if(i)field.textContent=t;else field.value=t};
            setDraft('原草稿');
            if(mock([host,'123','修改'])!=='draft-conflict'||events!==2||(i?field.textContent:field.value)!=='原草稿')return 76+i;
            setDraft('另一份草稿');
            if(!mock([host,'123','修改',true]).includes('变化')||events!==2)return 79+i;
            if(mock([host,'123','修改'])!=='draft-conflict'||mock([host,'123','修改',true])!=='submitted'||events!==3||received!=='修改'||!window.cloudChatSubmitted())return 82+i;
            // Exercise the actual overlay and native editor on the isolated page.
            const mount=location=>OVERLAY_SCRIPT;
            window.cloudLayer={open(){},close(){}};
            window.cloudReadChat=()=>[];
            delete window.cloudOverlay;
            mount({hostname:host,pathname:'/123'})(raw);
            setDraft('网页里的草稿');
            window.cloudOverlay(true);
            const custom=document.querySelector('#cloud-chat-overlay').shadowRoot.querySelector('input');
            mount({hostname:host,pathname:'/123'})(raw);
            window.cloudOverlay(true);
            if(document.querySelectorAll('#cloud-chat-overlay').length!==1)return 140+i;
            if(custom.value!=='网页里的草稿')return 90+i;
            window.cloudAllowChat(false,false);
            if(!custom.disabled||!custom.getRootNode().querySelector('.emoji').disabled||!custom.getRootNode().querySelector('.send').disabled)return 150+i;
            window.cloudAllowChat(true,false);
            if(custom.disabled||custom.value!=='网页里的草稿')return 160+i;
            const edit=value=>{custom.value=value;custom.dispatchEvent(new Event('input'))};
            custom.setSelectionRange(2,4);
            window.cloudInsertEmoji('[微笑]');
            if(custom.value!=='网页[微笑]草稿')return 180+i;
            edit('自绘输入');window.cloudOverlay(false,true);
            if((i?field.textContent:field.value)!=='自绘输入')return 93+i;
            setDraft('网页修改');window.cloudOverlay(true);
            if(custom.value!=='网页修改')return 96+i;
            edit('');window.cloudOverlay(false,true);
            if((i?field.textContent:field.value)!=='')return 99+i;
            window.cloudOverlay(true);edit('保留本地');setDraft('保留网页');window.cloudOverlay(false,true);
            window.cloudOverlay(true);
            if(custom.value!=='保留本地'||(i?field.textContent:field.value)!=='保留网页'||events!==3)return 102+i;
            const before=i?field.textContent:field.value;
            window.cloudChatLimit=s=>[s.length,5];
            edit('123456');
            const root=custom.getRootNode();
            if(custom.parentElement.querySelector('output')!==root.querySelector('output')||custom.parentElement.tagName!=='LABEL')return 183+i;
            if(!root.querySelector('.send').disabled||root.querySelector('output').textContent!=='6/5')return 105+i;
            if(!mock([host,'123','123456']).includes('上限')||events!==3)return 108+i;
            window.cloudOverlay(false,true);window.cloudOverlay(true);
            if(custom.value!=='123456'||(i?field.textContent:field.value)!==before)return 111+i;
            // Verify the same draft and disabled state survive the fullscreen theme switch.
            window.cloudOverlay(true,false,true);
            const sendControl=root.querySelector('.send');
            const disabledColor=getComputedStyle(sendControl).backgroundColor;
            if(!root.host.hasAttribute('data-immersive')||!sendControl.disabled||custom.value!=='123456')return 201+i;
            edit('12345');
            if(sendControl.disabled)return 114+i;
            if(getComputedStyle(sendControl).backgroundColor===disabledColor)return 204+i;
            window.cloudOverlay(true);
            if(root.host.hasAttribute('data-immersive')||custom.value!=='12345')return 207+i;
            // Hold callbacks on the blank page to model asynchronous editors.
            setDraft('');
            if(i===2)button.classList.add('disable');
            edit('你好');
            root.querySelector('.send').click();
            if(custom.readOnly||custom.value||events!==(i===2?3:4))return 120+i;
            if(i===2){
              queue.shift()();
              if(events!==3)return 124;
              button.classList.remove('disable');
              queue.shift()();
              queue.shift()();
              if(events!==4||received!=='你好')return 125;
            }
            edit('下一条');
            for(let k=0;k<10&&queue.length;k++)queue.shift()();
            if(custom.value!=='下一条'||root.querySelector('.send').disabled||events!==4)return 126+i;
            if(i===2){
              // Switch drafts before the platform action. Never click the changed editor.
              root.querySelector('.send').click();
              setDraft('其他草稿');
              queue.shift()();
              queue.shift()();
              if(events!==4||custom.value!=='下一条'||field.textContent!=='其他草稿')return 130;
              setDraft('');
              button.classList.add('disable');
              const clock=performance.now.bind(performance);
              let time=clock();
              performance.now=()=>time;
              root.querySelector('.send').click();
              edit('新草稿');
              time+=1000;
              queue.shift()();
              queue.shift()();
              delete performance.now;
              if(events!==4||custom.value!=='新草稿'||window.cloudChatSubmitted||root.querySelector('.send').disabled)return 131;
            }
            window.setTimeout=later;
            delete window.cloudChatLimit;
            window.cloudOverlay(false);
          }
          const initFeed=location=>{FEED_SCRIPT};
          const sample='<span style="color:rgb(220,30,80)">红</span><span style="color:#2388ff">蓝</span>';
          const fixtures=[
            '<div id="chat-items"><div class="chat-item"><span class="user-name">昵称：</span><span class="danmaku-item-right">'+sample+'</span></div></div>',
            '<div id="js-barrage-list"><div class="Barrage-listItem"><span class="Barrage-nickName">昵称</span><span class="Barrage-content">'+sample+'</span></div></div>',
            '<div id="chatroom"><div class="webcast-chatroom___item"><span>昵称：</span><span><span class="webcast-chatroom___content-with-emoji-text">'+sample+'</span></span></div></div>'
          ];
          for(const [i,hostname] of ['live.bilibili.com','www.douyu.com','live.douyin.com'].entries()){
            document.body.innerHTML=fixtures[i];initFeed({hostname});
            const line=window.cloudReadChat()[0];
            if(!line||line[0]!=='昵称'||JSON.stringify(line[2])!==JSON.stringify([['红','#dc1e50'],['蓝','#2388ff']]))return 40+i;
            const body=document.querySelector('.danmaku-item-right,.Barrage-content,.webcast-chatroom___content-with-emoji-text');
            const src='https://i0.hdslb.com/test.png';
            window.cloudSetChatIcons([['[dog]',src]]);
            body.textContent='前[dog]后';
            let parts=window.cloudReadChat()[0][2];
            if(parts.length!==3||parts[1][2]!==src||parts[2][0]!=='后')return 145+i;
            body.innerHTML='<img data-src="'+src+'">';
            parts=window.cloudReadChat()[0][2];
            if(parts.length!==1||parts[0][2]!==src)return 150+i;
            body.firstChild.dataset.src=src+'?v=2';
            if(window.cloudReadChat()[0][2][0][2]!==src+'?v=2')return 155+i;
            body.firstChild.dataset.src='file:///test';
            if(window.cloudReadChat()[0][2][0].length!==2)return 160+i;
            if(i===0){
              // One Bilibili face includes a rendered icon and a hidden copy label.
              const icon='<img class="open-menu" data-src="'+src+'" alt="[dog]">';
              const copy='<span class="open-menu" style="display:none">[dog]</span>';
              const face=icon+copy;
              const check=(html,expected)=>{
                body.innerHTML=html;
                const lines=window.cloudReadChat();
                return lines.length===1&&lines[0][2].map(p=>p[2]?'*':p[0]).join('')===expected;
              };
              if(!check(face,'*'))return 165;
              const wrap='<span class="danmaku-item-right v-middle ts-dot-2 pointer emoticon">'+face+'</span>';
              if(!check('收到'+wrap,'收到*'))return 171;
              if(!check(wrap+wrap,'**'))return 172;
              if(!check(face,'*'))return 173;
              body.firstChild.hidden=true;
              body.lastChild.style.display='inline';
              if(window.cloudReadChat()[0][2].length!==1||!window.cloudReadChat()[0][2][0][2])return 174;
              body.firstChild.hidden=false;
              if(window.cloudReadChat()[0][2].length!==2)return 175;
              if(!check('前'+face+face+'后','前**后'))return 166;
              if(!check('[dog][dog]','**'))return 167;
              if(!check(icon+icon,'**'))return 168;
              if(!check('<span>'+copy+icon+'</span>','*'))return 169;
              if(!check('<img hidden data-src="'+src+'"><span>[dog]</span>','*'))return 170;
            }
          }
          return 0;
        })())JS";
        web->runJavaScript(code.replace("CHAT_LAYOUT",scriptText("chat")).replace("SEND_SCRIPT",scriptText("chatSend")).replace("FEED_SCRIPT",scriptText("chatFeed"))
          .replace("OVERLAY_SCRIPT",scriptText("chatOverlay").replace("mode:'closed'","mode:'open'").replace("if(e.isTrusted)submit()","submit()")),[](QVariant v){
            bool ok=false;int result=v.toInt(&ok);QCoreApplication::exit(ok?result:60);
        });
    });
    QTimer::singleShot(15000,qApp,[]{QCoreApplication::exit(61);});
    web->setUrl(QUrl("about:blank"));
    return QApplication::exec();
}
