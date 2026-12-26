package org.meshmesh.app

import android.content.BroadcastReceiver
import android.content.Context
import android.content.Intent

/** After a phone restart or an update of the app: the service waits for the board again, if the user had not disconnected. */
class BootReceiver : BroadcastReceiver() {
    override fun onReceive(context: Context, intent: Intent) {
        if (intent.action != Intent.ACTION_BOOT_COMPLETED && intent.action != Intent.ACTION_MY_PACKAGE_REPLACED) return
        if (MeshService.canResume(context)) runCatching { context.startForegroundService(Intent(context, MeshService::class.java).setAction(MeshService.ACTION_RESUME)) }
    }
}
