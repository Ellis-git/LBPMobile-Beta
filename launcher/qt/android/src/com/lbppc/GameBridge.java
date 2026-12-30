package com.lbppc;

import android.content.Context;
import android.content.Intent;
import android.app.Activity;
import android.net.Uri;
import android.os.Build;
import android.os.Environment;
import android.provider.Settings;
import androidx.core.content.FileProvider;
import java.io.File;
import java.io.FileOutputStream;
import java.io.InputStream;

public final class GameBridge {
    private GameBridge() {}

    public static String filesDir(Context context) {
        return context.getFilesDir().getAbsolutePath();
    }

    public static boolean installPreparedFiles(Context context) {
        File out = new File(context.getFilesDir(), "out");
        if (!out.isDirectory() && !out.mkdirs()) return false;
        for (String name : new String[] {"boot-linked.bin", "content.bin", "file_edits.bin", "voice_fallback.txt"}) {
            try (InputStream input = context.getAssets().open("lbppc-prepared/" + name)) {
                File target = new File(out, name);
                try (FileOutputStream output = new FileOutputStream(target)) {
                    byte[] buffer = new byte[1024 * 1024];
                    int count;
                    while ((count = input.read(buffer)) != -1) output.write(buffer, 0, count);
                }
            } catch (java.io.FileNotFoundException optional) {
                if (name.equals("boot-linked.bin") || name.equals("content.bin")) return false;
            } catch (java.io.IOException error) {
                return false;
            }
        }
        File controller = new File(out, "controller");
        if (!controller.isDirectory() && !controller.mkdirs())
            android.util.Log.w("LBPMobile", "Could not create touch-controller asset folder");
        else {
            for (String name : new String[] {"crab.png", "D_D.png", "D_L.png", "D_R.png", "D_U.png", "jump.png",
                    "movearmL.png", "movearmR.png", "popit_menu.png", "SLauncher.png", "switch2tinyt.png",
                    "T_button.png", "walk.png"}) {
                try (InputStream input = context.getAssets().open("lbppc-touch/" + name)) {
                    File target = new File(controller, name);
                    try (FileOutputStream output = new FileOutputStream(target)) {
                        byte[] buffer = new byte[32 * 1024];
                        int count;
                        while ((count = input.read(buffer)) != -1) output.write(buffer, 0, count);
                    }
                } catch (java.io.IOException error) {
                    android.util.Log.w("LBPMobile", "Could not install touch-controller art " + name, error);
                }
            }
        }
        return true;
    }

    public static void launch(Context context) {
        context.startActivity(new Intent(context, GameActivity.class));
    }

    public static void pickFolder(Context context, int target) {
        Intent intent = new Intent(context, QtFolderPickerActivity.class);
        intent.putExtra("target", target);
        context.startActivity(intent);
    }

    public static void storageSettings(Context context) {
        if (Build.VERSION.SDK_INT >= 30) {
            Intent intent = new Intent(Settings.ACTION_MANAGE_APP_ALL_FILES_ACCESS_PERMISSION);
            intent.setData(Uri.parse("package:" + context.getPackageName()));
            context.startActivity(intent);
        } else if (context instanceof Activity) {
            ((Activity) context).requestPermissions(new String[] {
                android.Manifest.permission.READ_EXTERNAL_STORAGE,
                android.Manifest.permission.WRITE_EXTERNAL_STORAGE
            }, 43);
        }
    }

    public static void share(Context context, String path) {
        Uri uri = FileProvider.getUriForFile(context, context.getPackageName() + ".lbppc.reports", new File(path));
        Intent intent = new Intent(Intent.ACTION_SEND);
        intent.setType("application/zip");
        intent.putExtra(Intent.EXTRA_SUBJECT, "LBPMobile report");
        intent.putExtra(Intent.EXTRA_STREAM, uri);
        intent.addFlags(Intent.FLAG_GRANT_READ_URI_PERMISSION);
        context.startActivity(Intent.createChooser(intent, "Share report"));
    }

    public static native void onFolderPicked(int target, String path);

    public static String treePath(Uri uri) {
        if (uri == null || !"com.android.externalstorage.documents".equals(uri.getAuthority())) return "";
        String id = android.provider.DocumentsContract.getTreeDocumentId(uri);
        String[] parts = id.split(":", 2);
        if (parts.length == 0 || parts[0].isEmpty()) return "";
        String base = "primary".equalsIgnoreCase(parts[0])
                ? Environment.getExternalStorageDirectory().getAbsolutePath()
                : "/storage/" + parts[0];
        return parts.length == 2 && !parts[1].isEmpty() ? base + "/" + parts[1] : base;
    }
}
