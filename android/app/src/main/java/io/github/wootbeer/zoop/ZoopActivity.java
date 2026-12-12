package io.github.wootbeer.zoop;

import android.content.Context;
import android.content.res.Configuration;
import android.graphics.Color;
import android.graphics.Point;
import android.os.Build;
import android.os.Bundle;
import android.view.Display;
import android.view.KeyEvent;
import android.view.MotionEvent;
import android.view.View;
import android.view.ViewGroup;
import android.view.WindowInsets;
import android.view.WindowManager;
import android.view.inputmethod.InputMethodManager;

import org.libsdl.app.SDLActivity;

/* SDL runs the game (libmain.so, which has SDL2 built in); the touch
   controls (TouchControls) are drawn over it. */
public class ZoopActivity extends SDLActivity {
    private TouchControls touch;
    private NameKeyboard ownKeyboard;
    private boolean nameOn;
    private float nameY;

    @Override
    protected String[] getLibraries() {
        return new String[] { "main" };
    }

    @Override
    protected void onCreate(Bundle savedInstanceState) {
        // The whole screen, camera cutouts included
        if (Build.VERSION.SDK_INT >= 28) {
            WindowManager.LayoutParams attrs = getWindow().getAttributes();
            attrs.layoutInDisplayCutoutMode = WindowManager.LayoutParams.LAYOUT_IN_DISPLAY_CUTOUT_MODE_SHORT_EDGES;
            getWindow().setAttributes(attrs);
        }
        super.onCreate(savedInstanceState);
        if (mLayout == null) return;
        // The game's surface is the full screen's size from the start (as Descent GX's): the view
        // is smaller for a moment before the navigation bar is hidden, and a surface that followed
        // it would keep a black band where the bar was
        Display display = getWindowManager().getDefaultDisplay();
        Point size = new Point();
        display.getRealSize(size);
        mLayout.setBackgroundColor(Color.BLACK);
        if (mSurface != null) {
            mSurface.getHolder().setFixedSize(Math.max(size.x, size.y), Math.min(size.x, size.y));
        }
        Immersive.keep(this);
        touch = new TouchControls(this);
        touch.onEmptyTouch = new Runnable() {
            @Override
            public void run() {
                if (nameOn) showKeyboard();
            }
        };
        mLayout.addView(touch, new ViewGroup.LayoutParams(ViewGroup.LayoutParams.MATCH_PARENT,
                ViewGroup.LayoutParams.MATCH_PARENT));
    }

    @Override
    public void onWindowFocusChanged(boolean hasFocus) {
        super.onWindowFocusChanged(hasFocus);
        if (hasFocus) Immersive.apply(this);
    }

    // --- Typing a high score name -------------------------------------------------------------

    /** native callback (plat_sdl.c): the game asks for a name (y: where it is, of the screen's height) */
    @SuppressWarnings("unused")
    public void nameEntry(final boolean on, final float y) {
        runOnUiThread(new Runnable() {
            @Override
            public void run() {
                nameOn = on;
                nameY = y;
                if (on) {
                    showKeyboard();
                } else {
                    hideOwnKeyboard();
                }
            }
        });
    }

    /** The system's keyboard (SDL's text box focused), or, if it doesn't come up, Zoop's own */
    private void showKeyboard() {
        if (ownKeyboard != null) return;
        if (hardKeyboard()) {
            showOwnKeyboard();  // (the system's stays hidden with a physical keyboard)
            return;
        }
        // SDL adds its text box and asks for the keyboard at once, which the system can ignore
        // while the box isn't in the window yet: ask again once it is
        final View root = getWindow().getDecorView();
        root.postDelayed(new Runnable() {
            @Override
            public void run() {
                requestSystemKeyboard();
            }
        }, 120);
        root.postDelayed(new Runnable() {
            @Override
            public void run() {
                requestSystemKeyboard();
            }
        }, 450);
        root.postDelayed(new Runnable() {
            @Override
            public void run() {
                if (nameOn && ownKeyboard == null && !systemKeyboardShown()) showOwnKeyboard();
            }
        }, 1200);
    }

    @SuppressWarnings("deprecation")
    private void requestSystemKeyboard() {
        Object edit = mTextEdit;    // (SDL's DummyEdit: a View, its class not public)
        if (!nameOn || ownKeyboard != null || !(edit instanceof View)) return;
        View v = (View) edit;
        v.setVisibility(View.VISIBLE);
        v.requestFocus();
        InputMethodManager imm = (InputMethodManager) getSystemService(Context.INPUT_METHOD_SERVICE);
        if (imm != null) imm.showSoftInput(v, InputMethodManager.SHOW_FORCED);
    }

    private boolean systemKeyboardShown() {
        if (Build.VERSION.SDK_INT >= 30) {
            WindowInsets in = getWindow().getDecorView().getRootWindowInsets();
            return in != null && in.isVisible(WindowInsets.Type.ime());
        }
        return true;    // (can't tell: trust it)
    }

    private boolean hardKeyboard() {
        Configuration c = getResources().getConfiguration();
        return c.keyboard == Configuration.KEYBOARD_QWERTY
                && c.hardKeyboardHidden == Configuration.HARDKEYBOARDHIDDEN_NO;
    }

    private void showOwnKeyboard() {
        if (mLayout == null || ownKeyboard != null) return;
        ownKeyboard = new NameKeyboard(this);
        ownKeyboard.place(nameY);
        mLayout.addView(ownKeyboard, new ViewGroup.LayoutParams(ViewGroup.LayoutParams.MATCH_PARENT,
                ViewGroup.LayoutParams.MATCH_PARENT));
    }

    private void hideOwnKeyboard() {
        if (ownKeyboard != null && mLayout != null) mLayout.removeView(ownKeyboard);
        ownKeyboard = null;
    }

    // --- Input ----------------------------------------------------------------------------------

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
