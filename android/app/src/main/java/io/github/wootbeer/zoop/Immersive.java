package io.github.wootbeer.zoop;

import android.app.Activity;
import android.os.Build;
import android.os.Handler;
import android.os.Looper;
import android.view.View;
import android.view.WindowInsets;
import android.view.WindowInsetsController;

/**
 * Hides the system bars. Dialogs and the keyboard can bring them back for good, so they are
 * hidden again a moment after they show up, not only when the app comes back to the front.
 */
final class Immersive {
	private Immersive() {
	}

	private static final long AGAIN_MS = 1500;	// long enough to use bars swiped in on purpose

	/** From onCreate: hides the bars now and keeps them hidden */
	static void keep(final Activity a) {
		final View decor = a.getWindow().getDecorView();
		final Handler handler = new Handler(Looper.getMainLooper());
		final Runnable again = new Runnable() {
			@Override
			public void run() {
				if (!a.isFinishing() && !a.isDestroyed()) apply(a);
			}
		};
		apply(a);
		decor.setOnSystemUiVisibilityChangeListener(new View.OnSystemUiVisibilityChangeListener() {
			@Override
			public void onSystemUiVisibilityChange(int visibility) {
				if ((visibility & View.SYSTEM_UI_FLAG_HIDE_NAVIGATION) == 0
						|| (visibility & View.SYSTEM_UI_FLAG_FULLSCREEN) == 0) {
					handler.removeCallbacks(again);
					handler.postDelayed(again, AGAIN_MS);
				} else {
					// Hidden again: lay out to the whole screen again
					decor.requestLayout();
				}
			}
		});
		// Again after the game sets its video mode
		handler.postDelayed(again, 2000);
		handler.postDelayed(again, 6000);
	}

	@SuppressWarnings("deprecation")
	static void apply(Activity a) {
		View decor = a.getWindow().getDecorView();
		decor.setSystemUiVisibility(View.SYSTEM_UI_FLAG_LAYOUT_STABLE
				| View.SYSTEM_UI_FLAG_LAYOUT_HIDE_NAVIGATION
				| View.SYSTEM_UI_FLAG_LAYOUT_FULLSCREEN
				| View.SYSTEM_UI_FLAG_HIDE_NAVIGATION
				| View.SYSTEM_UI_FLAG_FULLSCREEN
				| View.SYSTEM_UI_FLAG_IMMERSIVE_STICKY);
		if (Build.VERSION.SDK_INT >= 30) {
			// Black band fix: always lay out under the bars, or after a dialog or the keyboard
			// their space can come back as a black band even with the bars hidden
			a.getWindow().setDecorFitsSystemWindows(false);
			WindowInsetsController c = decor.getWindowInsetsController();
			if (c != null) {
				c.setSystemBarsBehavior(WindowInsetsController.BEHAVIOR_SHOW_TRANSIENT_BARS_BY_SWIPE);
				c.hide(WindowInsets.Type.statusBars() | WindowInsets.Type.navigationBars());
			}
		}
	}
}
