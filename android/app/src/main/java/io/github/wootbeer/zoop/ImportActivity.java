package io.github.wootbeer.zoop;

import android.app.Activity;
import android.app.AlertDialog;
import android.content.ActivityNotFoundException;
import android.content.Context;
import android.content.DialogInterface;
import android.content.Intent;
import android.graphics.Color;
import android.net.Uri;
import android.os.Build;
import android.os.Bundle;
import android.os.Environment;
import android.provider.Settings;
import android.text.InputType;
import android.util.DisplayMetrics;
import android.view.Gravity;
import android.view.View;
import android.widget.Button;
import android.widget.EditText;
import android.widget.LinearLayout;
import android.widget.ProgressBar;
import android.widget.TextView;
import android.widget.Toast;

import java.io.File;
import java.util.ArrayList;
import java.util.List;

import io.github.wootbeer.zoop.DataImporter.CopyJob;
import io.github.wootbeer.zoop.DataImporter.Source;

/**
 * The Descore asset picker (from Descent GX), for Zoop. The game files aren't in the APK, so the
 * player picks the folder of their own copy of Zoop through the Storage Access Framework -- or
 * types a path on devices with no folder picker (Android TV) -- and it is copied into the app's
 * files folder, where the game looks. Finishes with RESULT_OK once the files are in place.
 * The buttons can be reached with a gamepad's d-pad (handhelds such as the Retroid Pocket).
 */
public class ImportActivity extends Activity {
	private static final int REQUEST_CODE_OPEN_DATA_FOLDER = 4242;

	private TextView progressText;
	private ProgressBar progressBar;

	/** The folder the game reads: Android/data/<package>/files */
	static File dataDir(Context c) {
		File d = c.getExternalFilesDir(null);
		return d != null ? d : c.getFilesDir();
	}

	/** True if the game files are there (GFX/ZOOP.OUT, in any letter case), as the game checks. */
	static boolean haveGameFiles(Context c) {
		File d = dataDir(c);
		return isGameDir(d) || isGameDir(new File(d, "Zoop95"));
	}

	private static File childIgnoreCase(File dir, String name) {
		File[] files = dir.listFiles();
		if (files != null) {
			for (File f : files) {
				if (f.getName().equalsIgnoreCase(name)) return f;
			}
		}
		return null;
	}

	private static boolean isGameDir(File d) {
		File gfx = childIgnoreCase(d, "GFX");
		return gfx != null && gfx.isDirectory() && childIgnoreCase(gfx, "ZOOP.OUT") != null;
	}

	@Override
	protected void onCreate(Bundle savedInstanceState) {
		super.onCreate(savedInstanceState);
		setImmersive();
		showDataPicker(null);
	}

	// --- Picker screen -----------------------------------------------------------------------

	private void showDataPicker(String errorMessage) {
		LinearLayout layout = new LinearLayout(this);
		layout.setOrientation(LinearLayout.VERTICAL);
		layout.setGravity(Gravity.CENTER);
		layout.setBackgroundColor(Color.BLACK);
		int pad = (int) dpToPx(24);
		layout.setPadding(pad, pad, pad, pad);

		TextView title = new TextView(this);
		title.setText("Zoop game files");
		title.setTextColor(Color.WHITE);
		title.setTextSize(22);
		title.setGravity(Gravity.CENTER);
		layout.addView(title);

		TextView message = new TextView(this);
		message.setText("Select the folder of your own copy of Zoop (1995, DOS): the folder that contains " +
				"the GFX and SFX folders, SAMPLE.OPL and ZOOP.WVL. A folder that has it inside (such as Zoop95) " +
				"works too.\n\nThe files (about 4 MB) are copied into the app.");
		message.setTextColor(Color.LTGRAY);
		message.setGravity(Gravity.CENTER);
		message.setPadding(0, (int) dpToPx(16), 0, (int) dpToPx(16));
		layout.addView(message);

		if (errorMessage != null) {
			TextView error = new TextView(this);
			error.setText(errorMessage);
			error.setTextColor(Color.rgb(255, 120, 120));
			error.setGravity(Gravity.CENTER);
			error.setPadding(0, 0, 0, (int) dpToPx(16));
			layout.addView(error);
		}

		Button chooseButton = new Button(this);
		chooseButton.setText("Choose Folder");
		chooseButton.setOnClickListener(new View.OnClickListener() {
			@Override
			public void onClick(View v) {
				openFolderPicker();
			}
		});
		layout.addView(chooseButton);

		// Always offer the typed-path route too, in case the device's picker is missing or broken
		// in a way we can't detect (e.g. it opens but only shows an error).
		Button typeButton = new Button(this);
		typeButton.setText("Type Folder Path");
		typeButton.setOnClickListener(new View.OnClickListener() {
			@Override
			public void onClick(View v) {
				showTypedFolderDialog();
			}
		});
		layout.addView(typeButton);

		setContentView(layout);
		chooseButton.requestFocus();
	}

