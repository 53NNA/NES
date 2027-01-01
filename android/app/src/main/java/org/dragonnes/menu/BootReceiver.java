package org.dragonnes.menu;

import android.content.BroadcastReceiver;
import android.content.Context;
import android.content.Intent;
import android.util.Log;

/** Launch the console on this Android 5.1.1 board, keeping the normal Home app available. */
public final class BootReceiver extends BroadcastReceiver {
    @Override public void onReceive(Context context, Intent intent) {
        if (!Intent.ACTION_BOOT_COMPLETED.equals(intent.getAction())) return;
        // Home already owns startup in console mode. Avoid restarting SDL.
        if (HomeActivity.isDefault(context)) return;
        Log.i("Menu53", "Boot complete. Starting 53NNES.");
        Intent game = new Intent(context, GameActivity.class);
        game.addFlags(Intent.FLAG_ACTIVITY_NEW_TASK | Intent.FLAG_ACTIVITY_SINGLE_TOP);
        context.startActivity(game);
    }
}
