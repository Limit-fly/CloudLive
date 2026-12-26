package io.github.limitfly.cloudlive;

import org.json.*;
import java.util.*;
import android.content.SharedPreferences;

final class Room {
    boolean offline;
    final Site site;
    final String id,title,author,cover;
    Room(Site s,String number,String t,String a,String c){
        site=s;id=number;title=t.isEmpty()?Ui.tr("直播间 ")+id:t;author=a;cover=c.startsWith("//")?"https:"+c:c;
    }
    String url(){return site.home()+id;}
    static List<Room> list(Site site,JSONArray rows){
        ArrayList<Room> result=new ArrayList<>();
        HashSet<String> seen=new HashSet<>();
        for(int i=0;i<rows.length()&&result.size()<60;i++){
            JSONObject o=rows.optJSONObject(i);
            if(o==null)continue;
            String id=o.optString("id");
            if(id.matches("[0-9]{1,20}")&&seen.add(id))
                result.add(new Room(site,id,o.optString("title"),o.optString("author"),o.optString("cover")));
        }
        return result;
    }
    static List<Room> history(SharedPreferences prefs,Site s){
        try{return list(s,new JSONArray(prefs.getString("recent"+s.key,"[]")));}
        catch(JSONException e){return new ArrayList<>();}
    }
    void remember(SharedPreferences prefs){
        List<Room> items=history(prefs,site);
        items.add(0,this);
        JSONArray rows=new JSONArray();
        HashSet<String> seen=new HashSet<>();
        try{
            for(Room r:items)if(seen.add(r.id)&&seen.size()<=50)
                rows.put(new JSONObject().put("id",r.id).put("title",r.title).put("author",r.author));
            prefs.edit().putString("recent"+site.key,rows.toString()).apply();
        }catch(JSONException ignored){}
    }
}
