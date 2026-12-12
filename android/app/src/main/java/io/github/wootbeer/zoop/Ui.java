package io.github.wootbeer.zoop;

import android.content.Context;
import android.graphics.Color;
import android.graphics.Typeface;
import android.graphics.drawable.Drawable;
import android.graphics.drawable.GradientDrawable;
import android.graphics.drawable.StateListDrawable;
import android.util.TypedValue;
import android.widget.Button;
import android.widget.TextView;

/**
 * The look of the touch controls' settings and editor (from Descent GX's Ui): dark panels, one amber
 * accent, and a clear focus outline so they read well when driven by a gamepad.
 */
final class Ui {
	private Ui() {
	}

	static final int BG = Color.rgb(0x0B, 0x0E, 0x13);
	static final int PANEL = Color.rgb(0x13, 0x18, 0x20);
	static final int PANEL_HI = Color.rgb(0x1C, 0x23, 0x2E);
	static final int LINE = Color.rgb(0x2A, 0x33, 0x42);
	static final int TEXT = Color.rgb(0xE6, 0xE9, 0xEE);
	static final int DIM = Color.rgb(0x8A, 0x93, 0xA3);
	static final int ACCENT = Color.rgb(0xF2, 0xA5, 0x41);
	static final int ACCENT_HI = Color.rgb(0xFF, 0xC2, 0x6E);
	static final int ON_ACCENT = Color.rgb(0x1A, 0x12, 0x05);

	static final Typeface HEAD = Typeface.create("sans-serif-condensed", Typeface.BOLD);
	static final Typeface BODY = Typeface.create("sans-serif", Typeface.NORMAL);

	static int dp(Context c, float dp) {
		return Math.round(TypedValue.applyDimension(TypedValue.COMPLEX_UNIT_DIP, dp, c.getResources().getDisplayMetrics()));
	}

	static TextView text(Context c, String s, float sp, int color, Typeface face) {
		TextView t = new TextView(c);
		t.setText(s);
		t.setTextSize(TypedValue.COMPLEX_UNIT_SP, sp);
		t.setTextColor(color);
		t.setTypeface(face);
		return t;
	}

	/** Small spaced-out caps, for section labels */
	static TextView label(Context c, String s) {
		TextView t = text(c, s.toUpperCase(java.util.Locale.US), 11, DIM, HEAD);
		t.setLetterSpacing(0.18f);
		return t;
	}

	private static GradientDrawable box(int fill, int stroke, int strokeDp, Context c) {
		GradientDrawable g = new GradientDrawable();
		g.setColor(fill);
		g.setCornerRadius(dp(c, 3));
		if (strokeDp > 0) {
			g.setStroke(dp(c, strokeDp), stroke);
		}
		return g;
	}

	static Drawable panel(Context c) {
		return box(PANEL, LINE, 1, c);
	}

	static Button primaryButton(Context c, String s) {
		Button b = baseButton(c, s);
		StateListDrawable d = new StateListDrawable();
		d.addState(new int[]{android.R.attr.state_focused}, box(ACCENT_HI, TEXT, 2, c));
		d.addState(new int[]{android.R.attr.state_pressed}, box(ACCENT_HI, Color.TRANSPARENT, 0, c));
		d.addState(new int[]{}, box(ACCENT, Color.TRANSPARENT, 0, c));
		b.setBackground(d);
		b.setTextColor(ON_ACCENT);
		return b;
	}

	static Button secondaryButton(Context c, String s) {
		Button b = baseButton(c, s);
		StateListDrawable d = new StateListDrawable();
		d.addState(new int[]{android.R.attr.state_focused}, box(PANEL_HI, ACCENT, 2, c));
		d.addState(new int[]{android.R.attr.state_pressed}, box(PANEL_HI, LINE, 1, c));
		d.addState(new int[]{}, box(Color.TRANSPARENT, LINE, 1, c));
		b.setBackground(d);
		b.setTextColor(TEXT);
		return b;
	}

	/** A choice of a row (Show: Automatic / Always / Off): the accent while picked */
	static void choiceOn(Button b, boolean on) {
		Context c = b.getContext();
		StateListDrawable d = new StateListDrawable();
		if (on) {
			d.addState(new int[]{android.R.attr.state_focused}, box(ACCENT_HI, TEXT, 2, c));
			d.addState(new int[]{}, box(ACCENT, Color.TRANSPARENT, 0, c));
		} else {
			d.addState(new int[]{android.R.attr.state_focused}, box(PANEL_HI, ACCENT, 2, c));
			d.addState(new int[]{android.R.attr.state_pressed}, box(PANEL_HI, LINE, 1, c));
			d.addState(new int[]{}, box(Color.TRANSPARENT, LINE, 1, c));
		}
		b.setBackground(d);
		b.setTextColor(on ? ON_ACCENT : TEXT);
	}

	private static Button baseButton(Context c, String s) {
		Button b = new Button(c);
		b.setText(s.toUpperCase(java.util.Locale.US));
		b.setTypeface(HEAD);
		b.setTextSize(TypedValue.COMPLEX_UNIT_SP, 14);
		b.setLetterSpacing(0.12f);
		b.setAllCaps(false);
		b.setStateListAnimator(null);
		b.setMinHeight(0);
		b.setMinimumHeight(0);
		b.setMinWidth(0);
		b.setMinimumWidth(0);
		b.setPadding(dp(c, 16), dp(c, 9), dp(c, 16), dp(c, 9));
		b.setFocusable(true);
		return b;
	}

	/** A window's system bars hidden, as in the game */
	static void immersive(android.view.Window w) {
		if (w == null) return;
		w.getDecorView().setSystemUiVisibility(android.view.View.SYSTEM_UI_FLAG_FULLSCREEN
				| android.view.View.SYSTEM_UI_FLAG_HIDE_NAVIGATION | android.view.View.SYSTEM_UI_FLAG_IMMERSIVE_STICKY
				| android.view.View.SYSTEM_UI_FLAG_LAYOUT_FULLSCREEN
				| android.view.View.SYSTEM_UI_FLAG_LAYOUT_HIDE_NAVIGATION
				| android.view.View.SYSTEM_UI_FLAG_LAYOUT_STABLE);
	}
}
