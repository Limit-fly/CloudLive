package io.github.limitfly.cloudlive;

final class ReleasePolicy {
    static final String REPO="Limit-fly/CloudLive", FILE="CloudLive-Android.apk";
    static final long MAX=128L*1024*1024;
    static int compare(String a,String b){
        String[] x=a.split("\\."),y=b.split("\\.");
        for(int i=0;i<3;i++){
            int c=Integer.compare(Integer.parseInt(x[i]),Integer.parseInt(y[i]));
            if(c!=0)return c;
        }
        return 0;
    }
    static String newer(String tag,boolean draft,boolean prerelease,String current){
        String prefix="android-v";
        if(draft||prerelease||!tag.matches("android-v[0-9]{1,6}(\\.[0-9]{1,6}){2}"))return null;
        String version=tag.substring(prefix.length());
        return compare(version,current)>0?version:null;
    }
    static boolean accepts(String tag,String file,String state,String digest,long length,String url){
        return FILE.equals(file)&&"uploaded".equals(state)&&digest.matches("sha256:[a-f0-9]{64}")&&length>0&&length<=MAX
            &&("https://github.com/"+REPO+"/releases/download/"+tag+"/"+FILE).equals(url);
    }
}
