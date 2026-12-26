package io.github.limitfly.cloudlive;

import android.view.*;
import android.widget.*;
import java.util.*;
import org.json.*;
import static io.github.limitfly.cloudlive.Ui.*;

final class CatalogPager {
    private final Directory d;
    private final int group;
    private final String search;
    private final boolean api;
    private final List<Room> rooms=new ArrayList<>();
    private final List<Room> shown=new ArrayList<>();
    private final Set<String> ids=new HashSet<>();
    private final TextView more;
    private String extract;
    private int page,token;
    private boolean loading,automatic=true;

    CatalogPager(Directory directory,int group,String search){
        d=directory;this.group=group;this.search=search;
        api=search.isEmpty()&&(d.site==Site.Y||d.site==Site.B&&group==0);
        more=d.u.pill("",false,()->load());
        more.setVisibility(View.GONE);
        more.setMinHeight(0);more.setTextSize(12);
    }
    void start(){
        d.pane.addView(more,new FrameLayout.LayoutParams(-1,d.u.dp(30),Gravity.BOTTOM));
        d.grid.setOnScrollListener(new AbsListView.OnScrollListener(){
            public void onScrollStateChanged(AbsListView view,int state){}
            public void onScroll(AbsListView view,int first,int visible,int total){
                if(automatic&&!loading&&first>0&&first+visible>=total-3)load();
            }
        });
        List<Room> cached=api?d.app.firstPages.get(d.site.directory(group,search)):null;
        if(cached!=null){
            rooms.addAll(cached);
            for(Room room:rooms)ids.add(room.id);
            page=1;loading=true;finish(++token,false);
        }else load();
    }
    private void load(){
        if(d.closed||loading)return;
        loading=true;int request=++token;
        more.setText(tr("加载中…"));
        if(api||d.reader==null||d.reader.dead){
            Web web=d.reader=d.hidden();
            String module=search.isEmpty()?"catalog":"search";
            extract=api?"document.body?.innerText":web.script(module).replace("CLOUD_PLATFORM_ADAPTER",web.script(d.site.key+"-"+module));
            web.failed=()->finish(request,false);
            web.loadUrl(d.site.directory(group,search,page+1));
        }else advance();
        d.pane.postDelayed(()->poll(request,0,rooms.size()),180);
        d.pane.postDelayed(()->finish(request,false),20000);
    }
    private void advance(){
        d.reader.js(d.reader.script("advance"),null);
    }
    private boolean active(int request){return !d.closed&&loading&&token==request;}
    private void poll(int request,int attempt,int start){
        if(!active(request))return;
        d.reader.js(extract,raw->{
            if(!active(request))return;
            try{
                String data=Web.decode(raw);
                JSONArray rows=api?d.site.parse(data):new JSONArray(data);
                for(Room room:Room.list(d.site,rows))if(ids.add(room.id))rooms.add(room);
                if(api){
                    page++;
                    if(page==1&&!rooms.isEmpty())
                        d.app.firstPages.put(d.site.directory(group,search),new ArrayList<>(rooms));
                    finish(request,rows.length()==0);
                    return;
                }
                if(rooms.size()-start>=20||rooms.size()>start&&attempt>=5){
                    finish(request,false);return;
                }
                if(rows.length()>0&&attempt%3==1)advance();
            }catch(JSONException ignored){}
            if(attempt>=(start==0?32:14)){finish(request,false);return;}
            d.pane.postDelayed(()->poll(request,attempt+1,start),attempt<5?240:500);
        });
    }
    private void finish(int request,boolean end){
        if(!active(request))return;
        if(api&&d.reader!=null&&!d.reader.dead)d.reader.dispose();
        int before=shown.size();
        shown.addAll(rooms.subList(before,rooms.size()));
        automatic=rooms.size()>before&&!end;
        android.util.Log.i("CloudLive",d.site.key+" catalog group="+group+" page="+page+" unique="+rooms.size()+" added="+(rooms.size()-before));
        if(rooms.isEmpty()){
            d.status.setText(tr("没有获取到直播间，点此重试\n也可登录平台或直接搜索房间号"));
            if(!d.reader.dead)d.reader.dispose();
        }else{
            if(before==0){
                FrameLayout.LayoutParams layout=(FrameLayout.LayoutParams)d.grid.getLayoutParams();
                layout.bottomMargin=d.u.dp(30);d.grid.setLayoutParams(layout);
                more.setVisibility(View.VISIBLE);
                d.show(shown);
            }else if(before<rooms.size()){
                ((BaseAdapter)d.grid.getAdapter()).notifyDataSetChanged();
            }
            more.setText(tr("已加载")+" "+rooms.size()+"   ·   "+tr(end?"已显示全部":automatic?"加载更多":"继续查找"));
            more.setEnabled(!end);
        }
        loading=false;
    }
}
