package org.dragonnes.menu;

import android.os.Bundle;
import android.util.Log;
import android.view.WindowManager;
import org.libsdl.app.SDLActivity;
import java.io.File;

public final class GameActivity extends SDLActivity {
    @Override public void onCreate(Bundle state) {
        super.onCreate(state);
        getWindow().addFlags(WindowManager.LayoutParams.FLAG_KEEP_SCREEN_ON);
    }

    @Override public String[] getLibraries() { return new String[]{"SDL2", "main"}; }

    @Override public String[] getArguments() {
        File home = getExternalFilesDir(null);
        if (home == null) {
            Log.e("Menu53", "App-specific device storage is unavailable");
            return new String[0];
        }
        File roms = new File(home, "roms");
        File saves = new File(getFilesDir(), "saves");
        if ((!roms.isDirectory() && !roms.mkdirs()) || (!saves.isDirectory() && !saves.mkdirs())) {
            Log.e("Menu53", "Could not create ROM or save directory");
            return new String[0];
        }
        return new String[]{roms.getAbsolutePath(), saves.getAbsolutePath()};
    }
}
