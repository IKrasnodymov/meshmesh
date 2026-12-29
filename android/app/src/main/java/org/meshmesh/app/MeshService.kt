package org.meshmesh.app

import android.annotation.SuppressLint
import android.app.Notification
import android.app.NotificationChannel
import android.app.NotificationManager
import android.app.PendingIntent
import android.app.Service
import android.bluetooth.BluetoothAdapter
import android.bluetooth.BluetoothDevice
import android.bluetooth.BluetoothManager
import android.Manifest
import android.content.BroadcastReceiver
import android.content.Context
import android.content.Intent
import android.content.IntentFilter
import android.content.pm.PackageManager
import android.location.Location
import android.location.LocationListener
import android.location.LocationManager
import android.os.SystemClock
import android.content.pm.ServiceInfo
import android.hardware.usb.UsbDevice
import android.hardware.usb.UsbManager
import android.net.Uri
import android.os.Binder
import android.os.Build
import android.os.IBinder
import androidx.core.app.NotificationCompat
import androidx.core.app.Person
import androidx.core.app.RemoteInput
import kotlinx.coroutines.CoroutineScope
import kotlinx.coroutines.Dispatchers
import kotlinx.coroutines.Job
import kotlinx.coroutines.SupervisorJob
import kotlinx.coroutines.cancel
import kotlinx.coroutines.delay
import kotlinx.coroutines.isActive
import kotlinx.coroutines.launch
import kotlinx.coroutines.withContext
import kotlinx.coroutines.withTimeoutOrNull
import org.json.JSONArray
import org.json.JSONObject
import org.meshmesh.app.api.ArchiveApi
import org.meshmesh.app.api.ApiReply
import org.meshmesh.app.api.CommandApi
import org.meshmesh.app.api.DeviceApi
import org.meshmesh.app.api.HttpApi
import org.meshmesh.app.api.TileStore
import org.meshmesh.app.flash.FirmwareUpdate
import org.meshmesh.app.flash.FlashPort
import org.meshmesh.app.link.BleLink
import org.meshmesh.app.link.LineTransport
import org.meshmesh.app.link.TcpLink
import org.meshmesh.app.link.UsbLink
import org.meshmesh.app.pack.Mcmp
import org.meshmesh.app.pack.PackedApi
import java.io.File
import java.io.IOException

/**
 * Owns the link to one board. It keeps it while the app is in the background (a foreground
 * service), polls the status there and turns new messages and chess moves into notifications.
 */
class MeshService : Service() {
    inner class Local : Binder() { val service get() = this@MeshService }

    private val scope = CoroutineScope(SupervisorJob() + Dispatchers.Main.immediate)
    private val binder = Local()
    @Volatile var api: DeviceApi? = null
        private set
    private var wifi: WifiJoin.Joined? = null
    private var connecting: Job? = null
    private var background: Job? = null
    private var keepAlive: Job? = null
    private var state = JSONObject().put("state", "idle")
    var onState: (String) -> Unit = {}
    private lateinit var tiles: TileStore
    private lateinit var notifications: NotificationManager
    /** The page is on the screen. A service started without it (BootReceiver) polls in the background from the start. */
    var uiVisible = false
        set(value) {
            field = value
            schedulePolling()
            ble?.relax(!value)
            // What Android refused from the background: the foreground service itself, or its location part.
            if (value && (if (foreground) fixWanted() else api != null)) goForeground()
        }
    private var ble: BleLink? = null
    private var retryPause = RETRY_MS
    private var losses = 0
    // Bluetooth switched off ends the link, and a waiting one silently: wait again when it is back.
    private val bluetoothState = object : BroadcastReceiver() {
        override fun onReceive(c: Context, i: Intent) {
            when (i.getIntExtra(BluetoothAdapter.EXTRA_STATE, -1)) {
                BluetoothAdapter.STATE_OFF -> api?.takeIf { it.kind == "ble" }?.let { lost(it, I18n.t("Bluetooth выключен")) }
                BluetoothAdapter.STATE_ON -> if (api == null && foreground && canResume(c)) { connecting?.cancel(); retryPause = RETRY_MS; lastBoard()?.let { connectBle(it, again = true) } }
            }
        }
    }

    override fun onCreate() {
        super.onCreate()
        tiles = TileStore(File(cacheDir, "tiles"))
        notifications = getSystemService(NotificationManager::class.java)
        I18n.init(this)
        channels()
        registerReceiver(bluetoothState, IntentFilter(BluetoothAdapter.ACTION_STATE_CHANGED))
    }

    /** Notification channels, named in the app's language (again when it changes). */
    fun channels() {
        notifications.createNotificationChannel(NotificationChannel(CHANNEL_LINK, I18n.t("Подключение к устройству"), NotificationManager.IMPORTANCE_LOW))
        notifications.createNotificationChannel(NotificationChannel(CHANNEL_MESSAGES, I18n.t("Сообщения"), NotificationManager.IMPORTANCE_HIGH))
        // Quiet hours and "sound off" of the page's settings: the same notifications without sound and vibration.
        notifications.createNotificationChannel(NotificationChannel(CHANNEL_QUIET, I18n.t("Сообщения без звука"), NotificationManager.IMPORTANCE_LOW))
    }