	private void showCopyingProgress() {
		LinearLayout layout = new LinearLayout(this);
		layout.setOrientation(LinearLayout.VERTICAL);
		layout.setGravity(Gravity.CENTER);
		layout.setBackgroundColor(Color.BLACK);
		int pad = (int) dpToPx(48);
		layout.setPadding(pad, pad, pad, pad);

		progressBar = new ProgressBar(this, null, android.R.attr.progressBarStyleHorizontal);
		progressBar.setMax(1000);
		layout.addView(progressBar, new LinearLayout.LayoutParams(LinearLayout.LayoutParams.MATCH_PARENT,
				LinearLayout.LayoutParams.WRAP_CONTENT));

		progressText = new TextView(this);
		progressText.setText("Looking for the game files...");
		progressText.setTextColor(Color.WHITE);
		progressText.setGravity(Gravity.CENTER);
		progressText.setPadding(0, (int) dpToPx(16), 0, 0);
		layout.addView(progressText);

		setContentView(layout);
	}

	private void setProgress(final String text, final long done, final long total) {
		runOnUiThread(new Runnable() {
			@Override
			public void run() {
				if (progressText != null) {
					progressText.setText(text);
				}
				if (progressBar != null && total > 0) {
					progressBar.setProgress((int) (done * 1000 / total));
				}
			}
		});
	}

	private void openFolderPicker() {
		if (!DataImporter.hasUsableFolderPicker(this)) {
			showTypedFolderDialog();
			return;
		}
		try {
			Intent intent = new Intent(Intent.ACTION_OPEN_DOCUMENT_TREE);
			startActivityForResult(intent, REQUEST_CODE_OPEN_DATA_FOLDER);
		} catch (ActivityNotFoundException e) {
			// No system folder picker (e.g. Android TV): let the user type the folder instead.
			showTypedFolderDialog();
		}
	}

	@Override
	protected void onActivityResult(int requestCode, int resultCode, Intent data) {
		super.onActivityResult(requestCode, resultCode, data);
		if (requestCode == REQUEST_CODE_OPEN_DATA_FOLDER) {
			if (resultCode != RESULT_OK || data == null || data.getData() == null) {
				// User cancelled -- leave the picker screen showing so they can try again.
				return;
			}
			importInBackground(Source.fromTree(data.getData()));
		}
	}

	// --- Fallback for devices without a system folder picker (Android TV) -------------------

	/**
	 * Asks for a folder path to import from. Needs "All files access" for most locations; the
	 * app's own external folder (where adb push can put files) needs no permission.
	 */
	private void showTypedFolderDialog() {
		final File appDir = getExternalFilesDir(null);
		final EditText input = new EditText(this);
		input.setSingleLine(true);
		input.setInputType(InputType.TYPE_CLASS_TEXT | InputType.TYPE_TEXT_VARIATION_URI);
		input.setText(Environment.getExternalStorageDirectory().getPath());
		input.setSelection(input.getText().length());

		String msg = "Type the path of the folder that contains your Zoop files (the GFX and SFX folders)."
				+ "\n\nReading most folders needs \"All files access\" (use the button below). "
				+ "Alternatively, copy the files to the app's own folder, where the game reads them directly:\n"
				+ (appDir != null ? appDir.getPath() : "(unavailable)");

		AlertDialog.Builder b = new AlertDialog.Builder(this);
		b.setTitle("Enter folder path");
		b.setMessage(msg);
		b.setView(input);
		b.setCancelable(false);
		b.setPositiveButton("Import", null);
		b.setNeutralButton("All files access", null);
		b.setNegativeButton("Cancel", null);
		final AlertDialog dialog = b.create();
		dialog.show();
		// Set the listeners after show() so the dialog stays open when the import can't proceed.
		dialog.getButton(DialogInterface.BUTTON_POSITIVE).setOnClickListener(new View.OnClickListener() {
			@Override
			public void onClick(View v) {
				File dir = new File(input.getText().toString().trim());
				File[] listing = dir.listFiles();
				if (!dir.isDirectory() || listing == null) {
					Toast.makeText(ImportActivity.this, dir.isDirectory()
							? "Can't read that folder. Grant \"All files access\" first."
							: "That folder doesn't exist.", Toast.LENGTH_LONG).show();
					return;
				}
				dialog.dismiss();
				importInBackground(Source.fromFile(dir));
			}
		});
		dialog.getButton(DialogInterface.BUTTON_NEUTRAL).setOnClickListener(new View.OnClickListener() {
			@Override
			public void onClick(View v) {
				requestAllFilesAccess();
			}
		});
		dialog.getButton(DialogInterface.BUTTON_NEGATIVE).setOnClickListener(new View.OnClickListener() {
			@Override
			public void onClick(View v) {
				dialog.dismiss();
			}
		});
	}

