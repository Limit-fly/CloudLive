package io.github.limitfly.cloudlive;

import android.app.*;
import android.graphics.*;
import android.view.*;
import android.widget.*;
import java.net.*;
import java.io.*;
import java.util.concurrent.*;
import java.math.BigDecimal;
import org.json.*;
import static io.github.limitfly.cloudlive.Ui.*;

final class Gifts {
    final Player p;
    final Ui u;
    final Dialog dialog;
    final TextView balance,note;
    final LinearLayout tabs;
    final GridView grid;
    final ExecutorService images=Executors.newFixedThreadPool(3);
    int generation;
    boolean bag;
    GiftOrder order;
    Dialog quantity;
    String path;
    Gifts(Player player){
        p=player;u=p.u;
        dialog=new LiveDialog(p.app);dialog.requestWindowFeature(Window.FEATURE_NO_TITLE);
        LinearLayout body=u.box(true);body.setPadding(u.dp(12),u.dp(8),u.dp(12),u.dp(8));body.setBackground(u.bg(WHITE,20));
        tabs=u.box(false);u.spacing(tabs,8);tabs.setGravity(Gravity.CENTER);body.addView(tabs,-1,u.dp(36));
        balance=u.label("",14,INK);body.addView(balance,-1,u.dp(28));
        note=u.label("",13,MUTED);note.setSingleLine(false);body.addView(note,-1,u.dp(44));
        grid=new GridView(p.app);grid.setVerticalScrollBarEnabled(false);grid.setNumColumns(GridView.AUTO_FIT);
        grid.setColumnWidth(u.dp(96));grid.setHorizontalSpacing(u.dp(9));grid.setVerticalSpacing(u.dp(10));
        body.addView(grid,fill());
        LinearLayout footer=u.box(false);
        footer.addView(u.pill(Ui.tr("刷新"),false,()->load(bag)),share());
        footer.addView(u.pill(Ui.tr("返回直播"),true,dialog::dismiss),share());body.addView(footer,-1,u.dp(44));
        dialog.setContentView(body);dialog.getWindow().setBackgroundDrawableResource(android.R.color.transparent);
        dialog.setOnDismissListener(d->{
            generation++;if(quantity!=null)quantity.dismiss();
            if(order!=null)order.end(Ui.tr("关闭"));
            p.web.js("window.cloudGifts?.stop()",null);images.shutdownNow();
        });
        dialog.show();
        android.util.DisplayMetrics screen=p.app.getResources().getDisplayMetrics();
        dialog.getWindow().setLayout(Math.min(screen.widthPixels-u.dp(16),u.dp(540)),Math.min(screen.heightPixels-u.dp(48),u.dp(560)));
        load(false);
    }
    void load(boolean inventory){
        if(order!=null||!dialog.isShowing())return;
        bag=inventory;int token=++generation;
        tabs.removeAllViews();
        tabs.addView(u.pill(Ui.tr("直播间礼物"),!bag,()->load(false)),u.tabWidth(2,64));
        tabs.addView(u.pill(Ui.tr("我的背包"),bag,()->load(true)),u.tabWidth(2,64));
        balance.setText(Ui.tr("余额读取中…"));note.setText(Ui.tr("正在读取")+p.room.site.label()+Ui.tr("礼物…"));
        grid.setAdapter(null);grid.setTag(null);
        p.web.js("window.cloudReadBag="+bag+";"+p.web.script("douyu-douyuBag")+";"+p.web.script("gifts"),null);
        poll(token,0);
    }
    void poll(int token,int count){
        if(token!=generation||p.web.dead)return;
        p.web.js("window.cloudGifts?.read()",raw->{
            if(token!=generation)return;
            try{
                JSONObject r=new JSONObject(Web.decode(raw));
                path=r.optString("path");
                String b=r.optString("balance");
                balance.setText(p.room.site.label()+"  ·  "+(b.isEmpty()?Ui.tr("暂无可核实余额"):b));
                JSONArray rows=r.optJSONArray(bag?"bag":"store");
                if(rows!=null&&rows.length()>0&&!rows.toString().equals(grid.getTag())){grid.setTag(rows.toString());display(rows);}
                if(rows!=null&&rows.length()==0)note.setText(bag?Ui.tr("背包暂无礼物"):Ui.tr("本房间暂无礼物"));
                if(rows!=null||r.optBoolean("done"))
                    android.util.Log.i("CloudLive",p.room.site.key+" "+(bag?"bag":"store")+" loaded="+(rows!=null)+" available="+(rows!=null&&rows.length()>0)+" balance="+!b.isEmpty());
                if(r.optBoolean("done")||r.optBoolean("bagError")){
                    if(rows==null)note.setText(Ui.tr("未获取到数据，请检查登录或刷新"));
                    return;
                }
            }catch(JSONException ignored){}
            if(count<70)grid.postDelayed(()->poll(token,count+1),400);
            else if(grid.getCount()==0)note.setText(Ui.tr("读取超时，请刷新或核对登录"));
        });
    }
    void display(JSONArray rows){
        note.setText(Ui.tr("点选礼物设置数量。如需充值请前往平台官网。"));
        grid.setOnItemClickListener((parent,v,i,id)->select(rows.optJSONArray(i)));
        grid.setAdapter(new BaseAdapter(){
            public int getCount(){return rows.length();}
            public Object getItem(int pos){return rows.optJSONArray(pos);}
            public long getItemId(int pos){return pos;}
            public View getView(int pos,View old,ViewGroup parent){
                JSONArray item=rows.optJSONArray(pos);
                LinearLayout card=u.box(true);card.setBackground(u.bg(BG,14));
                ImageView pic=new ImageView(p.app);pic.setImageResource(p.room.site.icon);pic.setScaleType(ImageView.ScaleType.FIT_CENTER);
                pic.setPadding(0,u.dp(5),0,0);card.addView(pic,-1,u.dp(43));
                if(item==null)return card;
                String src=item.optString(3);
                if(src.startsWith("//"))src="https:"+src;
                if(src.startsWith("https://")&&!images.isShutdown())image(pic,src);
                for(int i=0;i<2;i++){
                    TextView t=u.label(item.optString(i),12,i==0?INK:RED);
                    t.setGravity(Gravity.CENTER);card.addView(t,-1,u.dp(22));
                }
                return card;
            }
        });
    }
    void image(ImageView pic,String url){
        images.execute(()->{
            HttpURLConnection c=null;
            try{
                c=(HttpURLConnection)new URL(url).openConnection();
                c.setConnectTimeout(4000);c.setReadTimeout(4000);c.setInstanceFollowRedirects(false);
                c.setRequestProperty("Referer",p.room.site.home());
                try(InputStream in=c.getInputStream()){
                    Bitmap b=BitmapFactory.decodeStream(in);
                    if(b!=null)pic.post(()->pic.setImageBitmap(b));
                }
            }catch(Exception ignored){}finally{if(c!=null)c.disconnect();}
        });
    }
    void select(JSONArray item){
        if(order!=null||item==null||path==null)return;
        String name=item.optString(0),price=item.optString(1).trim()
            .replaceAll("(?<=\\d)\\s*(鱼翅|鱼丸|抖币|电池|银瓜子)$"," $1");
        if(!price.matches(bag?"× [0-9]+":"[0-9]+(?:\\.[0-9]+)? (鱼翅|鱼丸|抖币|电池|银瓜子)")){
            note.setText(Ui.tr("无法确认价格或库存，请刷新后再试"));return;
        }
        String target=p.room.site.label()+" · "+(p.room.author.isEmpty()?Ui.tr("直播间"):p.room.author)+" / "+path.replaceAll("[^0-9]","");
        LinearLayout box=u.box(true);quantity=u.dialog(name+"  ·  "+price,box);
        TextView recipient=u.label(target,14,INK);recipient.setSingleLine(false);box.addView(recipient);
        EditText count=u.field(Ui.tr("输入数量"));count.setInputType(android.text.InputType.TYPE_CLASS_NUMBER);count.setText("1");
        box.addView(count,-1,u.dp(46));
        TextView total=u.label("",14,RED);total.setSingleLine(false);box.addView(total,-1,u.dp(52));
        Runnable update=()->{
            int n=number(count);
            if(n==0)total.setText(Ui.tr("请输入 1 至 9999 的整数"));
            else if(bag)total.setText(Ui.tr("从背包赠送 ")+n+Ui.tr(" 个，不补差价"));
            else total.setText(Ui.tr("合计 ")+new BigDecimal(price.split(" ")[0]).multiply(BigDecimal.valueOf(n)).toPlainString()+" "+price.split(" ")[1]+Ui.tr(" · 确认后可能直接扣费"));
        };
        count.addTextChangedListener(new android.text.TextWatcher(){
            public void beforeTextChanged(CharSequence s,int a,int b,int c){}
            public void onTextChanged(CharSequence s,int a,int b,int c){update.run();}
            public void afterTextChanged(android.text.Editable e){}
        });
        update.run();
        box.addView(u.pill(Ui.tr("确认赠送"),true,()->{
            int n=number(count);
            if(n==0||order!=null||!dialog.isShowing())return;
            if(bag&&n>Double.parseDouble(price.substring(2))){total.setText(Ui.tr("库存不足"));return;}
            if(path.isEmpty()||!path.equals(p.activePath())){total.setText(Ui.tr("房间已变更，请刷新"));return;}
            quantity.dismiss();generation++;
            order=new GiftOrder(this,target+"\n"+name+" × "+n+"\n"+total.getText());
            note.setText(Ui.tr("正在核对平台订单，请勿重复操作"));
            order.begin(new JSONArray().put(p.room.site.host).put(path).put(bag?"bag":"store")
                .put(item.optString(2)).put(name).put(item.optString(3)).put(price).put(n));
        }));
        box.addView(u.pill(Ui.tr("取消"),false,quantity::dismiss));
    }
    int number(EditText e){
        String n=e.getText().toString();return n.matches("[1-9][0-9]{0,3}")?Integer.parseInt(n):0;
    }
    void complete(String result){
        order=null;
        if(!dialog.isShowing())return;
        p.toast(result);load(bag);note.setText(result);
    }
}
