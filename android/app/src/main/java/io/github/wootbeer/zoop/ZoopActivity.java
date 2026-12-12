package io.github.wootbeer.zoop;

import android.os.Bundle;
import android.view.KeyEvent;
import android.view.MotionEvent;
import android.view.ViewGroup;

import org.libsdl.app.SDLActivity;

/* SDL runs the game (libmain.so, which has SDL2 built in); the touch
   controls (TouchControls) are drawn over it. */
public class ZoopActivity extends SDLActivity {
    private TouchControls touch;

    @Override
    protected String[] getLibraries() {
        return new String[] { "main" };
    }

    @Override
    protected void onCreate(Bundle savedInstanceState) {
        super.onCreate(savedInstanceState);
        if (mLayout != null) {
            touch = new TouchControls(this);
            mLayout.addView(touch, new ViewGroup.LayoutParams(ViewGroup.LayoutParams.MATCH_PARENT,
                    ViewGroup.LayoutParams.MATCH_PARENT));
        }
    }

    @Override
    public boolean dispatchTouchEvent(MotionEvent event) {
        if (touch != null) touch.onAnyTouch(event);
        return super.dispatchTouchEvent(event);
    }

    @Override
    public boolean dispatchKeyEvent(KeyEvent event) {
        if (touch != null) {
            // The layout editor is touch only; the game is paused meanwhile
            if (touch.isEditing() && event.getKeyCode() == KeyEvent.KEYCODE_BACK) return true;
            touch.onGamepadKey(event);
        }
        return super.dispatchKeyEvent(event);
    }

    @Override
    public boolean dispatchGenericMotionEvent(MotionEvent event) {
        if (touch != null) touch.onGamepadMotion(event);
        return super.dispatchGenericMotionEvent(event);
    }
}
