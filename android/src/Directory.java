package io.github.limitfly.cloudlive;

import android.graphics.*;
import android.view.*;
import android.widget.*;
import android.util.LruCache;
import java.net.*;
import java.io.*;
import java.util.*;
import java.util.concurrent.*;
import org.json.*;
import static io.github.limitfly.cloudlive.Ui.*;

final class Directory {
    final MainActivity app;
    final Ui u;
    final GridView grid;
    final TextView status;
    final FrameLayout pane;
    final Site site;
    final ExecutorService workers=Executors.newFixedThreadPool(4);
    final LruCache<String,Bitmap> covers=new LruCache<>(20);
    Web reader,identity;
    boolean closed;
    int tries;
    Directory(MainActivity a,FrameLayout p,Site s){
        app=a;u=a.u;pane=p;site=s;
        grid=new GridView(a);grid.setNumColumns(a.wide()?4:2);
        grid.setVerticalSpacing(u.dp(12));grid.setHorizontalSpacing(u.dp(10));grid.setVerticalScrollBarEnabled(false);
        grid.setPadding(u.dp(12),u.dp(8),u.dp(12),u.dp(16));grid.setClipToPadding(false);
        grid.setBackgroundColor(BG);grid.setStretchMode(GridView.STRETCH_COLUMN_WIDTH);
        pane.addView(grid);
        status=u.label(Ui.tr("正在获取直播间…"),15,MUTED);status.setSingleLine(false);status.setGravity(Gravity.CENTER);
        pane.addView(status);status.setOnClickListener(v->app.render());
    }
    void close(){
        closed=true;if(identity!=null)identity.dispose();if(reader!=null)reader.dispose();workers.shutdownNow();covers.evictAll();
    }
    void load(int group,String search){
        if(group==-2){follow();return;}
        if(group<0){show(Room.history(app.prefs,site));return;}
        String url=site.directory(group,search);
        String key=url;
        List<Room> cached=app.catalogs.get(key);
        if(cached!=null){show(cached);return;}
        boolean json=search.isEmpty()&&(site==Site.Y||site==Site.B&&group==0);
        reader=new Web(app,site,false);
        reader.getSettings().setMediaPlaybackRequiresUserGesture(true);
        reader.setClickable(false);reader.setImportantForAccessibility(View.IMPORTANT_FOR_ACCESSIBILITY_NO_HIDE_DESCENDANTS);
        pane.addView(reader,0,new FrameLayout.LayoutParams(u.dp(1100),u.dp(800)));
        String module=search.isEmpty()?"catalog":"search";
        String extract=json?"document.body?.innerText":reader.script(module).replace("CLOUD_PLATFORM_ADAPTER",reader.script(site.key+"-"+module));
        reader.loadUrl(url);
        pane.postDelayed(new Runnable(){
            public void run(){
                if(closed||reader.dead)return;
                if(++tries>32){error();return;}
                reader.js(extract,raw->{
                    List<Room> items=Collections.emptyList();
                    try{
                        String data=Web.decode(raw);
                        items=Room.list(site,json?site.parse(data):new JSONArray(data));
                    }catch(Exception ignored){}
                    if(items.size()>=4||!items.isEmpty()&&tries>7){
                        app.catalogs.put(key,items);show(items);reader.dispose();
                    }else pane.postDelayed(this,550);
                });
            }
        },850);
        pane.postDelayed(()->{if(!closed&&!reader.dead)error();},23000);
    }
    void error(){
        reader.dispose();status.setText(Ui.tr("没有获取到直播间，点此重试\n也可登录平台或直接搜索房间号"));
    }
    void identify(TextView account){
        identity=identify(app,site,pane,()->account.setText(app.names.getOrDefault(site,Ui.tr("登录"))));
    }
    static Web identify(MainActivity app,Site site,FrameLayout pane,Runnable done){
        Web identity=hidden(app,site,pane);
        identity.loadUrl(site==Site.B?"https://api.bilibili.com/x/web-interface/nav":site==Site.Y?
            site.home()+"directory/all":site.home()+"categorynew/4_103");
        sample(pane,identity,identity.script(site.key+"-identity"),raw->{
            String name=Web.decode(raw);
            if(name.isEmpty()||name.equals("null"))return false;
            if(name.equals("-"))app.names.remove(site);else app.names.put(site,name);
            done.run();
            android.util.Log.i("CloudLive",site.key+" authenticated="+!name.equals("-"));
            return true;
        },()->{});
        return identity;
    }
    Web hidden(){return hidden(app,site,pane);}
    static Web hidden(MainActivity app,Site site,FrameLayout pane){
        Ui u=app.u;
        Web w=new Web(app,site,false);
        w.getSettings().setMediaPlaybackRequiresUserGesture(true);
        w.setImportantForAccessibility(View.IMPORTANT_FOR_ACCESSIBILITY_NO_HIDE_DESCENDANTS);
        pane.addView(w,0,new FrameLayout.LayoutParams(u.dp(1050),u.dp(700)));
        return w;
    }
    static void sample(FrameLayout pane,Web w,String code,java.util.function.Predicate<String> accept,Runnable timeout){
        pane.postDelayed(new Runnable(){
            int polls;
            public void run(){
                if(w.dead)return;
                if(++polls>35){w.dispose();timeout.run();return;}
                w.js(code,raw->{if(accept.test(raw))w.dispose();else pane.postDelayed(this,550);});
            }
        },650);
        pane.postDelayed(()->{if(!w.dead){w.dispose();timeout.run();}},23000);
    }
    void follow(){
        status.setText(Ui.tr("正在读取关注列表…"));
        reader=hidden();
        reader.loadUrl(site==Site.B?"https://api.live.bilibili.com/xlive/web-ucenter/user/following?page=1&page_size=10":
            site==Site.Y?site.home()+"directory/myFollow":"https://www.douyin.com/follow");
        String code=reader.script("following").replace("CLOUD_PLATFORM_ADAPTER",reader.script(site.key+"-following"));
        String origin=site==Site.B?"api.live.bilibili.com":site==Site.Y?"www.douyu.com":"www.douyin.com";
        sample(pane,reader,"location.origin==='https://"+origin+"'?("+code+"):null",raw->{
            try{
                JSONObject res=new JSONObject(raw);
                if(res.has("error")){
                    status.setText("guest".equals(res.optString("error"))?Ui.tr("请先登录")+site.label():Ui.tr("关注加载失败，点此重试"));return true;
                }
                JSONArray rows=res.getJSONArray("items");
                ArrayList<Room> live=new ArrayList<>(),offline=new ArrayList<>();
                Set<String> seen=new HashSet<>();
                for(int i=0;i<rows.length();i++){
                    JSONObject item=rows.getJSONObject(i);
                    String id=item.optString("id"),author=item.optString("author");
                    boolean valid=id.matches("[1-9][0-9]{0,19}");
                    if(!seen.add(valid?id:"@"+author))continue;
                    boolean on=item.optBoolean("live");
                    if(on&&!valid)android.util.Log.i("CloudLive",site.key+" live follow lacks room number");
                    Room r=new Room(site,valid?id:"",on?item.optString("title",author):author,on?author:Ui.tr("未开播"),item.optString("cover"));
                    r.offline=!on;(on?live:offline).add(r);
                }
                android.util.Log.i("CloudLive",site.key+" follows loaded, live="+!live.isEmpty()+" offline="+!offline.isEmpty()+" partial="+res.optBoolean("partial"));
                if(live.isEmpty()&&offline.isEmpty())status.setText(Ui.tr("暂无关注，点此刷新"));
                else followSections(live,offline);
                if(res.optBoolean("partial"))Toast.makeText(app,Ui.tr("平台仅返回部分关注"),Toast.LENGTH_SHORT).show();
                return true;
            }catch(JSONException ignored){return false;}
        },()->status.setText(Ui.tr("未读取到关注，请登录或点此重试")));
    }
    void followSections(List<Room> live,List<Room> offline){
        LinearLayout tabs=u.box(false);
        tabs.setPadding(u.dp(12),0,u.dp(12),0);
        u.spacing(tabs,8);
        pane.addView(tabs,new FrameLayout.LayoutParams(-1,u.dp(36)));
        for(View view:new View[]{grid,status}){
            FrameLayout.LayoutParams params=(FrameLayout.LayoutParams)view.getLayoutParams();
            params.topMargin=u.dp(36);
            view.setLayoutParams(params);
        }
        showSection(tabs,live,offline,true);
    }
    void showSection(LinearLayout tabs,List<Room> live,List<Room> offline,boolean on){
        tabs.removeAllViews();
        TextView active=u.pill(Ui.tr("开播中")+"  "+live.size(),on,()->{
            if(!on)showSection(tabs,live,offline,true);
        });
        liveDot(active);
        tabs.addView(active);
        tabs.addView(u.pill(Ui.tr("未开播")+"  "+offline.size(),!on,()->{
            if(on)showSection(tabs,live,offline,false);
        }));
        List<Room> items=on?live:offline;
        if(items.isEmpty()){
            grid.setAdapter(null);
            status.setText(on?Ui.tr("暂无关注的主播开播，点此刷新"):Ui.tr("暂无未开播的主播，点此刷新"));
            status.setVisibility(View.VISIBLE);
        }else{
            show(items);
            grid.setSelection(0);
        }
    }
    void liveDot(TextView label){
        android.graphics.drawable.GradientDrawable dot=u.bg(0xffff354b,4);
        dot.setBounds(0,0,u.dp(8),u.dp(8));
        label.setCompoundDrawables(dot,null,null,null);
        label.setCompoundDrawablePadding(u.dp(5));
    }
    void show(List<Room> rooms){
        if(rooms.isEmpty()){status.setText(Ui.tr("还没有观看记录"));return;}
        status.setVisibility(View.GONE);
        grid.setOnItemClickListener((p,v,i,id)->{
            Room r=rooms.get(i);
            if(r.id.isEmpty())Toast.makeText(app,Ui.tr("暂无可进入的直播间"),Toast.LENGTH_SHORT).show();
            else app.choose(r);
        });
        grid.setAdapter(new BaseAdapter(){
            public int getCount(){return rooms.size();}
            public Object getItem(int i){return rooms.get(i);}
            public long getItemId(int i){return i;}
            public View getView(int i,View old,ViewGroup parent){
                Room r=rooms.get(i);
                LinearLayout card=u.box(true);card.setBackground(u.bg(WHITE,14));card.setClipToOutline(true);
                FrameLayout frame=new FrameLayout(app);frame.setBackgroundColor(PINK);
                ImageView image=new ImageView(app);image.setScaleType(ImageView.ScaleType.CENTER);
                image.setImageResource(site.icon);frame.addView(image);
                TextView badge=u.label(r.offline?Ui.tr("未开播"):app.group==-1?Ui.tr("历史记录"):Ui.tr("直播"),11,WHITE);
                badge.setPadding(u.dp(8),0,u.dp(8),0);
                if(!r.offline&&app.group!=-1)liveDot(badge);
                badge.setBackground(u.bg(0xb320212b,11));
                FrameLayout.LayoutParams b=new FrameLayout.LayoutParams(-2,u.dp(22));b.leftMargin=b.topMargin=u.dp(8);
                frame.addView(badge,b);
                card.addView(frame,-1,Math.max(u.dp(88),grid.getColumnWidth()*9/16));
                TextView title=u.label(r.title,14,INK);title.setTypeface(Typeface.DEFAULT_BOLD);title.setPadding(u.dp(10),0,u.dp(10),0);
                card.addView(title,-1,u.dp(31));
                TextView author=u.label(r.author.isEmpty()?Ui.tr("房间 ")+r.id:r.author,12,MUTED);
                author.setPadding(u.dp(10),0,u.dp(10),u.dp(6));card.addView(author,-1,u.dp(27));
                if(r.cover.startsWith("https://"))picture(image,r.cover);
                return card;
            }
        });
    }
    void picture(ImageView image,String url){
        Bitmap hit=covers.get(url);
        if(hit!=null){set(image,hit);return;}
        if(closed)return;
        workers.execute(()->{
            HttpURLConnection c=null;
            try{
                c=(HttpURLConnection)new URL(url).openConnection();
                c.setRequestProperty("User-Agent",Web.UA);c.setRequestProperty("Referer",site.home());
                c.setReadTimeout(6500);c.setConnectTimeout(5500);
                try(InputStream in=c.getInputStream()){
                    BitmapFactory.Options opts=new BitmapFactory.Options();opts.inSampleSize=1;
                    Bitmap pic=BitmapFactory.decodeStream(in,null,opts);
                    if(pic!=null)app.runOnUiThread(()->{if(!closed){covers.put(url,pic);set(image,pic);}});
                }
            }catch(Exception ignored){}finally{if(c!=null)c.disconnect();}
        });
    }
    void set(ImageView image,Bitmap pic){image.setScaleType(ImageView.ScaleType.CENTER_CROP);image.setImageBitmap(pic);}
}
