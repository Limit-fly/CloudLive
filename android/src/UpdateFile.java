package io.github.limitfly.cloudlive;

import android.content.*;
import android.database.*;
import android.net.Uri;
import android.os.ParcelFileDescriptor;
import android.provider.OpenableColumns;
import java.io.*;

public final class UpdateFile extends ContentProvider {
    static final Uri URI=Uri.parse("content://io.github.limitfly.cloudlive.update/CloudLive.apk");
    static File apk(Context c){return new File(c.getCacheDir(),"update.apk");}
    public boolean onCreate(){return true;}
    public String getType(Uri uri){return URI.equals(uri)?"application/vnd.android.package-archive":null;}
    public ParcelFileDescriptor openFile(Uri uri,String mode)throws FileNotFoundException{
        if(!URI.equals(uri)||!"r".equals(mode))throw new FileNotFoundException();
        return ParcelFileDescriptor.open(apk(getContext()),ParcelFileDescriptor.MODE_READ_ONLY);
    }
    public Cursor query(Uri uri,String[] fields,String where,String[] args,String order){
        if(!URI.equals(uri))return null;
        String[] names=fields!=null?fields:new String[]{OpenableColumns.DISPLAY_NAME,OpenableColumns.SIZE};
        MatrixCursor result=new MatrixCursor(names);
        MatrixCursor.RowBuilder row=result.newRow();
        for(String field:names)row.add(OpenableColumns.SIZE.equals(field)?Long.valueOf(apk(getContext()).length()):
            OpenableColumns.DISPLAY_NAME.equals(field)?"CloudLive.apk":null);
        return result;
    }
    public Uri insert(Uri u,ContentValues v){throw new UnsupportedOperationException();}
    public int update(Uri u,ContentValues v,String s,String[] args){throw new UnsupportedOperationException();}
    public int delete(Uri u,String s,String[] args){throw new UnsupportedOperationException();}
}
