package org.meshmesh.app.pack

import org.json.JSONArray
import org.json.JSONObject
import org.meshmesh.app.api.ApiReply
import org.meshmesh.app.api.DeviceApi
import org.meshmesh.app.api.splitPath

/** How the messages to one conversation are written; the page keeps the choice per chat ("pack" in web/index.html). */
object Packing {
    /** What goes to the board, and what its history will then show here: the same text, or its Latin look-alikes. */
    data class Sent(val wire: String, val shown: String)

    // Cyrillic letters with the same look in Latin: one byte instead of two (the table of MeshCore Open Advanced, Cyr2Lat).
    private const val CYRILLIC = "\u0410\u0412\u0415\u0401\u0417\u041a\u041c\u041d\u041e\u0420\u0421\u0422\u0425\u042c\u0430\u0435\u0451\u043e\u0440\u0441\u0443\u0445"
    private const val LATIN = "ABEE3KMHOPCTXbaeeopcyx"
    // Texts that programs read: channel and contact links, chess, checkers, sea battle, character sheets.
    private val SERVICE = Regex("""(?s).*meshcore://.*|^(♟|🏁|🚢|🎲S).*""")

    /** Names in square brackets stay as they are: "@[Name] " is matched with the sender's name. */
    fun cyr2lat(text: String): String {
        var inside = false
        return text.mapIndexed { i, c ->
            if (c == '[') inside = text.indexOf(']', i) > 0 else if (c == ']') inside = false
            val at = if (inside) -1 else CYRILLIC.indexOf(c)
            if (at < 0) c else LATIN[at]
        }.joinToString("")
    }

    fun mode(settings: String?, conversation: String): String =
        runCatching { JSONObject(settings ?: "{}").optString(conversation) }.getOrDefault("")

    fun pack(text: String, mode: String, time: Long, mcmp: () -> Mcmp): Sent = when {
        text.isBlank() || Mcmp.isPacked(text) || SERVICE.matches(text) -> Sent(text, text)
        mode == "mcmp" -> Sent(mcmp().encode(text, time), text)
        mode == "cyr2lat" -> cyr2lat(text).let { Sent(it, it) }
        else -> Sent(text, text)
    }
}

/**
 * Opens compressed messages of the history and compresses the outgoing ones of the chats that ask for it, whatever the
 * link. The archive below keeps the texts as they came; the page, the search and the notifications get the opened ones.
 */
class PackedApi(private val link: DeviceApi, private val settings: () -> String?, private val mcmp: () -> Mcmp) : DeviceApi {
    override val kind get() = link.kind
    override val label get() = link.label
    override var onLost: (String) -> Unit
        get() = link.onLost
        set(value) { link.onLost = value }
    private val opened = object : LinkedHashMap<String, Mcmp.Message?>(64, .75f, true) {
        override fun removeEldestEntry(eldest: MutableMap.MutableEntry<String, Mcmp.Message?>) = size > 4096
    }

    private fun open(text: String): Mcmp.Message? = synchronized(opened) {
        if (opened.containsKey(text)) opened[text] else mcmp().decode(text).also { opened[text] = it }
    }

    private fun history(body: String): String {
        if (Mcmp.V3 !in body && Mcmp.V2 !in body) return body
        val rows = JSONArray(body)
        for (i in 0 until rows.length()) {
            val m = rows.getJSONObject(i); val text = m.optString("text")
            if (!Mcmp.isPacked(text)) continue
            val message = open(text) ?: continue
            // The author a reply is for travels apart from its text: shown as in the other messages, "@[Name] ".
            val author = message.replyTo?.takeIf { !message.text.startsWith("@[$it]") }
            m.put("text", (if (author != null) "@[$author] " else "") + message.text).put("packed", "MCMP")
        }
        return rows.toString()
    }

    override suspend fun request(method: String, path: String, body: String?): ApiReply {
        val route = splitPath(path).first
        if (method == "POST" && route == "/api/send" && body != null) {
            val j = JSONObject(body)
            val sent = Packing.pack(j.optString("text"), Packing.mode(settings(), j.optString("to")), System.currentTimeMillis() / 1000, mcmp)
            return link.request(method, path, j.put("text", sent.wire).toString())
        }
        val reply = link.request(method, path, body)
        return if (method == "GET" && route == "/api/messages" && reply.status == 200) kotlinx.coroutines.withContext(kotlinx.coroutines.Dispatchers.Default) { ApiReply(200, history(reply.body)) } else reply
    }

    override fun close() = link.close()
}
