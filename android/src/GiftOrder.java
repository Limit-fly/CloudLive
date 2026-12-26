package io.github.limitfly.cloudlive;

import org.json.*;
import java.util.UUID;
import android.app.*;
import android.widget.*;

final class GiftOrder {
    final Gifts gifts;
    final Web web;
    final String key=UUID.randomUUID().toString();
    final String summary;
    int polls;
    boolean attempted,confirmed,finished;
    Dialog confirm;
    GiftOrder(Gifts g,String detail){
        gifts=g;web=g.p.web;summary=detail;
    }
    void begin(JSONArray args){
        args.put(key);
        web.js(web.script("giftSheet")+"("+args+")",this::result);
        web.postDelayed(()->{if(!finished)end(attempted?Ui.tr("未确认结果，请核对平台记录，勿重复提交"):Ui.tr("已取消超时操作"));},60000);
    }
    void result(String raw){
        if(finished||web.dead)return;
        String state=Web.decode(raw);
        if(raw.startsWith("{")){
            try{end(new JSONObject(raw).getString("status"));return;}catch(JSONException ignored){}
        }
        if(state.equals("confirming")){
            if(confirmed){end(Ui.tr("待确认状态异常，请核对平台记录"));return;}
            LinearLayout body=gifts.p.u.box(true);
            confirm=gifts.p.u.dialog(Ui.tr("斗鱼消费确认"),body);
            TextView detail=gifts.p.u.label(summary,15,Ui.INK);detail.setSingleLine(false);body.addView(detail);
            body.addView(gifts.p.u.pill(Ui.tr("确认扣费"),true,()->{
                if(finished||confirmed)return;
                confirmed=true;confirm.dismiss();polls=0;
                web.js("window.cloudOrder?.confirm('"+key+"')",this::result);
            }));
            body.addView(gifts.p.u.pill(Ui.tr("取消"),false,()->end(Ui.tr("已取消确认"))));
            confirm.setOnCancelListener(x->end(Ui.tr("已取消确认")));
            return;
        }
        if(!state.isEmpty()&&!state.matches("ready|submitted|preparing|confirmed|null")){
            end(state);return;
        }
        if(++polls>100||"null".equals(raw)){
            end(attempted?Ui.tr("请核对平台记录，勿重复赠送"):Ui.tr("平台未提供有效赠送入口"));return;
        }
        boolean commit=state.equals("ready")&&!attempted;
        web.postDelayed(()->{
            if(finished||web.dead||!gifts.dialog.isShowing())return;
            if(commit)attempted=true;
            web.js("window.cloudOrder?.step("+commit+")",this::result);
        },150);
    }
    void end(String message){
        if(finished)return;
        finished=true;
        if(confirm!=null)confirm.dismiss();
        web.js("window.cloudOrder?.cancel()",null);
        gifts.complete(message);
    }
}
