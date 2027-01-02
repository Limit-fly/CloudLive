package io.github.limitfly.cloudlive;

import android.app.*;
import android.os.*;
import android.view.*;
import android.view.inputmethod.*;
import android.content.*;
import android.content.res.Configuration;
import android.widget.*;
import android.webkit.CookieManager;
import java.util.*;
import static io.github.limitfly.cloudlive.Ui.*;

public final class MainActivity extends Activity {
    Ui u;
    SharedPreferences prefs;
    LinearLayout root;
    final Map<Site,Room> current=new EnumMap<>(Site.class);
    final Set<Site> included=EnumSet.noneOf(Site.class);
    final LinkedHashMap<String,List<Room>> firstPages=new LinkedHashMap<String,List<Room>>(){
        protected boolean removeEldestEntry(Map.Entry<String,List<Room>> entry){return size()>8;}
    };
    final List<Player> players=new ArrayList<>();
    Site site=Site.B;
    boolean multi,picking,full,stopped;
    final RoomSearch search=new RoomSearch();
    String query="";
    int group=-2;
    final Map<Site,Integer> selected=new EnumMap<>(Site.class);
    final Map<Site,String> names=new EnumMap<>(Site.class);
    Updates updates;
    final Map<Site,List<Category>> categories=new EnumMap<>(Site.class);
    Directory directory;
    AccountPanel accountPanel;

