package io.github.limitfly.cloudlive;

import android.webkit.*;
import android.net.Uri;
import android.content.Context;
import java.io.*;
import java.util.*;
import org.json.*;

final class Web extends WebView {
    static final String UA="Mozilla/5.0 (Windows NT 10.0; Win64; x64) AppleWebKit/537.36 (KHTML, like Gecko) Chrome/142.0.0.0 Safari/537.36";
    static final Map<String,String> assets=new HashMap<>();
    boolean dead;
    String checkoutHost;
    Runnable ready,failed,cover;
    final Site site;
    Web(Context ctx,Site site,boolean interact){
        super(ctx);
        this.site=site;
        WebSettings settings=getSettings();
        settings.setJavaScriptEnabled(true);
        settings.setDomStorageEnabled(true);
        settings.setAllowFileAccess(false);
        settings.setAllowContentAccess(false);
        settings.setMediaPlaybackRequiresUserGesture(false);
        settings.setMixedContentMode(WebSettings.MIXED_CONTENT_NEVER_ALLOW);
        settings.setUserAgentString(UA);
        settings.setUseWideViewPort(true);
        settings.setLoadWithOverviewMode(true);
        settings.setBuiltInZoomControls(interact);
        settings.setDisplayZoomControls(false);
        setHorizontalScrollBarEnabled(false);
        setVerticalScrollBarEnabled(false);
        setBackgroundColor(0xff15161c);
        setWebViewClient(new WebViewClient(){
            @Override public boolean shouldOverrideUrlLoading(WebView v,WebResourceRequest r){
                if(!r.isForMainFrame())return false;
                return !site.allows(r.getUrl())||(checkoutHost!=null&&!checkoutHost.equals(r.getUrl().getHost()));
            }
            @Override public void onPageStarted(WebView v,String url,android.graphics.Bitmap icon){
                if(!dead&&cover!=null)cover.run();
            }
            @Override public void onPageCommitVisible(WebView v,String url){
                // gifts.js looks up the room's own request in resource timings.
                // In multiview Douyin can load its gift list after the default 250 entries.
                if(!dead&&site==Site.D&&ready!=null&&site.host.equals(Uri.parse(url).getHost()))
                    js("performance.setResourceTimingBufferSize(1500)",null);
                if(!dead&&ready!=null&&site.host.equals(Uri.parse(url).getHost()))ready.run();
            }
            @Override public void onPageFinished(WebView v,String url){
                if(!dead&&site.allows(Uri.parse(url))&&ready!=null)ready.run();
            }
            @Override public void onReceivedError(WebView v,WebResourceRequest r,WebResourceError e){
                if(r.isForMainFrame()&&!dead&&failed!=null)failed.run();
            }
            @Override public boolean onRenderProcessGone(WebView v,RenderProcessGoneDetail d){
                if(!dead){Runnable callback=failed;dispose();if(callback!=null)callback.run();}
                return true;
            }
        });
    }
    String script(String key){
        if(!assets.containsKey(key)){
            try(InputStream stream=getContext().getAssets().open(key+".js")){
                assets.put(key,read(stream));
            }catch(IOException e){throw new IllegalStateException(key,e);}
        }
        return assets.get(key);
    }
    static String read(InputStream in)throws IOException{
        ByteArrayOutputStream data=new ByteArrayOutputStream();
        byte[] buffer=new byte[8192]; int n;
        while((n=in.read(buffer))!=-1){
            if(data.size()+n>8000000)throw new IOException();
            data.write(buffer,0,n);
        }
        return data.toString("UTF-8");
    }
    static String decode(String raw){
        try{return new JSONArray("["+raw+"]").optString(0,"");}
        catch(Exception e){return "";}
    }
    void js(String code,ValueCallback<String> cb){
        if(!dead)evaluateJavascript(code,s->{if(!dead&&cb!=null)cb.onReceiveValue(s);});
    }
    void dispose(){
        if(dead)return;
        dead=true;
        ready=failed=cover=null;
        if(getParent() instanceof android.view.ViewGroup)((android.view.ViewGroup)getParent()).removeView(this);
        stopLoading();onPause();destroy();
    }
}
