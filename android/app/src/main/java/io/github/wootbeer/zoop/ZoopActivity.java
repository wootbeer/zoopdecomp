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

/* SDL runs the game (libmain.so); the touch controls are drawn over it. */
public class ZoopActivity extends SDLActivity {
    private TouchControls touch;
    private NameKeyboard ownKeyboard;
    private boolean nameOn;
    private float nameY;

    // Called by SDLActivity
    @Override
    protected String[] getLibraries() {
        return new String[] { "main" };
    }

    @Override
    protected void onCreate(Bundle savedInstanceState) {
        // Use the whole screen, camera cutouts included
        if (Build.VERSION.SDK_INT >= 28) {
            WindowManager.LayoutParams attrs = getWindow().getAttributes();
            attrs.layoutInDisplayCutoutMode = WindowManager.LayoutParams.LAYOUT_IN_DISPLAY_CUTOUT_MODE_SHORT_EDGES;
            getWindow().setAttributes(attrs);
        }
        // Black band fix: the window always covers the whole screen, so it is never laid out
        // smaller while the system bars show and left that way when they hide
        getWindow().addFlags(WindowManager.LayoutParams.FLAG_LAYOUT_NO_LIMITS);
        super.onCreate(savedInstanceState);
        if (mLayout == null) return;
        // Black band fix: the surface is fixed at the full screen size. The view is briefly
        // smaller before the nav bar hides, and a surface that followed it kept a band there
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

    @Override
    protected void onDestroy() {
        nameOn = false;
        View root = getWindow().getDecorView();
        root.removeCallbacks(askKeyboard);
        root.removeCallbacks(fallback);
        root.removeCallbacks(watch);
        hideOwnKeyboard();
        if (touch != null) touch.close();
        super.onDestroy();
    }

    // --- High score name entry ---

    /** Called from plat_sdl.c over JNI. y is the name's position as a fraction of screen height. */
    @SuppressWarnings("unused")
    public void nameEntry(final boolean on, final float y) {
        runOnUiThread(new Runnable() {
            @Override
            public void run() {
                if (isFinishing()) return;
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

    /** The system keyboard first; Zoop's own after 2.5 s only if the system one isn't up */
    private void showKeyboard() {
        if (ownKeyboard != null) return;
        // SDL asks for the keyboard before its text box is in the window, and the system
        // can ignore that: ask again a little later
        View root = getWindow().getDecorView();
        root.postDelayed(askKeyboard, 120);
        root.postDelayed(askKeyboard, 450);
        root.removeCallbacks(fallback);
        root.postDelayed(fallback, 2500);
        root.removeCallbacks(watch);
        root.postDelayed(watch, 300);
    }

    private final Runnable askKeyboard = new Runnable() {
        @Override
        public void run() {
            requestSystemKeyboard();
        }
    };

    private final Runnable fallback = new Runnable() {
        @Override
        public void run() {
            if (nameOn && ownKeyboard == null && !systemKeyboardShown()) showOwnKeyboard();
        }
    };

    /** Never both keyboards: if the system one comes up, Zoop's own goes */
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
        Object edit = mTextEdit;    // SDL's DummyEdit, a package-private View
        if (!nameOn || ownKeyboard != null || !(edit instanceof View)) return;
        View v = (View) edit;
        v.setVisibility(View.VISIBLE);
        v.requestFocus();
        InputMethodManager imm = (InputMethodManager) getSystemService(Context.INPUT_METHOD_SERVICE);
        if (imm != null) imm.showSoftInput(v, InputMethodManager.SHOW_FORCED);
    }

    /** By the IME insets, or by the window being panned or shrunk for the keyboard */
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
        // Hide the system keyboard in case it came up after all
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

    // --- Input ---

    @Override
    public boolean dispatchTouchEvent(MotionEvent event) {
        if (touch != null) touch.onAnyTouch(event);
        return super.dispatchTouchEvent(event);
    }

    @Override
    public boolean dispatchKeyEvent(KeyEvent event) {
        if (touch != null) {
            // The layout editor is touch only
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
