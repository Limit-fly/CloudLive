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
    final TextView status,warning;
    final Room room;
    final String active;
    int ticks,review,previousDays=-1,generation;
    boolean shown,installed;
    long started;
    final boolean club;
    Membership(Player p){this(p,false);}
    Membership(Player p,boolean club){
        this.club=club;
        room=p.room;
        String path=p.activePath();
        active=path.isEmpty()?room.id:path.replaceAll("[^0-9]","");
        MainActivity app=p.app;
        Ui u=p.u;
        Dialog d=dialog=new LiveDialog(app);
        d.requestWindowFeature(Window.FEATURE_NO_TITLE);
        LinearLayout root=u.box(true);root.setBackground(u.bg(WHITE,18));root.setClipToOutline(true);
        LinearLayout top=u.box(false);
        top.setPadding(u.dp(12),0,u.dp(6),0);
        top.addView(u.label((club?Ui.tr(room.site==Site.B?"粉丝勋章":"粉丝团"):title(room.site))+" · "+(room.author.isEmpty()?active:room.author+" / "+active),16,INK),share());
        top.addView(u.pill(Ui.tr("返回直播"),true,d::dismiss));
        root.addView(top,-1,u.dp(48));
        warning=u.label(Ui.tr(club?"请核对加入条件与费用。加入粉丝团可能需要送礼或付费。":"请核对主播、套餐和自动续费条款，确认后可能立即扣费。"),12,RED);
        warning.setSingleLine(false);warning.setPadding(u.dp(12),0,u.dp(12),u.dp(5));root.addView(warning);
        FrameLayout pane=new FrameLayout(app);
        web=new Web(app,room.site,true);
        web.getSettings().setMediaPlaybackRequiresUserGesture(true);
        web.getSettings().setLoadWithOverviewMode(room.site==Site.Y&&!club);
        web.getSettings().setUseWideViewPort(room.site==Site.Y&&!club);
        web.checkoutHost=room.site.host;
        web.setBackgroundColor(WHITE);
        pane.addView(web);
        status=u.label(Ui.tr(club?"粉丝团":"正在读取平台套餐…"),15,MUTED);status.setGravity(Gravity.CENTER);status.setSingleLine(false);
        if(!club&&room.site==Site.D&&"off".equals(p.relation.state))
            status.setText(Ui.tr("请先关注主播，然后重新打开主播会员。关注后是否提供套餐由平台决定。"));
        status.setBackgroundColor(BG);status.setClickable(true);pane.addView(status);
        root.addView(pane,fill());d.setContentView(root);
        d.getWindow().setBackgroundDrawableResource(android.R.color.transparent);
        d.setOnDismissListener(x->web.dispose());
        d.show();
        android.util.DisplayMetrics screen=app.getResources().getDisplayMetrics();
        d.getWindow().setLayout(Math.min(screen.widthPixels-u.dp(12),u.dp(room.site==Site.Y?970:510)),screen.heightPixels-u.dp(56));
        web.failed=this::error;
        loadPanel();
    }
    private void loadPanel(){
        final int current=++generation;
        ticks=0;shown=false;installed=false;
        started=android.os.SystemClock.elapsedRealtime();
        web.loadUrl(room.site.home()+(room.site==Site.B?"blanc/":"")+active);
        later(current,120);
        web.postDelayed(()->{if(current==generation&&!shown&&!web.dead)error();},33000);
    }
    void error(){
        status.setVisibility(View.VISIBLE);status.setText(Ui.tr(club?"该房间暂未显示粉丝团入口，请检查登录和关注状态。":"未能打开套餐，请检查登录状态或确认该主播已开通此服务。"));
    }
    void fitPanel(){
        web.js("window.cloudClubSize||[375,807]",raw->{
            if(web.dead||!dialog.isShowing())return;
            try{
                JSONArray dimensions=new JSONArray(raw);
                int w=dimensions.getInt(0),h=dimensions.getInt(1);
                if(w<200||w>1500||h<180||h>2000)return;
                android.util.DisplayMetrics m=web.getResources().getDisplayMetrics();
                int extra=dialog.getWindow().getDecorView().getHeight()-web.getHeight();
                float scale=Math.min(m.density,Math.min((m.widthPixels-12*m.density)/w,
                    (m.heightPixels-extra-56*m.density)/h));
                if(scale>0){
                    int width=Math.min(m.widthPixels-Math.round(12*m.density),Math.max(Math.round(290*m.density),Math.round(w*scale)));
                    dialog.getWindow().setLayout(width,Math.round(h*scale)+extra);
                }
            }catch(JSONException ignored){}
        });
    }
    void feedback(){
        if(web.dead||!shown)return;
        final int current=generation;
        web.js("window.cloudMemberFeedback?.("+review+","+previousDays+")",raw->{
            if(web.dead||current!=generation)return;
            JSONArray info;
            try{info=new JSONArray(raw);}catch(JSONException e){
                web.postDelayed(this::feedback,550);return;
            }
            String key=info.optString(0,"");
            int refresh=info.optInt(1),days=info.optInt(3,-1);
            String message=null;
            switch(key==null?"":key){
                case "active":warning.setText(Ui.tr("当前主播会员已生效，剩余 %1 天。续费前请核对金额。").replace("%1",String.valueOf(days)));break;
                case "opened":message="会员开通成功。请查看下方最新有效期。";break;
                case "renewed":message="会员续费成功。请查看下方最新有效期。";break;
                case "checking":message="正在核对会员状态，请勿重复提交。";break;
                case "paid":message="支付成功，正在核实会员状态。请勿重复支付。";break;
                case "paid-unverified":message="支付成功，暂未确认会员生效。请核对订单，勿重复支付。";break;
                case "unknown":message="暂未确认会员生效，请核对会员有效期和订单，勿重复支付。";break;
                case "cancelled":message="平台提示支付已取消。";break;
                case "no-feedback":message="未收到抖音的支付提示。请重新打开会员页核对有效期和订单，勿重复提交。";break;
                case "plans":message="请选择续费套餐并核对金额。点击下方确认续费可能立即扣款。";break;
                case "failed":message="抖音提示操作异常，请查看平台提示并核对订单。";break;
                case "pending":message="已点击确认，正在等待抖音返回结果，请勿重复提交。";break;
                case "cashier":message="请核对抖音会员补差价金额和支付方式。扫码支付前请确认主播和套餐，勿重复提交。";break;
                case "unsupported-sheet":message="无法核实新弹窗的来源，已阻止显示。请到抖音官网核对订单，勿重复提交。";break;
                case "next":message="请在抖音官方窗口核对下一步操作。";break;
                case "balance":message="抖音提示余额不足，请前往官网充值。";break;
            }
            if(message!=null){
                String text=Ui.tr(message);
                if(review!=0&&days>0&&days>previousDays&&("opened".equals(key)||"renewed".equals(key)))
                    text+="  "+Ui.tr("剩余 %1 天").replace("%1",String.valueOf(days));
                warning.setText(text);
            }
            if(refresh>=1&&refresh<=4){
                review=refresh;previousDays=info.optInt(2,-1);
                status.setText(Ui.tr("正在刷新会员有效期…"));
                status.setVisibility(View.VISIBLE);
                loadPanel();
                return;
            }
            web.postDelayed(this::feedback,550);
        });
    }
    private void later(int token,long ms){
        web.postDelayed(()->{if(token==generation&&dialog.isShowing())probe();},ms);
    }
    void probe(){
        if(web.dead||shown)return;
        int token=generation;
        long elapsed=android.os.SystemClock.elapsedRealtime()-started;
        if(elapsed>33000){error();return;}
        ticks++;
        if(review!=0&&ticks<12&&web.getProgress()<100){later(token,300);return;}
        Site site=room.site;
        if(installed){
            // Use the adapter in this document until a navigation replaces it.
            web.js("window.cloudMobileMembership?.()??null",raw->{
                if(token!=generation||web.dead)return;
                if(raw==null||raw.equals("null")){installed=false;later(token,50);return;}
                handle(token,Web.decode(raw));
            });
            return;
        }
        String module=club?"club":site==Site.B?"commerce":site==Site.Y?"douyu-diamonds":"douyin-anchor";
        String setup=site==Site.D?"if(!window.cloudPlayer&&document.querySelector('video')){"+web.script("player")+";"+web.script("chat")+";"+web.script("controls")+";window.cloudPlayer.watch(true);window.cloudChat.show(true,false);window.cloudControls.configure(0,false);}if(!document.querySelector('#chatroom,.__leftContainer'))return '';":"";
        JSONArray args=new JSONArray().put(club?"club":"member").put(active).put("").put(site.host).put("");
        String code="(()=>{window.cloudMobileMembership=()=>{if(location.origin!=='https://"+site.host+"'||!['/"+active+"','/blanc/"+active+"'].includes(location.pathname.replace(/\\/$/,''))||!document.body)return null;"+
            "document.querySelectorAll('video,audio').forEach(v=>{v.muted=true;v.volume=0});"+setup+
            web.script("webTheme")+";return ("+web.script(module)+"\n)("+args+");};return window.cloudMobileMembership();})()";
        web.js(code,raw->{
            if(token!=generation||web.dead)return;
            installed=raw!=null&&!raw.equals("null");
            handle(token,Web.decode(raw));
        });
    }
    private void handle(int token,String state){
        Site site=room.site;
        long elapsed=android.os.SystemClock.elapsedRealtime()-started;
        if("follow-required".equals(state)&&elapsed>=2200){
            status.setText(Ui.tr(club?"请先关注主播，再查看粉丝团。":"请先关注主播，然后重新打开主播会员。关注后是否提供套餐由平台决定。"));
            if(elapsed>=6500){shown=true;return;}
        }
        if("guard".equals(state)||"ready".equals(state)||"anchor".equals(state)||"diamonds".equals(state)){
            shown=true;status.setVisibility(View.GONE);
            if(club||site==Site.D)fitPanel();
            if(site==Site.D&&!club)feedback();
            android.util.Log.i("CloudLive",site.key+" membership="+state);
        }else later(token,elapsed<8000?150:350);
    }
}
