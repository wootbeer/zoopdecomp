package io.github.wootbeer.zoop;

import android.app.Activity;
import android.app.AlertDialog;
import android.app.Dialog;
import android.content.Context;
import android.content.DialogInterface;
import android.content.SharedPreferences;
import android.graphics.Canvas;
import android.graphics.Color;
import android.graphics.DashPathEffect;
import android.graphics.Paint;
import android.graphics.Path;
import android.graphics.RectF;
import android.graphics.Typeface;
import android.graphics.drawable.ColorDrawable;
import android.view.Gravity;
import android.view.HapticFeedbackConstants;
import android.view.InputDevice;
import android.view.KeyEvent;
import android.view.MotionEvent;
import android.view.View;
import android.view.ViewGroup;
import android.widget.Button;
import android.widget.FrameLayout;
import android.widget.LinearLayout;
import android.widget.ScrollView;
import android.widget.SeekBar;
import android.widget.TextView;

import java.util.ArrayList;
import java.util.HashMap;
import java.util.List;
import java.util.Locale;
import java.util.Map;

/**
 * Zoop's touch controls, over the game (after Descent GX's): a d-pad or a stick and buttons, each
 * holding the keys of the game's controls (plat_sdl.c: nativeButtons(), a bit per button: the same
 * keys the gamepad holds), so they work in the menus and in play.
 *
 * <ul>
 *   <li>D-pad: fixed; the direction is the arrow the thumb is nearest. One direction at a time, as
 *       the game moves (a little in favour of the one held, so it doesn't flicker between two).</li>
 *   <li>Stick: where the thumb lands is its middle; the direction is the way it moves from there.</li>
 *   <li>Button: Fire, Esc, Pause, a direction, or the settings (⚙: pauses the game).</li>
 * </ul>
 *
 * Automatic: shown once the screen is touched, hidden when a gamepad is used; or Always, or Off (the
 * ⚙ button alone). The layout -- where each control is, how big, what it does, which there are -- is
 * the player's: the editor (drag to move, then bigger / smaller / change / remove, or add).
 */
final class TouchControls extends View {
	static native void nativeButtons(int mask);

	static native void nativePause(boolean on);

	/** plat_sdl.c's T_ buttons, as bits */
	private static final int B_UP = 1, B_DOWN = 2, B_LEFT = 4, B_RIGHT = 8, B_FIRE = 16, B_ESC = 32, B_PAUSE = 64;

	private static int bits(String action) {
		switch (action) {
			case "up": return B_UP;
			case "down": return B_DOWN;
			case "left": return B_LEFT;
			case "right": return B_RIGHT;
			case "fire": return B_FIRE;
			case "esc": return B_ESC;
			case "pause": return B_PAUSE;
			default: return 0;
		}
	}

	// --- Settings and layout ------------------------------------------------------------------------

	static final String[] MODES = {"Automatic", "Always", "Off"};

	/** What the buttons can do: the action, its label on the button, its name */
	private static final String[][] BUTTON_ACTIONS = {
			{"fire", "FIRE", "Fire (and Enter)"}, {"esc", "ESC", "Esc: back / leave the game"},
			{"pause", "II", "Pause"}, {"menu", "⚙", "Touch controls settings"},
			{"up", "▲", "Up"}, {"down", "▼", "Down"}, {"left", "◀", "Left"}, {"right", "▶", "Right"},
	};

	private static String defaultLabel(String action) {
		for (String[] b : BUTTON_ACTIONS) {
			if (b[0].equals(action)) return b[1];
		}
		return action.toUpperCase(Locale.US);
	}

	private static String actionTitle(String action) {
		for (String[] b : BUTTON_ACTIONS) {
			if (b[0].equals(action)) return b[2];
		}
		return action;
	}

	private static final class Control {
		String kind;		// "dpad", "stick", "button"
		float fx, fy;		// centre, as a fraction of the screen
		float size;			// radius, dp
		String action = "";	// button: an action
		String label = "";

		static Control parse(String line) {
			String[] w = line.trim().split("\\s+", 5);
			try {
				Control c = new Control();
				c.kind = w[0];
				c.fx = Float.parseFloat(w[1]);
				c.fy = Float.parseFloat(w[2]);
				c.size = Float.parseFloat(w[3]);
				if (c.kind.equals("button")) {
					c.action = w[4].split("\\s+")[0];
					String rest = w[4].substring(c.action.length()).trim();
					c.label = rest.isEmpty() ? defaultLabel(c.action) : rest;
				} else if (!c.kind.equals("dpad") && !c.kind.equals("stick")) {
					return null;
				}
				return c;
			} catch (RuntimeException e) {
				return null;
			}
		}

		@Override
		public String toString() {
			if (!kind.equals("button")) {
				return String.format(Locale.US, "%s %.4f %.4f %.1f", kind, fx, fy, size);
			}
			return String.format(Locale.US, "button %.4f %.4f %.1f %s %s", fx, fy, size, action, label).trim();
		}
	}

