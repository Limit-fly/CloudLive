package io.github.limitfly.cloudlive;

import android.app.*;
import android.graphics.*;
import android.view.*;
import android.widget.*;
import android.text.*;
import android.text.style.*;
import org.json.*;
import static io.github.limitfly.cloudlive.Ui.*;

final class Player {
    final MainActivity app;
    final Ui u;
    final Room room;
    final LinearLayout view,body,chat,toolbar;
    final FrameLayout picture;
    final Web web;
    final TextView status,lines,send;
    final EditText editor;
    final ScrollView messages;
    boolean mute,danmaku,seen,showChat;
    int volume,ticks;
    long opening;
    int hiddenSamples;
    boolean fallback,injecting,attached;
    String last="";
    String boundPath;
    JSONArray quality;
    Gifts gifts;
    Membership membership;
    final FollowControls relation;
    boolean sending;
    Web identity;
    java.util.concurrent.Future<?> statusCheck;

    Player(MainActivity a,Room r){
        app=a;u=a.u;room=r;
        String key=r.site.key;
        volume=a.prefs.getInt(key+"Volume",80);mute=a.prefs.getBoolean(key+"Mute",false);
        danmaku=a.prefs.getBoolean(key+"Danmaku",true);
        view=u.box(true);body=u.box(!a.wide()||a.multi);
        relation=new FollowControls(this);
        toolbar=u.box(false);toolbar.setPadding(u.dp(4),0,u.dp(4),0);
        picture=new FrameLayout(a);picture.setBackgroundColor(0xff15161c);
        web=new Web(a,r.site,false);web.getSettings().setUseWideViewPort(false);
        web.getSettings().setLoadWithOverviewMode(false);
        // These are the hidden room page's decorative images. Gift icons and
        // membership/verification panels have their own, independent loaders.
        if(r.site==Site.D)web.getSettings().setBlockNetworkImage(true);
        picture.addView(web);
        if(a.multi&&!a.players.isEmpty())mute=true;
        status=u.label(Ui.tr("正在进入")+r.site.label()+Ui.tr("直播间…"),14,WHITE);status.setGravity(Gravity.CENTER);
        status.setBackgroundColor(0xff15161c);status.setOnClickListener(v->{if(app.full)app.toggleFull();else app.render();});
        picture.addView(status);
        body.addView(picture,a.wide()&&!a.multi?share():fill());
        chat=u.box(true);chat.setBackgroundColor(WHITE);chat.setPadding(u.dp(10),u.dp(6),u.dp(10),u.dp(6));
        TextView title=u.label(r.author.isEmpty()?r.title:r.author+" · "+r.title,15,INK);
        title.setTypeface(Typeface.DEFAULT_BOLD);chat.addView(title,-1,u.dp(30));
        lines=u.label(Ui.tr("等待聊天消息…"),14,MUTED);lines.setSingleLine(false);lines.setLineSpacing(u.dp(4),1);
        messages=new ScrollView(a);messages.setVerticalScrollBarEnabled(false);messages.addView(lines);chat.addView(messages,fill());
        LinearLayout composer=u.box(false);u.spacing(composer,6);editor=u.field(Ui.tr("说点什么…"));
        composer.addView(editor,share());send=u.pill(Ui.tr("发送"),true,this::submit);composer.addView(send);
        chat.addView(composer,-1,u.dp(36));chat.setMinimumHeight(0);
        if(a.wide()&&!a.multi)body.addView(chat,u.dp(295),-1);else body.addView(chat,fill());
        showChat=!a.full&&!a.multi&&!a.wide()&&a.prefs.getBoolean("chat",true);
        chat.setVisibility(showChat?View.VISIBLE:View.GONE);
        view.addView(body,fill());view.addView(u.rail(toolbar),-1,u.dp(38));tools();
        if(a.full)immersive(true);
        web.setOnTouchListener((v,event)->{
            if(!a.full)return false;
            if(event.getActionMasked()==MotionEvent.ACTION_UP)a.toggleFull();
            return true;
        });
        web.failed=()->fail();
        web.cover=()->{attached=false;injecting=false;};
        web.ready=()->{
            String url=web.getUrl();
            if(url==null||!r.site.host.equals(android.net.Uri.parse(url).getHost()))return;
            if(attached||injecting)return;
            injecting=true;
            StringBuilder js=new StringBuilder("(()=>{if(!document.body||!document.head||location.origin!=='https://"+r.site.host+"')return false;");
            for(String f:new String[]{"player","controls","chatFeed","chatLimit"})js.append(web.script(f)).append(";\n");
            js.append("window.cloudPlayer.watch(true);");
            js.append("if(!document.getElementById('cloud-mobile-fit')){const style=document.createElement('style');"+
                "style.id='cloud-mobile-fit';style.textContent='html.cloud-watch body video[data-cloud-layer][data-cloud-video]"+
                "{min-width:0!important;min-height:0!important;inset:0!important;max-width:100vw!important;"+
                "max-height:100vh!important;object-position:center!important;}';document.head.append(style);}");
            js.append("return !!window.cloudPlayer;})()");
            web.js(js.toString(),ok->{
                injecting=false;
                if(!"true".equals(ok)||attached)return;
                attached=true;audio();relation.onNavigation();
            });
        };
        view.postDelayed(()->{
            opening=android.os.SystemClock.elapsedRealtime();
            if(!web.dead)web.loadUrl(r.site==Site.B?r.site.home()+"blanc/"+r.id:r.url());
        },a.multi&&a.included.contains(Site.D)&&r.site!=Site.D?(r.site==Site.B?180:360):0);
        view.postDelayed(this::poll,150);
    }
    void immersive(boolean full){
        toolbar.setVisibility(full?View.GONE:View.VISIBLE);
        view.getChildAt(1).setVisibility(full?View.GONE:View.VISIBLE);
        chat.setVisibility(!full&&showChat?View.VISIBLE:View.GONE);
        if(full)app.hideKeyboard();
        tools();
    }
    String activePath(){
        if(web.dead||web.getUrl()==null)return "";
        android.net.Uri uri=android.net.Uri.parse(web.getUrl());
        String path=uri.getPath();
        if(!"https".equals(uri.getScheme())||!room.site.host.equals(uri.getHost())||path==null)return "";
        // Some platform vanity numbers resolve to a different canonical room number.
        // Use only a numeric room URL on the active platform; giftSheet rechecks it at submit time.
        if(boundPath!=null&&!boundPath.equals(path))return "";
        if(room.site==Site.B&&path.matches("/(?:blanc/)?[0-9]{1,20}/?"))return path;
        if(room.site==Site.Y&&path.matches("/[0-9]{1,20}/?"))return path;
        return path.matches("/"+room.id+"/?")?path:"";
    }
    void fail(){status.setVisibility(View.VISIBLE);status.setText(Ui.tr("暂未出画 · 轻触重试或登录"));}
    void close(){
        if(statusCheck!=null)statusCheck.cancel(true);
        relation.close();
        if(identity!=null)identity.dispose();
        if(gifts!=null)gifts.dialog.dismiss();
        if(membership!=null)membership.dialog.dismiss();
        web.dispose();
    }
    void chatAccess(){
        boolean allowed=app.names.containsKey(room.site);
        editor.setEnabled(allowed);editor.setAlpha(allowed?1f:.6f);
        editor.setHint(Ui.tr(allowed?"说点什么…":"登录后发言"));
        send.setEnabled(allowed&&!sending);
        send.setTextColor(allowed?RED:MUTED);
        send.setBackground(u.bg(allowed?PINK:BG,20));
        if(!allowed&&showChat&&identity==null)
            identity=Directory.identify(app,room.site,picture,this::tools);
    }
    void tools(){
        chatAccess();
        toolbar.removeAllViews();
        toolbar.addView(u.pill(room.site.label()+Ui.tr(" · 换房"),false,()->app.select(room.site)));
        toolbar.addView(u.pill(mute?Ui.tr("取消静音"):Ui.tr("静音"),mute,()->{mute=!mute;save();tools();}));
        toolbar.addView(u.pill(Ui.tr("聊天"),showChat,()->{
            showChat=!showChat;chat.setVisibility(showChat?View.VISIBLE:View.GONE);
            if(!app.multi&&!app.wide())app.prefs.edit().putBoolean("chat",showChat).apply();
            app.hideKeyboard();tools();
        }));
        toolbar.addView(u.pill(Ui.tr("礼物"),false,()->{
            if(!seen||web.dead){toast(Ui.tr("直播间尚未就绪"));return;}
            gifts=new Gifts(this);
        }));
        toolbar.addView(u.pill(Membership.title(room.site),false,()->membership=new Membership(this)));
        toolbar.addView(u.pill(Ui.tr("弹幕"),danmaku,()->{danmaku=!danmaku;save();tools();}));
        toolbar.addView(u.pill(Ui.tr("清晰度"),false,this::qualityMenu));
        toolbar.addView(u.pill(Ui.tr("音量"),false,this::soundMenu));
        relation.attach();
        toolbar.addView(u.pill(app.full?Ui.tr("退出全屏"):Ui.tr("全屏"),false,app::toggleFull));
        toolbar.addView(u.pill(Ui.tr("刷新"),false,app::render));
        if(!app.multi)toolbar.addView(u.pill(app.names.containsKey(room.site)?Ui.tr("账号"):Ui.tr("登录"),false,app::account));
    }
    void save(){
        String k=room.site.key;app.prefs.edit().putInt(k+"Volume",volume).putBoolean(k+"Mute",mute).putBoolean(k+"Danmaku",danmaku).apply();audio();
    }
    void audio(){
        web.js("window.cloudPlayer?.audio("+!mute+");window.cloudControls?.configure("+volume+","+danmaku+")",null);
    }
    void soundMenu(){
        LinearLayout box=u.box(true);Dialog d=u.dialog(room.site.label()+Ui.tr("音量"),box);
        SeekBar seek=new SeekBar(app);seek.setProgress(volume);
        seek.setOnSeekBarChangeListener(new SeekBar.OnSeekBarChangeListener(){
            public void onProgressChanged(SeekBar b,int n,boolean user){if(user){volume=n;mute=n==0;save();}}
            public void onStartTrackingTouch(SeekBar b){}
            public void onStopTrackingTouch(SeekBar b){tools();}
        });
        box.addView(seek,-1,u.dp(52));box.addView(u.pill(Ui.tr("完成"),true,d::dismiss));
    }
    void qualityMenu(){
        JSONArray rows=quality==null?null:quality.optJSONArray(0);
        if(rows==null||rows.length()==0){toast(Ui.tr("平台暂未提供画质选项"));return;}
        LinearLayout box=u.box(true);Dialog d=u.dialog(Ui.tr("选择清晰度"),box);
        for(int i=0;i<rows.length();i++){
            JSONArray row=rows.optJSONArray(i);if(row==null)continue;
            String name=row.optString(0);boolean locked=row.optBoolean(1);
            TextView t=u.pill(Ui.tr(name)+(locked?Ui.tr(" · 受限"):""),name.equals(quality.optString(1)),()->{
                web.js("window.cloudControls?.choose("+JSONObject.quote(name)+")",null);d.dismiss();
            });
            if(locked){t.setEnabled(false);t.setAlpha(.5f);}box.addView(t);
        }
    }
    void poll(){
        if(web.dead)return;
        if(opening==0){view.postDelayed(this::poll,160);return;}
        long elapsed=android.os.SystemClock.elapsedRealtime()-opening;
        if(seen&&ticks%5==1)relation.read();
        if(!seen&&!fallback&&elapsed>=17000&&room.site==Site.B){fallback=true;web.loadUrl(room.url());}
        boolean controls=seen||ticks%4==0;
        web.js("[window.cloudPlayer?.stat()?.slice(0,7),"+(controls?"window.cloudControls?.state()":"null")+","+(seen&&showChat?"window.cloudReadChat?.()?.slice(-35)":"null")+",!!document.body,!!window.cloudPlayer]",raw->{
            try{
                JSONArray data=new JSONArray(raw),state=data.optJSONArray(0);
                if(controls)quality=data.optJSONArray(1);
                if(!data.optBoolean(4)&&data.optBoolean(3)&&!injecting&&web.ready!=null){
                    attached=false;
                    web.ready.run();
                }
                if(state!=null&&state.optBoolean(4)&&state.optInt(1)>0){
                    hiddenSamples=0;
                    status.setVisibility(View.GONE);
                    if(!seen){
                        seen=true;
                        String path=activePath();if(!path.isEmpty())boundPath=path;
                        room.remember(app.prefs);
                    }
                }else if(!seen&&elapsed>=17000)fail();
                else if(seen&&room.site==Site.Y&&++hiddenSamples==6){
                    web.js("if(!window.cloudPlayer?.pausedByUser())window.cloudPlayer?.repair()",null);
                }else if(hiddenSamples>=10&&room.site==Site.Y)fail();
                if(ticks%5==0)android.util.Log.i("CloudLive","site="+room.site.key+" width="+(state==null?0:state.optInt(1))+" frames="+(state==null?0:state.optInt(3))+" visible="+(state!=null&&state.optBoolean(4)));
                if(showChat&&data.optJSONArray(2)!=null)feed(data.optJSONArray(2));
            }catch(Exception ignored){if(!seen&&elapsed>=17000)fail();}
        });
        ticks++;view.postDelayed(this::poll,seen?1100:elapsed<6500?160:elapsed<17000?380:1100);
    }
    void feed(JSONArray rows)throws JSONException{
        if(rows.length()==0||rows.toString().equals(last))return;
        last=rows.toString();
        boolean bottom=!messages.canScrollVertically(1);
        SpannableStringBuilder text=new SpannableStringBuilder();
        for(int i=0;i<rows.length();i++){
            JSONArray row=rows.getJSONArray(i),parts=row.getJSONArray(2);
            if(i>0)text.append("\n");
            String nick=row.optString(0).trim().replaceFirst("[：:]+$","").trim();
            if(!nick.isEmpty())text.append(nick+"：",new ForegroundColorSpan(MUTED),33);
            for(int j=0;j<parts.length();j++){
                JSONArray p=parts.getJSONArray(j);String color=p.optString(1);
                text.append(p.optString(0),new ForegroundColorSpan(color.matches("#[0-9a-fA-F]{6}")?Color.parseColor(color):INK),33);
            }
        }
        lines.setText(text);if(bottom)messages.post(()->messages.fullScroll(View.FOCUS_DOWN));
    }
    void toast(String msg){Toast.makeText(app,msg,Toast.LENGTH_SHORT).show();}
    void submit(){
        String text=editor.getText().toString().trim();if(text.isEmpty()||web.dead||sending||!app.names.containsKey(room.site))return;
        JSONArray args=new JSONArray().put(room.site.host).put(activePath().replaceAll("[^0-9]","")).put(text);
        sending=true;send.setEnabled(false);
        web.js(web.script("chatSend")+"("+args+")",raw->{
            String result=Web.decode(raw);
            if(!"submitted".equals(result)){
                toast(result.equals("draft-conflict")?Ui.tr("网页有其他草稿，请先核对"):result.isEmpty()||result.equals("null")?Ui.tr("请先登录并确认发言权限"):result);
                sending=false;chatAccess();return;
            }
            view.postDelayed(()->web.js("window.cloudChatSubmitted?.()",ack->{
                sending=false;chatAccess();
                if("true".equals(ack)){if(editor.getText().toString().trim().equals(text))editor.setText("");}
                else toast(Ui.tr("未确认发送，请核对聊天记录"));
            }),1300);
        });
    }
}
