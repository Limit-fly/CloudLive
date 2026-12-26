package io.github.limitfly.cloudlive;

import android.app.Dialog;
import android.graphics.Typeface;
import android.graphics.drawable.ColorDrawable;
import android.text.*;
import android.view.*;
import android.widget.*;
import java.util.*;
import org.json.*;
import static io.github.limitfly.cloudlive.Ui.*;

final class CategoryPicker extends BaseAdapter {
    private final MainActivity app;
    private final Site site;
    private final Ui u;
    private final Dialog dialog;
    private final GridView grid;
    private final EditText input;
    private final TextView status,refresh;
    private final List<Category> matches=new ArrayList<>();
    private List<Category> items;
    private boolean busy,failed,searching,unavailable;
    private Web games;
    private int revision;
    private final List<Category> online=new ArrayList<>();

    CategoryPicker(MainActivity app){
        this.app=app;site=app.site;u=app.u;
        dialog=new LiveDialog(app);dialog.requestWindowFeature(Window.FEATURE_NO_TITLE);
        LinearLayout panel=u.box(true),header=u.box(false),search=u.box(false);
        panel.setBackground(u.bg(WHITE,20));
        int pad=u.dp(14);
        panel.setPadding(pad,pad,pad,pad);
        TextView title=u.label(site.label()+tr(" · 全部分类"),17,INK);
        title.setTypeface(Typeface.DEFAULT_BOLD);
        header.addView(title,share());
        header.addView(u.pill(tr("关闭"),false,dialog::dismiss));
        panel.addView(header,-1,u.dp(42));
        input=u.field(tr("输入分类名称或分区名筛选"));
        input.setImeOptions(android.view.inputmethod.EditorInfo.IME_ACTION_SEARCH);
        input.setOnEditorActionListener((v,id,event)->{
            android.view.inputmethod.InputMethodManager keyboard=app.getSystemService(android.view.inputmethod.InputMethodManager.class);
            keyboard.hideSoftInputFromWindow(input.getWindowToken(),0);return true;
        });
        search.addView(input,share());u.spacing(search,6);
        refresh=u.pill(tr("刷新"),true,this::sync);
        search.addView(refresh);panel.addView(search,-1,u.dp(38));
        status=u.label("",12,MUTED);panel.addView(status,-1,u.dp(32));
        grid=new GridView(app);grid.setNumColumns(GridView.AUTO_FIT);grid.setColumnWidth(u.dp(130));
        grid.setVerticalSpacing(u.dp(7));grid.setHorizontalSpacing(u.dp(7));
        grid.setStretchMode(GridView.STRETCH_COLUMN_WIDTH);
        grid.setVerticalScrollBarEnabled(false);grid.setSelector(new ColorDrawable(0));
        grid.setAdapter(this);
        grid.setOnItemClickListener((p,v,index,id)->{
            Category choice=matches.get(index);
            dialog.dismiss();app.openCategory(site.indexOf(choice));
        });
        panel.addView(grid,fill());
        dialog.setContentView(panel);
        Window window=dialog.getWindow();window.setBackgroundDrawable(new ColorDrawable(0));
        window.setSoftInputMode(WindowManager.LayoutParams.SOFT_INPUT_ADJUST_RESIZE|WindowManager.LayoutParams.SOFT_INPUT_STATE_ALWAYS_HIDDEN);
        dialog.setOnDismissListener(x->{
            revision++;
            if(games!=null)games.dispose();
        });
        dialog.show();
        android.util.DisplayMetrics screen=app.getResources().getDisplayMetrics();
        window.setLayout(Math.min(u.dp(780),screen.widthPixels-u.dp(24)),Math.min(u.dp(580),screen.heightPixels-u.dp(54)));
        items=app.categories.get(site);
        input.addTextChangedListener(new TextWatcher(){
            public void beforeTextChanged(CharSequence s,int start,int count,int after){}
            public void onTextChanged(CharSequence s,int start,int before,int count){}
            public void afterTextChanged(Editable s){search(s.toString().trim());}
        });
        if(items==null){
            items=new ArrayList<>();
            for(int i=0;i<site.groups.length;i++)items.add(site.category(i));
            sync();
        }else filter();
    }
    private void sync(){
        if(busy)return;
        busy=true;refresh.setEnabled(false);filter();
        new Thread(()->{
            try{
                List<Category> fresh=Category.download(site);
                app.runOnUiThread(()->finish(fresh));
            }catch(Exception e){
                android.util.Log.w("CloudLive",site.key+" category sync "+e.getClass().getSimpleName());
                app.runOnUiThread(()->finish(null));
            }
        },"CategorySync").start();
    }
    private void finish(List<Category> fresh){
        if(app.isDestroyed()||app.isFinishing())return;
        failed=fresh==null;
        if(!failed){
            items=fresh;app.categories.put(site,items);
            android.util.Log.i("CloudLive",site.key+" categories="+items.size());
        }
        if(!dialog.isShowing())return;
        busy=false;refresh.setEnabled(true);filter();
    }
    private void search(String word){
        int current=++revision;
        online.clear();unavailable=false;
        searching=site==Site.D&&!word.isEmpty();
        filter();
        if(searching)grid.postDelayed(()->lookup(word,current,0),420);
    }
    private void lookup(String word,int current,int attempt){
        if(current!=revision||!dialog.isShowing())return;
        if(attempt>36||games!=null&&games.dead){
            searching=false;unavailable=true;filter();return;
        }
        if(games==null){
            games=Directory.hidden(app,site,(FrameLayout)app.findViewById(android.R.id.content));
            games.loadUrl(site.home()+"categorynew/4_103");
        }
        games.js(games.script("gameSearch")+"("+JSONObject.quote(word)+")",raw->{
            if(current!=revision)return;
            try{
                JSONArray results=new JSONArray(raw);
                for(int i=0;i<results.length();i++){
                    JSONArray row=results.getJSONArray(i);
                    String key="103_"+row.getString(0)+"_"+row.getString(1);
                    if(key.matches("103_[0-9]+_[0-9]+"))online.add(new Category(key,row.getString(2),"游戏"));
                }
                android.util.Log.i("CloudLive","douyin game matches="+online.size());
                searching=false;filter();
            }catch(JSONException e){
                grid.postDelayed(()->lookup(word,current,attempt+1),350);
            }
        });
    }
    private void filter(){
        String query=input.getText().toString().trim().toLowerCase(Locale.ROOT);
        matches.clear();
        for(Category c:items){
            String key=c.name+" "+c.parent+" "+tr(c.name)+" "+tr(c.parent);
            if(key.toLowerCase(Locale.ROOT).contains(query))matches.add(c);
        }
        Set<String> seen=new HashSet<>();
        for(Category c:matches)seen.add(c.id);
        for(Category c:online)if(seen.add(c.id))matches.add(c);
        String count=matches.size()+(online.isEmpty()?" / "+items.size():"")+" "+tr("个分类");
        status.setText(busy?tr("正在同步分类…"):failed?tr("同步失败，点刷新重试"):matches.isEmpty()?tr("没有匹配的分类"):count);
        if(searching)status.setText(tr("正在搜索游戏…"));
        else if(unavailable)status.setText(tr("游戏搜索暂不可用")+" · "+count);
        notifyDataSetChanged();grid.setSelection(0);
    }
    public int getCount(){return matches.size();}
    public Category getItem(int index){return matches.get(index);}
    public long getItemId(int index){return index;}
    public View getView(int index,View old,ViewGroup parent){
        Category c=getItem(index);
        boolean selected=app.group>=0&&app.query.isEmpty()&&site.category(app.group).id.equals(c.id);
        LinearLayout tile=u.box(true);
        tile.setBackground(new android.graphics.drawable.RippleDrawable(android.content.res.ColorStateList.valueOf(PINK),u.bg(selected?PINK:BG,13),u.bg(WHITE,13)));
        tile.setPadding(u.dp(9),u.dp(4),u.dp(9),u.dp(4));
        TextView name=u.label(tr(c.name),13,selected?RED:INK);
        name.setTypeface(Typeface.DEFAULT_BOLD);name.setSingleLine(false);name.setMaxLines(2);
        tile.addView(name,-1,u.dp(36));
        String detail=c.live<0?tr(c.parent):c.live==0?tr("暂无直播"):c.live+" "+tr("个直播间");
        tile.addView(u.label(detail,11,MUTED),-1,u.dp(18));
        return tile;
    }
}