	/* The game's 4:3 picture is in the middle; the controls sit beside it on wide screens */
	private static final String DEFAULT_LAYOUT =
			"dpad 0.115 0.64 74\n"
			+ "button 0.885 0.66 48 fire FIRE\n"
			+ "button 0.045 0.10 24 esc ESC\n"
			+ "button 0.955 0.10 24 pause II\n"
			+ "button 0.955 0.30 22 menu ⚙\n";

	private static SharedPreferences prefs(Context c) {
		return c.getSharedPreferences("zoop_touch", Context.MODE_PRIVATE);
	}

	static int setting(Context c, String id) {
		int fallback;
		switch (id) {
			case "tc_size": fallback = 100; break;
			case "tc_opacity": fallback = 50; break;
			case "tc_haptic": fallback = 1; break;
			default: fallback = 0; break;
		}
		return prefs(c).getInt(id, fallback);
	}

	static void setSetting(Context c, String id, int value) {
		prefs(c).edit().putInt(id, value).apply();
	}

	private static List<Control> parseLayout(String text) {
		List<Control> out = new ArrayList<Control>();
		for (String line : text.split("\n")) {
			Control k = Control.parse(line);
			if (k != null) out.add(k);
		}
		return out;
	}

	private void saveLayout() {
		StringBuilder sb = new StringBuilder();
		for (Control k : controls) sb.append(k).append('\n');
		prefs(getContext()).edit().putString("layout", sb.toString()).apply();
	}

	// --- The view -----------------------------------------------------------------------------------

	private final Activity activity;
	private List<Control> controls;
	private float scale, opacity;
	private boolean haptic;
	private int mode;
	private boolean touchMode, editing;
	private Control selected;

	private static final class Pointer {
		Control control;
		float cx, cy;		// a stick's middle (where the thumb landed)
		float x, y;
		int dir;			// d-pad / stick: the direction held (a B_ bit, 0 none)
	}

	private final Map<Integer, Pointer> pointers = new HashMap<Integer, Pointer>();
	private final Paint fill = new Paint(Paint.ANTI_ALIAS_FLAG), stroke = new Paint(Paint.ANTI_ALIAS_FLAG),
			text = new Paint(Paint.ANTI_ALIAS_FLAG), dashed = new Paint(Paint.ANTI_ALIAS_FLAG);
	private final Path arrow = new Path();
	private int sent = -1;

	/** A touch on none of the controls (while a name is asked for: brings the keyboard back) */
	Runnable onEmptyTouch;

	TouchControls(Activity activity) {
		super(activity);
		this.activity = activity;
		stroke.setStyle(Paint.Style.STROKE);
		stroke.setStrokeWidth(Ui.dp(activity, 2));
		dashed.setStyle(Paint.Style.STROKE);
		dashed.setStrokeWidth(Ui.dp(activity, 1.5f));
		dashed.setPathEffect(new DashPathEffect(new float[]{Ui.dp(activity, 8), Ui.dp(activity, 6)}, 0));
		text.setTextAlign(Paint.Align.CENTER);
		text.setTypeface(Typeface.create("sans-serif-condensed", Typeface.BOLD));
		controls = parseLayout(prefs(activity).getString("layout", DEFAULT_LAYOUT));
		touchMode = !hasGamepad();
		reloadSettings();
	}

	void reloadSettings() {
		Context c = getContext();
		scale = setting(c, "tc_size") / 100f;
		opacity = Math.max(0.1f, Math.min(1f, setting(c, "tc_opacity") / 100f));
		haptic = setting(c, "tc_haptic") != 0;
		mode = Math.max(0, Math.min(2, setting(c, "tc_mode")));
		updateShown();
		invalidate();
	}

	private static boolean hasGamepad() {
		for (int id : InputDevice.getDeviceIds()) {
			InputDevice d = InputDevice.getDevice(id);
			if (d != null && !d.isVirtual() && (d.getSources() & InputDevice.SOURCE_GAMEPAD) == InputDevice.SOURCE_GAMEPAD) {
				return true;
			}
		}
		return false;
	}

	/** All of the controls shown (else, in Off, the settings button alone) */
	private boolean full() {
		return editing || mode == 1 || (mode == 0 && touchMode);
	}

	private boolean visible(Control k) {
		return full() || (mode == 2 && k.action.equals("menu"));
	}

	private void updateShown() {
		boolean s = full() || mode == 2;
		if (!s) releaseAll();
		int v = s ? VISIBLE : INVISIBLE;	// (laid out meanwhile: a first touch can land on it at once)
		if (getVisibility() != v) setVisibility(v);
		invalidate();
	}

	/** Every touch on the activity (before the views): Automatic shows the controls */
	void onAnyTouch(MotionEvent e) {
		if (e.getActionMasked() == MotionEvent.ACTION_DOWN && !touchMode) {
			touchMode = true;
			updateShown();
		}
	}

