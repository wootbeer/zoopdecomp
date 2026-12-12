package io.github.wootbeer.zoop;

import android.app.Activity;
import android.os.Build;
import android.os.Handler;
import android.os.Looper;
import android.view.View;
import android.view.WindowInsets;
import android.view.WindowInsetsController;

/**
 * Full screen for the games: the status and navigation bars hidden, a swipe from the edge showing
 * them for a moment. Something else can bring them back for good (a dialog, the keyboard), so
 * whenever they show up and stay, they're hidden again a moment later, not only when the app comes
 * back to the front. (From Descent GX.)
 */
final class Immersive {
	private Immersive() {
	}

	private static final long AGAIN_MS = 1500;	// (long enough for a swipe to show them on purpose)

	/** Hides the bars now and keeps them hidden (from onCreate) */
	static void keep(final Activity a) {
		final View decor = a.getWindow().getDecorView();
		final Handler handler = new Handler(Looper.getMainLooper());
		final Runnable again = new Runnable() {
			@Override
			public void run() {
				if (!a.isFinishing()) apply(a);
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
					// Hidden again: the views laid out again to the whole screen
					decor.requestLayout();
				}
			}
		});
		// (and once more after the game's start, when it sets its video mode)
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
			// The game laid out under the bars, always: else, once a dialog or the keyboard has been
			// up, the bars' space can come back as a black band even with the bars hidden
			a.getWindow().setDecorFitsSystemWindows(false);
			WindowInsetsController c = decor.getWindowInsetsController();
			if (c != null) {
				c.setSystemBarsBehavior(WindowInsetsController.BEHAVIOR_SHOW_TRANSIENT_BARS_BY_SWIPE);
				c.hide(WindowInsets.Type.statusBars() | WindowInsets.Type.navigationBars());
			}
		}
	}
}
