package io.github.limitfly.cloudlive;

import java.io.InputStream;
import java.net.*;
import java.util.*;
import org.json.*;

final class Category {
    final String id,name,parent;
    int live=-1;
    Category(String id,String name,String parent){this.id=id;this.name=name;this.parent=parent;}

    static List<Category> download(Site site)throws Exception{
        String url=site==Site.B?"https://api.live.bilibili.com/room/v1/Area/getList":
                site==Site.Y?site.home()+"api/v1/game":site.home()+"categorynew/4_103";
        HttpURLConnection c=(HttpURLConnection)new URL(url).openConnection();
        c.setConnectTimeout(6500);c.setReadTimeout(12000);
        c.setRequestProperty("User-Agent",Web.UA);
        c.setRequestProperty("Referer",site.home());
        try(InputStream in=c.getInputStream()){
            return parse(site,Web.read(in));
        }finally{c.disconnect();}
    }

    static List<Category> parse(Site site,String data)throws JSONException{
        Map<String,Category> out=new LinkedHashMap<>();
        JSONArray rows;
        if(site==Site.D){
            String html=data.replace("\\\"","\"");
            String key="\"categoryData\":";
            int start=html.indexOf(key+"[");
            if(start<0)throw new JSONException("categoryData");
            rows=new JSONArray(new JSONTokener(html.substring(start+key.length())));
        }else rows=new JSONObject(data).getJSONArray("data");
        List<Category> idle=new ArrayList<>();
        for(int i=0;i<rows.length();i++){
            JSONObject row=rows.optJSONObject(i);
            if(row==null)continue;
            if(site==Site.Y){
                String id=row.optString("cate_id"),name=row.optString("game_name").trim();
                if(!id.matches("[0-9]+")||name.isEmpty())continue;
                Category item=new Category("2_"+id,name,"斗鱼");
                item.live=row.optInt("online_room",-1);
                if(item.live>0)out.put(item.id,item);else idle.add(item);
                continue;
            }
            boolean b=site==Site.B;
            JSONObject root=b?row:row.optJSONObject("partition");
            if(root==null)continue;
            String id=root.optString(b?"id":"id_str"),name=root.optString(b?"name":"title").trim();
            if(!id.matches("[0-9]+")||name.isEmpty())continue;
            out.put(id,new Category(id,name,b?"主分区":"频道"));
            JSONArray children=row.optJSONArray(b?"list":"sub_partition");
            if(children==null)continue;
            for(int j=0;j<children.length();j++){
                JSONObject child=children.optJSONObject(j);
                if(child!=null&&!b)child=child.optJSONObject("partition");
                if(child==null)continue;
                String sub=child.optString(b?"id":"id_str"),title=child.optString(b?"name":"title").trim();
                if(!sub.matches("[0-9]+")||title.isEmpty())continue;
                String key=id+(b?"&areaId=":"_"+child.optInt("type")+"_")+sub;
                out.put(key,new Category(key,title,name));
            }
        }
        for(Category item:idle)out.putIfAbsent(item.id,item);
        if(out.isEmpty())throw new JSONException("empty directory");
        return new ArrayList<>(out.values());
    }
}
