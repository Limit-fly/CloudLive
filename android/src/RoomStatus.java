package io.github.limitfly.cloudlive;

import java.io.InputStream;
import java.net.HttpURLConnection;
import java.net.URL;
import java.util.concurrent.*;
import java.util.regex.*;
import org.json.JSONObject;

// Public status only. A missing field, redirect or transport error cannot end a room.
final class RoomStatus {
    private static final ExecutorService probes=Executors.newFixedThreadPool(3);
    private static final Pattern status=Pattern.compile("^\"roomStore\":\\{\"roomInfo\":\\{\"room\":\\{\"id_str\":\"[0-9]+\",\"status\":4,");
    private static final Pattern webId=Pattern.compile("\"web_rid\":\"([0-9]+)\"");

    static boolean offline(Room r,String body)throws Exception{
        if(r.site==Site.D){
            String text=body.replace("\\\"","\"");
            int at=text.lastIndexOf("\"roomStore\":{\"roomInfo\":{\"room\":{");
            if(at<0)return false;
            String room=text.substring(at,Math.min(text.length(),at+100000));
            Matcher m=webId.matcher(room);
            return status.matcher(room).find()&&m.find()&&r.id.equals(m.group(1));
        }
        JSONObject root=new JSONObject(body);
        boolean b=r.site==Site.B;
        JSONObject row=root.getJSONObject(b?"data":"room");
        if(b&&root.optInt("code",-1)!=0)return false;
        if(!r.id.equals(row.optString("room_id"))&&!(b&&r.id.equals(row.optString("short_id"))))return false;
        String code=row.optString(b?"live_status":"show_status");
        return code.equals("0")||code.equals("2")||(!b&&code.equals("1")&&row.optInt("videoLoop")==1);
    }
    static Future<?> check(Player p){
        Room r=p.room;
        long start=android.os.SystemClock.elapsedRealtime();
        return probes.submit(()->{
            if(!r.id.matches("[0-9]{1,20}"))return;
            String url=r.site==Site.B?"https://api.live.bilibili.com/room/v1/Room/room_init?id="+r.id:
                r.site==Site.Y?r.site.home()+"betard/"+r.id:r.url();
            HttpURLConnection c=null;
            try{
                c=(HttpURLConnection)new URL(url).openConnection();
                c.setRequestProperty("User-Agent",Web.UA);
                c.setRequestProperty("Referer",r.site.home());
                c.setInstanceFollowRedirects(false);c.setUseCaches(false);
                c.setConnectTimeout(3500);c.setReadTimeout(4000);
                if(c.getResponseCode()!=200||Thread.currentThread().isInterrupted())return;
                try(InputStream in=c.getInputStream()){
                    if(!offline(r,Web.read(in)))return;
                }
                p.app.runOnUiThread(()->p.app.offline(p,start));
            }catch(Exception ignored){
                android.util.Log.i("CloudLive",r.site.key+" resume status unknown");
            }finally{if(c!=null)c.disconnect();}
        });
    }
}
