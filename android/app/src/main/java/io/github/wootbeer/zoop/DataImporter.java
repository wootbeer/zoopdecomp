package io.github.wootbeer.zoop;

import android.content.Context;
import android.database.Cursor;
import android.net.Uri;
import android.provider.DocumentsContract;

import java.io.Closeable;
import java.io.File;
import java.io.FileOutputStream;
import java.io.IOException;
import java.io.InputStream;
import java.io.OutputStream;
import java.util.ArrayList;
import java.util.List;

/**
 * Walking a picked folder (Storage Access Framework tree, or a plain path on devices without a
 * folder picker) and copying files out of it into app storage. From the Descore asset picker
 * (Descent GX), used by {@link ImportActivity}.
 */
final class DataImporter {
	private DataImporter() {
	}

	/**
	 * A file or folder in the picked location: either a SAF document (tree URI + document id)
	 * or, for the typed-path route, a plain File.
	 */
	static final class Source {
		final String name;
		final boolean isDir;
		final long size;
		final Uri treeUri;
		final String docId;
		final File file;

		private Source(String name, boolean isDir, long size, Uri treeUri, String docId, File file) {
			this.name = name;
			this.isDir = isDir;
			this.size = size;
			this.treeUri = treeUri;
			this.docId = docId;
			this.file = file;
		}

		static Source fromTree(Uri treeUri) {
			return new Source("", true, -1, treeUri, DocumentsContract.getTreeDocumentId(treeUri), null);
		}

		static Source fromFile(File file) {
			return new Source(file.getName(), file.isDirectory(), file.isDirectory() ? -1 : file.length(), null, null, file);
		}

		Uri uri() {
			return file != null ? Uri.fromFile(file) : DocumentsContract.buildDocumentUriUsingTree(treeUri, docId);
		}
	}

	/** One file to copy: where from, and its path relative to the game's data folder. */
	static final class CopyJob {
		final Source src;
		final String destPath;

		CopyJob(Source src, String destPath) {
			this.src = src;
			this.destPath = destPath;
		}
	}

	interface Progress {
		void update(String text, long done, long total);
	}

	/**
	 * True if ACTION_OPEN_DOCUMENT_TREE opens a real folder picker. Android TV / Google TV
	 * builds often have no picker but do have a "framework package stubs" app that claims the
	 * intent and only shows "You don't have an app for that" -- so no ActivityNotFoundException
	 * is thrown. Treat no handler, or only a stub handler, as no picker.
	 */
	static boolean hasUsableFolderPicker(Context context) {
		try {
			android.content.Intent intent = new android.content.Intent(android.content.Intent.ACTION_OPEN_DOCUMENT_TREE);
			android.content.pm.ResolveInfo ri = context.getPackageManager().resolveActivity(intent,
					android.content.pm.PackageManager.MATCH_DEFAULT_ONLY);
			if (ri == null || ri.activityInfo == null) {
				return false;
			}
			String pkg = ri.activityInfo.packageName;
			if (pkg != null && pkg.toLowerCase(java.util.Locale.US).contains("stub")) {
				android.util.Log.i("Zoop", "Folder picker intent goes to stub " + pkg + "; using typed path");
				return false;
			}
		} catch (RuntimeException e) {
			// Can't tell -- let the normal launch (and its ActivityNotFoundException fallback) decide.
		}
		return true;
	}