	/** A gamepad was used: Automatic hides the controls */
	void onGamepadKey(KeyEvent e) {
		int src = e.getSource();
		if (touchMode && ((src & InputDevice.SOURCE_GAMEPAD) == InputDevice.SOURCE_GAMEPAD
				|| (src & InputDevice.SOURCE_JOYSTICK) == InputDevice.SOURCE_JOYSTICK)) {
			touchMode = false;
			updateShown();
		}
	}

	void onGamepadMotion(MotionEvent e) {
		if (!touchMode || (e.getSource() & InputDevice.SOURCE_JOYSTICK) != InputDevice.SOURCE_JOYSTICK) return;
		if (Math.abs(e.getAxisValue(MotionEvent.AXIS_X)) > 0.4f || Math.abs(e.getAxisValue(MotionEvent.AXIS_Y)) > 0.4f
				|| Math.abs(e.getAxisValue(MotionEvent.AXIS_HAT_X)) > 0.4f || Math.abs(e.getAxisValue(MotionEvent.AXIS_HAT_Y)) > 0.4f) {
			touchMode = false;
			updateShown();
		}
	}

	private float px(Control k) {
		return k.fx * getWidth();
	}

	private float py(Control k) {
		return k.fy * getHeight();
	}

	private float radius(Control k) {
		return Ui.dp(getContext(), k.size) * scale;
	}

	/** The control under a point: the nearest whose circle (and a margin round it) it is in */
	private Control hit(float x, float y) {
		Control best = null;
		float bestD = Float.MAX_VALUE;
		for (Control k : controls) {
			if (!visible(k)) continue;
			float r = radius(k) * (k.kind.equals("button") ? 1.25f : 1.5f);
			float d = (float) Math.hypot(x - px(k), y - py(k));
			if (d <= r && d / r < bestD) {
				best = k;
				bestD = d / r;
			}
		}
		return best;
	}

	@Override
	public boolean onTouchEvent(MotionEvent e) {
		if (editing) return editTouch(e);
		switch (e.getActionMasked()) {
			case MotionEvent.ACTION_DOWN:
			case MotionEvent.ACTION_POINTER_DOWN: {
				int i = e.getActionIndex();
				float x = e.getX(i), y = e.getY(i);
				Control k = hit(x, y);
				if (k == null) {
					if (onEmptyTouch != null) onEmptyTouch.run();
					break;
				}
				if (k.action.equals("menu")) {
					if (haptic) performHapticFeedback(HapticFeedbackConstants.VIRTUAL_KEY);
					releaseAll();
					showSettings();
					break;
				}
				Pointer p = new Pointer();
				p.control = k;
				p.x = p.cx = x;
				p.y = p.cy = y;
				if (k.kind.equals("stick") && Math.hypot(x - px(k), y - py(k)) > radius(k)) {
					p.cx = px(k);	// landed outside the circle: its own middle
					p.cy = py(k);
				}
				pointers.put(e.getPointerId(i), p);
				if (k.kind.equals("button") && haptic) performHapticFeedback(HapticFeedbackConstants.VIRTUAL_KEY);
				update(p);
				send();
				invalidate();
				break;
			}
			case MotionEvent.ACTION_MOVE:
				for (int i = 0; i < e.getPointerCount(); i++) {
					Pointer p = pointers.get(e.getPointerId(i));
					if (p == null) continue;
					p.x = e.getX(i);
					p.y = e.getY(i);
					update(p);
				}
				send();
				invalidate();
				break;
			case MotionEvent.ACTION_UP:
			case MotionEvent.ACTION_POINTER_UP:
				if (pointers.remove(e.getPointerId(e.getActionIndex())) != null) {
					send();
					invalidate();
				}
				break;
			case MotionEvent.ACTION_CANCEL:
				releaseAll();
				break;
			default:
				break;
		}
		return true;	// every touch is the controls'
	}

	/** A d-pad's or stick's direction from where the thumb is: one of four, none near the middle */
	private void update(Pointer p) {
		Control k = p.control;
		if (k.kind.equals("button")) return;
		float r = radius(k);
		float ox = k.kind.equals("stick") ? p.cx : px(k), oy = k.kind.equals("stick") ? p.cy : py(k);
		float dx = p.x - ox, dy = p.y - oy;
		float dead = r * (k.kind.equals("stick") ? 0.18f : 0.22f);
		int dir;
		if (Math.hypot(dx, dy) < dead) {
			dir = 0;
		} else {
			// The held axis keeps it until the other is clearly further (no flicker on the diagonal)
			boolean wasX = p.dir == B_LEFT || p.dir == B_RIGHT, wasY = p.dir == B_UP || p.dir == B_DOWN;
			float ax = Math.abs(dx) * (wasX ? 1.3f : 1f), ay = Math.abs(dy) * (wasY ? 1.3f : 1f);
			dir = ax >= ay ? (dx < 0 ? B_LEFT : B_RIGHT) : (dy < 0 ? B_UP : B_DOWN);
		}
		if (dir != p.dir) {
			if (dir != 0 && haptic) performHapticFeedback(HapticFeedbackConstants.CLOCK_TICK);
			p.dir = dir;
		}
	}

