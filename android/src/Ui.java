package io.github.limitfly.cloudlive;

import android.content.*;
import android.graphics.*;
import android.graphics.drawable.*;
import android.view.*;
import android.widget.*;
import android.text.TextUtils;
import android.app.Dialog;

final class Ui {
    static final int RED=0xffef3649,INK=0xff30333c,MUTED=0xff737783,BG=0xfff6f7fa,PINK=0xffffe5e9,WHITE=Color.WHITE;
    final Context c;
    Ui(Context c){this.c=c;}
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
        TextView b=label(t,14,active?RED:INK);b.setGravity(Gravity.CENTER);b.setMinHeight(dp(40));
        b.setPadding(dp(12),0,dp(12),0);b.setTypeface(Typeface.DEFAULT_BOLD);
        b.setBackground(new RippleDrawable(android.content.res.ColorStateList.valueOf(0x30ef3649),bg(active?PINK:WHITE,20),bg(WHITE,20)));
        b.setOnClickListener(v->action.run());return b;
    }
    void logo(TextView t,int res){
        Drawable d=c.getDrawable(res);d.setBounds(0,0,dp(19),dp(19));android.text.SpannableString name=new android.text.SpannableString("   "+t.getText());
        name.setSpan(new android.text.style.ImageSpan(d,android.text.style.DynamicDrawableSpan.ALIGN_BOTTOM),0,1,33);
        t.setText(name);
    }
    EditText field(String hint){
        EditText e=new EditText(c);e.setHint(hint);e.setTextColor(INK);e.setTextSize(14);e.setSingleLine();
        e.setBackground(bg(BG,22));e.setPadding(dp(15),0,dp(12),0);e.setHintTextColor(MUTED);return e;
    }
    HorizontalScrollView rail(LinearLayout row){
        HorizontalScrollView scroll=new HorizontalScrollView(c);scroll.setHorizontalScrollBarEnabled(false);
        scroll.addView(row);scroll.setOverScrollMode(View.OVER_SCROLL_NEVER);return scroll;
    }
    Dialog dialog(String title,LinearLayout body){
        Dialog d=new Dialog(c);d.requestWindowFeature(Window.FEATURE_NO_TITLE);
        body.setBackground(bg(WHITE,20));body.setPadding(dp(18),dp(18),dp(18),dp(16));
        TextView h=label(title,18,INK);h.setTypeface(Typeface.DEFAULT_BOLD);body.addView(h,-1,dp(40));
        ScrollView scroll=new ScrollView(c);scroll.setVerticalScrollBarEnabled(false);scroll.addView(body);
        d.setContentView(scroll);d.getWindow().setBackgroundDrawable(new ColorDrawable(0));d.show();
        d.getWindow().setLayout(Math.min(dp(380),c.getResources().getDisplayMetrics().widthPixels-dp(32)),-2);return d;
    }
    static LinearLayout.LayoutParams share(){return new LinearLayout.LayoutParams(0,-1,1);}
    static LinearLayout.LayoutParams fill(){return new LinearLayout.LayoutParams(-1,0,1);}
}
