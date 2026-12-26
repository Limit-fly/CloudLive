package io.github.limitfly.cloudlive;

import android.os.Bundle;

// Restore navigation only. WebViews, dialogs and purchase actions never enter the snapshot.
final class PlaybackState {
    static Bundle save(MainActivity app){
        Bundle state=new Bundle();
        state.putString("site",app.site.key);
        state.putBoolean("multi",app.multi);
        state.putBoolean("picking",app.picking);
        state.putBoolean("full",app.full);
        for(Site s:Site.values()){
            Bundle tab=new Bundle();
            Room r=app.current.get(s);
            if(r!=null){
                tab.putString("room",r.id);
                tab.putString("title",r.title);
                tab.putString("author",r.author);
                tab.putBoolean("included",app.included.contains(s));
            }
            int group=app.selected.getOrDefault(s,-2);
            if(group<0)tab.putInt("group",group);
            else{
                // Extra category indices are allocated dynamically and can change on restart.
                Category c=s.category(group);
                tab.putStringArray("category",new String[]{c.id,c.name,c.parent});
            }
            state.putBundle(s.key,tab);
        }
        return state;
    }

    static void restore(MainActivity app,Bundle state){
        if(state==null)return;
        for(Site s:Site.values()){
            if(s.key.equals(state.getString("site")))app.site=s;
            Bundle tab=state.getBundle(s.key);
            if(tab==null)continue;
            String id=tab.getString("room","");
            if(id.matches("[0-9]{1,20}")){
                app.current.put(s,new Room(s,id,tab.getString("title",""),tab.getString("author",""),""));
                if(tab.getBoolean("included"))app.included.add(s);
            }
            String[] c=tab.getStringArray("category");
            int group=c!=null&&c.length==3?s.indexOf(new Category(c[0],c[1],c[2])):
                    (tab.getInt("group",-2)==-1?-1:-2);
            app.selected.put(s,group);
        }
        app.group=app.selected.getOrDefault(app.site,-2);
        app.multi=state.getBoolean("multi");
        app.picking=!app.multi&&state.getBoolean("picking");
        app.full=state.getBoolean("full")&&(app.multi?!app.included.isEmpty():app.current.containsKey(app.site));
    }
}