	private void releaseAll() {
		pointers.clear();
		send();
		invalidate();
	}

	/** What the controls hold now, to the game */
	private void send() {
		int mask = 0;
		for (Pointer p : pointers.values()) {
			mask |= p.control.kind.equals("button") ? bits(p.control.action) : p.dir;
		}
		if (mask == sent) return;
		sent = mask;
		try {
			nativeButtons(mask);
		} catch (UnsatisfiedLinkError ignored) {
		}
	}

	private static void pause(boolean on) {
		try {
			nativePause(on);
		} catch (UnsatisfiedLinkError ignored) {
		}
	}

	// --- Drawing ------------------------------------------------------------------------------------

	private Pointer pointerOf(Control k) {
		for (Pointer p : pointers.values()) {
			if (p.control == k) return p;
		}
		return null;
	}

	@Override
	protected void onDraw(Canvas canvas) {
		int a = (int) (255 * opacity);
		if (editing) {
			// Where the game's picture is
			float gw = Math.min(getWidth(), getHeight() * 4f / 3), gh = gw * 3 / 4;
			dashed.setColor(Color.argb(120, 255, 255, 255));
			canvas.drawRect((getWidth() - gw) / 2, (getHeight() - gh) / 2, (getWidth() + gw) / 2, (getHeight() + gh) / 2, dashed);
		}
		for (Control k : controls) {
			if (!visible(k)) continue;
			boolean sel = editing && k == selected;
			int line = sel ? Ui.ACCENT : Color.WHITE;
			float x = px(k), y = py(k), r = radius(k);
			int alpha = editing ? Math.max(a, 160) : a;
			Pointer p = pointerOf(k);
			if (k.kind.equals("stick")) {
				float cx = p != null ? p.cx : x, cy = p != null ? p.cy : y;
				fill.setColor(Color.argb(alpha / 3, 0, 0, 0));
				canvas.drawCircle(cx, cy, r, fill);
				stroke.setColor(withAlpha(line, alpha));
				canvas.drawCircle(cx, cy, r, stroke);
				drawArrows(canvas, cx, cy, r, p != null ? p.dir : 0, alpha, 0.78f);
				float kx = cx, ky = cy;
				if (p != null) {
					float dx = p.x - cx, dy = p.y - cy, len = (float) Math.hypot(dx, dy);
					if (len > r) {
						dx *= r / len;
						dy *= r / len;
					}
					kx += dx;
					ky += dy;
				}
				fill.setColor(withAlpha(p != null ? Ui.ACCENT : Color.WHITE, Math.min(255, alpha + 30)));
				canvas.drawCircle(kx, ky, r * 0.36f, fill);
				editName(canvas, k, "STICK");
				continue;
			}
			if (k.kind.equals("dpad")) {
				fill.setColor(Color.argb(alpha / 3, 0, 0, 0));
				canvas.drawCircle(x, y, r, fill);
				stroke.setColor(withAlpha(line, alpha));
				canvas.drawCircle(x, y, r, stroke);
				canvas.drawCircle(x, y, r * 0.22f, stroke);
				drawArrows(canvas, x, y, r, p != null ? p.dir : 0, alpha, 0.62f);
				editName(canvas, k, "D-PAD");
				continue;
			}
			boolean down = p != null;
			fill.setColor(down ? withAlpha(Ui.ACCENT, Math.min(255, alpha + 40)) : Color.argb(alpha / 2, 0, 0, 0));
			canvas.drawCircle(x, y, r, fill);
			stroke.setColor(withAlpha(line, alpha));
			canvas.drawCircle(x, y, r, stroke);
			text.setColor(withAlpha(down ? Ui.ON_ACCENT : Color.WHITE, Math.min(255, alpha + 60)));
			text.setTextSize(Math.max(Ui.dp(getContext(), 9), r * (k.label.length() > 3 ? 0.4f : 0.5f)));
			Paint.FontMetrics fm = text.getFontMetrics();
			canvas.drawText(k.label, x, y - (fm.ascent + fm.descent) / 2, text);
		}
	}

