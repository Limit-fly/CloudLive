package io.github.limitfly.cloudlive;

import android.graphics.*;
import java.util.*;
import static java.lang.Math.*;

// Locate only the three finder patterns. The code is never decoded or written to storage.
final class LoginQr {
    private static final class Mark {
        final int x; int y,count=1;final double size;
        Mark(int x,int y,double size){this.x=x;this.y=y;this.size=size;}
    }
    static Bitmap find(Bitmap image){
        int w=image.getWidth(),h=image.getHeight();
        int[] row=new int[w],n=new int[5];
        List<Mark> marks=new ArrayList<>();
        for(int y=0;y<h;y++){
            image.getPixels(row,0,w,0,y,w,1);
            int start=0;Arrays.fill(n,0);
            for(int x=1;x<w;x++){
                if((Color.green(row[x])<138)==(Color.green(row[x-1])<138))continue;
                System.arraycopy(n,1,n,0,4);n[4]=x-start;start=x;
                if(Color.green(row[x])<138||n[0]==0)continue;
                double u=(n[0]+n[1]+n[2]+n[3]+n[4])/7.;
                if(u<1.3||abs(n[2]-3*u)>u||abs(n[0]-u)>.65*u||abs(n[1]-u)>.65*u||
                    abs(n[3]-u)>.65*u||abs(n[4]-u)>.65*u)continue;
                int center=(int)round(x-3.5*u);
                boolean known=false;
                for(Mark m:marks)if(y-m.y<4*u&&abs(m.x-center)<u&&abs(m.size-u)<u*.35){
                    m.count++;known=true;break;
                }
                if(!known&&marks.size()<512)marks.add(new Mark(center,y,u));
            }
        }
        marks.removeIf(m->m.count<m.size*1.4);
        for(Mark m:marks)m.y+=m.count/2;
        for(Mark a:marks)for(Mark b:marks){
            int side=b.x-a.x;
            if(side<60||side<14*a.size||side>105*a.size||abs(b.y-a.y)>a.size||abs(a.size-b.size)>a.size*.35)continue;
            for(Mark c:marks){
                if(abs(c.x-a.x)>a.size||abs(c.y-a.y-side)>a.size||abs(a.size-c.size)>a.size*.35)continue;
                int pad=(int)ceil(4.5*max(a.size,max(b.size,c.size))),length=side+2*pad;
                if(a.x>=pad&&a.y>=pad&&a.x+side+pad<=w&&a.y+side+pad<=h)
                    return Bitmap.createBitmap(image,a.x-pad,a.y-pad,length,length);
            }
        }
        return null;
    }
}
