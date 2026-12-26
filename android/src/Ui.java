package io.github.limitfly.cloudlive;

import android.content.*;
import android.graphics.*;
import android.graphics.drawable.*;
import android.view.*;
import android.widget.*;
import android.text.TextUtils;
import android.app.Dialog;

final class Ui {
    static final int INK=0xff30333c,MUTED=0xff737783,BG=0xfff6f7fa,WHITE=Color.WHITE;
    static int RED=0xffef3649,PINK=0xffffe5e9;
    static boolean english;
    private static org.json.JSONObject dictionary;
    static String tr(String text){return english?dictionary.optString(text,text):text;}
    static void load(MainActivity app){
        if(dictionary==null){
            try(java.io.InputStream in=app.getAssets().open("en.json")){
                dictionary=new org.json.JSONObject(Web.read(in));
            }catch(Exception e){throw new IllegalStateException(e);}
        }
        english=app.prefs.getBoolean("english",false);
        int mode=app.prefs.getInt("accentMode",0);
        int color=Preferences.color(app,mode,app.prefs.getInt("customAccent",0xff2470c2));
        PINK=mode==0?0xffffe5e9:Color.rgb(230+Color.red(color)/10,230+Color.green(color)/10,230+Color.blue(color)/10);
        RED=color;
        while(mode!=0&&Color.luminance(RED)>0.23f)
            RED=Color.rgb(Color.red(RED)*9/10,Color.green(RED)*9/10,Color.blue(RED)*9/10);
    }
    final Context c;
    Ui(MainActivity app){this.c=app;load(app);}
    int dp(int n){return Math.round(n*c.getResources().getDisplayMetrics().density);}
    GradientDrawable bg(int color,int radius){
        GradientDrawable g=new GradientDrawable();g.setColor(color);g.setCornerRadius(dp(radius));return g;
    }
    LinearLayout box(boolean vertical){
        LinearLayout l=new LinearLayout(c);l.setOrientation(vertical?1:0);l.setGravity(Gravity.CENTER_VERTICAL);return l;
    }
    TextView label(String t,int size,int color){
        TextView x=new TextView(c);x.setText(t);x.setTextSize(size);x.setTextColor(color);
        x.setGravity(Gravity.CENTER_VERTICAL);x.setSingleLine();x.setEllipsize(TextUtils.TruncateAt.END);return x;
    }
    TextView pill(String t,boolean active,Runnable action){
        TextView b=label(t,13,active?RED:INK);b.setGravity(Gravity.CENTER);b.setMinHeight(dp(34));
        b.setPadding(dp(9),0,dp(9),0);b.setTypeface(Typeface.DEFAULT_BOLD);
        b.setBackground(new RippleDrawable(android.content.res.ColorStateList.valueOf((RED&0xffffff)|0x30000000),bg(active?PINK:WHITE,20),bg(WHITE,20)));
        b.setOnClickListener(v->action.run());return b;
    }
    void logo(TextView t,int res){
        Drawable d=c.getDrawable(res);d.setBounds(0,0,dp(19),dp(19));android.text.SpannableString name=new android.text.SpannableString("   "+t.getText());
        name.setSpan(new android.text.style.ImageSpan(d,android.text.style.DynamicDrawableSpan.ALIGN_BOTTOM),0,1,33);
        t.setText(name);
    }
    EditText field(String hint){
        EditText e=new EditText(c);e.setHint(hint);e.setTextColor(INK);e.setTextSize(14);e.setSingleLine();
        e.setBackground(bg(BG,22));e.setPadding(dp(11),0,dp(9),0);e.setHintTextColor(MUTED);return e;
    }
    void spacing(LinearLayout row,int gap){
        GradientDrawable space=bg(Color.TRANSPARENT,0);
        space.setSize(dp(gap),1);
        row.setDividerDrawable(space);
        row.setShowDividers(LinearLayout.SHOW_DIVIDER_MIDDLE);
    }
    void platformTab(LinearLayout tabs,Site site,boolean active,boolean compact,Runnable action){
        String name=site==null?tr("多屏同看"):site.label();
        TextView button=pill(name,active,action);
        button.setPadding(dp(2),0,dp(2),0);
        button.setIncludeFontPadding(false);
        int size=dp(compact?18:19);
        Drawable icon;
        if(site!=null)icon=c.getDrawable(site.icon);
        else{
            Bitmap grid=Bitmap.createBitmap(size,size,Bitmap.Config.ARGB_8888);
            Canvas canvas=new Canvas(grid);Paint paint=new Paint(Paint.ANTI_ALIAS_FLAG);
            paint.setColor(active?RED:MUTED);
            int edge=(size-dp(2))/2;
            for(int i=0;i<4;i++){
                int x=(i%2)*(size-edge),y=(i/2)*(size-edge);
                canvas.drawRoundRect(x,y,x+edge,y+edge,dp(2),dp(2),paint);
            }
            icon=new BitmapDrawable(c.getResources(),grid);
        }
        icon.setBounds(0,0,size,size);
        if(compact){
            button.setTextSize(c.getResources().getDisplayMetrics().widthPixels<dp(370)?10:12);
            button.setCompoundDrawablePadding(dp(3));
            button.setCompoundDrawables(null,icon,null,null);
            button.setPadding(0,dp(5),0,dp(5));
        }else{
            android.text.SpannableString label=new android.text.SpannableString("  "+name);
            label.setSpan(new android.text.style.ImageSpan(icon,android.text.style.DynamicDrawableSpan.ALIGN_BOTTOM),0,1,33);
            label.setSpan(new android.text.style.ImageSpan(bgSpace(8)),1,2,33);
            button.setText(label);
        }
        tabs.addView(button,tabWidth(4,214));
    }
    LinearLayout.LayoutParams tabWidth(int count,int reserved){
        int available=c.getResources().getDisplayMetrics().widthPixels-dp(reserved);
        return available>dp(124)*count?new LinearLayout.LayoutParams(dp(124),-1):share();
    }
    private Drawable bgSpace(int width){
        ColorDrawable space=new ColorDrawable(Color.TRANSPARENT);
        space.setBounds(0,0,dp(width),1);return space;
    }
    HorizontalScrollView rail(LinearLayout row){
        spacing(row,8);
        HorizontalScrollView scroll=new HorizontalScrollView(c);scroll.setHorizontalScrollBarEnabled(false);
        scroll.addView(row);scroll.setOverScrollMode(View.OVER_SCROLL_NEVER);return scroll;
    }
    Dialog dialog(String title,LinearLayout body){
        Dialog d=new LiveDialog(c);d.requestWindowFeature(Window.FEATURE_NO_TITLE);
        body.setBackground(bg(WHITE,20));body.setPadding(dp(18),dp(18),dp(18),dp(16));
        TextView h=label(title,18,INK);h.setTypeface(Typeface.DEFAULT_BOLD);body.addView(h,-1,dp(40));
        ScrollView scroll=new ScrollView(c);scroll.setVerticalScrollBarEnabled(false);scroll.addView(body);
        d.setContentView(scroll);d.getWindow().setBackgroundDrawable(new ColorDrawable(0));d.show();
        d.getWindow().setLayout(Math.min(dp(380),c.getResources().getDisplayMetrics().widthPixels-dp(32)),-2);return d;
    }
    static LinearLayout.LayoutParams share(){return new LinearLayout.LayoutParams(0,-1,1);}
    static LinearLayout.LayoutParams fill(){return new LinearLayout.LayoutParams(-1,0,1);}
}
