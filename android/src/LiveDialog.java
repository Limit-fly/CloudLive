package io.github.limitfly.cloudlive;

import android.app.Dialog;
import android.content.Context;
import android.view.*;

// Dialogs own a separate window and do not pass input through the Activity.
final class LiveDialog extends Dialog {
    LiveDialog(Context context){super(context);}

    static boolean controller(InputEvent event){
        if(event.isFromSource(InputDevice.SOURCE_GAMEPAD)||event.isFromSource(InputDevice.SOURCE_JOYSTICK))return true;
        if(!(event instanceof KeyEvent))return false;
        KeyEvent key=(KeyEvent)event;
        if(KeyEvent.isGamepadButton(key.getKeyCode()))return true;
        // Android can report a controller's D-pad and Back as keyboard events.
        InputDevice device=key.getDevice();
        return device!=null && (device.supportsSource(InputDevice.SOURCE_GAMEPAD)||
                device.supportsSource(InputDevice.SOURCE_JOYSTICK)) &&
                (key.isFromSource(InputDevice.SOURCE_DPAD)||device.getKeyboardType()!=InputDevice.KEYBOARD_TYPE_ALPHABETIC);
    }
    @Override public boolean dispatchKeyEvent(KeyEvent event){
        return controller(event)||super.dispatchKeyEvent(event);
    }
    @Override public boolean dispatchGenericMotionEvent(MotionEvent event){
        return controller(event)||super.dispatchGenericMotionEvent(event);
    }
}
