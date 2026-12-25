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
    final Map<String,List<Room>> catalogs=new LinkedHashMap<String,List<Room>>(){
        protected boolean removeEldestEntry(Map.Entry<String,List<Room>> item){return size()>12;}
    };
    final List<Player> players=new ArrayList<>();
    Site site=Site.B;
    boolean multi,picking,full,login,stopped;
    String query="";
    int group;
    Directory directory;
    Web auth;

    @Override public void onCreate(Bundle b){
        super.onCreate(b);u=new Ui(this);prefs=getSharedPreferences("cloud",MODE_PRIVATE);
        root=u.box(true);root.setBackgroundColor(BG);
        if(Build.VERSION.SDK_INT>=35)root.setOnApplyWindowInsetsListener((v,in)->{
            v.setPadding(in.getSystemWindowInsetLeft(),in.getSystemWindowInsetTop(),in.getSystemWindowInsetRight(),in.getSystemWindowInsetBottom());
            return in;
        });
        setContentView(root);render();
    }
    boolean wide(){return getResources().getConfiguration().orientation==2;}
    void hideKeyboard(){
        ((InputMethodManager)getSystemService(INPUT_METHOD_SERVICE)).hideSoftInputFromWindow(root.getWindowToken(),0);
    }
    void reset(){
        if(directory!=null){directory.close();directory=null;}
        if(auth!=null){auth.dispose();auth=null;}
        for(Player p:players)p.close();
        players.clear();root.removeAllViews();getWindow().clearFlags(WindowManager.LayoutParams.FLAG_KEEP_SCREEN_ON);
    }
    void tab(Site s){
        multi=s==null;picking=false;login=full=false;
        if(s!=null)site=s;
        group=0;query="";render();
    }
    void choose(Room r){
        hideKeyboard();current.put(site,r);included.add(site);
        if(picking){picking=false;multi=true;}
        render();
    }
    void select(Site s){
        site=s;current.remove(s);included.remove(s);picking=multi;multi=false;full=false;
        group=0;query="";render();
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
        if(login){
            LinearLayout bar=u.box(false);
            bar.addView(u.pill("‹ 返回",true,()->{CookieManager.getInstance().flush();login=false;catalogs.clear();render();}));
            bar.addView(u.label("  "+site.name+"官网  ·  可双指缩放登录",13,INK));
            root.addView(bar,-1,u.dp(48));
            auth=new Web(this,site,true);root.addView(auth,fill());
            auth.loadUrl(current.containsKey(site)?current.get(site).url():site.home());return;
        }
        {
            LinearLayout tabs=u.box(false);tabs.setBackgroundColor(WHITE);
            tabs.setPadding(u.dp(6),u.dp(5),u.dp(6),u.dp(5));
            for(Site s:Site.values()){
                TextView tab=u.pill(s.name,!multi&&site==s,()->tab(s));
                u.logo(tab,s.icon);tab.setPadding(u.dp(3),0,u.dp(3),0);
                tabs.addView(tab,share());
            }
            TextView all=u.pill("多屏同看",multi,()->tab(null));all.setPadding(0,0,0,0);tabs.addView(all,share());
            root.addView(tabs,-1,u.dp(52));
        }
        if(!multi&&!current.containsKey(site)){browse();return;}
        if(multi){
            LinearLayout bar=u.box(false);
            for(Site s:Site.values()){
                boolean active=included.contains(s);
                bar.addView(u.pill((current.containsKey(s)?(active?"✓ ":"○ "):"＋ ")+s.name,active,()->{
                    if(!current.containsKey(s)){select(s);return;}
                    if(!included.remove(s))included.add(s);render();
                }),share());
            }
            root.addView(bar,-1,u.dp(44));
        }
        if(full)for(int i=0;i<root.getChildCount();i++)root.getChildAt(i).setVisibility(View.GONE);
        if(multi&&included.isEmpty()){
            TextView empty=u.label("点上方平台选择直播间\n支持同时观看 1 至 3 路",16,MUTED);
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
    void browse(){
        LinearLayout row=u.box(false);row.setBackgroundColor(WHITE);row.setPadding(u.dp(10),0,u.dp(4),0);
        EditText input=u.field(picking?"选择多屏房间":"主播、直播间或房间号");
        input.setText(query);input.setImeOptions(EditorInfo.IME_ACTION_SEARCH);
        Runnable find=()->{
            hideKeyboard();query=input.getText().toString().trim();group=0;
            if(query.matches("[0-9]{1,20}"))choose(new Room(site,query,"","",""));else render();
        };
        input.setOnEditorActionListener((v,id,e)->{find.run();return true;});
        row.addView(input,share());row.addView(u.pill("搜索",true,find));
        row.addView(u.pill("登录",false,()->{login=true;render();}));
        root.addView(row,-1,u.dp(44));
        LinearLayout groups=u.box(false);groups.setPadding(u.dp(8),u.dp(5),u.dp(8),u.dp(5));
        groups.addView(u.pill(group==-1?"清空历史":"历史",group==-1,()->{
            if(group!=-1){query="";group=-1;render();return;}
            LinearLayout body=u.box(true);Dialog d=u.dialog("清空"+site.name+"观看记录？",body);
            body.addView(u.pill("确认清空",true,()->{prefs.edit().remove("recent"+site.key).apply();d.dismiss();render();}));
            body.addView(u.pill("取消",false,d::dismiss));
        }));
        for(int i=0;i<site.groups.length;i++){
            final int index=i;
            groups.addView(u.pill(site.groups[i].split(":")[0],group==i&&query.isEmpty(),()->{
                query="";group=index;catalogs.remove(site.directory(group,query));render();
            }));
        }
        root.addView(u.rail(groups),-1,u.dp(50));
        FrameLayout pane=new FrameLayout(this);root.addView(pane,fill());
        directory=new Directory(this,pane,site);directory.load(group,query);
    }
    @Override public void onBackPressed(){
        if(login){login=false;render();}
        else if(full)toggleFull();
        else if(multi)tab(site);
        else if(current.containsKey(site))select(site);
        else if(picking)tab(null);
        else if(!query.isEmpty()||group!=0){query="";group=0;render();}
        else super.onBackPressed();
    }
    @Override public void onConfigurationChanged(Configuration config){
        super.onConfigurationChanged(config);if(!login)render();
    }
    @Override public void onStop(){
        stopped=true;CookieManager.getInstance().flush();reset();super.onStop();
    }
    @Override public void onStart(){
        super.onStart();if(stopped){stopped=false;render();}
    }
    @Override public void onDestroy(){reset();super.onDestroy();}
}