    override fun onBind(intent: Intent): IBinder = binder

    override fun onStartCommand(intent: Intent?, flags: Int, startId: Int): Int {
        val conversation = intent?.getStringExtra(EXTRA_CHAT)
        when (intent?.action) {
            ACTION_DISCONNECT -> disconnect(I18n.t("Отключено"))
            ACTION_REPLY -> if (conversation != null) RemoteInput.getResultsFromIntent(intent)?.getCharSequence(EXTRA_TEXT)?.toString()?.trim()?.takeIf { it.isNotEmpty() }
                ?.let { reply(conversation, it, intent.getLongExtra(EXTRA_TIME, 0)) }
            ACTION_READ -> if (conversation != null) { Prefs(this).addRead(conversation, maxOf(threads.remove(conversation), intent.getLongExtra(EXTRA_TIME, 0))); chatRead(conversation) }
            ACTION_DISMISS -> if (conversation != null) threads.remove(conversation)
            else -> if (api != null || connecting?.isActive == true) showForeground() else if (intent == null || intent.action == ACTION_RESUME) resume(fromBoot = true) else stopSelf()
        }
        // An answer to a notification that outlived the link must not keep an idle service.
        if (conversation != null && api == null && connecting?.isActive != true) stopSelf()
        // Killed by Android while the link is wanted: started again without an intent, which resumes it.
        return if (Prefs(this).stay) START_STICKY else START_NOT_STICKY
    }

    private fun lastBoard(): BluetoothDevice? = Prefs(this).last?.takeIf { it.optString("kind") == "ble" }
        ?.let { l -> runCatching { getSystemService(BluetoothManager::class.java).adapter?.getRemoteDevice(l.optString("id")) }.getOrNull() }

    /** Waits for the last board again: after a phone restart, an app update, or Android ended the service. */
    fun resume(fromBoot: Boolean = false) {
        if (api != null || connecting?.isActive == true) return
        val board = if (canResume(this)) lastBoard() else null
        if (board == null && !fromBoot) return
        publish("connecting", "ble", waitText())
        // Always, once started as a foreground service: Android ends an app that does not show it.
        showForeground()
        if (board == null) { stopLink(); publish("idle") } else { retryPause = RETRY_MS; connectBle(board, again = true) }
    }

    private fun waitText() = I18n.t("Жду плату: подключусь, когда она будет рядом")

    override fun onDestroy() {
        runCatching { unregisterReceiver(bluetoothState) }
        disconnect(null)
        scope.cancel()
        super.onDestroy()
    }

    fun stateJson(): String = state.toString()

    private fun publish(name: String, kind: String? = null, message: String? = null, label: String? = null) {
        state = JSONObject().put("state", name).put("kind", kind ?: JSONObject.NULL).put("message", message ?: JSONObject.NULL).put("label", label ?: JSONObject.NULL)
        onState(state.toString())
    }

    suspend fun request(method: String, path: String, body: String?): ApiReply {
        val reply = api?.request(method, path, body) ?: return ApiReply.failed(I18n.t("Устройство не подключено"))
        if (method == "GET" && path == "/api/messages" && reply.status == 200) pageMessages = reply.body
        return reply
    }

    /** The history as the page last read it: what comes after it is news for the background. */
    private var pageMessages: String? = null

    // Connecting: each path ends in connected (the board answered "status") or failed.

    fun connectUsb(device: UsbDevice) = start("usb", device.deviceName) { stage ->
        stage(I18n.t("Подключение по USB…"))
        flashPort = FlashPort.Usb(device)
        val link = UsbLink.open(this, device)
        val transport = LineTransport(link)
        if (!link.native) fastUsb(transport, link)
        val api = CommandApi(transport, "usb", UsbLink.describe(device), tiles,
            recover = if (link.native) null else ({ slowUsb(transport, link) }),
            whileWaiting = if (link.native) ({ transport.link.write(byteArrayOf('\r'.code.toByte())) }) else null)
        api to transport
    }

    @SuppressLint("MissingPermission")
    fun connectBle(device: BluetoothDevice, again: Boolean = false) = start("ble", device.address, again) { stage ->
        if (again) stage(waitText())
        val link = BleLink.open(this, device, again, stage)
        ble = link
        val transport = LineTransport(link)
        CommandApi(transport, "ble", device.name ?: "MeshMesh BLE", tiles) to transport
    }

    fun connectTcp(host: String, port: Int) = start("tcp", "$host:$port") { stage ->
        stage(I18n.t("Подключение к мосту {0}:{1}…", host, port))
        flashPort = FlashPort.Tcp(host, port)
        val transport = LineTransport(TcpLink.open(host, port))
        CommandApi(transport, "tcp", I18n.t("USB через компьютер ({0})", host), tiles) to transport
    }

