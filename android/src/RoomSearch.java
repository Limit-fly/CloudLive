package io.github.limitfly.cloudlive;

import android.app.Dialog;
import android.widget.*;
import java.util.*;
import static io.github.limitfly.cloudlive.Ui.*;

final class RoomSearch {
    private static final String[] labels={"综合","直播间名","主播名"};
    int scope;
    private final Map<Site,LinkedHashMap<String,Room>> cache=new EnumMap<>(Site.class);
    private final Map<Site,Long> started=new EnumMap<>(Site.class);

    void remember(Site site,List<Room> rooms){
        long now=android.os.SystemClock.elapsedRealtime();
        if(now-started.getOrDefault(site,-120000L)>=120000){
            cache.put(site,new LinkedHashMap<>());started.put(site,now);
        }
        LinkedHashMap<String,Room> rows=cache.get(site);
        for(Room r:rooms)if(!r.offline&&!r.id.isEmpty()){
            rows.put(r.id,r);
            if(rows.size()>450)rows.remove(rows.keySet().iterator().next());
        }
    }
    boolean match(Room r,String word){
        String q=word.toLowerCase(Locale.ROOT);
        return scope!=2&&r.title.toLowerCase(Locale.ROOT).contains(q)
            ||scope!=1&&r.author.toLowerCase(Locale.ROOT).contains(q);
    }
    List<Room> local(Site site,String word){
        remember(site,Collections.emptyList());
        List<Room> rows=new ArrayList<>();
        for(Room r:cache.get(site).values())if(match(r,word))rows.add(r);
        return rows;
    }
    TextView selector(MainActivity app,EditText field,Runnable submit){
        Ui u=app.u;
        String initial=field.getHint().toString();
        TextView control=u.pill("",true,()->{});
        Runnable refresh=()->{
            control.setText(tr(labels[scope])+" ⌄");
            field.setHint(scope==0?initial:tr(labels[scope]));
        };
        refresh.run();
        control.setContentDescription(tr("搜索范围"));
        control.setOnClickListener(v->{
            app.hideKeyboard();
            LinearLayout body=u.box(true);u.spacing(body,6);
            Dialog dialog=u.dialog(tr("搜索范围"),body);
            for(int i=0;i<labels.length;i++){
                final int next=i;
                body.addView(u.pill(tr(labels[i]),scope==i,()->{
                    dialog.dismiss();scope=next;refresh.run();
                    if(!field.getText().toString().trim().isEmpty())submit.run();
                }),-1,u.dp(40));
            }
        });
        return control;
    }
}
