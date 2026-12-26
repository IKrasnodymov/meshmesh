package org.meshmesh.app

/**
 * What the message notifications show: one per conversation, with its last messages, as in messengers. A
 * conversation leaves when its chat is read (on the page or by the notification's button) or swiped away.
 */
class Threads {
    /** from: the sender, null for the user's own reply. time: the board's, seconds, 0 without a clock. */
    data class Line(val from: String?, val text: String, val time: Long)

    private val lines = HashMap<String, ArrayList<Line>>()

    fun add(conversation: String, line: Line): List<Line> {
        val a = lines.getOrPut(conversation) { ArrayList() }
        a += line
        while (a.size > KEPT) a.removeAt(0)
        return a.toList()
    }

    fun of(conversation: String): List<Line> = lines[conversation]?.toList() ?: emptyList()

    /** Forgets the conversation; the time of its last received message (0: none known). */
    fun remove(conversation: String): Long = lines.remove(conversation)?.filter { it.from != null }?.maxOfOrNull { it.time } ?: 0

    companion object { const val KEPT = 8 }
}