    fun connectWifi(ssid: String?, password: String, address: String) = start("wifi", ssid ?: address) { stage ->
        // A chosen network, or none yet: Android joins it (its own confirmation). Otherwise the
        // phone is already on a network with this address (joined in settings, or a computer).
        val joined: WifiJoin.Joined?
        val existing = WifiJoin.findNetworkFor(this, address)
        val network = if (address == WifiJoin.DEVICE_ADDRESS && (ssid != null || existing == null)) {
            stage(if (ssid != null) I18n.t("Подключение к {0}… Подтвердите сеть в запросе Android", ssid) else I18n.t("Выберите точку MM-… в запросе Android"))
            joined = WifiJoin.join(this, ssid, password)
            wifi = joined
            joined.network
        } else {
            joined = null
            existing
        }
        stage(I18n.t("Проверка пароля…"))
        val api = HttpApi("http://$address", password, network, ssid ?: address)
        val check = api.request("GET", "/api/config", null)
        if (check.status == 401) throw IOException(I18n.t("Неверный пароль Wi-Fi"))
        if (check.status != 200) throw IOException(I18n.t("Устройство не отвечает по адресу {0}", address) + (check.body.takeIf { it.isNotBlank() }?.let { ": $it" } ?: ""))
        joined?.onLost = { api.onLost(I18n.t("Wi-Fi: точка доступа устройства пропала")) }
        Prefs(this).savePassword(ssid ?: address, password)
        api to null
    }

    /** again: the link was lost and the service, still in the foreground, waits for the board to come back. */
    private fun start(kind: String, id: String, again: Boolean = false, open: suspend (stage: (String) -> Unit) -> Pair<DeviceApi, LineTransport?>) {
        if (!again) { disconnect(null); Prefs(this).stay = false }
        flashPort = null
        connecting = scope.launch {
            val stage: (String) -> Unit = { publish("connecting", kind, it); if (again && foreground) showForeground() }
            var opened: DeviceApi? = null
            try {
                val (rawApi, transport) = open(stage)
                opened = rawApi
                stage(I18n.t("Чтение состояния…"))
                val status = rawApi.request("GET", "/api/status", null)
                if (status.status != 200) throw IOException(status.body.ifBlank { I18n.t("Устройство не ответило на status") })
                val s = JSONObject(status.body)
                val key = s.optString("public_key")
                val archive = if (key.matches(Regex("[a-fA-F0-9]{64}"))) withContext(Dispatchers.IO) { ArchiveApi(rawApi, File(filesDir, "messages"), key) } else rawApi
                val api = PackedApi(archive, { Prefs(this@MeshService).packing }) { mcmp(this@MeshService) }
                opened = api
                val board = s.optString("board_name").ifBlank { if (s.optString("board") == "heltec_v4") "Heltec V4" else "ThinkNode M9" }
                val node = s.optString("node").takeLast(6)
                val label = "$board · ${s.optString("name").ifBlank { node }}"
                this@MeshService.api = api
                api.onLost = { reason -> scope.launch { lost(api, reason) } }
                Prefs(this@MeshService).last = JSONObject().put("kind", kind).put("id", id).put("label", label)
                Prefs(this@MeshService).stay = kind == "ble"
                retryPause = RETRY_MS
                publish("connected", kind, null, "$label · ${KIND_TEXT[kind]}")
                rememberCredentials(api, s)
                goForeground()
                notifications.cancel(ID_LOST)
                schedulePolling()
                applyWardrive()
                ble?.relax(!uiVisible)
                if (kind == "usb" && transport != null) keepAliveUsb(api, transport)
            } catch (e: kotlinx.coroutines.CancellationException) {
                if (opened !== api) opened?.close() // cancelled while connecting
                throw e
            } catch (e: Throwable) {
                if (opened !== api) opened?.close()
                wifi?.release(); wifi = null
                ble = null
                if (again && e !is BleLink.NotPaired) {
                    // Still away (or Bluetooth is off): wait again, up to 5 minutes between the tries.
                    publish("connecting", kind, waitText())
                    connecting = scope.launch { delay(retryPause); retryPause = minOf(retryPause * 2, RETRY_MAX_MS); lastBoard()?.let { connectBle(it, again = true) } }
                    return@launch
                }
                val message = e.message ?: e.javaClass.simpleName
                if (again) { Prefs(this@MeshService).stay = false; stopLink(); if (!uiVisible) notify(ID_LOST, I18n.t("Связь с устройством потеряна"), message, "") }
                publish("failed", kind, message)
            }
        }
    }

    /** Over USB or BLE the board tells its access point password: Wi-Fi then needs no typing. */
    private suspend fun rememberCredentials(api: DeviceApi, status: JSONObject) {
        if (api.kind == "wifi" || !status.optBoolean("wifi")) return
        val c = runCatching { JSONObject(api.request("GET", "/api/connections", null).body) }.getOrNull() ?: return
        val ssid = c.optString("ssid"); val password = c.optString("password")
        if (ssid.isNotEmpty() && password.isNotEmpty()) Prefs(this).savePassword(ssid, password)
    }

