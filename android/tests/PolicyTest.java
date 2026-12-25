package io.github.limitfly.cloudlive;

public final class PolicyTest {
    public static void main(String[] args) {
        String tag="android-v1.10.0";
        assert "1.10.0".equals(ReleasePolicy.newer(tag,false,false,"1.9.9"));
        for(String invalid:new String[]{"v9.0.0","android-v1.1.0","android-v1.0.0","android-v2x0x0","android-v2.0.0-beta"})
            assert ReleasePolicy.newer(invalid,false,false,"1.1.0")==null;
        assert ReleasePolicy.newer(tag,true,false,"1.1.0")==null;
        assert ReleasePolicy.newer(tag,false,true,"1.1.0")==null;
        String file=ReleasePolicy.FILE,hash="sha256:"+"a".repeat(64);
        String url="https://github.com/Limit-fly/CloudLive/releases/download/"+tag+"/"+file;
        assert ReleasePolicy.accepts(tag,file,"uploaded",hash,124389,url);
        assert !ReleasePolicy.accepts(tag,file,"uploaded",hash,124389,url+"?redirect=1");
        assert !ReleasePolicy.accepts(tag,file,"uploaded",hash,0,url);
        assert !ReleasePolicy.accepts(tag,file,"uploaded","",124389,url);
        assert !ReleasePolicy.accepts(tag,file,"starter",hash,124389,url);
        System.out.println("Release filtering and asset checks passed");
    }
}
