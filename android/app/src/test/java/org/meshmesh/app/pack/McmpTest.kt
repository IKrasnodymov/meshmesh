package org.meshmesh.app.pack

import kotlinx.coroutines.runBlocking
import org.json.JSONArray
import org.json.JSONObject
import org.junit.Assert.assertArrayEquals
import org.junit.Assert.assertEquals
import org.junit.Assert.assertNull
import org.junit.Assert.assertTrue
import org.junit.Test
import org.meshmesh.app.api.ApiReply
import org.meshmesh.app.api.DeviceApi
import java.io.File

class McmpTest {
    private fun hex(b: ByteArray) = b.joinToString("") { "%02x".format(it) }
    private fun ByteArray.varName(s: String) = this + s.encodeToByteArray().let { byteArrayOf(it.size.toByte()) + it }

    /** docs/MCMP_V3_PROTOCOL.md of MeshCore Open Advanced: what its codec writes for these texts. */
    @Test fun textsOfTheSpecification() {
        for ((text, segment, message) in listOf(
            Triple("", "", "mcmp3:XLZt\$A"),
            Triple("ok", null, "mcmp3:XLZt\$APgD"),
            Triple("hello hello hello hello", "007d6a9f41a17e7be0", "mcmp3:XLZt\$A1[?<Nuc]\$VVB"),
            Triple("hello hello hello hello 𐍈 hello hello hello hello", "017d7bfcf35d5311aecd94a7868487438f55afd500", "mcmp3:XLZt\$A2[=K0[`SEDWTc`fvNVp/P8~fNA"),
            Triple("Привет, как дела?", "00bfc4ad0b", "mcmp3:XLZt\$AT|.nTIA"),
            Triple("ok 👍", "0082b597", "mcmp3:XLZt\$A5Fr^l"),
        )) {
            if (segment != null) assertEquals(text, segment, hex(codec.compress(text)))
            assertEquals(text, message, codec.encode(text, 0x01020304))
            assertEquals(Mcmp.Message(text, 0x01020304, null), codec.decode(message))
        }
    }

    @Test fun anyTextComesBackAndRussianIsShorter() {
        val texts = listOf("Проверка связи, 868.731 МГц, SF8", "Как слышно? 73!", "日本語のテキスト", "a\nb\tc", "🧑‍🚀🇷🇺", "\u0001\u0002", "@[Игорь] ок", "ъ".repeat(70), "العربية")
        for (t in texts) assertEquals(t, codec.decompress(codec.compress(t)))
        for (t in texts) assertEquals(t, codec.decode(codec.encode(t, 1))?.text)
        val long = "Завтра собираемся у ретранслятора в десять утра, возьмите запасные батареи и антенну"
        assertTrue(codec.encode(long, 1).length * 2 < long.encodeToByteArray().size)
    }

    @Test fun signedNamedReplyOpens() {
        val body = byteArrayOf(7, 4, 3, 2, 1).varName("Ann") + ByteArray(64) + byteArrayOf().varName("Борис") + byteArrayOf(1, 0, 0, 0) + codec.compress("да")
        assertEquals(Mcmp.Message("да", 0x01020304, "Борис"), codec.decode(Mcmp.V3 + Mcmp.base91(body)))
    }

    @Test fun damagedTextsStayClosed() {
        for (t in listOf("hello", "mcmp3:", "mcmp3:x", "mcmp3:'''", "mcmp3:XLZt\$A2[=K0", "mcmp2:")) assertNull(t, codec.decode(t))
        val random = java.util.Random(7)
        repeat(300) { codec.decode(Mcmp.V3 + Mcmp.base91(ByteArray(1 + random.nextInt(60)).also(random::nextBytes).also { b -> b[0] = (b[0].toInt() and 7).toByte() })) }
    }

    @Test fun base91() {
        val random = java.util.Random(1)
        for (n in 0..200) { val b = ByteArray(n).also(random::nextBytes); assertArrayEquals(b, Mcmp.unbase91(Mcmp.base91(b))) }
    }

    @Test fun latinLookAlikesKeepNames() {
        assertEquals("@[Сева] Bcё пoнял".replace("ё", "e").replace("п", "п"), Packing.cyr2lat("@[Сева] Всё понял"))
        val link = "meshcore://channel/add?name=Сосна"
        assertEquals(link, Packing.pack(link, "cyr2lat", 1) { codec }.wire)
        assertEquals("♟1 АВ", Packing.pack("♟1 АВ", "mcmp", 1) { codec }.wire)
    }

    private class Board(val answer: String) : DeviceApi {
        override val kind = "usb"; override val label = "board"; override var onLost: (String) -> Unit = {}
        var sent: JSONObject? = null
        override suspend fun request(method: String, path: String, body: String?): ApiReply { if (method == "POST") sent = JSONObject(body!!); return ApiReply(200, answer) }
        override fun close() {}
    }

    @Test fun historyIsOpenedAndTheChosenChatCompressed() = runBlocking {
        val reply = Mcmp.V3 + Mcmp.base91(byteArrayOf(1, 1, 0, 0, 0).varName("Борис") + byteArrayOf(1, 0, 0, 0) + codec.compress("да"))
        val board = Board(JSONArray().put(JSONObject().put("text", codec.encode("Привет", 5))).put(JSONObject().put("text", "plain"))
            .put(JSONObject().put("text", reply)).put(JSONObject().put("text", "mcmp3:'")).toString())
        val api = PackedApi(board, { """{"#a":"mcmp","#b":"cyr2lat"}""" }) { codec }
        val rows = JSONArray(api.request("GET", "/api/messages?x=1", null).body)
        assertEquals(listOf("Привет", "plain", "@[Борис] да", "mcmp3:'"), (0..3).map { rows.getJSONObject(it).getString("text") })
        assertEquals(listOf("MCMP", "", "MCMP", ""), (0..3).map { rows.getJSONObject(it).optString("packed") })
        suspend fun send(to: String) = JSONObject().put("to", to).put("text", "Нет").let { api.request("POST", "/api/send", it.toString()); board.sent!!.getString("text") }
        assertEquals("Нет", codec.decode(send("#a"))?.text)
        assertEquals("Heт", send("#b"))
        assertEquals("Нет", send("ALL"))
    }

    companion object { private val codec by lazy { Mcmp(File("src/main/assets/mcmp.bin").inputStream()) } }
}