    // M9 over its CH340: 921600 baud for map tiles (tools/maps.py does the same).
    private suspend fun fastUsb(transport: LineTransport, link: UsbLink) {
        val ok = runCatching { transport.exclusive { exchange("baud 921600") } }.getOrNull()?.startsWith("OK") == true
        if (ok) { delay(150); link.setBaud(921600) }
    }

    private suspend fun slowUsb(transport: LineTransport, link: UsbLink): Boolean {
        if (link.baud == 115200) return false
        transport.exclusive { link.setBaud(115200) }
        return true
    }

    /** The M9 returns to 115200 baud after 10 s without input: a carriage return every 3 s idle. */
    private fun keepAliveUsb(api: DeviceApi, transport: LineTransport) {
        keepAlive?.cancel()
        keepAlive = scope.launch {
            while (isActive && this@MeshService.api === api) {
                delay(1000)
                if (System.currentTimeMillis() - transport.lastActivity > 3000) runCatching { transport.poke(byteArrayOf('\r'.code.toByte())) }
            }
        }
    }

    private fun lost(which: DeviceApi, reason: String) {
        if (api !== which) return
        api = null
        which.close()
        ble = null
        val board = if (which.kind == "ble") lastBoard() else null
        if (board == null) stopLink() else { stopWardrive(); background?.cancel(); background = null; keepAlive?.cancel(); keepAlive = null }
        publish("lost", which.kind, reason)
        if (board != null) connectBle(board, again = true)
        // A link that comes back by itself within half a minute is not worth a notification.
        val loss = ++losses
        scope.launch {
            if (board != null) delay(30_000)
            if (loss == losses && api == null && !uiVisible && Alerts(Prefs(this@MeshService).alerts).lost) notify(ID_LOST, I18n.t("Связь с устройством потеряна"), reason, "")
        }
    }

    // Firmware from the site over the USB link (flash/FirmwareUpdate): the ROM loader takes the port,
    // then the app connects again. A failed write can be repeated: the board stays in its loader.
    private var flashPort: FlashPort? = null
    private var flashEnv: String? = null
    private var flashLang: String? = null
    private var flashing: Job? = null
    val flashingNow get() = flashing?.isActive == true
    /** Set by the activity: Android's access question for a USB device that appears during an update. */
    var askUsb: (suspend (UsbDevice) -> Boolean)? = null

    private suspend fun usbAccess(d: UsbDevice) = getSystemService(UsbManager::class.java).hasPermission(d) || askUsb?.invoke(d) == true

    fun flashFirmware(retry: Boolean) {
        if (flashing?.isActive == true) return
        val port = flashPort ?: return publish("failed", null, I18n.t("Прошивка ставится только при подключении по USB"))
        flashing = scope.launch {
            if (!retry) { flashEnv = null; flashLang = null }
            if (!retry) api?.let { a ->
                runCatching {
                    val status = JSONObject(a.request("GET", "/api/status", null).body)
                    flashEnv = FirmwareUpdate.envFor(status)
                    flashLang = FirmwareUpdate.langFor(status) { JSONObject(a.request("GET", "/api/config", null).body) }
                }
            }
            val env = flashEnv
            if (env.isNullOrEmpty()) return@launch publish("failed", port.kind, I18n.t("Не удалось определить плату"))
            disconnect(null)
            flashPort = port
            try {
                val target = FirmwareUpdate(this@MeshService, port, env, flashLang, ::usbAccess) { s -> state = s; onState(s.toString()) }.run()
                flashEnv = null
                publish("flashing", port.kind, I18n.t("MeshMesh {0} записана. Подключение…", target.version))
                delay(5000)
                when (port) {
                    is FlashPort.Tcp -> connectTcp(port.host, port.port)
                    is FlashPort.Usb -> {
                        // Native USB and nRF52 boards come back as a new USB device after their restart.
                        var d: UsbDevice? = null
                        for (i in 0 until 15) { d = port.appDevice(this@MeshService); if (d != null) break; delay(1000) }
                        if (d != null && usbAccess(d)) connectUsb(d)
                        else publish("idle", "usb", I18n.t("MeshMesh {0} установлена. Подключите плату снова", target.version))
                    }
                }
            } catch (e: kotlinx.coroutines.CancellationException) {
                throw e
            } catch (e: Throwable) {
                state = JSONObject().put("state", "failed").put("kind", port.kind).put("flash", true)
                    .put("message", (e.message ?: e.javaClass.simpleName) + I18n.t(". Ключ, настройки и история не затронуты; повторите обновление"))
                onState(state.toString())
            }
        }
    }

    fun disconnect(reason: String?) {
        connecting?.cancel(); connecting = null
        losses++
        if (reason != null) Prefs(this).stay = false // the user ended it
        ble = null
        val old = api
        api = null
        old?.close()
        stopLink()
        if (reason != null) publish("idle", old?.kind, reason)
    }