	/** The four arrows of a d-pad or stick, the held one lit, at at (of r) from the middle */
	private void drawArrows(Canvas canvas, float x, float y, float r, int dir, int alpha, float at) {
		int[] dirs = {B_UP, B_DOWN, B_LEFT, B_RIGHT};
		float[][] v = {{0, -1}, {0, 1}, {-1, 0}, {1, 0}};
		float s = r * 0.2f;
		for (int i = 0; i < 4; i++) {
			float ax = x + v[i][0] * r * at, ay = y + v[i][1] * r * at;
			// a triangle pointing out: its tip further out, its base across
			arrow.reset();
			arrow.moveTo(ax + v[i][0] * s, ay + v[i][1] * s);
			arrow.lineTo(ax - v[i][0] * s * 0.6f + v[i][1] * s, ay - v[i][1] * s * 0.6f + v[i][0] * s);
			arrow.lineTo(ax - v[i][0] * s * 0.6f - v[i][1] * s, ay - v[i][1] * s * 0.6f - v[i][0] * s);
			arrow.close();
			boolean on = dir == dirs[i];
			fill.setColor(withAlpha(on ? Ui.ACCENT : Color.WHITE, on ? Math.min(255, alpha + 80) : Math.min(255, alpha + 20)));
			canvas.drawPath(arrow, fill);
		}
	}

	private void editName(Canvas canvas, Control k, String name) {
		if (!editing) return;
		text.setColor(withAlpha(Color.WHITE, 230));
		text.setTextSize(Ui.dp(getContext(), 12));
		canvas.drawText(name, px(k), py(k) + radius(k) + Ui.dp(getContext(), 16), text);
	}

	private static int withAlpha(int color, int alpha) {
		return Color.argb(Math.max(0, Math.min(255, alpha)), Color.red(color), Color.green(color), Color.blue(color));
	}

	// --- Settings (the ⚙ button: the game paused meanwhile) -----------------------------------------

	private Dialog settings;

	/** A dialog closed: the system bars (and their space) hidden again */
	private final DialogInterface.OnDismissListener fullScreenAgain = new DialogInterface.OnDismissListener() {
		@Override
		public void onDismiss(DialogInterface d) {
			Immersive.apply(activity);
		}
	};
	private boolean reopenSettings;	// (Reset: shown again with the new values, the game still paused)

	void showSettings() {
		if (settings != null && settings.isShowing()) return;
		pause(true);
		final Context c = activity;
		final Dialog d = new Dialog(c, android.R.style.Theme_DeviceDefault_Dialog_NoActionBar);
		settings = d;
		LinearLayout list = new LinearLayout(c);
		list.setOrientation(LinearLayout.VERTICAL);
		int pad = Ui.dp(c, 18);
		list.setPadding(pad, pad, pad, pad);
		list.setBackground(Ui.panel(c));
		list.addView(Ui.text(c, "Touch controls", 22, Ui.TEXT, Ui.HEAD));
		TextView note = Ui.text(c, "The game is paused.", 13, Ui.DIM, Ui.BODY);
		note.setPadding(0, 0, 0, Ui.dp(c, 10));
		list.addView(note);

		final boolean[] editAfter = {false};
		Button edit = Ui.secondaryButton(c, "Edit layout");
		edit.setOnClickListener(new View.OnClickListener() {
			@Override
			public void onClick(View v) {
				editAfter[0] = true;
				d.dismiss();
			}
		});
		list.addView(edit, wrap(c, 0));

		list.addView(sectionLabel(c, "Show"));
		final LinearLayout modes = new LinearLayout(c);
		modes.setOrientation(LinearLayout.HORIZONTAL);
		for (int i = 0; i < MODES.length; i++) {
			final int m = i;
			Button b = Ui.secondaryButton(c, MODES[i]);
			Ui.choiceOn(b, i == mode);
			b.setOnClickListener(new View.OnClickListener() {
				@Override
				public void onClick(View v) {
					setSetting(c, "tc_mode", m);
					reloadSettings();
					for (int j = 0; j < modes.getChildCount(); j++) Ui.choiceOn((Button) modes.getChildAt(j), j == m);
				}
			});
			LinearLayout.LayoutParams lp = new LinearLayout.LayoutParams(ViewGroup.LayoutParams.WRAP_CONTENT,
					ViewGroup.LayoutParams.WRAP_CONTENT);
			lp.rightMargin = Ui.dp(c, 6);
			modes.addView(b, lp);
		}
		list.addView(modes);
		TextView modeNote = Ui.text(c, "Automatic: shown once you touch the screen, hidden when a gamepad is used. "
				+ "Off: the ⚙ button alone.", 12, Ui.DIM, Ui.BODY);
		modeNote.setPadding(0, Ui.dp(c, 4), 0, 0);
		list.addView(modeNote);

		list.addView(slider(c, "Size", "tc_size", 50, 200));
		list.addView(slider(c, "Opacity", "tc_opacity", 10, 100));

		list.addView(sectionLabel(c, "Vibrate"));
		final LinearLayout vib = new LinearLayout(c);
		String[] onOff = {"On", "Off"};
		for (int i = 0; i < 2; i++) {
			final int on = 1 - i;
			Button b = Ui.secondaryButton(c, onOff[i]);
			Ui.choiceOn(b, haptic == (on == 1));
			b.setOnClickListener(new View.OnClickListener() {
				@Override
				public void onClick(View v) {
					setSetting(c, "tc_haptic", on);
					reloadSettings();
					for (int j = 0; j < vib.getChildCount(); j++) Ui.choiceOn((Button) vib.getChildAt(j), (1 - j) == on);
				}
			});
			LinearLayout.LayoutParams lp = new LinearLayout.LayoutParams(ViewGroup.LayoutParams.WRAP_CONTENT,
					ViewGroup.LayoutParams.WRAP_CONTENT);
			lp.rightMargin = Ui.dp(c, 6);
			vib.addView(b, lp);
		}
		list.addView(vib);

		LinearLayout bottom = new LinearLayout(c);
		bottom.setOrientation(LinearLayout.HORIZONTAL);
		bottom.setGravity(Gravity.END);
		bottom.setPadding(0, Ui.dp(c, 16), 0, 0);
		Button reset = Ui.secondaryButton(c, "Reset");
		reset.setOnClickListener(new View.OnClickListener() {
			@Override
			public void onClick(View v) {
				confirmReset(d);
			}
		});
		Button resume = Ui.primaryButton(c, "Resume");
		resume.setOnClickListener(new View.OnClickListener() {
			@Override
			public void onClick(View v) {
				d.dismiss();
			}
		});
		bottom.addView(reset);
		LinearLayout.LayoutParams rp = new LinearLayout.LayoutParams(ViewGroup.LayoutParams.WRAP_CONTENT,
				ViewGroup.LayoutParams.WRAP_CONTENT);
		rp.leftMargin = Ui.dp(c, 8);
		bottom.addView(resume, rp);
		list.addView(bottom);

		ScrollView sv = new ScrollView(c);
		sv.addView(list);
		d.setContentView(sv);
		d.setOnDismissListener(new DialogInterface.OnDismissListener() {
			@Override
			public void onDismiss(DialogInterface di) {
				settings = null;
				Immersive.apply(activity);
				if (reopenSettings) {
					reopenSettings = false;
					showSettings();
				} else if (editAfter[0]) {
					edit(new Runnable() {
						@Override
						public void run() {
							showSettings();
						}
					});
				} else {
					pause(false);
				}
			}
		});
		android.view.Window w = d.getWindow();
		if (w != null) {
			w.setBackgroundDrawable(new ColorDrawable(Color.TRANSPARENT));
			w.setLayout(Math.min(getResources().getDisplayMetrics().widthPixels * 9 / 10, Ui.dp(c, 520)),
					ViewGroup.LayoutParams.WRAP_CONTENT);
			// (not focusable while shown, so the system bars stay hidden)
			w.setFlags(android.view.WindowManager.LayoutParams.FLAG_NOT_FOCUSABLE,
					android.view.WindowManager.LayoutParams.FLAG_NOT_FOCUSABLE);
		}
		d.show();
		if (w != null) {
			Ui.immersive(w);
			w.clearFlags(android.view.WindowManager.LayoutParams.FLAG_NOT_FOCUSABLE);
		}
		resume.requestFocus();
	}