	static List<Source> listChildren(Context context, Source dir) {
		List<Source> out = new ArrayList<Source>();
		if (dir.file != null) {
			File[] files = dir.file.listFiles();
			if (files != null) {
				for (File f : files) {
					out.add(Source.fromFile(f));
				}
			}
			return out;
		}
		// (Some storage providers -- USB drives and SD cards on TVs and older phones -- throw here
		// instead of returning nothing: a folder they won't list is an empty one, not a crash.)
		Cursor cursor;
		try {
			Uri childrenUri = DocumentsContract.buildChildDocumentsUriUsingTree(dir.treeUri, dir.docId);
			cursor = context.getContentResolver().query(childrenUri, new String[]{
					DocumentsContract.Document.COLUMN_DOCUMENT_ID,
					DocumentsContract.Document.COLUMN_DISPLAY_NAME,
					DocumentsContract.Document.COLUMN_MIME_TYPE,
					DocumentsContract.Document.COLUMN_SIZE}, null, null, null);
		} catch (RuntimeException e) {
			android.util.Log.w("Zoop", "Couldn't list " + dir.name, e);
			return out;
		}
		if (cursor == null) {
			return out;
		}
		try {
			while (cursor.moveToNext()) {
				String name = cursor.getString(1);
				if (name == null) {
					continue;
				}
				boolean isDir = DocumentsContract.Document.MIME_TYPE_DIR.equals(cursor.getString(2));
				// (no size, or 0, from some providers: -1, copied without the same-size skip)
				long size = cursor.isNull(3) ? -1 : cursor.getLong(3);
				if (size == 0 && !isDir) size = -1;
				out.add(new Source(name, isDir, size, dir.treeUri, cursor.getString(0), null));
			}
		} finally {
			cursor.close();
		}
		return out;
	}

	static Source findChild(List<Source> children, String name, boolean wantDir) {
		for (Source s : children) {
			if (s.isDir == wantDir && s.name.equalsIgnoreCase(name)) {
				return s;
			}
		}
		return null;
	}

	/** Adds a copy job for every file in the folder and its subfolders, keeping the layout. */
	static void collectAll(Context context, Source dir, String prefix, int depth, List<CopyJob> out) {
		if (depth > 4 || out.size() > 2000) {
			return;
		}
		for (Source s : listChildren(context, dir)) {
			if (s.isDir) {
				collectAll(context, s, prefix + s.name + "/", depth + 1, out);
			} else {
				out.add(new CopyJob(s, prefix + s.name));
			}
		}
	}

	/**
	 * Copies the files into a game's data folder (via a .tmp file, so a failed copy never leaves a
	 * truncated file behind). Files already present with the same size are skipped. Runs on a
	 * background thread. Returns null on success, or a user-facing error message.
	 */
	static String copy(Context context, File gamedata, List<CopyJob> jobs, Progress progress) {
		long total = 0;
		for (CopyJob j : jobs) {
			total += Math.max(j.src.size, 0);
		}
		long done = 0;
		int n = 0;
		byte[] buffer = new byte[256 * 1024];
		for (CopyJob j : jobs) {
			n++;
			File dest = new File(gamedata, j.destPath);
			//noinspection ResultOfMethodCallIgnored
			dest.getParentFile().mkdirs();
			if (j.src.size > 0 && dest.length() == j.src.size) {
				done += j.src.size;
				continue;
			}
			String label = "Copying " + j.destPath + " (" + n + " of " + jobs.size() + ")";
			File temp = new File(dest.getPath() + ".tmp");
			InputStream in = null;
			OutputStream out = null;
			try {
				in = context.getContentResolver().openInputStream(j.src.uri());
				if (in == null) {
					throw new IOException("could not open " + j.src.name);
				}
				out = new FileOutputStream(temp);
				int read;
				long lastUpdate = 0;
				while ((read = in.read(buffer)) != -1) {
					out.write(buffer, 0, read);
					done += read;
					if (progress != null && done - lastUpdate > 4 * 1024 * 1024) {
						lastUpdate = done;
						progress.update(label, done, total);
					}
				}
				out.close();
				out = null;
				//noinspection ResultOfMethodCallIgnored
				dest.delete();
				if (!temp.renameTo(dest)) {
					throw new IOException("rename failed for " + j.destPath);
				}
				if (progress != null) {
					progress.update(label, done, total);
				}
			} catch (IOException | RuntimeException e) {
				// (RuntimeException: a provider's SecurityException or IllegalArgumentException, as
				// some USB drives and SD cards give -- an error message, not a crash)
				//noinspection ResultOfMethodCallIgnored
				temp.delete();
				return "Couldn't copy " + j.destPath + ": " + e.getMessage()
						+ (e.getMessage() != null && e.getMessage().contains("ENOSPC") ? " (device storage is full)" : "");
			} finally {
				closeQuietly(in);
				closeQuietly(out);
			}
		}
		return null;
	}

	private static void closeQuietly(Closeable c) {
		if (c != null) {
			try {
				c.close();
			} catch (IOException ignored) {
			}
		}
	}
}
