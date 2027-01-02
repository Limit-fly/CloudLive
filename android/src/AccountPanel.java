package io.github.limitfly.cloudlive;

import android.app.Dialog;
import android.graphics.Typeface;
import android.view.*;
import android.webkit.CookieManager;
import android.widget.*;
import static io.github.limitfly.cloudlive.Ui.*;

final class AccountPanel {
    final MainActivity app;
    final Site site;
    final Ui u;
    final Dialog dialog;
    final FrameLayout pane;
    final TextView state;
    final View curtain;
    Web web;
    boolean opened;
    int ticks;
    AccountPanel(MainActivity a){
        app=a;site=a.site;u=a.u;
        Dialog d=dialog=new LiveDialog(a);d.requestWindowFeature(Window.FEATURE_NO_TITLE);
        LinearLayout panel=u.box(true);panel.setBackground(u.bg(WHITE,20));panel.setClipToOutline(true);
        panel.setPadding(u.dp(12),u.dp(10),u.dp(12),u.dp(10));
        LinearLayout top=u.box(false);
        TextView title=u.label(site.label()+Ui.tr("账号"),18,INK);title.setTypeface(Typeface.DEFAULT_BOLD);u.logo(title,site.icon);
        top.addView(title,share());top.addView(u.pill(Ui.tr("关闭"),false,d::dismiss));panel.addView(top,-1,u.dp(42));
        state=u.label("",14,MUTED);state.setGravity(Gravity.CENTER);state.setSingleLine(false);
        panel.addView(state,-1,u.dp(44));
        pane=new FrameLayout(a);panel.addView(pane,fill());
        curtain=new View(a);curtain.setBackgroundColor(WHITE);curtain.setClickable(true);
        pane.addView(curtain,-1,-1);
        LinearLayout row=u.box(false);
        row.addView(u.pill(Ui.tr("重新加载"),false,this::begin),share());
        row.addView(u.pill(Ui.tr("完成"),true,this::finish),share());panel.addView(row,-1,u.dp(46));
        d.setContentView(panel);d.getWindow().setBackgroundDrawableResource(android.R.color.transparent);
        d.getWindow().addFlags(WindowManager.LayoutParams.FLAG_SECURE);
        d.setOnDismissListener(x->{if(web!=null)web.dispose();if(app.accountPanel==this)app.accountPanel=null;});
        d.show();size();
        begin();
    }
    void size(){
        android.util.DisplayMetrics m=app.getResources().getDisplayMetrics();
        dialog.getWindow().setLayout(Math.min(m.widthPixels-u.dp(16),u.dp(560)),Math.min(m.heightPixels-u.dp(46),u.dp(600)));
    }
    void finish(){
        dialog.dismiss();CookieManager.getInstance().flush();
        app.refreshAccount();
    }
    void mask(boolean show){
        curtain.setVisibility(show?View.VISIBLE:View.GONE);
        web.setImportantForAccessibility(show?View.IMPORTANT_FOR_ACCESSIBILITY_NO_HIDE_DESCENDANTS:View.IMPORTANT_FOR_ACCESSIBILITY_AUTO);
    }
    void begin(){
        if(web!=null)web.dispose();
        ticks=0;opened=false;
        state.setText(Ui.tr("正在获取")+site.label()+Ui.tr("登录组件…"));
        Web page=web=new Web(app,site,true);
        page.setBackgroundColor(WHITE);mask(true);
        page.cover=()->mask(true);
        page.getSettings().setMediaPlaybackRequiresUserGesture(true);
        page.getSettings().setLoadWithOverviewMode(false);
        page.getSettings().setUseWideViewPort(false);
        page.setHorizontalScrollBarEnabled(false);
        pane.addView(page,0,new FrameLayout.LayoutParams(-1,-1));
        page.failed=()->state.setText(Ui.tr("连接失败，请重新加载"));
        page.loadUrl(site==Site.Y?"https://passport.douyu.com/member/login":
            site.home()+(site==Site.B?"p/eden/area-tags?parentAreaId=2":"categorynew/4_103"));
        pane.postDelayed(()->poll(page),250);
    }
    void poll(Web page){
        if(page.dead||page!=web)return;
        ++ticks;
        String login=page.script("login").replace("%1",Boolean.toString(!opened&&(ticks<12||ticks%10==0)));
        page.js(page.script("webTheme")+";"+page.script("accountForm")+"("+login.trim()+")",raw->{
            if(page!=web)return;
            boolean visible="true".equals(raw);
            mask(!visible);
            if(visible){
                opened=true;
                state.setText(Ui.tr("请在官方认证控件内登录或验证"));
            }else if(opened)state.setText(Ui.tr("请点「完成」核对登录状态"));
            else if(ticks>65){
                state.setText(Ui.tr("未加载登录组件，请重试或点「完成」刷新账号"));return;
            }
            pane.postDelayed(()->poll(page),opened?650:300);
        });
    }
}