    @Override public void onCreate(Bundle b){
        super.onCreate(b);prefs=getSharedPreferences("cloud",MODE_PRIVATE);u=new Ui(this);
        root=u.box(true);root.setBackgroundColor(BG);
        if(Build.VERSION.SDK_INT>=35)root.setOnApplyWindowInsetsListener((v,in)->{
            v.setPadding(in.getSystemWindowInsetLeft(),in.getSystemWindowInsetTop(),in.getSystemWindowInsetRight(),in.getSystemWindowInsetBottom());
            return in;
        });
        if(b!=null)PlaybackState.restore(this,b.getBundle("playback"));
        setContentView(root);render();updates=new Updates(this);updates.check(false);
    }
    @Override protected void onSaveInstanceState(Bundle out){
        super.onSaveInstanceState(out);
        out.putBundle("playback",PlaybackState.save(this));
    }
    @Override public boolean dispatchKeyEvent(KeyEvent event){
        return LiveDialog.controller(event)||super.dispatchKeyEvent(event);
    }
    @Override public boolean dispatchGenericMotionEvent(MotionEvent event){
        return LiveDialog.controller(event)||super.dispatchGenericMotionEvent(event);
    }
    boolean wide(){return getResources().getConfiguration().orientation==2;}
    void hideKeyboard(){
        ((InputMethodManager)getSystemService(INPUT_METHOD_SERVICE)).hideSoftInputFromWindow(root.getWindowToken(),0);
    }
    void reset(){
        if(directory!=null){directory.close();directory=null;}
        if(accountPanel!=null){accountPanel.dialog.dismiss();accountPanel=null;}
        for(Player p:players)p.close();
        players.clear();root.removeAllViews();getWindow().clearFlags(WindowManager.LayoutParams.FLAG_KEEP_SCREEN_ON);
    }
    void tab(Site s){
        multi=s==null;picking=false;full=false;
        if(s!=null)site=s;
        group=selected.getOrDefault(site,-2);query="";render();
        checkRestored();
    }
    void checkRestored(){
        if(stopped||multi||players.size()!=1)return;
        Player p=players.get(0);
        p.statusCheck=RoomStatus.check(p);
    }
    void offline(Player p,long start){
        if(stopped||multi||site!=p.room.site||current.get(site)!=p.room||
            players.size()!=1||players.get(0)!=p||p.web.dead)return;
        android.util.Log.i("CloudLive",site.key+" room.offline ms="+(SystemClock.elapsedRealtime()-start));
        selected.put(site,-2);
        select(site);
    }
    void choose(Room r){
        if(stopped||multi||r.site!=site)return;
        hideKeyboard();current.put(site,r);included.add(site);
        if(picking){picking=false;multi=true;}
        render();
    }
    void select(Site s){
        site=s;current.remove(s);included.remove(s);picking=multi;multi=false;full=false;
        group=selected.getOrDefault(site,-2);query="";render();
    }
    void toggleFull(){
        full=!full;
        getWindow().getDecorView().setSystemUiVisibility(full?View.SYSTEM_UI_FLAG_IMMERSIVE_STICKY|View.SYSTEM_UI_FLAG_FULLSCREEN|View.SYSTEM_UI_FLAG_HIDE_NAVIGATION:View.SYSTEM_UI_FLAG_LIGHT_STATUS_BAR);
        for(int i=0;i<root.getChildCount()-1;i++)root.getChildAt(i).setVisibility(full?View.GONE:View.VISIBLE);
        for(Player p:players)p.immersive(full);
    }
    void render(){
        if(stopped)return;
        reset();
        getWindow().getDecorView().setSystemUiVisibility(full?View.SYSTEM_UI_FLAG_IMMERSIVE_STICKY|View.SYSTEM_UI_FLAG_FULLSCREEN|View.SYSTEM_UI_FLAG_HIDE_NAVIGATION:View.SYSTEM_UI_FLAG_LIGHT_STATUS_BAR);
        {
            LinearLayout tabs=u.box(false);tabs.setBackgroundColor(WHITE);
            boolean compact=getResources().getDisplayMetrics().widthPixels<u.dp(612);
            tabs.setGravity(Gravity.CENTER);tabs.setPadding(u.dp(8),u.dp(4),u.dp(8),u.dp(4));u.spacing(tabs,compact?4:10);
            for(Site s:Site.values())u.platformTab(tabs,s,!multi&&site==s,compact,()->tab(s));
            u.platformTab(tabs,null,multi,compact,()->tab(null));
            FrameLayout header=new FrameLayout(this);header.setBackgroundColor(WHITE);
            int side=u.dp(compact?44:84);
            FrameLayout.LayoutParams layout=new FrameLayout.LayoutParams(-1,-1);
            layout.rightMargin=side;
            if(getResources().getDisplayMetrics().widthPixels>=u.dp(720))layout.leftMargin=side;
            header.addView(tabs,layout);
            TextView settings=u.pill(compact?"⚙":Ui.tr("设置"),false,()->Preferences.open(this));
            settings.setTextSize(compact?21:14);
            settings.setContentDescription(Ui.tr("设置"));
            settings.setPadding(0,0,0,0);
            FrameLayout.LayoutParams edge=new FrameLayout.LayoutParams(side-u.dp(6),u.dp(36),Gravity.RIGHT|Gravity.CENTER_VERTICAL);
            edge.rightMargin=u.dp(5);header.addView(settings,edge);
            root.addView(header,-1,u.dp(compact?56:44));
        }
        if(!multi&&!current.containsKey(site)){browse();return;}
        if(multi){
            LinearLayout bar=u.box(false);bar.setGravity(Gravity.CENTER);u.spacing(bar,8);
            for(Site s:Site.values()){
                boolean active=included.contains(s);
                bar.addView(u.pill((current.containsKey(s)?(active?"✓ ":"○ "):"＋ ")+s.label(),active,()->{
                    if(!current.containsKey(s)){select(s);return;}
                    if(!included.remove(s))included.add(s);render();
                }),u.tabWidth(3,16));
            }
            root.addView(bar,-1,u.dp(36));
        }
        if(full)for(int i=0;i<root.getChildCount();i++)root.getChildAt(i).setVisibility(View.GONE);
        if(multi&&included.isEmpty()){
            TextView empty=u.label(Ui.tr("点上方平台选择直播间\n支持同时观看 1 至 3 路"),16,MUTED);
            empty.setSingleLine(false);empty.setGravity(Gravity.CENTER);root.addView(empty,fill());return;
        }
        LinearLayout stage=u.box(!wide());root.addView(stage,fill());
        getWindow().addFlags(WindowManager.LayoutParams.FLAG_KEEP_SCREEN_ON);
        LinearLayout column=null;
        for(Site s:Site.values())if(multi?included.contains(s):site==s){
            Player p=new Player(this,current.get(s));players.add(p);
            if(multi&&wide()&&included.size()==3){
                if(players.size()==1)stage.addView(p.view,new LinearLayout.LayoutParams(0,-1,1.6f));
                else{
                    if(column==null){column=u.box(true);stage.addView(column,share());}
                    column.addView(p.view,fill());
                }
            }else stage.addView(p.view,wide()?share():fill());
        }
    }
    void refreshAccount(){
        names.remove(site);firstPages.clear();render();
        if(!multi&&!players.isEmpty()){
            Player player=players.get(0);
            if(player.identity==null)player.identity=Directory.identify(this,site,player.picture,player::tools);
        }
    }
    void account(){
        hideKeyboard();
        if(!names.containsKey(site)){accountPanel=new AccountPanel(this);return;}
        LinearLayout box=u.box(true);
        Dialog d=u.dialog(site.label()+Ui.tr(" · 已登录"),box);
        TextView nick=u.label(names.get(site),17,INK);nick.setSingleLine(false);
        box.addView(nick);
        box.addView(u.pill(Ui.tr("刷新登录状态"),true,()->{
            d.dismiss();refreshAccount();
        }));
        box.addView(u.pill(Ui.tr("关闭"),false,d::dismiss));
    }
    void openCategory(int index){
        query="";group=index;firstPages.remove(site.directory(index,query));render();
    }
    void browse(){
        if(query.isEmpty())selected.put(site,group);
        LinearLayout row=u.box(false);row.setBackgroundColor(WHITE);row.setPadding(u.dp(12),u.dp(4),u.dp(8),u.dp(4));u.spacing(row,6);
        EditText input=u.field(picking?Ui.tr("选择多屏房间"):Ui.tr("主播、直播间或房间号"));
        input.setText(query);input.setImeOptions(EditorInfo.IME_ACTION_SEARCH);
        Runnable find=()->{
            hideKeyboard();query=input.getText().toString().trim();group=0;
            if(search.scope==0&&query.matches("[0-9]{1,20}"))choose(new Room(site,query,"","",""));else render();
        };
        input.setOnEditorActionListener((v,id,e)->{find.run();return true;});
        boolean tight=getResources().getDisplayMetrics().widthPixels<u.dp(480);
        if(tight)input.setHint(Ui.tr("搜索"));
        row.addView(search.selector(this,input,find));
        if(tight)row.addView(input,new LinearLayout.LayoutParams(0,-1,1));
        else row.addView(input,u.dp(204),-1);
        row.addView(u.pill(Ui.tr("搜索"),true,find));
        if(!tight)row.addView(new View(this),share());
        TextView account=u.pill(names.getOrDefault(site,Ui.tr("登录")),false,this::account);
        account.setMaxWidth(u.dp(tight?62:94));row.addView(account);
        root.addView(row,-1,u.dp(42));
        LinearLayout groups=u.box(false);groups.setPadding(u.dp(12),u.dp(8),u.dp(12),u.dp(4));
        groups.addView(u.pill(Ui.tr("关注"),group==-2,()->{query="";group=-2;render();}));
        groups.addView(u.pill(group==-1?Ui.tr("清空历史"):Ui.tr("历史"),group==-1,()->{
            if(group!=-1){query="";group=-1;render();return;}
            LinearLayout body=u.box(true);Dialog d=u.dialog(Ui.tr("清空")+site.label()+Ui.tr("观看记录？"),body);
            body.addView(u.pill(Ui.tr("确认清空"),true,()->{prefs.edit().remove("recent"+site.key).apply();d.dismiss();render();}));
            body.addView(u.pill(Ui.tr("取消"),false,d::dismiss));
        }));
        groups.addView(u.pill(Ui.tr("全部分类"),false,()->new CategoryPicker(this)));
        boolean extra=group>=site.groups.length&&query.isEmpty();
        if(extra)groups.addView(u.pill(Ui.tr(site.category(group).name),true,()->openCategory(group)));
        for(int i=0;i<site.groups.length;i++){
            final int index=i;
            groups.addView(u.pill(Ui.tr(site.groups[i].split(":")[0]),group==i&&query.isEmpty(),()->{
                openCategory(index);
            }));
        }
        HorizontalScrollView rail=u.rail(groups);
        root.addView(rail,-1,u.dp(46));
        if(group>=0&&query.isEmpty()){
            View active=groups.getChildAt(extra?3:group+3);
            rail.post(()->rail.scrollTo(Math.max(0,active.getRight()+u.dp(12)-rail.getWidth()),0));
        }
        FrameLayout pane=new FrameLayout(this);root.addView(pane,fill());
        directory=new Directory(this,pane,site);directory.load(group,query);directory.identify(account);
    }
    @Override public void onBackPressed(){
        if(full)toggleFull();
        else if(multi)tab(site);
        else if(current.containsKey(site))select(site);
        else if(picking)tab(null);
        else if(!query.isEmpty()||group!=-2){query="";group=-2;render();}
        else super.onBackPressed();
    }
    @Override public void onConfigurationChanged(Configuration config){
        super.onConfigurationChanged(config);if(accountPanel!=null&&accountPanel.dialog.isShowing())accountPanel.size();else render();
    }
    @Override public void onStop(){
        stopped=true;CookieManager.getInstance().flush();reset();super.onStop();
    }
    @Override public void onResume(){super.onResume();if(updates!=null)updates.resume();}
    @Override public void onStart(){
        Ui.load(this);
        super.onStart();if(stopped){stopped=false;render();}
        checkRestored();
    }
    @Override public void onDestroy(){reset();super.onDestroy();}
}
