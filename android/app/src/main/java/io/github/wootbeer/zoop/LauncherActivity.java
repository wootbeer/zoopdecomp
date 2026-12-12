package io.github.wootbeer.zoop;

import android.app.Activity;
import android.content.Intent;
import android.os.Bundle;

/**
 * Starts the game, or first the asset picker when the game files haven't been imported yet.
 */
public class LauncherActivity extends Activity {
	private static final int REQUEST_IMPORT = 1;

	@Override
	protected void onCreate(Bundle savedInstanceState) {
		super.onCreate(savedInstanceState);
		if (savedInstanceState != null) {
			return;     // recreated while the picker is open: wait for its result
		}
		if (ImportActivity.haveGameFiles(this)) {
			startGame();
		} else {
			startActivityForResult(new Intent(this, ImportActivity.class), REQUEST_IMPORT);
		}
	}

	@Override
	protected void onActivityResult(int requestCode, int resultCode, Intent data) {
		super.onActivityResult(requestCode, resultCode, data);
		if (requestCode == REQUEST_IMPORT && resultCode == RESULT_OK) {
			startGame();
		} else {
			finish();
		}
	}

	private void startGame() {
		startActivity(new Intent(this, ZoopActivity.class));
		finish();
	}
}
