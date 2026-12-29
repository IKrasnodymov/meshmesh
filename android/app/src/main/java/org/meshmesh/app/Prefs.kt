package org.meshmesh.app

import android.content.Context
import org.json.JSONObject

/**
 * App-private settings (no backup, see data_extraction_rules.xml): the last device and the
 * access point passwords. A device draws a new password at each boot; an old one is only a guess.
 */
class Prefs(context: Context) {
    private val p = context.getSharedPreferences("meshmesh", Context.MODE_PRIVATE)

    var last: JSONObject?
        get() = p.getString("last", null)?.let { runCatching { JSONObject(it) }.getOrNull() }
        set(value) { p.edit().putString("last", value?.toString()).apply() }

    /** The Bluetooth link is wanted until the user ends it: after a loss, a phone restart or an app update (MeshService.resume). */
    var stay: Boolean
        get() = p.getBoolean("stay", false)
        set(value) { p.edit().putBoolean("stay", value).apply() }

    /** Conversations read in a notification, with the time of the last message, until the page takes them (MeshNative.takeReads). */
    @Synchronized fun addRead(conversation: String, time: Long) {
        val o = runCatching { JSONObject(p.getString("reads", null) ?: "{}") }.getOrDefault(JSONObject())
        if (time > o.optLong(conversation)) p.edit().putString("reads", o.put(conversation, time).toString()).commit()
    }
    @Synchronized fun takeReads(): String {
        val s = p.getString("reads", null) ?: return "{}"
        p.edit().remove("reads").commit()
        return s
    }

    var address: String
        get() = p.getString("address", WifiJoin.DEVICE_ADDRESS)!!
        set(value) { p.edit().putString("address", value).apply() }

    var bridge: String
        get() = p.getString("bridge", "10.0.2.2:8771")!!
        set(value) { p.edit().putString("bridge", value).apply() }

    /** Notification settings as the page keeps them (Alerts.parse). */
    var alerts: String?
        get() = p.getString("alerts", null)
        set(value) { p.edit().putString("alerts", value).apply() }

    /** How messages are written, per conversation: {id: "mcmp" | "cyr2lat"} (PackedApi). */
    var packing: String?
        get() = p.getString("packing", null)
        set(value) { p.edit().putString("packing", value).apply() }

    /** The phone's position goes to the board's wardrive log while connected (MeshService.wardriveLocation). */
    var wardriveFix: Boolean
        get() = p.getBoolean("wardrive_fix", false)
        set(value) { p.edit().putBoolean("wardrive_fix", value).apply() }

    /** The page's language (I18n). */
    var lang: String?
        get() = p.getString("lang", null)
        set(value) { p.edit().putString("lang", value).apply() }

    fun password(ssid: String): String? = p.getString("wifi:$ssid", null)
    fun savePassword(ssid: String, password: String) { p.edit().putString("wifi:$ssid", password).apply() }

    /** What the connection screen shows: last device, saved networks, addresses. */
    fun snapshot(): JSONObject {
        val saved = JSONObject()
        for ((k, v) in p.all) if (k.startsWith("wifi:") && v is String) saved.put(k.removePrefix("wifi:"), v)
        return JSONObject().put("last", last ?: JSONObject.NULL).put("passwords", saved)
            .put("address", address).put("bridge", bridge).put("firmware", BuildConfig.FIRMWARE)
    }
}