	private void requestAllFilesAccess() {
		if (Build.VERSION.SDK_INT >= 30) {
			if (Environment.isExternalStorageManager()) {
				Toast.makeText(this, "All files access is already granted.", Toast.LENGTH_SHORT).show();
				return;
			}
			try {
				startActivity(new Intent(Settings.ACTION_MANAGE_APP_ALL_FILES_ACCESS_PERMISSION,
						Uri.parse("package:" + getPackageName())));
				return;
			} catch (RuntimeException e) {
				// fall through to the general list
			}
			try {
				startActivity(new Intent(Settings.ACTION_MANAGE_ALL_FILES_ACCESS_PERMISSION));
				return;
			} catch (RuntimeException e) {
				// fall through
			}
			Toast.makeText(this, "Can't open the settings screen. Grant access with: adb shell appops set --uid "
					+ getPackageName() + " MANAGE_EXTERNAL_STORAGE allow", Toast.LENGTH_LONG).show();
		} else if (Build.VERSION.SDK_INT >= 23) {
			requestPermissions(new String[]{"android.permission.READ_EXTERNAL_STORAGE"}, 4244);
		}
	}

	// --- Import --------------------------------------------------------------------------------

	private void importInBackground(final Source root) {
		showCopyingProgress();
		new Thread(new Runnable() {
			@Override
			public void run() {
				String error;
				try {
					error = doImport(root);
				} catch (RuntimeException e) {
					error = "Couldn't copy the game files: " + e;
				}
				final String result = error;
				runOnUiThread(new Runnable() {
					@Override
					public void run() {
						if (result != null) {
							showDataPicker(result);
						} else if (!haveGameFiles(ImportActivity.this)) {
							showDataPicker("The copy finished but the game files are still missing.");
						} else {
							setResult(RESULT_OK);
							if (getCallingActivity() == null) {
								// opened from the "Change game files" shortcut: go on to the game
								startActivity(new Intent(ImportActivity.this, ZoopActivity.class));
							}
							finish();
						}
					}
				});
			}
		}).start();
	}

	/** The folder holding GFX/ZOOP.OUT: the picked one, or one up to two levels inside it. */
	private Source findGameRoot(Source dir, int depth) {
		List<Source> children = DataImporter.listChildren(this, dir);
		Source gfx = DataImporter.findChild(children, "GFX", true);
		if (gfx != null && DataImporter.findChild(DataImporter.listChildren(this, gfx), "ZOOP.OUT", false) != null) {
			return dir;
		}
		if (depth < 2) {
			for (Source s : children) {
				if (s.isDir) {
					Source found = findGameRoot(s, depth + 1);
					if (found != null) return found;
				}
			}
		}
		return null;
	}

	/** Runs on a background thread. Returns null on success, or a user-facing error message. */
	private String doImport(Source root) {
		setProgress("Looking for the game files...", 0, 0);
		Source game = findGameRoot(root, 0);
		if (game == null) {
			return "Couldn't find Zoop's GFX folder (with ZOOP.OUT) in that folder. "
					+ "Please pick the folder of your Zoop install.";
		}
		List<CopyJob> jobs = new ArrayList<CopyJob>();
		DataImporter.collectAll(this, game, "", 0, jobs);
		return DataImporter.copy(this, dataDir(this), jobs, new DataImporter.Progress() {
			@Override
			public void update(String text, long done, long total) {
				setProgress(text, done, total);
			}
		});
	}

	private float dpToPx(float dp) {
		DisplayMetrics metrics = getResources().getDisplayMetrics();
		return dp * ((float) metrics.densityDpi / DisplayMetrics.DENSITY_DEFAULT);
	}

	/** Enables immersive mode, hiding navigation controls */
	private void setImmersive() {
		getWindow().getDecorView().setSystemUiVisibility(
				View.SYSTEM_UI_FLAG_LAYOUT_STABLE
						| View.SYSTEM_UI_FLAG_LAYOUT_HIDE_NAVIGATION
						| View.SYSTEM_UI_FLAG_LAYOUT_FULLSCREEN
						| View.SYSTEM_UI_FLAG_HIDE_NAVIGATION
						| View.SYSTEM_UI_FLAG_FULLSCREEN
						| View.SYSTEM_UI_FLAG_IMMERSIVE_STICKY);
	}
}
