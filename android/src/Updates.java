package io.github.limitfly.cloudlive;

import android.app.*;
import android.content.*;
import android.content.pm.*;
import android.net.Uri;
import android.provider.Settings;
import android.widget.*;
import java.io.*;
import java.net.*;
import java.security.MessageDigest;
import java.util.Arrays;
import org.json.*;

final class Updates {
    private final MainActivity app;
    private final PackageInfo installed;
    private boolean busy,permission;
    private String version;
    private JSONObject asset;
    Updates(MainActivity a){
        app=a;
        try{installed=a.getPackageManager().getPackageInfo(a.getPackageName(),PackageManager.GET_SIGNATURES);}
        catch(Exception e){throw new IllegalStateException(e);}
    }
    static HttpURLConnection get(String url)throws IOException{
        for(int hops=0;hops<5;hops++){
            URL u=new URL(url);
            if(!"https".equals(u.getProtocol())||!Arrays.asList("api.github.com","github.com",
                "release-assets.githubusercontent.com","objects.githubusercontent.com").contains(u.getHost()))throw new IOException();
            HttpURLConnection c=(HttpURLConnection)u.openConnection();
            c.setInstanceFollowRedirects(false);c.setConnectTimeout(10000);c.setReadTimeout(18000);
            c.setRequestProperty("User-Agent","CloudLive-Android");
            int status=c.getResponseCode();
            if(status==200)return c;
            String location=c.getHeaderField("Location");c.disconnect();
            if(status<300||status>=400||location==null)throw new IOException();
            url=location;
        }
        throw new IOException();
    }
    private boolean valid(){return !app.isDestroyed()&&!app.isFinishing()&&!app.stopped;}
    private void note(String msg){if(valid())Toast.makeText(app,msg,Toast.LENGTH_LONG).show();}
    String currentVersion(){return installed.versionName;}
    void check(boolean manual){
        if(busy){if(manual)note(Ui.tr("正在检查或下载更新"));return;}
        busy=true;
        if(manual)note(Ui.tr("云上直播 Android v")+installed.versionName+Ui.tr(" · 正在检查更新"));
        new Thread(()->{
            try{
                HttpURLConnection c=get("https://api.github.com/repos/"+ReleasePolicy.REPO+"/releases?per_page=50");
                JSONArray releases;
                try(InputStream in=c.getInputStream()){releases=new JSONArray(Web.read(in));}finally{c.disconnect();}
                String latest=installed.versionName;
                JSONObject best=null;
                for(int i=0;i<releases.length();i++){
                    JSONObject r=releases.getJSONObject(i);
                    String tag=r.optString("tag_name");
                    String v=ReleasePolicy.newer(tag,r.optBoolean("draft"),r.optBoolean("prerelease"),latest);
                    if(v==null)continue;
                    JSONArray files=r.getJSONArray("assets");
                    for(int j=0;j<files.length();j++){
                        JSONObject item=files.getJSONObject(j);
                        if(ReleasePolicy.accepts(tag,item.optString("name"),item.optString("state"),
                            item.optString("digest"),item.optLong("size"),item.optString("browser_download_url"))){
                            latest=v;best=item;break;
                        }
                    }
                }
                String next=latest;JSONObject file=best;
                android.util.Log.i("CloudLive","Android release check complete, upgrade="+(file!=null));
                app.runOnUiThread(()->{
                    busy=false;if(!valid())return;
                    if(file==null){if(manual)note(Ui.tr("当前已是最新 Android 版本 v")+installed.versionName);return;}
                    asset=file;version=next;
                    LinearLayout box=app.u.box(true);Dialog d=app.u.dialog(Ui.tr("新版本 v")+version,box);
                    box.addView(app.u.label(Ui.tr("保留登录、历史和设置，安装由系统确认"),14,Ui.MUTED));
                    box.addView(app.u.pill(Ui.tr("下载并更新"),true,()->{d.dismiss();download();}));
                    box.addView(app.u.pill(Ui.tr("稍后再说"),false,d::dismiss));
                });
            }catch(Exception e){android.util.Log.i("CloudLive","Android release check failed: "+e.getClass().getSimpleName());app.runOnUiThread(()->{busy=false;if(manual)note(Ui.tr("无法连接 GitHub，请稍后重试"));});}
        },"Android-releases").start();
    }
    void download(){
        if(busy)return;
        busy=true;note(Ui.tr("正在下载并校验安装包"));
        new Thread(()->{
            File part=new File(app.getCacheDir(),"update.part");
            try{
                HttpURLConnection c=get(asset.getString("browser_download_url"));
                try(InputStream in=c.getInputStream();FileOutputStream out=new FileOutputStream(part)){
                    byte[] data=new byte[16384];int n;long total=0;
                    while((n=in.read(data))!=-1){
                        total+=n;if(total>asset.getLong("size"))throw new IOException();
                        out.write(data,0,n);
                    }
                }finally{c.disconnect();}
                File apk=UpdateFile.apk(app);
                if(!part.renameTo(apk))throw new IOException();
                verify(apk);
                app.runOnUiThread(()->{busy=false;if(valid())install();});
            }catch(Exception e){
                part.delete();
                app.runOnUiThread(()->{busy=false;note(Ui.tr("下载或校验失败，已停止安装"));});
            }
        },"Android-download").start();
    }
    private void verify(File apk)throws Exception{
        if(apk.length()!=asset.getLong("size"))throw new IOException();
        MessageDigest sha=MessageDigest.getInstance("SHA-256");
        try(FileInputStream in=new FileInputStream(apk)){
            byte[] data=new byte[16384];int n;while((n=in.read(data))!=-1)sha.update(data,0,n);
        }
        StringBuilder digest=new StringBuilder("sha256:");
        for(byte b:sha.digest())digest.append(String.format(java.util.Locale.ROOT,"%02x",b&255));
        PackageInfo candidate=app.getPackageManager().getPackageArchiveInfo(apk.getPath(),PackageManager.GET_SIGNATURES);
        if(!digest.toString().equals(asset.getString("digest"))||candidate==null||
            !installed.packageName.equals(candidate.packageName)||candidate.versionCode<=installed.versionCode||
            !version.equals(candidate.versionName)||candidate.signatures==null||candidate.signatures.length!=1||
            !Arrays.equals(installed.signatures,candidate.signatures))throw new IOException();
    }
    void resume(){
        if(!permission)return;permission=false;
        if(app.getPackageManager().canRequestPackageInstalls())install();
        else note(Ui.tr("未允许安装，已取消更新"));
    }
    private void install(){
        try{
            if(!app.getPackageManager().canRequestPackageInstalls()){
                permission=true;
                app.startActivity(new Intent(Settings.ACTION_MANAGE_UNKNOWN_APP_SOURCES,Uri.parse("package:"+app.getPackageName())));
                return;
            }
            app.startActivity(new Intent(Intent.ACTION_VIEW).setDataAndType(UpdateFile.URI,"application/vnd.android.package-archive")
                .addFlags(Intent.FLAG_GRANT_READ_URI_PERMISSION));
        }catch(Exception e){permission=false;note(Ui.tr("无法打开系统安装界面，请检查安装权限"));}
    }
}
