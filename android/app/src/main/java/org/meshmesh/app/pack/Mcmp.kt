package org.meshmesh.app.pack

import java.io.DataInputStream
import java.io.InputStream

/**
 * MCMP, the text compression of MeshCore Open Advanced (MIT, github.com/HDDen/meshcore-open, docs/MCMP_V3_PROTOCOL.md):
 * arithmetic coding over a model of English and Russian text that both sides hold (assets/mcmp.bin, tools/mcmp_model.py).
 * Every number here is a part of the format: the vectors of that document are in McmpTest.
 */
class Mcmp(model: InputStream) {
    /** An opened message; the author is set for a reply to a message of a channel or a room. */
    data class Message(val text: String, val time: Long, val replyTo: String?)

    private class Table(val count: Int, val keys: ShortArray, val from: IntArray, val symbols: ShortArray, val counts: IntArray, val totals: IntArray)
    private class Range(val low: Int, val high: Int)

    private val order: Int
    private val points: IntArray
    private val number = HashMap<Int, Int>()
    private val script: IntArray
    private val tables: Array<Table>
    private val eof: Int
    private val esc: Int

    init {
        DataInputStream(model.buffered(1 shl 16)).use { d ->
            require(ByteArray(5).also(d::readFully).decodeToString() == "MCMP1") { "MCMP model" }
            order = d.readUnsignedByte()
            points = IntArray(d.readUnsignedShort()) { d.readInt() }
            tables = Array(order + 1) { n ->
                val count = d.readInt(); val entries = d.readInt()
                val keys = ShortArray(count * n); val from = IntArray(count + 1); val totals = IntArray(count)
                val symbols = ShortArray(entries); val counts = IntArray(entries); var at = 0
                for (i in 0 until count) {
                    for (k in 0 until n) keys[i * n + k] = d.readShort()
                    repeat(varint { d.readUnsignedByte() }) { symbols[at] = d.readShort(); counts[at] = varint { d.readUnsignedByte() }; totals[i] += counts[at++] }
                    from[i + 1] = at
                }
                Table(count, keys, from, symbols, counts, totals)
            }
        }
        points.forEachIndexed { i, p -> number[p] = i }
        script = IntArray(points.size) { scriptOf(points[it]) }
        eof = number.getValue(3); esc = number.getValue(4)
    }

    // The model.

    private fun find(t: Table, n: Int, context: IntArray): Int {
        var low = 0; var high = t.count - 1
        while (low <= high) {
            val mid = (low + high) ushr 1
            var order = 0
            for (k in 0 until n) {
                val c = context[context.size - n + k]
                if (c < 0) return -1
                order = (t.keys[mid * n + k].toInt() and 0xffff) - (number[c] ?: return -1)
                if (order != 0) break
            }
            if (order == 0) return mid
            if (order < 0) low = mid + 1 else high = mid - 1
        }
        return -1
    }

    /** Bounds of every symbol after this context, of SCALE: symbol i takes [bounds(i), bounds(i + 1)). */
    private fun bounds(context: IntArray, escapes: Boolean): IntArray {
        val rows = IntArray(order + 1); val weights = DoubleArray(order + 1)
        var weight = 0.0; var longest = -1
        for (n in order downTo 0) {
            rows[n] = find(tables[n], n, context)
            if (rows[n] < 0) continue
            val total = tables[n].totals[rows[n]]
            val confidence = total / (total + 1.5)
            weights[n] = ((n + 1) * (n + 1) * (n + 1)).toDouble() * StrictMath.log((total + 1).toDouble()) * confidence
            weight += weights[n]
            if (n > longest) longest = n
        }
        val boost = if (longest <= 2) 32 else 8
        var near = -1
        for (i in context.indices.reversed()) {
            if (context[i] == BOS) continue
            near = scriptOf(context[i])
            if (near != COMMON) break
        }
        val sizes = IntArray(points.size) { i ->
            when {
                i == esc -> if (escapes) 500 else 0
                near > COMMON && (script[i] == near || script[i] == COMMON) -> boost
                script[i] == COMMON -> maxOf(1, boost / 3)
                else -> 1
            }
        }
        val scale = SCALE - sizes.sum() // the smallest shares never come near a half of the scale with this vocabulary
        if (weight > 0) for (n in order downTo 0) {
            val row = rows[n]; if (row < 0) continue
            val t = tables[n]; val factor = (weights[n] / weight) * scale / t.totals[row]
            for (e in t.from[row] until t.from[row + 1]) sizes[t.symbols[e].toInt()] += (t.counts[e] * factor).toInt()
        }
        // The shares are rounded down: what is left goes to the first most likely symbol.
        val left = SCALE - sizes.sum()
        check(left >= 0) { "MCMP shares" }
        sizes[sizes.indices.maxBy { sizes[it] }] += left
        val out = IntArray(points.size + 1)
        for (i in sizes.indices) out[i + 1] = out[i] + sizes[i]
        return out
    }

