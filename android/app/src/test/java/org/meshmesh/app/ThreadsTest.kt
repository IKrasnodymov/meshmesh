package org.meshmesh.app

import org.junit.Assert.assertEquals
import org.junit.Test

class ThreadsTest {
    private fun line(n: Int, time: Long = n.toLong()) = Threads.Line("Bob", "m$n", time)

    @Test fun keepsTheLastMessagesOfEachConversation() {
        val t = Threads()
        for (i in 1..Threads.KEPT + 3) t.add("A", line(i))
        t.add("B", line(1))
        assertEquals((4..Threads.KEPT + 3).map { "m$it" }, t.of("A").map { it.text })
        assertEquals(1, t.of("B").size)
    }

    @Test fun readUpToTheLastReceivedMessageNotTheOwnReply() {
        val t = Threads()
        t.add("A", line(1, 100)); t.add("A", line(2, 0)); t.add("A", Threads.Line(null, "reply", 900))
        assertEquals(100, t.remove("A"))
        assertEquals(emptyList<Threads.Line>(), t.of("A"))
        assertEquals(0, t.remove("A"))
    }
}