    private fun stopLink() {
        stopWardrive()
        background?.cancel(); background = null
        keepAlive?.cancel(); keepAlive = null
        wifi?.release(); wifi = null
        runCatching { stopForeground(STOP_FOREGROUND_REMOVE) }
        foreground = false
        stopSelf()
    }

    private var foreground = false

    /** Started once per link; Android then calls onStartCommand, which only shows the notification. */
    private fun goForeground() {
        if (!foreground) runCatching { startForegroundService(Intent(this, MeshService::class.java)) }
        showForeground()
    }

    private fun showForeground() {
        val label = state.optString("label")
        val open = PendingIntent.getActivity(this, 0, Intent(this, MainActivity::class.java).addFlags(Intent.FLAG_ACTIVITY_SINGLE_TOP), PendingIntent.FLAG_IMMUTABLE)
        val stop = PendingIntent.getService(this, 1, Intent(this, MeshService::class.java).setAction(ACTION_DISCONNECT), PendingIntent.FLAG_IMMUTABLE)
        val n = Notification.Builder(this, CHANNEL_LINK)
            .setSmallIcon(R.drawable.ic_stat).setColor(0xFF1FC2AE.toInt())
            .setContentTitle(if (api != null) I18n.t("MeshMesh подключён") else Prefs(this).last?.optString("label").orEmpty().ifBlank { "MeshMesh" })
            .setContentText(if (api != null) label else state.optString("message"))
            .setContentIntent(open).setOngoing(true)
            .addAction(Notification.Action.Builder(null, I18n.t("Отключить"), stop).build())
            .build()
        // The phone's position for the wardrive log keeps coming with the screen off: a location service as well.
        // Started from the background the location type is refused: the link alone then (uiVisible adds it later).
        val link = ServiceInfo.FOREGROUND_SERVICE_TYPE_CONNECTED_DEVICE
        for (type in if (fixWanted()) listOf(link or ServiceInfo.FOREGROUND_SERVICE_TYPE_LOCATION, link) else listOf(link)) try {
            startForeground(ID_LINK, n, type)
            foreground = true
            break
        } catch (_: Exception) {
            // Not allowed from the background on this Android: the link still works while the app is open.
        }
    }

    // The phone's position for the board's wardrive log (docs/wardrive.md): while it is on and the link is up, GPS
    // fixes of 50 m or better go to the board every 5 s ("fix"); the board uses each one for 30 s.
    private var fixJob: Job? = null
    private var fix: Location? = null
    private var fixAt = 0L
    private var fixSentAt = 0L
    private val fixListener = LocationListener { fix = it; fixAt = SystemClock.elapsedRealtime() }

    private fun fixAllowed() = checkSelfPermission(Manifest.permission.ACCESS_FINE_LOCATION) == PackageManager.PERMISSION_GRANTED
    private fun fixWanted() = Prefs(this).wardriveFix && fixAllowed()

    fun wardriveLocation(on: Boolean) {
        Prefs(this).wardriveFix = on
        applyWardrive()
        if (foreground) showForeground()
    }

    fun wardriveState(): String {
        val f = fix
        val o = JSONObject().put("on", Prefs(this).wardriveFix).put("permission", fixAllowed())
        if (f != null) o.put("accuracy", f.accuracy.toDouble()).put("fix_age", (SystemClock.elapsedRealtime() - fixAt) / 1000)
        if (fixSentAt > 0) o.put("age", (SystemClock.elapsedRealtime() - fixSentAt) / 1000)
        return o.toString()
    }

    @SuppressLint("MissingPermission") // fixWanted checks it
    private fun applyWardrive() {
        stopWardrive()
        if (!fixWanted() || api == null) return
        val manager = getSystemService(LocationManager::class.java) ?: return
        runCatching { manager.requestLocationUpdates(LocationManager.GPS_PROVIDER, 2000L, 0f, fixListener, mainLooper) }
        fixJob = scope.launch {
            while (isActive) {
                val f = fix
                val api = api
                if (api != null && f != null && SystemClock.elapsedRealtime() - fixAt < 10_000 && f.hasAccuracy() && f.accuracy <= 50f) {
                    val body = JSONObject().put("action", "fix").put("lat", f.latitude).put("lon", f.longitude).put("accuracy", f.accuracy.toDouble())
                    if (runCatching { api.request("POST", "/api/wardrive", body.toString()).status }.getOrDefault(0) == 200) fixSentAt = SystemClock.elapsedRealtime()
                }
                delay(5000)
            }
        }
    }

    private fun stopWardrive() {
        fixJob?.cancel(); fixJob = null
        runCatching { getSystemService(LocationManager::class.java)?.removeUpdates(fixListener) }
        fix = null
    }

