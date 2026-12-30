package com.lbppc;

import android.app.Activity;
import android.content.Intent;
import android.net.Uri;
import android.os.Bundle;
import android.provider.DocumentsContract;
import android.provider.Settings;

/**
 * Transparent trampoline to Android's system folder picker
 * (ACTION_OPEN_DOCUMENT_TREE). This activity has no UI of its own: the
 * picker shown to the player is the system DocumentsUI, the same dialog
 * other Android apps use. The chosen tree URI (or null when cancelled)
 * is handed back to native code, which converts it to a filesystem path.
 */
public class FolderPickerActivity extends Activity {
    private static final int REQUEST_TREE = 4242;

    public static native void onFolderPicked(String uri);

    /** Opens this app's All files access toggle (needed to read a picked folder by path). */
    public static void openAllFilesSettings(Activity activity) {
        try {
            Intent intent = new Intent(Settings.ACTION_MANAGE_APP_ALL_FILES_ACCESS_PERMISSION);
            intent.setData(Uri.parse("package:" + activity.getPackageName()));
            activity.startActivity(intent);
        } catch (Exception ignored) {
        }
    }

    public static void open(Activity activity) {
        Intent intent = new Intent(activity, FolderPickerActivity.class);
        intent.addFlags(Intent.FLAG_ACTIVITY_NO_ANIMATION);
        activity.startActivity(intent);
    }

    @Override
    protected void onCreate(Bundle savedInstanceState) {
        super.onCreate(savedInstanceState);
        Intent intent = new Intent(Intent.ACTION_OPEN_DOCUMENT_TREE);
        intent.addFlags(Intent.FLAG_GRANT_READ_URI_PERMISSION
                | Intent.FLAG_GRANT_PERSISTABLE_URI_PERMISSION);
        intent.putExtra(DocumentsContract.EXTRA_PROMPT, "Choose this folder");
        try {
            startActivityForResult(intent, REQUEST_TREE);
        } catch (Exception e) {
            finishWith(null);
        }
    }

    @Override
    protected void onActivityResult(int requestCode, int resultCode, Intent data) {
        super.onActivityResult(requestCode, resultCode, data);
        if (requestCode != REQUEST_TREE) {
            return;
        }
        String uri = null;
        if (resultCode == RESULT_OK && data != null && data.getData() != null) {
            uri = data.getData().toString();
        }
        finishWith(uri);
    }

    private void finishWith(String uri) {
        try {
            onFolderPicked(uri);
        } catch (Throwable ignored) {
        }
        finish();
        overridePendingTransition(0, 0);
    }
}
