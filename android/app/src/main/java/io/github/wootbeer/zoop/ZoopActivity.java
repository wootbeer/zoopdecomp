package io.github.wootbeer.zoop;

import android.content.Context;
import android.graphics.Color;
import android.graphics.Point;
import android.graphics.Rect;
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
        // The window is the whole screen whether the system bars are shown or not, so it is
        // never laid out smaller while they are and left so when they go (a black band)
        getWindow().addFlags(WindowManager.LayoutParams.FLAG_LAYOUT_NO_LIMITS);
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
        // Zoop's own only if the system's still isn't up a while later (never both: see watch)
        root.removeCallbacks(fallback);
        root.postDelayed(fallback, 2500);
        root.removeCallbacks(watch);
        root.postDelayed(watch, 300);
    }

    private final Runnable fallback = new Runnable() {
        @Override
        public void run() {
            if (nameOn && ownKeyboard == null && !systemKeyboardShown()) showOwnKeyboard();
        }
    };

    /** While a name is asked for: if the system's keyboard comes up, Zoop's own goes */
    private final Runnable watch = new Runnable() {
        @Override
        public void run() {
            if (!nameOn) return;
            if (ownKeyboard != null && systemKeyboardShown()) hideOwnKeyboard();
            getWindow().getDecorView().postDelayed(this, 300);
        }
    };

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

    /** The system's keyboard is up: by its insets, or by the window panned / shrunk for it */
    private boolean systemKeyboardShown() {
        View decor = getWindow().getDecorView();
        if (Build.VERSION.SDK_INT >= 30) {
            WindowInsets in = decor.getRootWindowInsets();
            if (in != null && (in.isVisible(WindowInsets.Type.ime())
                    || in.getInsets(WindowInsets.Type.ime()).bottom > 0)) return true;
        }
        if (mLayout != null) {
            Rect r = new Rect();
            mLayout.getWindowVisibleDisplayFrame(r);
            if (decor.getHeight() > 0 && r.height() < decor.getHeight() * 0.8f) return true;
        }
        return false;
    }

    private void showOwnKeyboard() {
        if (mLayout == null || ownKeyboard != null) return;
        // (and the system's away, should it be up after all: never both)
        Object edit = mTextEdit;
        InputMethodManager imm = (InputMethodManager) getSystemService(Context.INPUT_METHOD_SERVICE);
        if (imm != null && edit instanceof View) imm.hideSoftInputFromWindow(((View) edit).getWindowToken(), 0);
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
