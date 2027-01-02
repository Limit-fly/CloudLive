package io.github.limitfly.cloudlive;

import android.net.Uri;
import org.json.*;

enum Site {
    B("B站","bilibili","live.bilibili.com",R.drawable.bilibili,
      "推荐:all 网游:2 手游:3 单机:6 娱乐:1 电台:5 虚拟主播:9 生活:10 知识:11 赛事:13 聊天室:14 互动玩法:15 购物:16"),
    Y("斗鱼","douyu","www.douyu.com",R.drawable.douyu,
      "推荐:0_0 英雄联盟:2_1 王者荣耀:2_181 CS2:2_6 三角洲行动:2_4133 DOTA2:2_3 和平精英:2_350 星秀:2_1008 户外:2_124 颜值:2_201"),
    D("抖音","douyin","live.douyin.com",R.drawable.douyin,
      "推荐:feed 游戏:103 聊天:101 音乐:102 二次元:104 舞蹈:105 文化:106 生活:107 运动:108 三角洲行动:103_1_1011032 王者荣耀:103_1_1010045 和平精英:103_1_1010032 无畏契约:103_1_1010017 英雄联盟:103_1_1010014 火影忍者手游:103_1_1010042 QQ飞车端游:103_1_1010146 金铲铲之战:103_1_1010055 CSGO:103_1_1010003 穿越火线:103_1_1010037");

    final String name,key,host;
    final String[] groups;
    final int icon;
    private final java.util.List<Category> extra=new java.util.ArrayList<>();
    int indexOf(Category category){
        for(int i=0;i<groups.length;i++)if(groups[i].split(":",2)[1].equals(category.id))return i;
        for(int i=0;i<extra.size();i++)if(extra.get(i).id.equals(category.id))return groups.length+i;
        extra.add(category);return groups.length+extra.size()-1;
    }
    Category category(int index){
        if(index>=groups.length)return extra.get(index-groups.length);
        String[] pair=groups[index].split(":",2);
        return new Category(pair[1],pair[0],"常用");
    }
    Site(String n,String k,String h,int i,String g){name=n;key=k;host=h;icon=i;groups=g.split(" ");}
    String label(){return Ui.tr(name);}
    String home(){return "https://"+host+"/";}
    boolean allows(Uri u){
        String domain=u.getHost(),root=key+".com";
        return "https".equals(u.getScheme())&&domain!=null&&(domain.equals(root)||domain.endsWith("."+root));
    }
    String directory(int tab,String search){return directory(tab,search,1);}
    String directory(int tab,String search,int page){
        if(!search.isEmpty()){
            String q=Uri.encode(search);
            if(this==B)return "https://search.bilibili.com/live?keyword="+q;
            if(this==Y)return home()+"search/?kw="+q;
            return "https://www.douyin.com/search/"+q+"?type=live";
        }
        String id=category(tab).id;
        if(this==B)return tab==0?"https://api.live.bilibili.com/room/v1/room/get_user_recommend?page="+page+"&page_size=36":home()+"p/eden/area-tags?parentAreaId="+id;
        if(this==Y)return home()+"gapi/rkc/directory/mixList/"+id+"/"+page;
        return id.equals("feed")?home():home()+"categorynew/4_"+id;
    }
    JSONArray parse(String data)throws JSONException{
        JSONArray results=new JSONArray();
        JSONObject obj=new JSONObject(data);
        JSONArray rows=this==B?obj.getJSONArray("data"):obj.getJSONObject("data").getJSONArray("rl");
        for(int i=0;i<rows.length();i++){
            JSONObject r=rows.optJSONObject(i);
            if(r==null)continue;
            String cover=r.optString(this==B?"system_cover":"rs16");
            if(cover.isEmpty())cover=r.optString("user_cover");
            results.put(new JSONObject().put("id",r.optString(this==B?"roomid":"rid"))
                .put("title",r.optString(this==B?"title":"rn")).put("author",r.optString(this==B?"uname":"nn")).put("cover",cover));
        }
        return results;
    }
}