    // Background: the page is not polling, so the service does (every 8 s). A change of the RX counter
    // rereads the history and the chess, checkers and sea battle games (else every 32 s); incoming messages after
    // the last one seen, game news (ChessNews, DuelNews) and new nodes become notifications as the page's settings
    // say (Alerts; its "chess" switch is the page's "Games").
    private var lastRx = -1
    private var lastRev = ""
    private var lastSeen: Set<String>? = null

    private fun incoming(messages: String): List<JSONObject> {
        val a = JSONArray(messages)
        return (0 until a.length()).map { a.getJSONObject(it) }.filter { !it.optBoolean("outgoing") }
    }
    // Without the time: the board fills it in later for messages received before its clock was set.
    private fun key(m: JSONObject) = "${m.optLong("session")}|${m.optString("source")}|${m.optLong("id")}|${m.optString("text").hashCode()}"
    private var chessGames: JSONArray? = null
    private var duelGames: JSONArray? = null
    private var knownNodes: Set<String>? = null
    private var channelNames = HashMap<String, String>()

    private fun schedulePolling() {
        background?.cancel(); background = null
        if (uiVisible || api == null) { lastRx = -1; lastSeen = null; chessGames = null; duelGames = null; knownNodes = null; return }
        background = scope.launch {
            // A message between the page's last look and the first poll is news too.
            pageMessages?.let { page -> pageMessages = null; lastSeen = withContext(Dispatchers.Default) { runCatching { incoming(page).map(::key).toSet() }.getOrNull() } }
            var round = 0
            while (isActive) {
                val api = api ?: break
                val began = SystemClock.elapsedRealtime()
                val heard = runCatching { pollStatus(api) }.getOrDefault(false)
                if (heard || round % 4 == 0) { runCatching { pollChess(api) }; runCatching { pollDuel(api) } }
                round++
                delay((began + 8000 - SystemClock.elapsedRealtime()).coerceAtLeast(2000))
            }
        }
    }

    /** True when the board received something since the last poll. */
    private suspend fun pollStatus(api: DeviceApi): Boolean {
        val reply = api.request("GET", "/api/status", null)
        if (reply.status != 200) return false
        val status = JSONObject(reply.body)
        val rx = status.optInt("rx", -1)
        if (rx == lastRx) return false
        val first = lastRx < 0
        // Other people's packets move the counter too; the messages (21 KB over Bluetooth) are read when they changed.
        val rev = if (status.has("history_rev")) "${status.optInt("boot")}/${status.optLong("history_rev")}" else ""
        if (!first && rev.isNotEmpty() && rev == lastRev) {
            lastRx = rx
            val alerts = Alerts(Prefs(this).alerts)
            if (alerts.nodes) pollNodes(api, alerts) else knownNodes = null
            return true
        }
        // 20 KB: seconds over the quiet link of the background, one second over the fast one.
        ble?.relax(false)
        val messages = try { api.request("GET", "/api/messages", null) } finally { ble?.relax(!uiVisible) }
        if (messages.status != 200) return false
        lastRx = rx; lastRev = rev
        val incoming = withContext(Dispatchers.Default) { incoming(messages.body) }
        val previous = lastSeen
        lastSeen = incoming.map(::key).toSet()
        if (previous == null) return !first
        val fresh = incoming.filter { key(it) !in previous }.takeLast(MAX_FRESH)
        val alerts = Alerts(Prefs(this).alerts)
        val me = status.optString("name")
        for (m in fresh) {
            val id = Alerts.conversation(m)
            val how = alerts.forMessage(id, m.optString("text"), me) ?: continue
            val from = m.optString("name").ifBlank { m.optString("source") }
            titles[id] = if (Alerts.isChannel(id)) channelName(api, id) else from
            threads.add(id, Threads.Line((if (how == "mention") "@ " else "") + from, if (Mcmp.isPacked(m.optString("text"))) I18n.t("Сжатое сообщение (MCMP): не удалось раскрыть") else m.optString("text"), m.optLong("time")))
            showThread(id, alerts)
        }
        if (alerts.nodes) pollNodes(api, alerts) else knownNodes = null
        return true
    }

    private suspend fun channelName(api: DeviceApi, id: String): String {
        if (id == "ALL") return "Public"
        if (id !in channelNames) runCatching {
            val list = JSONObject(api.request("GET", "/api/channels", null).body).optJSONArray("channels")
            for (i in 0 until (list?.length() ?: 0)) list!!.getJSONObject(i).let { channelNames[it.optString("id")] = it.optString("name") }
        }
        return channelNames[id]?.ifBlank { null } ?: I18n.t("Канал")
    }

    /** Nodes heard for the first time while the app is in the background (after a change of the RX counter). */
    private suspend fun pollNodes(api: DeviceApi, alerts: Alerts) {
        val reply = api.request("GET", "/api/nodes", null)
        if (reply.status != 200) return
        val a = JSONArray(reply.body)
        val ids = (0 until a.length()).map { a.getJSONObject(it) }
        val before = knownNodes
        knownNodes = ids.map { it.optString("id") }.toSet()
        if (before != null) for (p in ids.filter { it.optString("id") !in before })
            notify(ID_NODE + (p.optString("id").hashCode() and 0xFFFF), I18n.t("Новый узел"), p.optString("name").ifBlank { p.optString("id") }, "node/" + p.optString("id"), alerts)
    }

