package org.dragonnes.menu;

import android.app.Activity;
import android.content.Context;
import android.content.Intent;
import android.content.pm.PackageManager;
import android.content.pm.ResolveInfo;
import android.os.Environment;
import android.os.Handler;
import android.util.Log;

/** Optional black Home window. Android may start Home before ROM storage is mounted. */
public final class HomeActivity extends Activity {
    private final Handler handler = new Handler();
    private final Runnable openGame = new Runnable() {
        @Override public void run() {
            if (!Environment.MEDIA_MOUNTED.equals(Environment.getExternalStorageState())
                    || getExternalFilesDir(null) == null) {
                handler.postDelayed(this, 500);
                return;
            }
            Log.i("NEShome", "Opening 53NNES from Home");
            Intent game = new Intent(HomeActivity.this, GameActivity.class);
            game.addFlags(Intent.FLAG_ACTIVITY_NEW_TASK | Intent.FLAG_ACTIVITY_SINGLE_TOP);
            startActivity(game);
        }
    };

    static boolean isDefault(Context context) {
        Intent home = new Intent(Intent.ACTION_MAIN).addCategory(Intent.CATEGORY_HOME);
        ResolveInfo result = context.getPackageManager().resolveActivity(
                home, PackageManager.MATCH_DEFAULT_ONLY);
        return result != null && result.activityInfo != null
                && HomeActivity.class.getName().equals(result.activityInfo.name)
                && context.getPackageName().equals(result.activityInfo.packageName);
    }

    @Override protected void onResume() {
        super.onResume();
        handler.post(openGame);
    }

    @Override protected void onPause() {
        handler.removeCallbacks(openGame);
        super.onPause();
    }
}
