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
    Web reader;
    boolean closed;
    int tries;
    Directory(MainActivity a,FrameLayout p,Site s){
        app=a;u=a.u;pane=p;site=s;
        grid=new GridView(a);grid.setNumColumns(a.wide()?4:2);
        grid.setVerticalSpacing(u.dp(12));grid.setHorizontalSpacing(u.dp(10));grid.setVerticalScrollBarEnabled(false);
        grid.setPadding(u.dp(12),u.dp(8),u.dp(12),u.dp(16));grid.setClipToPadding(false);
        grid.setBackgroundColor(BG);grid.setStretchMode(GridView.STRETCH_COLUMN_WIDTH);
        pane.addView(grid);
        status=u.label("正在获取直播间…",15,MUTED);status.setSingleLine(false);status.setGravity(Gravity.CENTER);
        pane.addView(status);status.setOnClickListener(v->app.render());
    }
    void close(){
        closed=true;if(reader!=null)reader.dispose();workers.shutdownNow();covers.evictAll();
    }
    void load(int group,String search){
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
        reader.dispose();status.setText("没有获取到直播间，点此重试\n也可登录平台或直接搜索房间号");
    }
    void show(List<Room> rooms){
        if(rooms.isEmpty()){status.setText("还没有观看记录");return;}
        status.setVisibility(View.GONE);
        grid.setOnItemClickListener((p,v,i,id)->app.choose(rooms.get(i)));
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
                TextView badge=u.label("  "+(r.cover.isEmpty()?"历史记录":"● 直播")+"  ",11,WHITE);
                badge.setBackground(u.bg(0xb320212b,11));
                FrameLayout.LayoutParams b=new FrameLayout.LayoutParams(-2,u.dp(22));b.leftMargin=b.topMargin=u.dp(8);
                frame.addView(badge,b);
                card.addView(frame,-1,Math.max(u.dp(88),grid.getColumnWidth()*9/16));
                TextView title=u.label(r.title,14,INK);title.setTypeface(Typeface.DEFAULT_BOLD);title.setPadding(u.dp(10),0,u.dp(10),0);
                card.addView(title,-1,u.dp(31));
                TextView author=u.label(r.author.isEmpty()?"房间 "+r.id:r.author,12,MUTED);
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
