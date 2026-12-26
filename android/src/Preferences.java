package io.github.limitfly.cloudlive;

import android.app.Dialog;
import android.content.res.ColorStateList;
import android.graphics.Color;
import android.text.*;
import android.view.View;
import android.widget.*;
import static io.github.limitfly.cloudlive.Ui.*;

final class Preferences {
    private final MainActivity app;
    private final Ui u;
    private final LinearLayout body, picker, languages, modes;
    private final EditText hex;
    private final TextView error;
    private final View preview;
    private final SeekBar[] channels=new SeekBar[3];
    private boolean en=english, syncing;
    private int mode, custom;

    static int color(MainActivity app,int mode,int custom){
        if(mode==2)return custom;
        if(mode==1){
            if(android.os.Build.VERSION.SDK_INT>=31)return app.getColor(android.R.color.system_accent1_600);
            return android.content.res.Resources.getSystem().getColor(android.R.color.holo_blue_dark,null);
        }
        return 0xffef3649;
    }

    static void open(MainActivity app){
        Ui u=app.u;
        LinearLayout menu=u.box(true);
        Dialog dialog=u.dialog(tr("设置"),menu);
        String[] labels={tr("语言"),tr("主题色"),tr("软件更新")};
        String[] values={english?"English":"简体中文",new String[]{tr("默认红"),tr("系统"),tr("自定义")}[app.prefs.getInt("accentMode",0)],"v"+app.updates.currentVersion()};
        for(int i=0;i<labels.length;i++){
            final int index=i;
            LinearLayout row=u.box(false);
            row.setPadding(u.dp(10),0,u.dp(10),0);
            row.setBackground(new android.graphics.drawable.RippleDrawable(ColorStateList.valueOf(PINK),u.bg(WHITE,14),u.bg(WHITE,14)));
            row.addView(u.label(labels[i],15,INK),share());
            row.addView(u.label(values[i]+"   ›",14,RED));
            row.setOnClickListener(v->{
                if(index==2){
                    LinearLayout details=u.box(true);
                    Dialog update=u.dialog(tr("软件更新"),details);
                    details.addView(u.label("CloudLive Android  v"+app.updates.currentVersion(),15,INK),-1,u.dp(44));
                    details.addView(u.pill(tr("检查更新"),true,()->{
                        update.dismiss();dialog.dismiss();app.updates.check(true);
                    }));
                    details.addView(u.pill(tr("返回"),false,update::dismiss));
                }
                else new Preferences(app,index==0,dialog);
            });
            menu.addView(row,-1,u.dp(48));
        }
        menu.addView(u.pill(tr("关闭"),true,dialog::dismiss));
    }

    private Preferences(MainActivity app,boolean language,Dialog parent){
        this.app=app;u=app.u;
        mode=app.prefs.getInt("accentMode",0);
        custom=app.prefs.getInt("customAccent",0xff2470c2);
        body=u.box(true);
        Dialog dialog=u.dialog(language?tr("语言"):tr("主题色"),body);
        languages=row(body);
        languages.addView(u.pill("简体中文",!en,()->{en=false;refresh();}),share());
        languages.addView(u.pill("English",en,()->{en=true;refresh();}),share());
        modes=row(body);
        String[] names={tr("默认红"),tr("系统"),tr("自定义")};
        for(int i=0;i<3;i++){
            final int index=i;
            TextView button=u.pill(names[i],mode==i,()->{mode=index;refresh();});
            button.setPadding(0,0,0,0);
            modes.addView(button,share());
        }
        picker=u.box(true);body.addView(picker,-1,-2);
        LinearLayout input=row(picker);
        preview=new View(app);input.addView(preview,u.dp(38),u.dp(38));
        hex=u.field("#2470C2");hex.setFilters(new InputFilter[]{new InputFilter.LengthFilter(7)});
        input.addView(hex,share());
        error=u.label(tr("使用六位色值，例如 #2470C2"),12,RED);
        picker.addView(error,-1,u.dp(26));
        for(int i=0;i<3;i++){
            LinearLayout line=row(picker);
            line.addView(u.label("RGB".substring(i,i+1),14,INK),u.dp(22),-1);
            SeekBar slider=channels[i]=new SeekBar(app);
            slider.setMax(255);
            slider.setThumbTintList(ColorStateList.valueOf(RED));
            slider.setProgressTintList(ColorStateList.valueOf(RED));
            line.addView(slider,share());
            slider.setOnSeekBarChangeListener(new SeekBar.OnSeekBarChangeListener(){
                public void onStartTrackingTouch(SeekBar s){}
                public void onStopTrackingTouch(SeekBar s){}
                public void onProgressChanged(SeekBar s,int value,boolean user){
                    if(user)update(Color.rgb(channels[0].getProgress(),channels[1].getProgress(),channels[2].getProgress()),true);
                }
            });
        }
        hex.addTextChangedListener(new TextWatcher(){
            public void beforeTextChanged(CharSequence t,int start,int count,int after){}
            public void onTextChanged(CharSequence t,int start,int before,int count){}
            public void afterTextChanged(Editable value){
                if(syncing)return;
                String s=value.toString();
                if(s.matches("#?[a-fA-F0-9]{6}"))update(Color.parseColor(s.startsWith("#")?s:"#"+s),false);
                else error.setVisibility(View.VISIBLE);
            }
        });
        update(custom,true);refresh();
        languages.setVisibility(language?View.VISIBLE:View.GONE);
        if(language){modes.setVisibility(View.GONE);picker.setVisibility(View.GONE);}
        LinearLayout actions=row(body);
        actions.addView(u.pill(tr("取消"),false,dialog::dismiss),share());
        actions.addView(u.pill(tr("保存"),true,()->{
            if(mode==2&&error.getVisibility()==View.VISIBLE){hex.requestFocus();return;}
            app.prefs.edit().putBoolean("english",en).putInt("accentMode",mode).putInt("customAccent",custom).apply();
            dialog.dismiss();parent.dismiss();Ui.load(app);
            if(app.players.isEmpty())app.render();
            else Toast.makeText(app,tr("返回列表后应用新设置"),Toast.LENGTH_SHORT).show();
        }),share());
    }

    private LinearLayout row(LinearLayout parent){
        LinearLayout line=u.box(false);u.spacing(line,6);parent.addView(line,-1,u.dp(40));return line;
    }
    private void update(int color,boolean write){
        syncing=true;custom=color;
        if(write)hex.setText(String.format("#%06X",color&0xffffff));
        preview.setBackground(u.bg(color,19));error.setVisibility(View.GONE);
        for(int i=0;i<3;i++)channels[i].setProgress((color>>(16-i*8))&255);
        syncing=false;
    }
    private void refresh(){
        select(languages,en?1:0);select(modes,mode);
        picker.setVisibility(mode==2&&modes.getVisibility()==View.VISIBLE?View.VISIBLE:View.GONE);
    }
    private void select(LinearLayout row,int active){
        for(int i=0;i<row.getChildCount();i++){
            TextView option=(TextView)row.getChildAt(i);
            option.setTextColor(i==active?RED:INK);
            option.setBackground(u.bg(i==active?PINK:WHITE,22));
        }
    }
}
