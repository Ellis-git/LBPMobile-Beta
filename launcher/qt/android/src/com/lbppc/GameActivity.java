package com.lbppc;

import android.content.pm.ActivityInfo;
import android.util.Log;

import org.libsdl.app.SDLActivity;

/** Runs SDL in a separate process from the Qt activity. */
public class GameActivity extends SDLActivity {
    /**
     * The game always runs in landscape. SDL creates a resizable window and calls
     * setOrientation(w, h, resizable, hint) with no orientation hint, which SDLActivity
     * turns into SCREEN_ORIENTATION_FULL_USER; on a portrait phone (or an emulator with
     * the portrait lock on) that leaves the game squeezed into a portrait surface and
     * the touch controller drawn along the top edge. Force sensor landscape instead.
     */
    @Override
    public void setOrientationBis(int w, int h, boolean resizable, String hint) {
        Log.i("LBPMobile", "GameActivity: forcing sensor landscape (SDL asked "
                + w + "x" + h + " resizable=" + resizable + " hint=" + hint + ")");
        setRequestedOrientation(ActivityInfo.SCREEN_ORIENTATION_SENSOR_LANDSCAPE);
    }
}
