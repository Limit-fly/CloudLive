package io.github.limitfly.cloudlive;

import android.app.*;
import android.view.*;
import android.widget.*;
import org.json.*;
import static io.github.limitfly.cloudlive.Ui.*;

final class Membership {
    static String title(Site s){return s==Site.B?Ui.tr("大航海 · 舰长"):s==Site.Y?Ui.tr("钻粉"):Ui.tr("主播会员");}
    final Dialog dialog;
    final Web web;
    final TextView status;
    final Room room;
    final String active;
    int ticks;
    boolean shown;
    Membership(Player p){
        room=p.room;
        String path=p.activePath();
        active=path.isEmpty()?room.id:path.replaceAll("[^0-9]","");
        MainActivity app=p.app;
        Ui u=p.u;
        Dialog d=dialog=new Dialog(app);
        d.requestWindowFeature(Window.FEATURE_NO_TITLE);
        LinearLayout root=u.box(true);root.setBackground(u.bg(WHITE,18));root.setClipToOutline(true);
        LinearLayout top=u.box(false);
        top.setPadding(u.dp(12),0,u.dp(6),0);
        top.addView(u.label(title(room.site)+" · "+(room.author.isEmpty()?active:room.author+" / "+active),16,INK),share());
        top.addView(u.pill(Ui.tr("返回直播"),true,d::dismiss));
        root.addView(top,-1,u.dp(48));
        TextView warning=u.label(Ui.tr("请核对主播、套餐和自动续费条款，确认后可能立即扣费。"),12,RED);
        warning.setSingleLine(false);warning.setPadding(u.dp(12),0,u.dp(12),u.dp(5));root.addView(warning);
        FrameLayout pane=new FrameLayout(app);
        web=new Web(app,room.site,true);
        web.getSettings().setMediaPlaybackRequiresUserGesture(true);
        web.getSettings().setLoadWithOverviewMode(room.site==Site.Y);
        web.getSettings().setUseWideViewPort(room.site==Site.Y);
        web.checkoutHost=room.site.host;
        web.setBackgroundColor(WHITE);
        pane.addView(web);
        status=u.label(Ui.tr("正在读取平台套餐…"),15,MUTED);status.setGravity(Gravity.CENTER);status.setSingleLine(false);
        status.setBackgroundColor(BG);status.setClickable(true);pane.addView(status);
        root.addView(pane,fill());d.setContentView(root);
        d.getWindow().setBackgroundDrawableResource(android.R.color.transparent);
        d.setOnDismissListener(x->web.dispose());
        d.show();
        android.util.DisplayMetrics screen=app.getResources().getDisplayMetrics();
        d.getWindow().setLayout(Math.min(screen.widthPixels-u.dp(12),u.dp(room.site==Site.Y?970:510)),screen.heightPixels-u.dp(56));
        web.failed=this::error;
        web.loadUrl(room.site.home()+(room.site==Site.B?"blanc/":"")+active);
        web.postDelayed(this::probe,750);
        web.postDelayed(()->{if(!shown&&!web.dead)error();},33000);
    }
    void error(){
        status.setVisibility(View.VISIBLE);status.setText(Ui.tr("未能打开套餐，请检查登录状态或确认该主播已开通此服务。"));
    }
    void probe(){
        if(web.dead||shown)return;
        if(++ticks>54){error();return;}
        Site site=room.site;
        String module=site==Site.B?"commerce":site==Site.Y?"douyu-diamonds":"douyin-anchor";
        String setup=site==Site.D?"if(!window.cloudPlayer&&document.querySelector('video')){"+web.script("player")+";"+web.script("chat")+";"+web.script("controls")+";window.cloudPlayer.watch(true);window.cloudChat.show(true,false);window.cloudControls.configure(0,false);}if(!document.querySelector('#chatroom'))return '';":"";
        JSONArray args=new JSONArray().put("member").put("").put("").put(site.host).put("");
        String code="(()=>{if(location.origin!=='https://"+site.host+"'||!['/"+active+"','/blanc/"+active+"'].includes(location.pathname.replace(/\\/$/,''))||!document.body)return '';"+
            "document.querySelectorAll('video,audio').forEach(v=>{v.muted=true;v.volume=0});"+setup+
            web.script("webTheme")+";return ("+web.script(module)+"\n)("+args+");})()";
        web.js(code,raw->{
            String state=Web.decode(raw);
            if("guard".equals(state)||"ready".equals(state)||"anchor".equals(state)||"diamonds".equals(state)){
                shown=true;status.setVisibility(View.GONE);
                android.util.Log.i("CloudLive",site.key+" membership="+state);
            }else web.postDelayed(this::probe,450);
        });
    }
}