    // The coder: 32-bit unsigned bounds in Long.

    private class Encoder {
        private var low = 0L; private var high = MASK; private var pending = 0
        private val bits = java.io.ByteArrayOutputStream(); private var byte = 0; private var held = 0
        private fun put(bit: Int) { byte = byte shl 1 or bit; if (++held == 8) { bits.write(byte); byte = 0; held = 0 } }
        private fun emit(bit: Int) { put(bit); repeat(pending) { put(1 - bit) }; pending = 0 }
        fun code(from: Int, to: Int, total: Int) {
            val range = high - low + 1
            high = low + range * to / total - 1
            low += range * from / total
            while (true) {
                if (high < HALF) emit(0)
                else if (low >= HALF) { emit(1); low -= HALF; high -= HALF }
                else if (low >= QUARTER && high < HALF + QUARTER) { pending++; low -= QUARTER; high -= QUARTER }
                else break
                low = low shl 1 and MASK; high = (high shl 1 or 1) and MASK
            }
        }
        fun finish(): ByteArray { pending++; emit(if (low < QUARTER) 0 else 1); while (held > 0) put(0); return bits.toByteArray() }
    }

    private class Decoder(private val data: ByteArray) {
        private var low = 0L; private var high = MASK; private var value = 0L; private var at = 0
        init { repeat(32) { value = value shl 1 or bit() } }
        private fun bit(): Long { val i = at++; return if (i shr 3 >= data.size) 0 else (data[i shr 3].toLong() shr (7 - (i and 7))) and 1 }
        /** Reading far past the end: not a message. */
        val spent get() = at > data.size * 8 + 64
        fun decode(total: Int, pick: (Int) -> Range): Int {
            val range = high - low + 1
            val scaled = (((value - low + 1) * total - 1) / range).toInt()
            val r = pick(scaled)
            high = low + range * r.high / total - 1
            low += range * r.low / total
            while (true) {
                if (high < HALF) Unit
                else if (low >= HALF) { low -= HALF; high -= HALF; value -= HALF }
                else if (low >= QUARTER && high < HALF + QUARTER) { low -= QUARTER; high -= QUARTER; value -= QUARTER }
                else break
                low = low shl 1 and MASK; high = (high shl 1 or 1) and MASK; value = (value shl 1 or bit()) and MASK
            }
            return r.low
        }
        fun even(total: Int) = decode(total) { Range(it, it + 1) }
    }

    private fun start() = IntArray(order) { BOS }
    private fun shift(context: IntArray, point: Int) { System.arraycopy(context, 1, context, 0, order - 1); context[order - 1] = point }

    /** The compressed segment of a body: a flag byte and the arithmetic stream, or the text itself when that is shorter. */
    @Synchronized fun compress(text: String): ByteArray {
        if (text.isEmpty()) return ByteArray(0)
        val chars = text.codePoints().toArray(); val escapes = chars.any { it !in number }
        val encoder = Encoder(); val context = start()
        for (c in chars) {
            val b = bounds(context, escapes); val i = number[c]
            if (i != null) encoder.code(b[i], b[i + 1], SCALE)
            else {
                encoder.code(b[esc], b[esc + 1], SCALE)
                val block = BLOCKS.indexOfFirst { c in it }
                if (block >= 0) { encoder.code(block, block + 1, BLOCKS.size + 1); val r = BLOCKS[block]; encoder.code(c - r.first, c - r.first + 1, r.last - r.first + 1) }
                else { encoder.code(BLOCKS.size, BLOCKS.size + 1, BLOCKS.size + 1); for (s in 0..14 step 7) { val v = c shr s and 127; encoder.code(v, v + 1, 128) } }
            }
            shift(context, c)
        }
        val end = bounds(context, escapes); encoder.code(end[eof], end[eof + 1], SCALE)
        val packed = byteArrayOf(if (escapes) 1 else 0) + encoder.finish(); val plain = text.encodeToByteArray()
        return if (packed.size > plain.size && plain[0] !in 0..1) plain else packed
    }

    @Synchronized fun decompress(data: ByteArray): String {
        if (data.isEmpty()) return ""
        if (data[0] !in 0..1) return data.decodeToString(throwOnInvalidSequence = true)
        val text = stream(data.copyOfRange(1, data.size), data[0].toInt() == 1)
        require(compress(text).contentEquals(data)) { "MCMP text" }
        return text
    }

    private fun stream(data: ByteArray, escapes: Boolean): String {
        val decoder = Decoder(data); val context = start(); val out = StringBuilder()
        repeat(4096) {
            val b = bounds(context, escapes); var symbol = 0
            decoder.decode(SCALE) { at ->
                var low = 0; var high = points.size - 1
                while (low < high) { val mid = (low + high) ushr 1; if (b[mid + 1] <= at) low = mid + 1 else high = mid }
                symbol = low; Range(b[low], b[low + 1])
            }
            if (symbol == eof) return out.toString()
            var c = points[symbol]
            if (symbol == esc && escapes) {
                val block = decoder.even(BLOCKS.size + 1)
                c = if (block < BLOCKS.size) BLOCKS[block].let { it.first + decoder.even(it.last - it.first + 1) }
                else decoder.even(128) or (decoder.even(128) shl 7) or (decoder.even(128) shl 14)
            }
            require(!decoder.spent && Character.isValidCodePoint(c)) { "MCMP stream" }
            out.appendCodePoint(c); shift(context, c)
        }
        throw IllegalArgumentException("MCMP stream")
    }

