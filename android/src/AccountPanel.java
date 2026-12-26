package io.github.limitfly.cloudlive;

import android.app.Dialog;
import android.graphics.*;
import android.view.*;
import android.webkit.CookieManager;
import android.widget.*;
import org.json.*;
import static io.github.limitfly.cloudlive.Ui.*;

final class AccountPanel {
    final MainActivity app;
    final Site site;
    final Ui u;
    final Dialog dialog;
    final FrameLayout pane;
    final ImageView qr;
    final TextView state,mode;
    Web web;
    boolean form,opened,ready;
    int ticks,scans;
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
        qr=new ImageView(a);qr.setBackgroundColor(WHITE);qr.setClickable(true);
        qr.setScaleType(ImageView.ScaleType.FIT_CENTER);qr.setPadding(0,u.dp(10),0,u.dp(10));
        pane.addView(qr);
        LinearLayout row=u.box(false);
        mode=u.pill(Ui.tr("其他方式"),false,()->{form=!form;if(!form){ready=false;scans=0;qr.setImageDrawable(null);}applyMode();});
        row.addView(mode,share());
        row.addView(u.pill(Ui.tr("重新加载"),false,this::begin),share());
        row.addView(u.pill(Ui.tr("完成"),true,this::finish),share());panel.addView(row,-1,u.dp(46));
        d.setContentView(panel);d.getWindow().setBackgroundDrawableResource(android.R.color.transparent);
        d.getWindow().addFlags(WindowManager.LayoutParams.FLAG_SECURE);
        d.setOnDismissListener(x->{if(web!=null)web.dispose();qr.setImageDrawable(null);});
        d.show();size();
        begin();
    }
    void size(){
        android.util.DisplayMetrics m=app.getResources().getDisplayMetrics();
        dialog.getWindow().setLayout(Math.min(m.widthPixels-u.dp(16),u.dp(form?880:415)),Math.min(m.heightPixels-u.dp(46),u.dp(form?680:480)));
    }
    void finish(){
        dialog.dismiss();CookieManager.getInstance().flush();
        app.refreshAccount();
    }
    void applyMode(){
        size();
        mode.setText(form?Ui.tr("扫码登录"):Ui.tr("其他方式"));
        if(web!=null&&!web.dead){
            web.getSettings().setLoadWithOverviewMode(form);
            web.getSettings().setUseWideViewPort(form);
            web.setLayoutParams(layout());
        }
        qr.setVisibility(form&&opened?View.GONE:View.VISIBLE);
        if(opened)state.setText(form?Ui.tr("请在官方认证控件内登录或验证"):!ready?Ui.tr("正在获取二维码…"):Ui.tr("请使用")+site.label()+Ui.tr("客户端扫码，完成后点「完成」"));
    }
    FrameLayout.LayoutParams layout(){
        // Give the hidden authentication surface enough pixels for the platform QR.
        return form?new FrameLayout.LayoutParams(-1,-1):new FrameLayout.LayoutParams(u.dp(site==Site.Y?820:1024),u.dp(610),Gravity.CENTER);
    }
    void begin(){
        if(web!=null)web.dispose();
        form=opened=ready=false;ticks=scans=0;qr.setImageDrawable(null);applyMode();
        state.setText(Ui.tr("正在获取")+site.label()+Ui.tr("登录组件…"));
        Web page=web=new Web(app,site,true);
        page.setBackgroundColor(WHITE);
        // The passport surface in Douyu is a separate iframe. Render it with its parent for the QR preview.
        if(site==Site.Y)page.setLayerType(View.LAYER_TYPE_SOFTWARE,null);
        page.cover=()->{
            qr.setVisibility(View.VISIBLE);qr.setImageDrawable(null);
            opened=false;ready=false;ticks=scans=0;
        };
        page.getSettings().setLoadWithOverviewMode(false);
        page.getSettings().setUseWideViewPort(false);
        page.getSettings().setMediaPlaybackRequiresUserGesture(true);
        page.setImportantForAccessibility(View.IMPORTANT_FOR_ACCESSIBILITY_NO_HIDE_DESCENDANTS);
        pane.addView(page,0,layout());
        page.failed=()->state.setText(Ui.tr("连接失败，请重新加载"));
        page.loadUrl(site.home()+(site==Site.B?"p/eden/area-tags?parentAreaId=2":site==Site.Y?"directory/all":"categorynew/4_103"));
        pane.postDelayed(()->poll(page),300);
    }
    void poll(Web page){
        if(page.dead||page!=web)return;
        ticks++;
        boolean canClick=site!=Site.Y||page.getProgress()>70||ticks>9;
        String login=page.script("login").replace("%1",Boolean.toString(canClick&&!opened&&(ticks<12||ticks%10==0)));
        page.js(page.script("webTheme")+";"+login,raw->{
            if(page!=web)return;
            if(ticks%15==0&&!opened)android.util.Log.i("CloudLive",site.key+" login phase "+("clicked".equals(Web.decode(raw))?"clicked":"pending"));
            if(raw!=null&&raw.startsWith("[")){
                try{
                    JSONArray panel=new JSONArray(raw);
                    if(!opened)android.util.Log.i("CloudLive",site.key+" official auth mounted");
                    opened=true;
                    if(panel.optBoolean(4))form=true;
                    if(!form&&ready&&scans++>70){
                        qr.setImageDrawable(null);state.setText(Ui.tr("二维码可能已过期，请点「重新加载」"));
                    }
                    if(!form&&!ready&&page.getWidth()>0&&page.getHeight()>0){
                        // The authentication filter has hidden surrounding content before drawing.
                        int w=page.getWidth(),h=page.getHeight();
                        int x=Math.max(0,(int)(panel.optDouble(0,0)*w)-12);
                        int y=Math.max(0,(int)(panel.optDouble(1,0)*h)-12);
                        int width=Math.min(w-x,(int)(panel.optDouble(2,1)*w)+24);
                        int height=Math.min(h-y,(int)(panel.optDouble(3,1)*h)+24);
                        if(width<64||height<64||site==Site.Y&&scans%2==1){x=y=0;width=w;height=h;}
                        Bitmap frame=Bitmap.createBitmap(width,height,Bitmap.Config.ARGB_8888);
                        Canvas canvas=new Canvas(frame);canvas.translate(-x,-y);page.draw(canvas);
                        Bitmap code=LoginQr.find(frame);
                        if(code!=null){
                            qr.setImageBitmap(code);ready=true;
                            android.util.Log.i("CloudLive",site.key+" native QR ready");
                        }else if(++scans>=8){
                            form=true;
                            android.util.Log.i("CloudLive",site.key+" using official authentication control");
                        }
                        if(code!=frame)frame.recycle();
                    }
                    if((form||ready)&&qr.getVisibility()!=(form?View.GONE:View.VISIBLE))applyMode();
                    else if(ready&&!form&&scans<70)state.setText(Ui.tr("请使用")+site.label()+Ui.tr("客户端扫码，完成后点「完成」"));
                    page.setImportantForAccessibility(form?View.IMPORTANT_FOR_ACCESSIBILITY_AUTO:View.IMPORTANT_FOR_ACCESSIBILITY_NO_HIDE_DESCENDANTS);
                }catch(JSONException ignored){}
            }else if(opened){
                ready=false;scans=0;
                qr.setVisibility(View.VISIBLE);qr.setImageDrawable(null);
                state.setText(Ui.tr("请点「完成」核对登录状态"));
            }else if(ticks>55){
                state.setText(Ui.tr("未加载登录组件，请重试或点「完成」刷新账号"));return;
            }
            pane.postDelayed(()->poll(page),opened?800:360);
        });
    }
}
