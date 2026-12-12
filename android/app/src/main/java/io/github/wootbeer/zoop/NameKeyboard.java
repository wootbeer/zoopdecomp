package io.github.wootbeer.zoop;

import android.content.Context;
import android.graphics.Color;
import android.graphics.drawable.GradientDrawable;
import android.graphics.drawable.StateListDrawable;
import android.view.Gravity;
import android.view.HapticFeedbackConstants;
import android.view.KeyEvent;
import android.view.View;
import android.widget.FrameLayout;
import android.widget.LinearLayout;
import android.widget.TextView;

import org.libsdl.app.SDLActivity;

/**
 * Zoop's own keyboard for a high score name, for when the system's can't come up (on handhelds
 * whose built-in controls count as a physical keyboard, Android keeps its keyboard hidden). The
 * letters, digits and '.' the game takes, Delete and OK, sent as key presses (SDL's, as a keyboard's).
 * Touch only: a gamepad keeps the game's own name entry (up / down change the letter).
 */
final class NameKeyboard extends FrameLayout {
	private static final String[] ROWS = {"1234567890", "QWERTYUIOP", "ASDFGHJKL.", "ZXCVBNM"};

	private final LinearLayout panel;

	NameKeyboard(Context c) {
		super(c);
		panel = new LinearLayout(c);
		panel.setOrientation(LinearLayout.VERTICAL);
		GradientDrawable bg = new GradientDrawable();
		bg.setColor(Color.argb(225, 0x13, 0x18, 0x20));
		bg.setCornerRadius(Ui.dp(c, 6));
		bg.setStroke(Ui.dp(c, 1), Ui.LINE);
		panel.setBackground(bg);
		int pad = Ui.dp(c, 5);
		panel.setPadding(pad, pad, pad, pad);
		for (int r = 0; r < ROWS.length; r++) {
			LinearLayout row = new LinearLayout(c);
			row.setOrientation(LinearLayout.HORIZONTAL);
			for (char ch : ROWS[r].toCharArray()) {
				row.addView(key(c, String.valueOf(ch), code(ch)), keyParams(c, 1));
			}
			if (r == ROWS.length - 1) {
				row.addView(key(c, "⌫", KeyEvent.KEYCODE_DEL), keyParams(c, 1.5f));
				TextView ok = key(c, "OK", KeyEvent.KEYCODE_ENTER);
				ok.setTextColor(Ui.ON_ACCENT);
				ok.setBackground(keyBackground(c, Ui.ACCENT, Ui.ACCENT_HI));
				row.addView(ok, keyParams(c, 1.5f));
			}
			panel.addView(row);
		}
		setClickable(false);
	}

	private static int code(char ch) {
		if (ch >= 'A' && ch <= 'Z') return KeyEvent.KEYCODE_A + (ch - 'A');
		if (ch >= '0' && ch <= '9') return KeyEvent.KEYCODE_0 + (ch - '0');
		return KeyEvent.KEYCODE_PERIOD;
	}

	private static LinearLayout.LayoutParams keyParams(Context c, float weight) {
		LinearLayout.LayoutParams lp = new LinearLayout.LayoutParams(Ui.dp(c, 40 * weight), Ui.dp(c, 40));
		int m = Ui.dp(c, 2);
		lp.setMargins(m, m, m, m);
		return lp;
	}

	private static StateListDrawable keyBackground(Context c, int fill, int pressed) {
		StateListDrawable d = new StateListDrawable();
		GradientDrawable p = new GradientDrawable();
		p.setColor(pressed);
		p.setCornerRadius(Ui.dp(c, 4));
		GradientDrawable n = new GradientDrawable();
		n.setColor(fill);
		n.setCornerRadius(Ui.dp(c, 4));
		d.addState(new int[]{android.R.attr.state_pressed}, p);
		d.addState(new int[]{}, n);
		return d;
	}

	private TextView key(Context c, String label, final int keycode) {
		TextView t = Ui.text(c, label, 17, Ui.TEXT, Ui.HEAD);
		t.setGravity(Gravity.CENTER);
		t.setBackground(keyBackground(c, Ui.PANEL_HI, Ui.ACCENT));
		t.setFocusable(false);
		t.setClickable(true);
		t.setOnClickListener(new View.OnClickListener() {
			@Override
			public void onClick(View v) {
				v.performHapticFeedback(HapticFeedbackConstants.VIRTUAL_KEY);
				SDLActivity.onNativeKeyDown(keycode);
				SDLActivity.onNativeKeyUp(keycode);
			}
		});
		return t;
	}

	/** Shown at the top of the screen when the name is in its lower half, else at the bottom */
	void place(float nameY) {
		removeAllViews();
		addView(panel, new LayoutParams(LayoutParams.WRAP_CONTENT, LayoutParams.WRAP_CONTENT,
				Gravity.CENTER_HORIZONTAL | (nameY > 0.5f ? Gravity.TOP : Gravity.BOTTOM)));
		int m = Ui.dp(getContext(), 8);
		setPadding(m, m, m, m);
	}
}