	private static TextView sectionLabel(Context c, String s) {
		TextView t = Ui.label(c, s);
		t.setPadding(0, Ui.dp(c, 14), 0, Ui.dp(c, 6));
		return t;
	}

	private static LinearLayout.LayoutParams wrap(Context c, int top) {
		LinearLayout.LayoutParams lp = new LinearLayout.LayoutParams(ViewGroup.LayoutParams.WRAP_CONTENT,
				ViewGroup.LayoutParams.WRAP_CONTENT);
		lp.topMargin = Ui.dp(c, top);
		return lp;
	}

	private View slider(final Context c, final String title, final String id, final int min, int max) {
		LinearLayout box = new LinearLayout(c);
		box.setOrientation(LinearLayout.VERTICAL);
		final TextView label = sectionLabel(c, title + "  " + setting(c, id) + "%");
		box.addView(label);
		SeekBar bar = new SeekBar(c);
		bar.setMax(max - min);
		bar.setProgress(setting(c, id) - min);
		bar.setKeyProgressIncrement(5);
		bar.setOnSeekBarChangeListener(new SeekBar.OnSeekBarChangeListener() {
			@Override
			public void onProgressChanged(SeekBar s, int progress, boolean fromUser) {
				setSetting(c, id, progress + min);
				label.setText((title + "  " + (progress + min) + "%").toUpperCase(Locale.US));
				reloadSettings();
			}

			@Override
			public void onStartTrackingTouch(SeekBar s) {
			}

			@Override
			public void onStopTrackingTouch(SeekBar s) {
			}
		});
		box.addView(bar, new LinearLayout.LayoutParams(ViewGroup.LayoutParams.MATCH_PARENT,
				ViewGroup.LayoutParams.WRAP_CONTENT));
		return box;
	}

