package cz.garon.musicgenerator

import android.content.Intent
import android.os.ParcelFileDescriptor
import android.os.SystemClock
import androidx.test.ext.junit.runners.AndroidJUnit4
import androidx.test.platform.app.InstrumentationRegistry
import cz.garon.musicgenerator.engine.Playback
import cz.garon.musicgenerator.model.Tuning
import org.junit.Assert.assertFalse
import org.junit.Test
import org.junit.runner.RunWith

/** The page under a hurried thumb. */
@RunWith(AndroidJUnit4::class)
class ScreenTest {
    private val instrumentation = InstrumentationRegistry.getInstrumentation()

    private fun input(command: String) {
        ParcelFileDescriptor.AutoCloseInputStream(instrumentation.uiAutomation.executeShellCommand("input $command")).use { it.readBytes() }
    }

    /** The mix sticks to the top while the page scrolls below it. The row cache of Compose 1.13 crashed there on the way back up after a choice. */
    @Test
    fun choosingDeepInThePageSurvivesAQuickWayBack() {
        val context = instrumentation.targetContext
        instrumentation.runOnMainSync { Playback.get(context).selectGenres(Tuning.of("synthwave" to 60, "deephouse" to 40), sound = false) }
        val activity = instrumentation.startActivitySync(Intent(context, MainActivity::class.java).addFlags(Intent.FLAG_ACTIVITY_NEW_TASK))
        val page = activity.window.decorView
        fun swipe(from: Float, to: Float, ms: Int) = input("swipe ${page.width / 2} ${(page.height * from).toInt()} ${page.width / 2} ${(page.height * to).toInt()} $ms")
        try {
            SystemClock.sleep(1000)
            repeat(14) { i ->
                swipe(0.75f, 0.2f, 200)
                swipe(0.75f, 0.3f, 300)
                SystemClock.sleep(600)
                input("tap ${page.width * (2 + 3 * (i % 3)) / 10} ${(page.height * (0.46f + 0.095f * (i % 4))).toInt()}")
                SystemClock.sleep(300L + 100 * (i % 6))
                val ms = 70 + i * 53 % 260
                swipe(0.42f, 0.83f, ms)
                repeat(2) { swipe(0.3f, 0.83f, ms) }
                SystemClock.sleep(300)
            }
            assertFalse(activity.isDestroyed)
        } finally {
            instrumentation.runOnMainSync {
                Playback.get(context).stop()
                activity.finish()
            }
        }
    }
}
