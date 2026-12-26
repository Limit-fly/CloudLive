package io.github.limitfly.cloudlive;

import android.app.Dialog;
import android.widget.*;
import android.graphics.drawable.StateListDrawable;
import android.graphics.drawable.ColorDrawable;
import android.view.Gravity;
import org.json.JSONArray;

final class FollowControls {
    final Player p;
    TextView button;
    LinearLayout overlay;
    int reads;
    String state="",goal="",url="",path="";
    int generation,attempts;
    Web profile;
    boolean clicked;
    FollowControls(Player player){p=player;}
    void attach(){
        button=p.u.pill("",false,this::activate);
        TextView club=p.u.pill(Ui.tr(p.room.site==Site.B?"粉丝勋章":"粉丝团"),false,()->p.membership=new Membership(p,true));
        if(p.app.multi){
            if(overlay==null){
                overlay=p.u.box(false);overlay.setBackgroundColor(0);
                FrameLayout.LayoutParams size=new FrameLayout.LayoutParams(-2,-2,Gravity.TOP|Gravity.START);
                size.setMargins(p.u.dp(5),p.u.dp(4),0,0);
                p.picture.addView(overlay,size);
            }
            overlay.removeAllViews();
            for(TextView item:new TextView[]{button,club}){
                StateListDrawable bg=new StateListDrawable();
                bg.addState(new int[]{android.R.attr.state_pressed},p.u.bg(Ui.RED,17));
                bg.addState(new int[]{android.R.attr.state_hovered},p.u.bg(0xc91c1e27,17));
                bg.addState(new int[0],new ColorDrawable(0));
                item.setBackground(bg);item.setTextColor(Ui.WHITE);
                item.setShadowLayer(p.u.dp(3),0,p.u.dp(1),0xff000000);
                overlay.addView(item);
            }
        }else{
            p.toolbar.addView(button);p.toolbar.addView(club);
        }
        paint();
    }
    void paint(){
        button.setText(Ui.tr(!goal.isEmpty()?"处理中…":state.equals("on")?"取消关注":state.equals("off")?"关注主播":"查看关注"));
        button.setEnabled(goal.isEmpty());
        button.setAlpha(goal.isEmpty()?1:.6f);
    }
    void read(){if(goal.isEmpty()&&!p.activePath().isEmpty())query("state");}
    void onNavigation(){
        generation++;reads=0;state="";goal="";paint();
        read();
    }
    void activate(){
        if(!goal.isEmpty())return;
        if(state.equals("off")){begin("on");return;}
        if(!state.equals("on")){read();return;}
        LinearLayout box=p.u.box(true);
        Dialog dialog=p.u.dialog(Ui.tr("确定取消关注此主播吗？"),box);
        box.addView(p.u.label(p.room.author.isEmpty()?p.room.id:p.room.author,15,Ui.INK));
        box.addView(p.u.pill(Ui.tr("取消关注"),true,()->{
            dialog.dismiss();
            if(!p.web.dead&&state.equals("on"))begin("off");
        }));
        box.addView(p.u.pill(Ui.tr("取消"),false,dialog::dismiss));
    }
    void begin(String target){
        if(p.activePath().isEmpty()||!goal.isEmpty())return;
        generation++;goal=target;path=p.activePath();attempts=0;paint();
        query(goal.equals("on")?"follow":"unfollow");
    }
    void close(){
        generation++;
        if(profile!=null)profile.dispose();
        profile=null;clicked=false;
    }
    void end(boolean ok,boolean reload){
        close();goal="";state="";paint();
        if(!ok)Toast.makeText(p.app,Ui.tr("未能确认关注状态，请检查登录和平台关注列表。未重复提交。"),Toast.LENGTH_LONG).show();
        if(reload)p.web.reload();
        else read();
    }
    void query(String action){
        if(p.web.dead)return;
        if(!goal.isEmpty()&&(!path.equals(p.activePath())||++attempts>40)){end(false,false);return;}
        Web web=profile==null?p.web:profile;
        JSONArray args=profile!=null?new JSONArray().put(url):new JSONArray().put(p.room.site.host).put(p.activePath().replaceAll("[^0-9]",""));
        int token=generation;
        web.js(web.script(profile==null?"relation":"douyin-remove")+"("+args.put(action)+")",raw->{
            if(p.web.dead||generation!=token)return;
            String result=Web.decode(raw);
            if(goal.isEmpty()){
                state=result;paint();
                if(++reads<25&&(!state.equals("off")&&!state.equals("on")||reads<5)){
                    p.web.postDelayed(()->{if(token==generation)read();},200);
                }
                return;
            }
            if(action.equals("unfollow")&&profile==null&&p.room.site==Site.D&&result.matches("https://www\\.douyin\\.com/user/[A-Za-z0-9_-]+")){
                url=result;
                profile=new Web(p.app,Site.D,false);
                profile.getSettings().setMediaPlaybackRequiresUserGesture(true);
                profile.checkoutHost="www.douyin.com";
                profile.loadUrl(url);
            }else if(profile!=null&&!clicked&&result.equals("on")){
                clicked=true;query("unfollow");return;
            }else if(result.equals("removed")&&goal.equals("off")){end(true,true);return;}
            else if(result.equals(goal)&&(profile==null||clicked)){end(true,profile!=null);return;}
            p.web.postDelayed(()->{if(token==generation)query("state");},400);
        });
    }
}
