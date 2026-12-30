package com.lbppc;

import android.app.Activity;
import android.content.Intent;
import android.os.Bundle;

public class QtFolderPickerActivity extends Activity {
    private static final int PICK = 42;

    @Override protected void onCreate(Bundle state) {
        super.onCreate(state);
        if (state != null) return;
        try {
            startActivityForResult(new Intent(Intent.ACTION_OPEN_DOCUMENT_TREE), PICK);
        } catch (Exception e) {
            finish();
        }
    }

    @Override protected void onActivityResult(int request, int result, Intent data) {
        super.onActivityResult(request, result, data);
        if (request == PICK && result == RESULT_OK && data != null && data.getData() != null) {
            String path = GameBridge.treePath(data.getData());
            GameBridge.onFolderPicked(getIntent().getIntExtra("target", 0), path);
        }
        finish();
        overridePendingTransition(0, 0);
    }
}