	private void confirmReset(final Dialog settingsDialog) {
		new AlertDialog.Builder(activity, android.R.style.Theme_DeviceDefault_Dialog_Alert)
				.setMessage("Put the touch controls back as they were at first: the layout, size, opacity and the rest?")
				.setPositiveButton("Reset", new DialogInterface.OnClickListener() {
					@Override
					public void onClick(DialogInterface dialog, int which) {
						prefs(activity).edit().clear().apply();
						controls = parseLayout(DEFAULT_LAYOUT);
						reloadSettings();
						reopenSettings = true;
						settingsDialog.dismiss();
					}
				})
				.setNegativeButton("Cancel", null)
				.setOnDismissListener(fullScreenAgain)
				.show();
	}

	// --- Editing ------------------------------------------------------------------------------------

	private float dragX, dragY;
	private Control dragging;
	private Runnable onEditChanged;

	private boolean editTouch(MotionEvent e) {
		switch (e.getActionMasked()) {
			case MotionEvent.ACTION_DOWN: {
				dragging = hit(e.getX(), e.getY());
				selected = dragging;
				dragX = e.getX();
				dragY = e.getY();
				if (onEditChanged != null) onEditChanged.run();
				invalidate();
				break;
			}
			case MotionEvent.ACTION_MOVE:
				if (dragging != null && getWidth() > 0 && getHeight() > 0) {
					dragging.fx += (e.getX() - dragX) / getWidth();
					dragging.fy += (e.getY() - dragY) / getHeight();
					dragX = e.getX();
					dragY = e.getY();
					dragging.fx = Math.max(0, Math.min(1, dragging.fx));
					dragging.fy = Math.max(0, Math.min(1, dragging.fy));
					invalidate();
				}
				break;
			case MotionEvent.ACTION_UP:
			case MotionEvent.ACTION_CANCEL:
				if (dragging != null) saveLayout();
				dragging = null;
				break;
			default:
				break;
		}
		return true;
	}

	private void resizeSelected(float factor) {
		if (selected == null) return;
		selected.size = Math.max(14, Math.min(150, selected.size * factor));
		saveLayout();
		invalidate();
	}

	private void removeSelected() {
		if (selected == null) return;
		if (selected.action.equals("menu")) {
			int menus = 0;
			for (Control k : controls) if (k.action.equals("menu")) menus++;
			if (menus < 2) {
				new AlertDialog.Builder(activity, android.R.style.Theme_DeviceDefault_Dialog_Alert)
						.setMessage("Keep one ⚙ button: it is the way back to these settings.")
						.setPositiveButton("OK", null).setOnDismissListener(fullScreenAgain).show();
				return;
			}
		}
		controls.remove(selected);
		selected = null;
		saveLayout();
		invalidate();
	}

	private static final String[] PAD_KINDS = {"dpad", "stick"};
	private static final String[] PAD_NAMES = {"D-pad (fixed: the arrow nearest your thumb)",
			"Stick (where your thumb lands is the middle)"};

	private void changeSelected() {
		final Control k = selected;
		if (k == null) return;
		if (!k.kind.equals("button")) {
			new AlertDialog.Builder(activity, android.R.style.Theme_DeviceDefault_Dialog_Alert)
					.setTitle("This control")
					.setItems(PAD_NAMES, new DialogInterface.OnClickListener() {
						@Override
						public void onClick(DialogInterface dialog, int which) {
							k.kind = PAD_KINDS[which];
							saveLayout();
							invalidate();
						}
					})
					.setOnDismissListener(fullScreenAgain)
				.show();
			return;
		}
		final String[] titles = new String[BUTTON_ACTIONS.length];
		for (int i = 0; i < titles.length; i++) titles[i] = BUTTON_ACTIONS[i][2] + "   (" + BUTTON_ACTIONS[i][1] + ")";
		new AlertDialog.Builder(activity, android.R.style.Theme_DeviceDefault_Dialog_Alert)
				.setTitle("This button does")
				.setItems(titles, new DialogInterface.OnClickListener() {
					@Override
					public void onClick(DialogInterface dialog, int which) {
						k.action = BUTTON_ACTIONS[which][0];
						k.label = BUTTON_ACTIONS[which][1];
						saveLayout();
						invalidate();
						if (onEditChanged != null) onEditChanged.run();
					}
				})
				.setOnDismissListener(fullScreenAgain)
				.show();
	}

	private void addControl() {
		final List<String> titles = new ArrayList<String>();
		final List<String> lines = new ArrayList<String>();
		titles.add("D-pad");
		lines.add("dpad 0.5 0.5 64");
		titles.add("Stick");
		lines.add("stick 0.5 0.5 64");
		for (String[] b : BUTTON_ACTIONS) {
			titles.add("Button: " + b[2]);
			lines.add("button 0.5 0.5 30 " + b[0] + " " + b[1]);
		}
		new AlertDialog.Builder(activity, android.R.style.Theme_DeviceDefault_Dialog_Alert)
				.setTitle("Add")
				.setItems(titles.toArray(new String[0]), new DialogInterface.OnClickListener() {
					@Override
					public void onClick(DialogInterface dialog, int which) {
						Control k = Control.parse(lines.get(which));
						if (k != null) {
							controls.add(k);
							selected = k;
							saveLayout();
							invalidate();
							if (onEditChanged != null) onEditChanged.run();
						}
					}
				})
				.setOnDismissListener(fullScreenAgain)
				.show();
	}