    private suspend fun pollChess(api: DeviceApi) {
        val reply = api.request("GET", "/api/chess", null)
        if (reply.status != 200) return
        val games = JSONObject(reply.body).optJSONArray("games") ?: return
        // One notification per game, replaced by its next news; a tap opens the board.
        val alerts = Alerts(Prefs(this).alerts)
        chessGames?.takeIf { alerts.chess }?.let { before ->
            for (n in ChessNews.between(before, games))
                notify(ID_CHESS + (n.game.toIntOrNull(16) ?: 0), I18n.t("Шахматы · {0}", n.title), n.text, "board/${n.game}", alerts)
        }
        chessGames = games
    }

    /** Checkers and sea battle (firmware 0.33.0+; older firmware answers an error and is skipped). */
    private suspend fun pollDuel(api: DeviceApi) {
        val reply = api.request("GET", "/api/duel", null)
        if (reply.status != 200) return
        val games = JSONObject(reply.body).optJSONArray("games") ?: return
        val alerts = Alerts(Prefs(this).alerts)
        duelGames?.takeIf { alerts.chess }?.let { before ->
            for (n in DuelNews.between(before, games))
                notify(ID_DUEL + (n.game.toIntOrNull(16) ?: 0), n.title, n.text, "duel/${n.game}", alerts)
        }
        duelGames = games
    }

    // One notification per conversation (Threads) with its last messages, a reply field and "read".
    private val threads = Threads()
    private val titles = HashMap<String, String>()
    private val cleared = HashSet<String>()

    private fun chatIntent(action: String, conversation: String, time: Long) = Intent(this, MeshService::class.java).setAction(action)
        .setData(Uri.fromParts("chat", conversation, null)).putExtra(EXTRA_CHAT, conversation).putExtra(EXTRA_TIME, time)

    /** alerts: a new message, with its sound; null: the same notification after the user's own reply. */
    private fun showThread(conversation: String, alerts: Alerts?, failed: Boolean = false) {
        if (Build.VERSION.SDK_INT >= 33 && checkSelfPermission(Manifest.permission.POST_NOTIFICATIONS) != PackageManager.PERMISSION_GRANTED) return
        val lines = threads.of(conversation).ifEmpty { return }
        val time = lines.maxOf { it.time }
        val channel = Alerts.isChannel(conversation)
        val title = titles[conversation] ?: I18n.t("Сообщения")
        val style = NotificationCompat.MessagingStyle(Person.Builder().setName(I18n.t("Вы")).build()).setGroupConversation(channel)
        if (channel) style.conversationTitle = title
        for (l in lines) style.addMessage(l.text, if (l.time > 0) l.time * 1000 else System.currentTimeMillis(), l.from?.let { Person.Builder().setName(it).build() })
        val flags = PendingIntent.FLAG_UPDATE_CURRENT
        val open = PendingIntent.getActivity(this, 0, Intent(this, MainActivity::class.java).setData(Uri.fromParts("chat", conversation, null))
            .putExtra(MainActivity.EXTRA_ROUTE, "chat/$conversation").addFlags(Intent.FLAG_ACTIVITY_SINGLE_TOP), flags or PendingIntent.FLAG_IMMUTABLE)
        val reply = PendingIntent.getService(this, 0, chatIntent(ACTION_REPLY, conversation, time), flags or (if (Build.VERSION.SDK_INT >= 31) PendingIntent.FLAG_MUTABLE else 0))
        val read = PendingIntent.getService(this, 0, chatIntent(ACTION_READ, conversation, time), flags or PendingIntent.FLAG_IMMUTABLE)
        val gone = PendingIntent.getService(this, 0, chatIntent(ACTION_DISMISS, conversation, time), flags or PendingIntent.FLAG_IMMUTABLE)
        val a = alerts ?: Alerts(Prefs(this).alerts)
        val n = NotificationCompat.Builder(this, if (a.sound && !a.quietAt()) CHANNEL_MESSAGES else CHANNEL_QUIET)
            .setSmallIcon(R.drawable.ic_stat).setColor(0xFF1FC2AE.toInt()).setStyle(style)
            .setContentTitle(title).setContentText(lines.last().text).setCategory(NotificationCompat.CATEGORY_MESSAGE)
            .setContentIntent(open).setDeleteIntent(gone).setAutoCancel(true).setOnlyAlertOnce(alerts == null)
            .addAction(NotificationCompat.Action.Builder(0, I18n.t("Ответить"), reply).setAllowGeneratedReplies(false).setSemanticAction(NotificationCompat.Action.SEMANTIC_ACTION_REPLY)
                .setShowsUserInterface(false).addRemoteInput(RemoteInput.Builder(EXTRA_TEXT).setLabel(I18n.t("Ответить")).build()).build())
            .addAction(NotificationCompat.Action.Builder(0, I18n.t("Прочитано"), read).setSemanticAction(NotificationCompat.Action.SEMANTIC_ACTION_MARK_AS_READ)
                .setShowsUserInterface(false).build())
        // The answered notification shows the reply for a moment and leaves; a reply that was not sent stays.
        if (alerts == null && !failed) n.setTimeoutAfter(REPLY_SHOWN_MS)
        cleared -= conversation
        notifications.notify("chat/$conversation", ID_MESSAGE, n.build())
    }