    // The container and its text form.

    /** An unsigned MCMP v3 message as text; "" is not a message. */
    fun encode(text: String, time: Long): String {
        val head = byteArrayOf(0, time.toByte(), (time shr 8).toByte(), (time shr 16).toByte(), (time shr 24).toByte())
        return V3 + base91(head + compress(text))
    }

    /** Null: not an MCMP text, or it does not open. A signature is not checked. */
    fun decode(text: String): Message? = runCatching {
        when {
            text.startsWith(V3) -> {
                val body = unbase91(text.substring(V3.length)); var at = 0
                fun byte() = body[at++].toInt() and 255
                fun bytes(n: Int): ByteArray { require(n >= 0 && n <= body.size - at) { "MCMP body" }; at += n; return body.copyOfRange(at - n, at) }
                fun u32() = bytes(4).foldRight(0L) { b, v -> v shl 8 or (b.toLong() and 255) }
                fun name() = bytes(varint(::byte)).decodeToString(throwOnInvalidSequence = true)
                val flags = byte(); require(flags and 7.inv() == 0) { "MCMP flags" }
                val time = u32()
                if (flags and 4 != 0) name()
                if (flags and 2 != 0) bytes(64)
                val author = if (flags and 1 != 0) name().also { u32() } else null
                Message(decompress(bytes(body.size - at)), time, author?.ifEmpty { null })
            }
            text.startsWith(V2) && text.length > V2.length -> when (text[V2.length]) {
                '!' -> Message("", 0, null)
                '"', '#' -> Message(synchronized(this) { stream(unbase91(text.substring(V2.length + 1)), text[V2.length] == '#') }, 0, null)
                else -> Message(text.substring(V2.length), 0, null)
            }
            else -> null
        }
    }.getOrNull()

    companion object {
        const val V3 = "mcmp3:"
        const val V2 = "mcmp2:"
        fun isPacked(text: String) = text.startsWith(V3) || text.startsWith(V2)

        private const val SCALE = 1 shl 20
        private const val MASK = 0xffffffffL
        private const val HALF = 1L shl 31
        private const val QUARTER = 1L shl 30
        private const val BOS = 2
        private const val COMMON = 0
        private val BLOCKS = listOf(0x0400..0x04FF, 0x0100..0x024F, 0x2000..0x206F, 0x2190..0x21FF, 0x2600..0x27BF,
            0x1F300..0x1F5FF, 0x1F600..0x1F64F, 0x1F900..0x1F9FF, 0xFE00..0xFE0F, 0x1FA70..0x1FAFF)
        private const val BASE91 = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789!#$%&()*+,./:;<=>?@[]^_`{|}~\""

        private fun scriptOf(c: Int) = when {
            c < 0x41 || c > 0xFFFF -> COMMON
            c <= 0x24F || c in 0x1E00..0x1EFF -> 1
            c in 0x400..0x52F -> 2
            else -> 3
        }
        private inline fun varint(byte: () -> Int): Int {
            var v = 0; var shift = 0
            while (true) { val b = byte(); v = v or (b and 127 shl shift); if (b < 128) return v; shift += 7; require(shift < 35) { "MCMP number" } }
        }
        fun base91(data: ByteArray): String {
            val out = StringBuilder(); var bits = 0; var held = 0
            for (b in data) {
                bits = bits or ((b.toInt() and 255) shl held); held += 8
                if (held > 13) {
                    val width = if (bits and 8191 > 88) 13 else 14; val v = bits and ((1 shl width) - 1)
                    bits = bits ushr width; held -= width
                    out.append(BASE91[v % 91]).append(BASE91[v / 91])
                }
            }
            if (held > 0) { out.append(BASE91[bits % 91]); if (held > 7 || bits > 90) out.append(BASE91[bits / 91]) }
            return out.toString()
        }
        fun unbase91(text: String): ByteArray {
            val out = java.io.ByteArrayOutputStream(); var bits = 0; var held = 0; var first = -1
            for (c in text) {
                val d = BASE91.indexOf(c); require(d >= 0) { "basE91" }
                if (first < 0) { first = d; continue }
                val v = first + d * 91; first = -1
                bits = bits or (v shl held); held += if (v and 8191 > 88) 13 else 14
                while (held > 7) { out.write(bits); bits = bits ushr 8; held -= 8 }
            }
            if (first >= 0) out.write(bits or (first shl held))
            return out.toByteArray()
        }
    }
}