	private void resetLayout() {
		new AlertDialog.Builder(activity, android.R.style.Theme_DeviceDefault_Dialog_Alert)
				.setMessage("Put the controls back where they were at first?")
				.setPositiveButton("Reset", new DialogInterface.OnClickListener() {
					@Override
					public void onClick(DialogInterface dialog, int which) {
						controls = parseLayout(DEFAULT_LAYOUT);
						selected = null;
						saveLayout();
						invalidate();
						if (onEditChanged != null) onEditChanged.run();
					}
				})
				.setNegativeButton("Cancel", null)
				.setOnDismissListener(fullScreenAgain)
				.show();
	}

	/** The layout editor, over the paused game; done runs when it closes */
	void edit(final Runnable done) {
		final ViewGroup parent = (ViewGroup) getParent();
		releaseAll();
		editing = true;
		selected = null;
		updateShown();
		final FrameLayout bar = new FrameLayout(activity);
		LinearLayout tools = new LinearLayout(activity);
		tools.setOrientation(LinearLayout.HORIZONTAL);
		tools.setGravity(Gravity.CENTER_VERTICAL);
		tools.setBackground(Ui.panel(activity));
		int pad = Ui.dp(activity, 6);
		tools.setPadding(pad, pad, pad, pad);
		final TextView hint = Ui.text(activity, "", 12, Ui.DIM, Ui.BODY);
		hint.setPadding(Ui.dp(activity, 8), 0, Ui.dp(activity, 8), 0);
		hint.setMaxWidth(Ui.dp(activity, 170));
		tools.addView(hint);
		final List<Button> needSelection = new ArrayList<Button>();
		String[] names = {"Add", "Bigger", "Smaller", "Change", "Remove", "Reset", "Done"};
		Button doneButton = null;
		for (final String n : names) {
			Button b = n.equals("Done") ? Ui.primaryButton(activity, n) : Ui.secondaryButton(activity, n);
			b.setPadding(Ui.dp(activity, 11), Ui.dp(activity, 8), Ui.dp(activity, 11), Ui.dp(activity, 8));
			b.setOnClickListener(new View.OnClickListener() {
				@Override
				public void onClick(View v) {
					switch (n) {
						case "Add": addControl(); break;
						case "Bigger": resizeSelected(1.12f); break;
						case "Smaller": resizeSelected(1 / 1.12f); break;
						case "Change": changeSelected(); break;
						case "Remove": removeSelected(); break;
						case "Reset": resetLayout(); break;
						default:
							parent.removeView(bar);
							editing = false;
							selected = null;
							onEditChanged = null;
							updateShown();
							if (done != null) done.run();
							return;
					}
					if (onEditChanged != null) onEditChanged.run();
				}
			});
			LinearLayout.LayoutParams lp = new LinearLayout.LayoutParams(ViewGroup.LayoutParams.WRAP_CONTENT,
					ViewGroup.LayoutParams.WRAP_CONTENT);
			lp.leftMargin = Ui.dp(activity, 5);
			tools.addView(b, lp);
			if (n.equals("Bigger") || n.equals("Smaller") || n.equals("Change") || n.equals("Remove")) needSelection.add(b);
			if (n.equals("Done")) doneButton = b;
		}
		onEditChanged = new Runnable() {
			@Override
			public void run() {
				for (Button b : needSelection) {
					b.setEnabled(selected != null);
					b.setAlpha(selected != null ? 1f : 0.4f);
				}
				if (selected == null) {
					hint.setText("Drag a control to move it, or tap it to pick it.");
				} else if (selected.kind.equals("button")) {
					hint.setText(actionTitle(selected.action));
				} else {
					hint.setText(selected.kind.equals("dpad") ? "D-pad" : "Stick");
				}
			}
		};
		onEditChanged.run();
		bar.addView(tools, new FrameLayout.LayoutParams(ViewGroup.LayoutParams.WRAP_CONTENT,
				ViewGroup.LayoutParams.WRAP_CONTENT, Gravity.CENTER_HORIZONTAL | Gravity.BOTTOM));
		bar.setPadding(0, 0, 0, Ui.dp(activity, 10));
		// The bar takes touches only on its buttons: the rest reach the controls underneath
		parent.addView(bar, new ViewGroup.LayoutParams(ViewGroup.LayoutParams.MATCH_PARENT,
				ViewGroup.LayoutParams.MATCH_PARENT));
		if (doneButton != null) doneButton.requestFocus();
	}

	boolean isEditing() {
		return editing;
	}

	boolean settingsShown() {
		return settings != null && settings.isShowing();
	}
}