    private fun reply(conversation: String, text: String, time: Long) = scope.launch {
        if (api == null) withTimeoutOrNull(REPLY_WAIT_MS) { while (api == null && connecting?.isActive == true) delay(300) }
        val sent = request("POST", "/api/send", JSONObject().put("to", conversation).put("text", text).toString())
        val ok = sent.status == 200
        threads.add(conversation, Threads.Line(null, if (ok) text else I18n.t("Не отправлено: {0}", text), System.currentTimeMillis() / 1000))
        showThread(conversation, null, failed = !ok)
        if (ok) { threads.remove(conversation); Prefs(this@MeshService).addRead(conversation, time) }
    }

    /** The conversation was read on the page (called again and again while its chat is open). */
    fun chatRead(conversation: String) {
        val shown = threads.of(conversation).isNotEmpty()
        threads.remove(conversation)
        if (cleared.add(conversation) || shown) notifications.cancel("chat/$conversation", ID_MESSAGE)
    }

    private fun notify(id: Int, title: String, text: String, route: String, alerts: Alerts = Alerts(Prefs(this).alerts)) {
        if (Build.VERSION.SDK_INT >= 33 && checkSelfPermission(android.Manifest.permission.POST_NOTIFICATIONS) != android.content.pm.PackageManager.PERMISSION_GRANTED) return
        val open = PendingIntent.getActivity(this, id, Intent(this, MainActivity::class.java).putExtra(MainActivity.EXTRA_ROUTE, route)
            .addFlags(Intent.FLAG_ACTIVITY_SINGLE_TOP), PendingIntent.FLAG_IMMUTABLE or PendingIntent.FLAG_UPDATE_CURRENT)
        notifications.notify(id, Notification.Builder(this, if (alerts.sound && !alerts.quietAt()) CHANNEL_MESSAGES else CHANNEL_QUIET)
            .setSmallIcon(R.drawable.ic_stat).setColor(0xFF1FC2AE.toInt())
            .setContentTitle(title).setContentText(text).setStyle(Notification.BigTextStyle().bigText(text))
            .setContentIntent(open).setAutoCancel(true).build())
    }

    companion object {
        const val ACTION_DISCONNECT = "org.meshmesh.app.DISCONNECT"
        const val ACTION_RESUME = "org.meshmesh.app.RESUME"
        const val ACTION_REPLY = "org.meshmesh.app.REPLY"
        const val ACTION_READ = "org.meshmesh.app.READ"
        const val ACTION_DISMISS = "org.meshmesh.app.DISMISS"
        const val EXTRA_CHAT = "chat"
        const val EXTRA_TIME = "time"
        const val EXTRA_TEXT = "text"
        private const val RETRY_MS = 5_000L
        private const val RETRY_MAX_MS = 300_000L
        private const val REPLY_WAIT_MS = 20_000L
        private const val REPLY_SHOWN_MS = 5_000L
        private const val MAX_FRESH = 20

        /** A Bluetooth link the user has not ended, and the phone still allows it. */
        fun canResume(c: Context): Boolean = Prefs(c).stay && Prefs(c).last?.optString("kind") == "ble" &&
            (Build.VERSION.SDK_INT < 31 || c.checkSelfPermission(Manifest.permission.BLUETOOTH_CONNECT) == PackageManager.PERMISSION_GRANTED)
        const val CHANNEL_LINK = "link"
        const val CHANNEL_MESSAGES = "messages"
        private var codec: Mcmp? = null
        /** The language model (3 MB in memory) is read when the first compressed message needs it. */
        @Synchronized fun mcmp(c: Context): Mcmp = codec ?: Mcmp(c.applicationContext.assets.open("mcmp.bin")).also { codec = it }
        const val CHANNEL_QUIET = "quiet"
        const val ID_LINK = 1
        const val ID_MESSAGE = 1000 // with the tag "chat/ID": one notification per conversation
        const val ID_CHESS = 100000 // + the game number: one notification per game
        const val ID_LOST = 4
        const val ID_NODE = 200000 // + a hash of the node ID
        const val ID_DUEL = 300000 // + the game number: one notification per checkers or sea battle game
        val KIND_TEXT get() = mapOf("wifi" to "Wi-Fi", "ble" to "Bluetooth", "usb" to "USB", "tcp" to I18n.t("USB через компьютер"))
    }
}
